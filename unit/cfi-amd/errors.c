#include <pmb887x.h>

#include "amd.h"
#include "test.h"

#define TEST_WORD 0x5AA5
#define ERROR_BITS (AMD_STATUS_WRITE_BUFFER_ABORT | AMD_STATUS_EXCEEDED_TIMING_LIMITS)

enum buffer_error {
	EXCESS_COUNT,
	WRONG_PAGE,
	WRONG_CONFIRM,
};

static void test_program_status(uint16_t first, uint16_t second) {
	test_eq_u32("DQ2 stays high across both reads", AMD_STATUS_ERASE_TOGGLE, first & second & AMD_STATUS_ERASE_TOGGLE);
	test_check("DQ6 toggles between reads", ((first ^ second) & AMD_STATUS_TOGGLE) != 0);
}

static void test_busy_status(uint32_t address) {
	uint16_t first = MMIO16(address);
	uint16_t second = MMIO16(address);
	test_program_status(first, second);
}

static bool check_program(const struct amd_flash *flash, uint32_t address, const char *name) {
	uint32_t toggles;
	enum amd_operation_result result = amd_wait_ready(address, flash->program_timeout_ms, &toggles);
	if (result != AMD_OPERATION_DONE)
		amd_command(amd_bank_of(flash, address), AMD_CMD_RESET);
	return test_eq_u32(name, AMD_OPERATION_DONE, result);
}

static void test_cross_bank_failure(const struct amd_flash *flash, uint32_t address) {
	amd_command(flash->base, AMD_CMD_PROGRAM);
	MMIO16(address) = TEST_WORD;
	amd_reset(address + 2);
	amd_reset(address + 4);
	if (!check_program(flash, address, "failed bank returns to array after reset"))
		return;

	test_eq_u32("failed bank ignores cross-bank program data", 0xFFFF, MMIO16(address));
	test_eq_u32("first reset leaves its word erased", 0xFFFF, MMIO16(address + 2));
	test_eq_u32("next reset is not consumed as program data", 0xFFFF, MMIO16(address + 4));
}

static void test_abort(const struct amd_flash *flash, uint32_t page, enum buffer_error error) {
	uint32_t bank = amd_bank_of(flash, page);
	uint32_t bytes = flash->cfi.write_buffer_size;
	amd_unlock(bank);
	MMIO16(page) = AMD_CMD_WRITE_TO_BUFFER;
	switch (error) {
		case EXCESS_COUNT:
			MMIO16(page) = bytes / 2;
			break;
		case WRONG_PAGE:
			MMIO16(page) = 1;
			MMIO16(page) = TEST_WORD;
			MMIO16(page + bytes) = 0x2468;
			break;
		case WRONG_CONFIRM:
			MMIO16(page) = 0;
			MMIO16(page) = TEST_WORD;
			MMIO16(page) = 0;
			break;
	}

	uint16_t first = MMIO16(page);
	uint16_t second = MMIO16(page);
	printf("# abort status %04X %04X\n", first, second);
	test_eq_u32("abort reports DQ1 without DQ5", AMD_STATUS_WRITE_BUFFER_ABORT, first & ERROR_BITS);
	test_program_status(first, second);
	if (error == WRONG_CONFIRM)
		test_eq_u32("DQ7 inverts the last loaded data bit", 0, first & AMD_STATUS_DATA_POLLING);

	amd_reset(page);
	first = MMIO16(page);
	second = MMIO16(page);
	test_check("plain reset does not stop DQ6", ((first ^ second) & AMD_STATUS_TOGGLE) != 0);
	amd_command(bank, AMD_CMD_RESET);
	test_check("abort reset leaves both pages erased", cfi_range_is_blank(page, bytes * 2));

	uint16_t data = TEST_WORD;
	amd_start_program_buffer(flash, page, page, &data, 1);
	if (error == EXCESS_COUNT)
		test_busy_status(page);
	if (check_program(flash, page, "buffer accepts retry"))
		test_eq_u32("retry data reads back", TEST_WORD, MMIO16(page));
}

