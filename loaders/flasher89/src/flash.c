#include "flash.h"

#include <pmb887x.h>
#include <string.h>

#include "protocol.h"

#define FLASH_BASE					0xA0000000
#define FLASH_MAX_WINDOWS			3
#define FLASH_MAX_WINDOW_SIZE_LOG2	26
#define FLASH_MAX_WINDOW_SIZE		(1 << FLASH_MAX_WINDOW_SIZE_LOG2)
#define FLASH_EBU_MASK0_SIZE_LOG2	27
#define FLASH_BUSAP_MAX_DELAYS		0xFFFFFFFF

static const uint8_t FLASH_CHIP_SELECTS[FLASH_MAX_WINDOWS] = { 0, 2, 3 };

static nor_die_t flash_dies[FLASH_MAX_WINDOWS];
static flash_window_t flash_windows[FLASH_MAX_WINDOWS];
static uint32_t flash_window_count;

uint32_t nor_impl_get_time_us(void) {
	return stopwatch_elapsed_us(0);
}

void nor_impl_sleep_us(__attribute__((unused)) uint32_t _us) {
	protocol_report_busy();
}

void nor_impl_lock(__attribute__((unused)) nor_die_t *_die, __attribute__((unused)) bool _mask_irq) {
}

void nor_impl_unlock(__attribute__((unused)) nor_die_t *_die, __attribute__((unused)) bool _mask_irq) {
}

bool nor_impl_is_code(
	__attribute__((unused)) const nor_die_t *_die,
	__attribute__((unused)) uint32_t _offset,
	__attribute__((unused)) uint32_t _size
) {
	return false;
}

bool nor_impl_wait_irq(__attribute__((unused)) uint32_t _us) {
	return false;
}

