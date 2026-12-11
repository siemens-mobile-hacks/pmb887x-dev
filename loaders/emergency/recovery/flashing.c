#include "flashing.h"

#include <pmb887x.h>
#include <string.h>

#define FLASHING_CS					0
#define FLASHING_WINDOW_SIZE_LOG2	26
#define FLASHING_MASK0_SIZE_LOG2	27
#define FLASHING_PART_SIZE			0x8000
#define FLASHING_BUSAP_MAX_DELAYS	0xFFFFFFFF
#define FLASHING_OTP_UNKNOWN			UINT32_MAX

static uint8_t flashing_buffer[FLASH_MAX_BLOCK_SIZE] __attribute__((aligned(4)));

static uint32_t flashing_get_time_ms(void) {
	return stopwatch_elapsed_ms(0);
}

static void flashing_mount_window(uint32_t size_log2) {
	EBU_ADDRSEL(FLASHING_CS) = EBU_ADDRSEL_REGENAB |
		((FLASHING_MASK0_SIZE_LOG2 - size_log2) << EBU_ADDRSEL_MASK_SHIFT) |
		((FLASHING_BASE >> 12) << EBU_ADDRSEL_BASE_SHIFT);
	EBU_BUSCON(FLASHING_CS) = EBU_BUSCON_AALIGN | (1 << EBU_BUSCON_CTYPE_SHIFT) | (1 << EBU_BUSCON_CMULT_SHIFT) |
		EBU_BUSCON_DLOAD | (1 << EBU_BUSCON_BCGEN_SHIFT) | (1 << EBU_BUSCON_PORTW_SHIFT);
	EBU_BUSAP(FLASHING_CS) = FLASHING_BUSAP_MAX_DELAYS;
}

const flash_chip_t *flashing_mount(void) {
	if (flash_get_chip_count() != 0)
		return flash_get_chip(0);

	flash_init((flash_host_t) { .get_time_ms = flashing_get_time_ms, .idle = wdt_serve });
	flashing_mount_window(FLASHING_WINDOW_SIZE_LOG2);

	flash_chip_t chip = { .cs = FLASHING_CS, .address = FLASHING_BASE };
	flash_die_t die;
	if (!flash_chip_probe(&chip, &die))
		return NULL;

	uint32_t window_size_log2 = MIN(die.size_log2, FLASHING_WINDOW_SIZE_LOG2);
	chip.size = 1 << window_size_log2;
	flashing_mount_window(window_size_log2);
	flash_chip_set_window_regions(&chip, &die, 0);
	return flash_add_chip(&chip);
}

static uint32_t flashing_get_otp_offset(const flash_chip_t *chip, enum flashing_otp_field field) {
	static const uint32_t INTEL_OFFSETS[] = { [FLASHING_OTP_ESN] = 0x02, [FLASHING_OTP_IMEI] = 0x14 };
	static const uint32_t AMD_OFFSETS[] = { [FLASHING_OTP_ESN] = FLASHING_OTP_UNKNOWN, [FLASHING_OTP_IMEI] = 0x100 };
	return chip->command_set == FLASH_COMMAND_SET_AMD ? AMD_OFFSETS[field] : INTEL_OFFSETS[field];
}

bool flashing_read_otp(enum flashing_otp_field field, uint8_t *data, uint32_t size) {
	const flash_chip_t *chip = flashing_mount();
	if (!chip)
		return false;

	uint32_t offset = flashing_get_otp_offset(chip, field);
	uint32_t address = chip->address + offset;
	if (offset == FLASHING_OTP_UNKNOWN || !flash_is_range_valid(FLASH_SPACE_OTP, address, size))
		return false;
	flash_read(FLASH_SPACE_OTP, address, data, size);
	return true;
}

static flashing_result_t flashing_write_range(
	const flash_chip_t *chip,
	storage_file_t *file,
	flashing_range_t *range,
	uint32_t done,
	uint32_t total,
	flashing_progress_t progress
) {
	md5_t md5;
	md5_init(&md5);
	for (uint32_t offset = 0; offset < range->size;) {
		uint32_t address = chip->address + range->flash_offset + offset;
		flash_result_t failure = { .status = FLASH_STATUS_FAILED, .address = address };
		flash_block_t block;
		if (!flash_get_block(FLASH_SPACE_MAIN, address, &block))
			return (flashing_result_t) { .outcome = FLASHING_FAILED, .flash = failure };

		for (uint32_t part = 0; part < block.size; part += FLASHING_PART_SIZE) {
			uint32_t part_size = MIN(block.size - part, FLASHING_PART_SIZE);
			if (!progress(address, done + offset + part, total))
				return (flashing_result_t) { .outcome = FLASHING_CANCELLED, .flash = { .address = address } };
			if (!storage_read(file, range->file_offset + offset + part, flashing_buffer + part, part_size))
				return (flashing_result_t) { .outcome = FLASHING_FAILED, .flash = failure };
		}

		md5_update(&md5, flashing_buffer, block.size);
		flash_result_t result = flash_block_write(&block, flashing_buffer);
		if (result.status != FLASH_STATUS_DONE)
			return (flashing_result_t) { .outcome = FLASHING_FAILED, .flash = result };
		offset += block.size;
	}
	md5_finish(&md5, range->md5);
	return (flashing_result_t) { .outcome = FLASHING_DONE };
}

