#include "flash.h"

#include <string.h>

#include "flash-driver.h"

#define FLASH_BASE					0xA0000000
#define FLASH_MAX_WINDOW_SIZE_LOG2	26
#define FLASH_EBU_MASK0_SIZE_LOG2	27
#define FLASH_QUERY_SIGNATURE		0x595251
#define FLASH_BLANK_BYTE			0xFF
#define FLASH_TIMEOUT_MARGIN		4
#define FLASH_MAX_TIME_EXPONENT		28
#define FLASH_PROBE_QUERY_OFFSET	(0x555 * sizeof(uint16_t))
#define FLASH_PROBE_AMD_RESET		0xF0
#define FLASH_PROBE_INTEL_RESET		0xFF
#define FLASH_BUSAP_MAX_DELAYS		0xFFFFFFFF

enum flash_query_word {
	FLASH_QUERY_SIGNATURE_WORD = 0x10,
	FLASH_QUERY_COMMAND_SET = 0x13,
	FLASH_QUERY_BUFFER_PROGRAM_TYPICAL_US = 0x20,
	FLASH_QUERY_BLOCK_ERASE_TYPICAL_MS = 0x21,
	FLASH_QUERY_BUFFER_PROGRAM_MAX_FACTOR = 0x24,
	FLASH_QUERY_BLOCK_ERASE_MAX_FACTOR = 0x25,
	FLASH_QUERY_DEVICE_SIZE = 0x27,
	FLASH_QUERY_WRITE_BUFFER_SIZE = 0x2A,
	FLASH_QUERY_REGION_COUNT = 0x2C,
	FLASH_QUERY_REGIONS = 0x2D,
};

typedef struct flash_die_t flash_die_t;

struct flash_die_t {
	uint32_t size_log2;
	uint32_t region_count;
	flash_region_t regions[FLASH_MAX_REGIONS];
};

static const uint8_t flash_chip_selects[FLASH_MAX_CHIPS] = { 0, 2, 3 };
static flash_chip_t flash_chips[FLASH_MAX_CHIPS];
static uint32_t flash_chip_count;
flash_idle_handler_t flash_idle_handler;

static uint32_t flash_read_query(uint32_t address, uint32_t word, uint32_t byte_count) {
	uint32_t value = 0;
	for (uint32_t i = 0; i < byte_count; i++)
		value |= (MMIO16(address + (word + i) * sizeof(uint16_t)) & 0xFF) << (i * 8);
	return value;
}

static void flash_cs_mount(uint32_t cs, uint32_t address, uint32_t size_log2) {
	EBU_ADDRSEL(cs) = EBU_ADDRSEL_REGENAB | ((FLASH_EBU_MASK0_SIZE_LOG2 - size_log2) << EBU_ADDRSEL_MASK_SHIFT) |
		((address >> 12) << EBU_ADDRSEL_BASE_SHIFT);
	EBU_BUSCON(cs) = EBU_BUSCON_AALIGN | (1 << EBU_BUSCON_CTYPE_SHIFT) | (1 << EBU_BUSCON_CMULT_SHIFT) |
		EBU_BUSCON_DLOAD | (1 << EBU_BUSCON_BCGEN_SHIFT) | (1 << EBU_BUSCON_PORTW_SHIFT);
	EBU_BUSAP(cs) = FLASH_BUSAP_MAX_DELAYS;
}

static void flash_cs_unmount(uint32_t cs) {
	EBU_ADDRSEL(cs) = 0;
	EBU_BUSCON(cs) = 0;
}

static uint32_t flash_read_max_time(uint32_t address, enum flash_query_word typical, enum flash_query_word max_factor) {
	uint32_t typical_exponent = flash_read_query(address, typical, 1);
	uint32_t exponent = typical_exponent + flash_read_query(address, max_factor, 1);
	if (typical_exponent == 0 || exponent > FLASH_MAX_TIME_EXPONENT)
		return 0;
	return 1 << exponent;
}

static void flash_probe_reset(uint32_t address) {
	MMIO16(address) = FLASH_PROBE_AMD_RESET;
	MMIO16(address) = FLASH_PROBE_INTEL_RESET;
}