static void flash_cs_mount(uint32_t cs, uint32_t address, uint32_t size) {
	uint32_t size_log2 = __builtin_ctz(size);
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

static uint32_t flash_align_address(uint32_t address, uint32_t window_size) {
	return (address + window_size - 1) & ~(window_size - 1);
}

static void flash_window_set_regions(flash_window_t *window) {
	const nor_die_t *die = window->die;
	uint32_t window_end = window->die_offset + window->size;
	uint32_t region_start = 0;
	for (uint32_t i = 0; i < die->region_count; i++) {
		const nor_region_t *region = &die->regions[i];
		uint32_t region_end = region_start + region->block_count * region->block_size;
		uint32_t start = MAX(region_start, window->die_offset);
		uint32_t end = MIN(region_end, window_end);
		if (start < end) {
			window->regions[window->region_count++] = (nor_region_t) {
				.block_count = (end - start) / region->block_size,
				.block_size = region->block_size,
			};
		}
		region_start = region_end;
	}
}

/* A 1 Gbit die takes two chip selects, both windows answer with the same ID. */
static bool flash_is_next_window(uint32_t index, const nor_die_t *die) {
	if (index == 0)
		return false;

	const flash_window_t *previous = &flash_windows[index - 1];
	const nor_die_t *previous_die = previous->die;
	if (previous_die->vid != die->vid || memcmp(previous_die->pid, die->pid, sizeof(die->pid)) != 0)
		return false;
	return previous->die_offset + previous->size < previous_die->size;
}

static uint32_t flash_window_mount(uint32_t cs, uint32_t next_address) {
	nor_die_t *die = &flash_dies[flash_window_count];
	flash_window_t *window = &flash_windows[flash_window_count];
	uint32_t probe_address = flash_align_address(next_address, FLASH_MAX_WINDOW_SIZE);
	flash_cs_mount(cs, probe_address, FLASH_MAX_WINDOW_SIZE);
	if (!nor_probe(die, (void *) probe_address)) {
		flash_cs_unmount(cs);
		return next_address;
	}

	window->cs = cs;
	window->size = MIN(die->size, FLASH_MAX_WINDOW_SIZE);
	window->address = flash_align_address(next_address, window->size);
	flash_cs_mount(cs, window->address, window->size);

	if (flash_is_next_window(flash_window_count, die)) {
		const flash_window_t *previous = &flash_windows[flash_window_count - 1];
		window->die = previous->die;
		window->die_offset = previous->die_offset + previous->size;
	} else {
		window->die = die;
		die->base = (volatile uint8_t *) window->address;
	}
	flash_window_set_regions(window);
	flash_window_count++;
	return window->address + window->size;
}

void flash_mount(void) {
	for (uint32_t i = 0; i < FLASH_MAX_WINDOWS; i++)
		flash_cs_unmount(FLASH_CHIP_SELECTS[i]);
	uint32_t next_address = FLASH_BASE;
	for (uint32_t i = 0; i < FLASH_MAX_WINDOWS; i++)
		next_address = flash_window_mount(FLASH_CHIP_SELECTS[i], next_address);
}

uint32_t flash_get_window_count(void) {
	return flash_window_count;
}

const flash_window_t *flash_get_window(uint32_t index) {
	return &flash_windows[index];
}

const flash_window_t *flash_find_window(uint32_t address) {
	for (uint32_t i = 0; i < flash_window_count; i++) {
		if (address - flash_windows[i].address < flash_windows[i].size)
			return &flash_windows[i];
	}
	return NULL;
}

static uint32_t flash_window_get_space_size(const flash_window_t *window, enum flash_space space) {
	switch (space) {
		case FLASH_SPACE_MAIN:
			return window->size;
		case FLASH_SPACE_EFA:
			return window->die->efa_size;
		case FLASH_SPACE_OTP:
			return window->die->otp_size;
	}
	return 0;
}

bool flash_is_range_valid(enum flash_space space, uint32_t address, uint32_t size) {
	const flash_window_t *window = flash_find_window(address);
	if (window == NULL)
		return false;

	if (space == FLASH_SPACE_MAIN) {
		while (size > window->address + window->size - address) {
			size -= window->address + window->size - address;
			address = window->address + window->size;
			window = flash_find_window(address);
			if (window == NULL)
				return false;
		}
		return true;
	}

	uint32_t space_size = flash_window_get_space_size(window, space);
	uint32_t offset = address - window->address;
	return offset <= space_size && size <= space_size - offset;
}

static nor_status_t flash_window_read(
	const flash_window_t *window,
	enum flash_space space,
	uint32_t offset,
	void *data,
	uint32_t size
) {
	switch (space) {
		case FLASH_SPACE_MAIN:
			return nor_sync_read(window->die, window->die_offset + offset, data, size);
		case FLASH_SPACE_EFA:
			return nor_sync_efa_read(window->die, offset, data, size);
		case FLASH_SPACE_OTP:
			return nor_sync_otp_read(window->die, offset, data, size);
	}
	return NOR_STATUS_INVALID;
}

nor_result_t flash_read(enum flash_space space, uint32_t address, void *data, uint32_t size) {
	nor_result_t result = { .status = NOR_STATUS_DONE, .offset = address };
	uint8_t *bytes = data;
	while (size != 0 && result.status == NOR_STATUS_DONE) {
		const flash_window_t *window = flash_find_window(address);
		uint32_t piece_size = MIN(size, window->address + window->size - address);
		result.offset = address;
		result.status = flash_window_read(window, space, address - window->address, bytes, piece_size);
		address += piece_size;
		bytes += piece_size;
		size -= piece_size;
	}
	return result;
}

bool flash_get_block(enum flash_space space, uint32_t address, flash_block_t *block) {
	const flash_window_t *window = flash_find_window(address);
	if (window == NULL)
		return false;

	uint32_t offset = address - window->address;
	bool is_found = false;
	block->die = window->die;
	block->address = window->address;
	if (space == FLASH_SPACE_MAIN) {
		is_found = nor_get_block(window->die, window->die_offset + offset, &block->nor);
		block->address += block->nor.offset - window->die_offset;
	} else if (space == FLASH_SPACE_EFA) {
		is_found = nor_efa_get_block(window->die, offset, &block->nor);
		block->address += block->nor.offset;
	}
	return is_found && block->nor.size <= FLASH_MAX_BLOCK_SIZE;
}

nor_result_t flash_block_write(const flash_block_t *block, const uint8_t *data) {
	const nor_block_t *nor = &block->nor;
	nor_result_t result = { .offset = nor->offset };
	if (nor->is_efa) {
		result.status = nor_sync_efa_set_lock(block->die, nor->offset, nor->size, false);
	} else {
		result.status = nor_sync_set_lock(block->die, nor->offset, nor->size, false);
	}
	if (result.status == NOR_STATUS_DONE)
		result = nor_block_write(block->die, nor, data);
	result.offset += block->address - nor->offset;
	return result;
}