static void test_reprogram(const struct amd_flash *flash, uint32_t address, bool buffered, uint32_t suspend_poll) {
	uint32_t bank = amd_bank_of(flash, address);
	uint32_t toggles;
	uint16_t data[] = { 0xAAAA, 0x0040 };
	for (uint32_t i = 0; i < 16; i++) {
		uint32_t page = address + i * flash->cfi.write_buffer_size;
		amd_start_program_word(flash, page, 0x5555);
		if (!buffered && i == 0)
			test_busy_status(page);
		enum amd_operation_result result = amd_wait_ready(page, flash->program_timeout_ms, &toggles);
		if (result != AMD_OPERATION_DONE || MMIO16(page) != 0x5555) {
			test_check("prepare word with zero bits", false);
			amd_reset(page);
			return;
		}

		uint32_t last = page;
		if (buffered) {
			amd_start_program_buffer(flash, page, page, data, ARRAY_SIZE(data));
			last += 2;
		} else {
			amd_start_program_word(flash, page, data[0]);
		}

		enum amd_operation_result suspend = AMD_OPERATION_DONE;
		if (suspend_poll) {
			MMIO16(bank) = AMD_CMD_PROGRAM_SUSPEND;
			suspend = amd_wait_ready(suspend_poll, flash->program_timeout_ms, &toggles);
			MMIO16(bank) = AMD_CMD_PROGRAM_RESUME;
		}
		result = amd_wait_ready(last, flash->program_timeout_ms, &toggles);
		uint16_t first = MMIO16(last);
		uint16_t second = MMIO16(last);
		if (!buffered && result == AMD_OPERATION_FAILED) {
			test_cross_bank_failure(flash, page + 6);
		} else {
			amd_reset(page);
		}
		if (MMIO16(page) != 0 || (buffered && MMIO16(last) != data[1])) {
			test_check("reset exposes only one-to-zero changes", false);
			return;
		}
		if (!test_is_qemu()) {
			if (suspend == AMD_OPERATION_FAILED && result == AMD_OPERATION_FAILED)
				continue;
			if (suspend == AMD_OPERATION_DONE && result == AMD_OPERATION_DONE)
				continue;
		}
		if (suspend_poll && !test_eq_u32("program suspend stops DQ6 in another sector", AMD_OPERATION_DONE, suspend))
			return;

		printf("# attempt %lu status %04X %04X\n", i + 1, first, second);
		if (!test_eq_u32("zero to one program fails before timeout", AMD_OPERATION_FAILED, result))
			return;
		uint16_t expected = AMD_STATUS_EXCEEDED_TIMING_LIMITS;
		if (buffered)
			expected |= AMD_STATUS_DATA_POLLING;
		test_eq_u32("DQ5 failure inverts the last data bit DQ7", expected, first & (ERROR_BITS | AMD_STATUS_DATA_POLLING));
		test_program_status(first, second);
		uint16_t next = 0x4321;
		amd_start_program_buffer(flash, page, page + 4, &next, 1);
		if (check_program(flash, page + 4, "another word in the same page remains programmable"))
			test_eq_u32("new buffer data reads back", next, MMIO16(page + 4));
		return;
	}
	test_skip("DQ5 failure and recovery", "no DQ5 observed at the requested stage in 16 attempts");
}

static void test_duplicate_load(const struct amd_flash *flash, uint32_t address) {
	amd_unlock(amd_bank_of(flash, address));
	MMIO16(address) = AMD_CMD_WRITE_TO_BUFFER;
	MMIO16(address) = 1;
	MMIO16(address) = 0xAAAA;
	MMIO16(address) = 0x5555;
	MMIO16(address) = AMD_CMD_PROGRAM_BUFFER_TO_FLASH;
	if (check_program(flash, address, "duplicate loads consume two cycles"))
		test_eq_u32("only the last value is programmed", 0x5555, MMIO16(address));
}