static bool flash_chip_probe(flash_chip_t *chip, flash_die_t *die) {
	uint32_t address = chip->address;

	flash_probe_reset(address);
	MMIO16(address + FLASH_PROBE_QUERY_OFFSET) = FLASH_READ_QUERY;
	bool has_signature = flash_read_query(address, FLASH_QUERY_SIGNATURE_WORD, 3) == FLASH_QUERY_SIGNATURE;
	uint32_t command_set = flash_read_query(address, FLASH_QUERY_COMMAND_SET, 2);
	uint32_t write_buffer_size_log2 = flash_read_query(address, FLASH_QUERY_WRITE_BUFFER_SIZE, 2);
	uint32_t program_max_us = flash_read_max_time(
		address, FLASH_QUERY_BUFFER_PROGRAM_TYPICAL_US, FLASH_QUERY_BUFFER_PROGRAM_MAX_FACTOR
	);
	uint32_t erase_max_ms = flash_read_max_time(
		address, FLASH_QUERY_BLOCK_ERASE_TYPICAL_MS, FLASH_QUERY_BLOCK_ERASE_MAX_FACTOR
	);
	die->size_log2 = flash_read_query(address, FLASH_QUERY_DEVICE_SIZE, 1);
	die->region_count = flash_read_query(address, FLASH_QUERY_REGION_COUNT, 1);
	if (has_signature && die->region_count <= FLASH_MAX_REGIONS) {
		for (uint32_t i = 0; i < die->region_count; i++) {
			uint32_t region = flash_read_query(address, FLASH_QUERY_REGIONS + i * 4, 4);
			die->regions[i].block_count = (region & 0xFFFF) + 1;
			die->regions[i].block_size = (region >> 16) * 256;
		}
	}
	flash_probe_reset(address);

	if (!has_signature)
		return false;
	if (die->region_count > FLASH_MAX_REGIONS)
		return false;
	if (die->size_log2 >= 32)
		return false;
	if (write_buffer_size_log2 == 0 || write_buffer_size_log2 >= 32)
		return false;
	if (program_max_us == 0 || erase_max_ms == 0)
		return false;

	uint32_t write_buffer_size = 1 << write_buffer_size_log2;
	uint64_t regions_size = 0;
	for (uint32_t i = 0; i < die->region_count; i++) {
		const flash_region_t *region = &die->regions[i];
		if (region->block_size > FLASH_MAX_BLOCK_SIZE || region->block_size % write_buffer_size != 0)
			return false;
		regions_size += (uint64_t) region->block_count * region->block_size;
	}
	if (regions_size != (uint64_t) 1 << die->size_log2)
		return false;

	switch (command_set) {
		case FLASH_COMMAND_SET_INTEL_EXTENDED:
		case FLASH_COMMAND_SET_INTEL:
		case FLASH_COMMAND_SET_INTEL_M18:
			chip->driver = &flash_intel_driver;
			break;
		case FLASH_COMMAND_SET_AMD:
			chip->driver = &flash_amd_driver;
			break;
		default:
			return false;
	}

	chip->command_set = command_set;
	chip->write_buffer_size = write_buffer_size;
	chip->program_timeout_ms = (program_max_us / 1000 + 1) * FLASH_TIMEOUT_MARGIN;
	chip->erase_timeout_ms = erase_max_ms * FLASH_TIMEOUT_MARGIN;
	chip->driver->chip_init(chip);
	return true;
}

static bool flash_is_filled(const uint8_t *data, uint32_t size, uint8_t value) {
	for (uint32_t i = 0; i < size; i++) {
		if (data[i] != value)
			return false;
	}
	return true;
}

static void flash_chip_read_plane(
	const flash_chip_t *chip,
	enum flash_space space,
	uint32_t offset,
	void *data,
	uint32_t size
) {
	uint32_t plane_offset = space == FLASH_SPACE_OTP ? chip->driver->otp_offset : 0;
	chip->driver->space_enter(chip, space);
	memcpy(data, (const void *) (chip->address + plane_offset + offset), size);
	chip->driver->space_leave(chip, space);
}

