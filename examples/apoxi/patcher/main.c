#include "app.h"
#include "mmu.h"

#include <stdbool.h>
#include <inttypes.h>
#include <string.h>

#include <pmb887x.h>

#include <common/flash/flash.h>
#include <common/md5/md5.h>

#define FLASH_BASE	0xA0000000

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

static uint32_t get_time_ms(void) {
	uint64_t ticks = ((uint64_t) STM_TIM6 << 32) | STM_TIM0;
	return ticks / stm_ticks_per_ms;
}

static void idle(void) {
}

static bool probe_flash(apoxi_app_io_t *io) {
	flash_chip_t chip = { .address = FLASH_BASE };
	flash_die_t die;
	flash_access_state_t access;

	unlock_flash_access(&access, FLASH_BASE);
	bool is_probed = flash_chip_probe(&chip, &die);
	lock_flash_access(&access);
	if (!is_probed)
		return false;

	apoxi_app_log_printf(io, "Detected flash %04X:%04X", chip.vid, chip.pid[0]);
	if (chip.command_set == FLASH_COMMAND_SET_AMD)
		apoxi_app_log_printf(io, ":%04X:%04X", chip.pid[1], chip.pid[2]);
	apoxi_app_log_printf(io, ", command set %04X\n", chip.command_set);

	chip.size = 1u << die.size_log2;
	flash_chip_set_window_regions(&chip, &die, 0);
	flash_add_chip(&chip);
	return true;
}

static bool is_md5_equal(md5_t *md5, const uint8_t expected[MD5_DIGEST_SIZE]) {
	uint8_t digest[MD5_DIGEST_SIZE];
	md5_finish(md5, digest);
	return memcmp(digest, expected, sizeof(digest)) == 0;
}

static flash_result_t write_flash(uint32_t address, const uint8_t *data, uint32_t size) {
	flash_result_t result = { .status = FLASH_STATUS_DONE, .address = address };
	uint32_t end = address + size;
	while (address != end && result.status == FLASH_STATUS_DONE) {
		flash_block_t block;
		flash_get_block(FLASH_SPACE_MAIN, address, &block);
		uint32_t block_offset = address - block.address;
		uint32_t piece_size = MIN(end - address, block.size - block_offset);
		flash_access_state_t access;

		unlock_flash_access(&access, block.address);
		flash_read(FLASH_SPACE_MAIN, block.address, block_data, block.size);
		memcpy(block_data + block_offset, data, piece_size);
		result = flash_block_write(&block, block_data);
		lock_flash_access(&access);

		address += piece_size;
		data += piece_size;
	}
	return result;
}

static bool is_flash_md5_equal(uint32_t address, uint32_t size, const uint8_t expected[MD5_DIGEST_SIZE]) {
	md5_t md5;
	md5_init(&md5);
	uint32_t end = address + size;
	while (address != end) {
		flash_block_t block;
		flash_get_block(FLASH_SPACE_MAIN, address, &block);
		uint32_t piece_size = MIN(end - address, block.address + block.size - address);
		flash_access_state_t access;

		unlock_flash_access(&access, block.address);
		flash_read(FLASH_SPACE_MAIN, address, block_data, piece_size);
		lock_flash_access(&access);
		md5_update(&md5, block_data, piece_size);

		address += piece_size;
	}
	return is_md5_equal(&md5, expected);
}

void apoxi_app_main(apoxi_app_io_t *io) {
	uint32_t address = io->input[INPUT_ADDRESS];
	uint32_t size = io->input[INPUT_SIZE];
	const uint8_t *data_md5 = (const uint8_t *) io->input[INPUT_DATA_MD5];
	const uint8_t *data = (const uint8_t *) io->input[INPUT_DATA];

	flash_init((flash_host_t) { .get_time_ms = get_time_ms, .idle = idle });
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

	if (size == 0 || !flash_is_range_valid(FLASH_SPACE_MAIN, address, size)) {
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
	flash_result_t result = write_flash(address, data, size);
	if (result.status != FLASH_STATUS_DONE) {
		apoxi_app_log_printf(io, "Flash write failed with status %d at %08" PRIX32 ", device status %04" PRIX32 "\n",
			result.status, result.address, result.device_status);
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