static void test_protection(const struct amd_flash *flash, uint32_t sector) {
	amd_write_dyb(flash, sector, AMD_CMD_DYB_SET);
	test_eq_u32("DYB protects the programmed sector", 0, amd_read_dyb(flash, sector));
	uint32_t toggles;
	amd_start_program_word(flash, sector + 2, 0);
	if (check_program(flash, sector + 2, "protected program returns to array"))
		test_eq_u32("protected program preserves erased word", 0xFFFF, MMIO16(sector + 2));
	amd_start_erase_sector(flash, sector);
	enum amd_operation_result result = amd_wait_ready(sector, flash->erase_timeout_ms, &toggles);
	test_eq_u32("protected erase returns to array", AMD_OPERATION_DONE, result);
	test_eq_u32("protected erase preserves programmed word", TEST_WORD, MMIO16(sector));
	amd_write_dyb(flash, sector, AMD_CMD_DYB_CLEAR);
}

static void test_errors(const struct amd_flash *flash, uint32_t sector, uint32_t size) {
	uint32_t bank = amd_bank_of(flash, sector);
	uint32_t bytes = flash->cfi.write_buffer_size;
	test_category("Incomplete unlock");
	MMIO16(bank + AMD_UNLOCK1_ADDRESS * 2) = AMD_CMD_UNLOCK1;
	MMIO16(bank + AMD_UNLOCK1_ADDRESS * 2) = AMD_CMD_PROGRAM;
	MMIO16(sector) = TEST_WORD;
	test_eq_u32("omitting second unlock cycle prevents programming", 0xFFFF, MMIO16(sector));
	amd_reset(bank);

	test_category("Excess buffer count");
	test_abort(flash, sector, EXCESS_COUNT);
	test_category("Page crossing");
	test_abort(flash, sector + 2 * bytes, WRONG_PAGE);
	test_category("Invalid confirm command");
	test_abort(flash, sector + 4 * bytes, WRONG_CONFIRM);
	test_category("Confirm in another sector");
	uint32_t other;
	uint32_t other_size;
	if (amd_find_blank_sector(flash, sector + size, &other, &other_size) && amd_bank_of(flash, other) == bank) {
		uint32_t page = sector + 6 * bytes;
		amd_unlock(bank);
		MMIO16(page) = AMD_CMD_WRITE_TO_BUFFER;
		MMIO16(page) = 0;
		MMIO16(page) = TEST_WORD;
		MMIO16(other) = AMD_CMD_PROGRAM_BUFFER_TO_FLASH;
		uint32_t toggles;
		enum amd_operation_result result = amd_wait_ready(page, flash->program_timeout_ms, &toggles);
		test_eq_u32("same-bank confirm completes", AMD_OPERATION_DONE, result);
		amd_command(bank, AMD_CMD_RESET);
		test_eq_u32("confirm programs the loaded page", TEST_WORD, MMIO16(page));
		test_eq_u32("confirm sector stays blank", 0xFFFF, MMIO16(other));
	} else {
		test_skip("cross-sector confirm", "no second blank sector in the same bank");
	}

	test_category("Duplicate buffer loads");
	test_duplicate_load(flash, sector + 8 * bytes);
	test_category("Word program over zero");
	test_reprogram(flash, sector + 32 * bytes, false, 0);
	test_category("Buffer program over zero");
	test_reprogram(flash, sector + 48 * bytes, true, 0);
	test_category("Program failure after suspend and resume");
	uint32_t poll = sector == bank ? sector + size : bank;
	if (amd_bank_of(flash, poll) == bank) {
		test_reprogram(flash, sector + 16 * bytes, true, poll);
	} else {
		test_skip("program suspend", "no other sector in this bank");
	}
	test_category("Protected sector");
	test_protection(flash, sector);
}