static bool flash_chip_is_same_die(const flash_chip_t *first, const flash_chip_t *second) {
	bool has_same_id = first->command_set == second->command_set && first->vid == second->vid &&
		memcmp(first->pid, second->pid, sizeof(first->pid)) == 0;
	if (!has_same_id)
		return false;

	MMIO16(first->address + FLASH_PROBE_QUERY_OFFSET) = FLASH_READ_QUERY;
	bool is_query_shared = flash_read_query(second->address, FLASH_QUERY_SIGNATURE_WORD, 3) == FLASH_QUERY_SIGNATURE;
	flash_probe_reset(first->address);
	return is_query_shared;
}

static void flash_chip_set_window_regions(flash_chip_t *chip, const flash_die_t *die, uint32_t die_offset) {
	uint64_t window_end = (uint64_t) die_offset + chip->size;
	uint64_t region_start = 0;

	chip->region_count = 0;
	for (uint32_t i = 0; i < die->region_count; i++) {
		const flash_region_t *region = &die->regions[i];
		uint64_t region_end = region_start + (uint64_t) region->block_count * region->block_size;
		uint64_t start = MAX(region_start, die_offset);
		uint64_t end = MIN(region_end, window_end);
		if (start < end) {
			chip->regions[chip->region_count].block_count = (end - start) / region->block_size;
			chip->regions[chip->region_count].block_size = region->block_size;
			chip->region_count++;
		}
		region_start = region_end;
	}
}

void flash_init(flash_idle_handler_t idle_handler) {
	flash_idle_handler = idle_handler;
	for (uint32_t i = 0; i < FLASH_MAX_CHIPS; i++)
		flash_cs_unmount(flash_chip_selects[i]);

	uint32_t max_window_size = 1 << FLASH_MAX_WINDOW_SIZE_LOG2;
	uint32_t next_address = FLASH_BASE;
	const flash_chip_t *previous = NULL;
	uint32_t previous_die_offset = 0;
	for (uint32_t i = 0; i < FLASH_MAX_CHIPS; i++) {
		flash_chip_t *chip = &flash_chips[flash_chip_count];
		flash_die_t die;
		memset(chip, 0, sizeof(*chip));
		chip->cs = flash_chip_selects[i];
		chip->address = (next_address + max_window_size - 1) & ~(max_window_size - 1);

		flash_cs_mount(chip->cs, chip->address, FLASH_MAX_WINDOW_SIZE_LOG2);
		if (!flash_chip_probe(chip, &die)) {
			flash_cs_unmount(chip->cs);
			continue;
		}

		uint32_t window_size_log2 = MIN(die.size_log2, FLASH_MAX_WINDOW_SIZE_LOG2);
		uint64_t die_size = (uint64_t) 1 << die.size_log2;
		uint32_t die_offset = 0;
		if (previous != NULL) {
			uint64_t previous_end = (uint64_t) previous_die_offset + previous->size;
			if (previous_end < die_size && flash_chip_is_same_die(previous, chip))
				die_offset = previous_end;
		}

		chip->size = 1 << window_size_log2;
		chip->address = (next_address + chip->size - 1) & ~(chip->size - 1);
		flash_cs_mount(chip->cs, chip->address, window_size_log2);
		flash_chip_set_window_regions(chip, &die, die_offset);

		next_address = chip->address + chip->size;
		previous = chip;
		previous_die_offset = die_offset;
		flash_chip_count++;
	}
}

uint32_t flash_get_chip_count(void) {
	return flash_chip_count;
}

const flash_chip_t *flash_get_chip(uint32_t index) {
	return &flash_chips[index];
}

static const flash_chip_t *flash_find_chip(uint32_t address) {
	for (uint32_t i = 0; i < flash_chip_count; i++) {
		const flash_chip_t *chip = &flash_chips[i];
		if (address - chip->address < chip->size)
			return chip;
	}
	return NULL;
}

uint32_t flash_get_space_size(const flash_chip_t *chip, enum flash_space space) {
	switch (space) {
		case FLASH_SPACE_MAIN:
			return chip->size;
		case FLASH_SPACE_EFA:
			return chip->efa_size;
		case FLASH_SPACE_OTP:
			return chip->driver->otp_size;
	}
	return 0;
}

