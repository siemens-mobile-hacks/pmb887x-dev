#include "app.h"
#include "mmu.h"

#include <stdbool.h>
#include <inttypes.h>
#include <string.h>

#include <pmb887x.h>

#include <common/md5/md5.h>
#include <nor-block.h>

#define FLASH_BASE				0xA0000000
#define FLASH_MAX_BLOCK_SIZE	0x40000

enum app_input {
	INPUT_ADDRESS,
	INPUT_SIZE,
	INPUT_DATA_MD5,
	INPUT_DATA,
};

enum app_status {
	STATUS_DONE,
	STATUS_NO_FLASH,
	STATUS_NO_TIME_BASE,
	STATUS_INVALID_RANGE,
	STATUS_DATA_CORRUPTED,
	STATUS_WRITE_FAILED,
	STATUS_VERIFY_FAILED,
};

static _Alignas(uint32_t) uint8_t block_data[FLASH_MAX_BLOCK_SIZE];
static uint32_t stm_ticks_per_ms;
static nor_die_t flash_die;

uint32_t nor_impl_get_time_us(void) {
	uint64_t ticks = ((uint64_t) STM_TIM6 << 32) | STM_TIM0;
	return ticks * 1000 / stm_ticks_per_ms;
}

void nor_impl_sleep_us(__attribute__((unused)) uint32_t _us) {
}

void nor_impl_lock(__attribute__((unused)) nor_die_t *_die, __attribute__((unused)) bool _mask_irq) {
}

void nor_impl_unlock(__attribute__((unused)) nor_die_t *_die, __attribute__((unused)) bool _mask_irq) {
}

/* The application runs from RAM and nothing else runs until it returns. */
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

static bool probe_flash(apoxi_app_io_t *io) {
	flash_access_state_t access;

	unlock_flash_access(&access, FLASH_BASE);
	bool is_probed = nor_probe(&flash_die, (void *) FLASH_BASE);
	lock_flash_access(&access);
	if (!is_probed)
		return false;

	apoxi_app_log_printf(io, "Detected flash %04X:%04X", flash_die.vid, flash_die.pid[0]);
	if (flash_die.command_set == NOR_COMMAND_SET_AMD)
		apoxi_app_log_printf(io, ":%04X:%04X", flash_die.pid[1], flash_die.pid[2]);
	apoxi_app_log_printf(io, ", command set %04X\n", flash_die.command_set);
	return true;
}

static bool is_range_valid(uint32_t address, uint32_t size) {
	uint32_t offset = address - FLASH_BASE;
	if (size == 0 || offset >= flash_die.size || size > flash_die.size - offset)
		return false;
	for (uint32_t i = 0; i < flash_die.region_count; i++) {
		if (flash_die.regions[i].block_size > FLASH_MAX_BLOCK_SIZE)
			return false;
	}
	return true;
}

static bool is_md5_equal(md5_t *md5, const uint8_t expected[MD5_DIGEST_SIZE]) {
	uint8_t digest[MD5_DIGEST_SIZE];
	md5_finish(md5, digest);
	return memcmp(digest, expected, sizeof(digest)) == 0;
}

static nor_result_t write_block(const nor_block_t *block, uint32_t block_offset, const uint8_t *data, uint32_t size) {
	nor_result_t result = { .offset = block->offset };
	result.status = nor_sync_read(&flash_die, block->offset, block_data, block->size);
	if (result.status != NOR_STATUS_DONE || memcmp(block_data + block_offset, data, size) == 0)
		return result;

	memcpy(block_data + block_offset, data, size);
	result.status = nor_sync_set_lock(&flash_die, block->offset, block->size, false);
	if (result.status != NOR_STATUS_DONE)
		return result;
	return nor_block_write(&flash_die, block, block_data);
}

static nor_result_t write_flash(uint32_t address, const uint8_t *data, uint32_t size) {
	uint32_t offset = address - FLASH_BASE;
	uint32_t end = offset + size;
	nor_result_t result = { .status = NOR_STATUS_DONE, .offset = offset };
	while (offset != end && result.status == NOR_STATUS_DONE) {
		nor_block_t block;
		nor_get_block(&flash_die, offset, &block);
		uint32_t block_offset = offset - block.offset;
		uint32_t piece_size = MIN(end - offset, block.size - block_offset);
		flash_access_state_t access;

		unlock_flash_access(&access, FLASH_BASE + block.offset);
		result = write_block(&block, block_offset, data, piece_size);
		lock_flash_access(&access);

		offset += piece_size;
		data += piece_size;
	}
	return result;
}

static bool is_flash_md5_equal(uint32_t address, uint32_t size, const uint8_t expected[MD5_DIGEST_SIZE]) {
	md5_t md5;
	md5_init(&md5);
	uint32_t offset = address - FLASH_BASE;
	uint32_t end = offset + size;
	while (offset != end) {
		nor_block_t block;
		nor_get_block(&flash_die, offset, &block);
		uint32_t piece_size = MIN(end - offset, block.offset + block.size - offset);
		flash_access_state_t access;

		unlock_flash_access(&access, FLASH_BASE + block.offset);
		nor_status_t status = nor_sync_read(&flash_die, offset, block_data, piece_size);
		lock_flash_access(&access);
		if (status != NOR_STATUS_DONE)
			return false;
		md5_update(&md5, block_data, piece_size);

		offset += piece_size;
	}
	return is_md5_equal(&md5, expected);
}

void apoxi_app_main(apoxi_app_io_t *io) {
	uint32_t address = io->input[INPUT_ADDRESS];
	uint32_t size = io->input[INPUT_SIZE];
	const uint8_t *data_md5 = (const uint8_t *) io->input[INPUT_DATA_MD5];
	const uint8_t *data = (const uint8_t *) io->input[INPUT_DATA];

	if (!probe_flash(io)) {
		apoxi_app_log_printf(io, "Flash probe failed\n");
		io->output[0] = STATUS_NO_FLASH;
		return;
	}

	stm_ticks_per_ms = cpu_get_stm_freq() / 1000;
	if (stm_ticks_per_ms == 0) {
		apoxi_app_log_printf(io, "STM is stopped, no time base for flash timeouts\n");
		io->output[0] = STATUS_NO_TIME_BASE;
		return;
	}

	if (!is_range_valid(address, size)) {
		apoxi_app_log_printf(io, "Range %08" PRIX32 "+%" PRIX32 " is outside the flash\n", address, size);
		io->output[0] = STATUS_INVALID_RANGE;
		return;
	}

	md5_t md5;
	md5_init(&md5);
	md5_update(&md5, data, size);
	if (!is_md5_equal(&md5, data_md5)) {
		apoxi_app_log_printf(io, "New data does not match its MD5\n");
		io->output[0] = STATUS_DATA_CORRUPTED;
		return;
	}

	apoxi_app_log_printf(io, "Writing %08" PRIX32 "+%" PRIX32 "\n", address, size);
	nor_result_t result = write_flash(address, data, size);
	if (result.status != NOR_STATUS_DONE) {
		apoxi_app_log_printf(io, "Flash write failed with status %d at %08" PRIX32 ", device status %04X\n",
			result.status, FLASH_BASE + result.offset, result.device_status);
		io->output[0] = STATUS_WRITE_FAILED;
		return;
	}

	if (!is_flash_md5_equal(address, size, data_md5)) {
		apoxi_app_log_printf(io, "Written flash does not match the MD5\n");
		io->output[0] = STATUS_VERIFY_FAILED;
		return;
	}

	apoxi_app_log_printf(io, "Flash written and verified\n");
	io->output[0] = STATUS_DONE;
}