flashing_result_t flashing_write(
	storage_file_t *file,
	flashing_range_t *ranges,
	uint32_t count,
	flashing_progress_t progress
) {
	const flashing_result_t failure = { .outcome = FLASHING_FAILED, .flash = { .status = FLASH_STATUS_FAILED } };
	const flash_chip_t *chip = flashing_mount();
	if (!chip || count == 0)
		return failure;

	uint32_t file_size = storage_get_size(file);
	uint32_t total = 0;
	for (uint32_t i = 0; i < count; i++) {
		const flashing_range_t *range = &ranges[i];
		if (range->flash_offset >= chip->size || range->size > chip->size - range->flash_offset)
			return failure;
		if (range->file_offset > file_size || range->size > file_size - range->file_offset)
			return failure;
		if (range->size == 0 || range->size > UINT32_MAX - total)
			return failure;

		uint32_t start = chip->address + range->flash_offset;
		uint32_t end = start + range->size;
		flash_block_t block;
		if (!flash_get_block(FLASH_SPACE_MAIN, start, &block) || start != block.address)
			return failure;
		if (!flash_get_block(FLASH_SPACE_MAIN, end - 1, &block) || end != block.address + block.size)
			return failure;
		total += range->size;
	}

	uint32_t done = 0;
	for (uint32_t i = 0; i < count; i++) {
		flashing_result_t result = flashing_write_range(chip, file, &ranges[i], done, total, progress);
		if (result.outcome != FLASHING_DONE)
			return result;
		done += ranges[i].size;
	}
	progress(chip->address + ranges[count - 1].flash_offset + ranges[count - 1].size, total, total);
	return (flashing_result_t) { .outcome = FLASHING_DONE };
}

enum flashing_outcome flashing_backup(storage_file_t *file, flashing_range_t *range, flashing_progress_t progress) {
	const flash_chip_t *chip = flashing_mount();
	if (!chip || range->flash_offset >= chip->size)
		return FLASHING_FAILED;
	if (range->size == 0 || range->size > chip->size - range->flash_offset)
		return FLASHING_FAILED;

	uint32_t start = chip->address + range->flash_offset;
	md5_t md5;
	md5_init(&md5);
	for (uint32_t done = 0; done < range->size;) {
		uint32_t chunk = MIN(range->size - done, FLASHING_PART_SIZE);
		if (!progress(start + done, done, range->size))
			return FLASHING_CANCELLED;
		memcpy(flashing_buffer, (const void *) (start + done), chunk);
		md5_update(&md5, flashing_buffer, chunk);
		if (!storage_write(file, flashing_buffer, chunk))
			return FLASHING_FAILED;
		done += chunk;
	}
	md5_finish(&md5, range->md5);
	progress(start + range->size, range->size, range->size);
	return FLASHING_DONE;
}

enum flashing_outcome flashing_verify_md5(
	const fullflash_reader_t *reader,
	uint32_t offset,
	const flashing_range_t *range,
	flashing_progress_t progress
) {
	if (offset > reader->size || range->size > reader->size - offset)
		return FLASHING_VERIFY_FAILED;

	uint32_t address = FLASHING_BASE + range->flash_offset;
	md5_t md5;
	md5_init(&md5);
	for (uint32_t done = 0; done < range->size;) {
		uint32_t chunk = MIN(range->size - done, FLASHING_PART_SIZE);
		if (!progress(address + done, done, range->size))
			return FLASHING_VERIFY_CANCELLED;
		if (!reader->read(reader->context, offset + done, flashing_buffer, chunk))
			return FLASHING_VERIFY_FAILED;
		md5_update(&md5, flashing_buffer, chunk);
		done += chunk;
	}

	uint8_t digest[MD5_DIGEST_SIZE];
	md5_finish(&md5, digest);
	progress(address + range->size, range->size, range->size);
	return memcmp(digest, range->md5, sizeof(digest)) == 0 ? FLASHING_DONE : FLASHING_MD5_MISMATCH;
}