bool flash_is_range_valid(enum flash_space space, uint32_t address, uint32_t size) {
	const flash_chip_t *chip = flash_find_chip(address);
	if (chip == NULL)
		return false;

	if (space == FLASH_SPACE_MAIN) {
		while (size > chip->address + chip->size - address) {
			size -= chip->address + chip->size - address;
			address = chip->address + chip->size;
			chip = flash_find_chip(address);
			if (chip == NULL)
				return false;
		}
		return true;
	}

	uint32_t plane_size = flash_get_space_size(chip, space);
	uint32_t plane_offset = address - chip->address;
	return plane_offset <= plane_size && size <= plane_size - plane_offset;
}

const uint8_t *flash_read(enum flash_space space, uint32_t address, uint8_t *buffer, uint32_t size) {
	if (space == FLASH_SPACE_MAIN)
		return (const uint8_t *) address;

	const flash_chip_t *chip = flash_find_chip(address);
	flash_chip_read_plane(chip, space, address - chip->address, buffer, size);
	return buffer;
}

uint32_t flash_dump_cfi(uint32_t address, uint16_t words[FLASH_MAX_CFI_DUMP_WORDS]) {
	const flash_chip_t *chip = flash_find_chip(address);
	if (chip == NULL)
		return 0;

	chip->driver->dump_cfi(chip, words);
	return chip->driver->cfi_dump_words;
}

bool flash_get_block(uint32_t address, flash_block_t *block) {
	const flash_chip_t *chip = flash_find_chip(address);
	if (chip == NULL)
		return false;

	uint32_t region_address = chip->address;
	for (uint32_t i = 0; i < chip->region_count; i++) {
		const flash_region_t *region = &chip->regions[i];
		uint32_t region_size = region->block_count * region->block_size;
		if (address - region_address < region_size) {
			block->chip = chip;
			block->address = address - (address - region_address) % region->block_size;
			block->size = region->block_size;
			return true;
		}
		region_address += region_size;
	}
	return false;
}

static flash_result_t flash_block_erase(const flash_block_t *block) {
	flash_result_t result = block->chip->driver->block_erase(block->chip, block->address);
	if (result.status != FLASH_STATUS_DONE)
		return result;
	if (!flash_is_filled((const uint8_t *) block->address, block->size, FLASH_BLANK_BYTE))
		result.status = FLASH_STATUS_NOT_BLANK;
	return result;
}

flash_result_t flash_block_write(const flash_block_t *block, const uint8_t *data) {
	const flash_chip_t *chip = block->chip;
	const uint8_t *current = (const uint8_t *) block->address;
	flash_result_t result = { .status = FLASH_STATUS_DONE, .address = block->address };
	if (memcmp(current, data, block->size) == 0)
		return result;

	bool needs_erase = false;
	for (uint32_t piece = 0; piece < block->size && !needs_erase; piece += chip->write_buffer_size) {
		bool is_changed = memcmp(current + piece, data + piece, chip->write_buffer_size) != 0;
		needs_erase = is_changed && !flash_is_filled(current + piece, chip->write_buffer_size, FLASH_BLANK_BYTE);
	}

	if (!chip->driver->block_unlock(chip, block->address)) {
		result.status = FLASH_STATUS_PROTECTED;
		return result;
	}
	if (needs_erase) {
		result = flash_block_erase(block);
		if (result.status != FLASH_STATUS_DONE)
			return result;
	}

	for (uint32_t piece = 0; piece < block->size; piece += chip->write_buffer_size) {
		if (flash_is_filled(data + piece, chip->write_buffer_size, FLASH_BLANK_BYTE))
			continue;
		if (!needs_erase && memcmp(current + piece, data + piece, chip->write_buffer_size) == 0)
			continue;
		result = chip->driver->buffer_program(chip, block->address + piece, data + piece, chip->write_buffer_size);
		if (result.status != FLASH_STATUS_DONE)
			return result;
	}

	for (uint32_t i = 0; i < block->size; i++) {
		if (current[i] != data[i]) {
			result.status = FLASH_STATUS_MISMATCH;
			result.address = block->address + i;
			return result;
		}
	}
	return result;
}