static void test_program_in_suspended_sector(const struct amd_flash *flash, uint32_t sector) {
	uint32_t toggles;
	enum amd_operation_result result = amd_wait_ready(sector, flash->program_timeout_ms, &toggles);
	if (!test_eq_u32("erase suspend stops DQ6", AMD_OPERATION_DONE, result))
		return;

	uint16_t first = MMIO16(sector);
	uint16_t second = MMIO16(sector);
	uint16_t mask = AMD_STATUS_TOGGLE | AMD_STATUS_ERASE_TOGGLE;
	bool suspended = ((first ^ second) & mask) == AMD_STATUS_ERASE_TOGGLE;
	test_check("erase suspended before program", suspended);
	if (suspended) {
		amd_start_program_word(flash, sector, TEST_WORD);
		first = MMIO16(sector);
		second = MMIO16(sector);
		test_eq_u32("program in suspended sector leaves only DQ2 toggling", AMD_STATUS_ERASE_TOGGLE,
			(first ^ second) & mask);
	}
}

static void test_suspend_and_cleanup(const struct amd_flash *flash, uint32_t sector, uint32_t size) {
	uint32_t bank = amd_bank_of(flash, sector);
	uint32_t toggles;
	amd_start_erase_sector(flash, sector);
	stopwatch_t started = stopwatch_get();
	uint16_t status = MMIO16(sector);
	while (!(status & AMD_STATUS_ERASE_STARTED) && stopwatch_elapsed_ms(started) < flash->program_timeout_ms) {
		test_watchdog_serve();
		status = MMIO16(sector);
	}

	if (status & AMD_STATUS_ERASE_STARTED) {
		MMIO16(bank) = AMD_CMD_ERASE_SUSPEND;
		test_program_in_suspended_sector(flash, sector);
		MMIO16(bank) = AMD_CMD_ERASE_RESUME;
	} else {
		test_check("DQ3 indicates erase start before timeout", false);
	}
	enum amd_operation_result result = amd_wait_ready(sector, flash->erase_timeout_ms, &toggles);
	test_eq_u32("cleanup erase completes", AMD_OPERATION_DONE, result);
	test_check("entire test sector is blank", cfi_range_is_blank(sector, size));
}

int main(void) {
	test_start("S29WS256N program errors and recovery");
	EBU_CLC = 1 << MOD_CLC_RMC_SHIFT;
	struct amd_flash flash;
	if (!amd_find_flash(&flash)) {
		test_skip("AMD errors", "no AMD flash");
		return test_finish();
	}

	printf("# ID %04X:%04X:%04X:%04X\n", flash.manufacturer, flash.device[0], flash.device[1], flash.device[2]);
	if (flash.manufacturer != 1 || flash.device[0] != 0x227E || flash.device[1] != 0x2230 || flash.device[2] != 0x2200) {
		test_skip("AMD errors", "requires S29WS256N");
		return test_finish();
	}

	uint32_t sector;
	uint32_t size;
	if (!amd_find_blank_sector(&flash, flash.base, &sector, &size)) {
		test_skip("AMD errors", "no blank sector outside first bank");
		return test_finish();
	}

	printf("# sector %08lX size %lu\n", sector, size);
	uint16_t dyb = amd_read_dyb(&flash, sector);
	if (flash.cfi.write_buffer_size != 64 || size < 4096) {
		test_skip("AMD errors", "unsupported geometry");
		return test_finish();
	}
	if (amd_read_ppb(&flash, sector) != AMD_PROTECTION_CLEAR || dyb > 1) {
		test_skip("AMD errors", "unsuitable sector or geometry");
		return test_finish();
	}

	amd_write_dyb(&flash, sector, AMD_CMD_DYB_CLEAR);
	uint16_t unlocked = amd_read_dyb(&flash, sector);
	test_eq_u32("test sector unprotected", AMD_PROTECTION_CLEAR, unlocked);
	if (unlocked == AMD_PROTECTION_CLEAR) {
		test_errors(&flash, sector, size);
		test_category("Program during erase suspend and cleanup");
		test_suspend_and_cleanup(&flash, sector, size);
	}
	amd_write_dyb(&flash, sector, dyb ? AMD_CMD_DYB_CLEAR : AMD_CMD_DYB_SET);
	test_eq_u32("original DYB restored", dyb, amd_read_dyb(&flash, sector));
	return test_finish();
}
