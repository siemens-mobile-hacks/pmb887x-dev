#include <pmb887x.h>

#include "intel.h"
#include "test.h"

#define REGION_SIZE 1024
#define HALF_SIZE 16
#define STATUS_CONTROL_ERROR (STATUS_READY | BIT(4) | BIT(9))
#define STATUS_OBJECT_ERROR (STATUS_READY | BIT(4) | BIT(8))
#define STATUS_ILLEGAL_WORD (STATUS_READY | BIT(4) | BIT(8) | BIT(9))
#define STATUS_SEQUENCE_ERROR (STATUS_READY | BIT(5) | BIT(4))
#define STATUS_LOCKED_PROGRAM (STATUS_READY | BIT(4) | BIT(1))
#define STATUS_LOCKED_ERASE (STATUS_READY | BIT(5) | BIT(1))

#ifdef TEST_M58PR512
#define FLASH_VENDOR 0x0020
#define FLASH_DEVICE 0x8819
#define FLASH_NAME "ST M58PR512"
#define STATUS_ERASED_B_ONES STATUS_ILLEGAL_WORD
#define STATUS_OBJECT_ONES STATUS_OBJECT_ERROR
#else
#define FLASH_VENDOR 0x0089
#define FLASH_DEVICE 0x887E
#define FLASH_NAME "Intel M18"
#define STATUS_ERASED_B_ONES STATUS_READY
#define STATUS_OBJECT_ONES STATUS_READY
#endif

static uint16_t program_buffer(
	const struct flash_device *flash,
	uint32_t address,
	const uint16_t *data,
	uint32_t words
) {
	uint16_t ready;
	uint16_t status = cfi_program_buffer(flash, address, data, words, &ready);
	test_eq_u32("buffer accepts setup", STATUS_READY, ready);
	return status;
}

static void test_latched_error(uint32_t address, uint16_t expected) {
	cfi_enter_status(address);
	uint16_t status = MMIO16(address);
	cfi_enter_read_array(address);
	test_eq_u32("region error survives read-array mode", expected, status);
	test_eq_u32("clear status releases the region error", STATUS_READY, cfi_clear_status(address));
}

static void test_buffer_count(uint32_t address) {
	MMIO16(address) = CFI_CMD_CLEAR_STATUS_REGISTER;
	cfi_enter_status(address);
	MMIO16(address) = CFI_CMD_BUFFER_PROGRAM;
	uint16_t ready = cfi_wait_ready(address);
	MMIO16(address) = 0x0200;
	uint16_t count_status = MMIO16(address);
	MMIO16(address) = 0x1234;
	MMIO16(address + 2) = 0x2345;
	uint16_t status = cfi_wait_ready(address);
	cfi_enter_read_array(address);
	test_eq_u32("buffer accepts setup before excess data", STATUS_READY, ready);
	test_eq_u32("count 0200h does not abort at load", STATUS_READY, count_status);
	test_eq_u32("second word instead of confirm aborts the buffer", STATUS_SEQUENCE_ERROR, status);
	test_check("excess data leaves the region blank", cfi_range_is_blank(address, REGION_SIZE));

	uint32_t retry = address + REGION_SIZE;
	MMIO16(retry) = CFI_CMD_CLEAR_STATUS_REGISTER;
	cfi_enter_status(retry);
	MMIO16(retry) = CFI_CMD_BUFFER_PROGRAM;
	ready = cfi_wait_ready(retry);
	MMIO16(retry) = 0xFE01;
	MMIO16(retry) = 0x1234;
	MMIO16(retry + 2) = 0x2345;
	MMIO16(retry) = CFI_CMD_CONFIRM;
	status = cfi_wait_ready(retry);
	cfi_enter_read_array(retry);
	test_eq_u32("buffer accepts retry after abort", STATUS_READY, ready);
	test_eq_u32("count FE01h accepts two words", STATUS_READY, status);
	test_eq_u32("first word reads back", 0x1234, MMIO16(retry));
	test_eq_u32("second word reads back", 0x2345, MMIO16(retry + 2));
}

static void test_locked_block(const struct flash_device *flash) {
	uint32_t block = flash->test_block;
	uint16_t data = 0x1234;
	test_eq_u32("locked word program is rejected", STATUS_LOCKED_PROGRAM, cfi_program_word(flash, block, data, false));
	test_eq_u32("locked all-ones program is rejected", STATUS_LOCKED_PROGRAM,
		cfi_program_word(flash, block, 0xFFFF, false));
	test_eq_u32("locked B word reports only the lock", STATUS_LOCKED_PROGRAM,
		cfi_program_word(flash, block + HALF_SIZE, data, false));
	test_eq_u32("locked buffer program is rejected", STATUS_LOCKED_PROGRAM, program_buffer(flash, block, &data, 1));
	test_eq_u32("locked erase is rejected", STATUS_LOCKED_ERASE, cfi_erase_block(block, false));
	test_check("locked region stays blank", cfi_range_is_blank(block, REGION_SIZE));
	cfi_clear_status(block);
}

static uint16_t execute_wrong_confirm(uint32_t address, uint16_t setup) {
	MMIO16(address) = CFI_CMD_CLEAR_STATUS_REGISTER;
	MMIO16(address) = setup;
	MMIO16(address) = CFI_CMD_READ_ARRAY;
	cfi_enter_status(address);
	uint16_t status = cfi_wait_ready(address);
	cfi_enter_read_array(address);
	return status;
}

static void test_buffer_read_mode(uint32_t address) {
	uint16_t data = 0x1234;
	MMIO16(address) = CFI_CMD_CLEAR_STATUS_REGISTER;
	MMIO16(address) = CFI_CMD_BUFFER_PROGRAM;
	test_eq_u32("buffer setup keeps read-array mode", 0xFFFF, MMIO16(address));
	MMIO16(address) = 0;
	MMIO16(address) = data;
	test_eq_u32("buffer load keeps read-array mode", 0xFFFF, MMIO16(address));
	MMIO16(address) = CFI_CMD_CONFIRM;
	test_eq_u32("buffer confirm enters status mode", STATUS_READY, cfi_wait_ready(address));
	cfi_enter_read_array(address);
	test_eq_u32("buffer data reads back", data, MMIO16(address));
}

static void test_command_errors(const struct flash_device *flash, uint32_t address) {
	test_eq_u32("control word is programmed", STATUS_READY, cfi_program_word(flash, address, 0x1234, false));
	test_eq_u32("setting programmed bits reports no error", STATUS_READY,
		cfi_program_word(flash, address, 0xF0F0, false));
	test_eq_u32("programming only clears bits", 0x1030, MMIO16(address));

	cfi_program_word(flash, address + HALF_SIZE, 0, false);
	MMIO16(address + 2) = CFI_CMD_PROGRAM_SETUP;
	MMIO16(address + 2) = 0x5555;
	uint16_t status = cfi_wait_ready(address);
	cfi_enter_read_array(address);
	test_eq_u32("uncleared error is reported by the next program", STATUS_ILLEGAL_WORD, status);
	test_eq_u32("uncleared error does not block the next program", 0x5555, MMIO16(address + 2));

	test_eq_u32("wrong erase confirm is rejected", STATUS_SEQUENCE_ERROR,
		execute_wrong_confirm(address, CFI_CMD_BLOCK_ERASE_SETUP));
	test_eq_u32("wrong erase confirm preserves data", 0x1030, MMIO16(address));
	test_eq_u32("wrong blank check confirm is rejected", STATUS_SEQUENCE_ERROR,
		execute_wrong_confirm(address, CFI_CMD_BLANK_CHECK_SETUP));
	test_eq_u32("wrong lock confirm is rejected", STATUS_SEQUENCE_ERROR,
		execute_wrong_confirm(address, CFI_CMD_BLOCK_LOCK_SETUP));
	test_eq_u32("wrong lock confirm keeps the block unlocked", 0, cfi_read_lock_status(flash->test_block) & 3);
	cfi_clear_status(address);
}

static void test_erase_suspend(uint32_t address) {
	MMIO16(address) = CFI_CMD_CLEAR_STATUS_REGISTER;
	MMIO16(address) = CFI_CMD_BLOCK_ERASE_SETUP;
	MMIO16(address) = CFI_CMD_CONFIRM;
	MMIO16(address) = CFI_CMD_PROGRAM_ERASE_SUSPEND;
	cfi_enter_status(address);
	uint16_t status = cfi_wait_ready(address);
	if (!(status & STATUS_ERASE_SUSPEND)) {
		cfi_enter_read_array(address);
		test_skip("program in an erase-suspended block", "erase completed before suspend");
		return;
	}
	test_eq_u32("erase is suspended", STATUS_READY | STATUS_ERASE_SUSPEND, status);

	MMIO16(address) = CFI_CMD_PROGRAM_SETUP;
	MMIO16(address) = 0;
	cfi_enter_status(address);
	status = cfi_wait_ready(address);
	test_eq_u32("program in an erase-suspended block is rejected",
		STATUS_READY | STATUS_ERASE_SUSPEND | BIT(4), status);

	MMIO16(address) = CFI_CMD_CLEAR_STATUS_REGISTER;
	MMIO16(address) = CFI_CMD_CONFIRM;
	cfi_enter_status(address);
	status = cfi_wait_ready(address);
	cfi_enter_read_array(address);
	test_eq_u32("resumed erase completes", STATUS_READY, status);
	test_eq_u32("resumed erase leaves the word blank", 0xFFFF, MMIO16(address));
}

static void test_regions(const struct flash_device *flash) {
	uint32_t control = flash->test_block;
	uint32_t object = control + REGION_SIZE;
	uint32_t erased = object + REGION_SIZE;
	uint16_t data[] = { 0xFFFE, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x7FFF };

	uint16_t status = cfi_program_word(flash, erased + HALF_SIZE, 0xFFFE, false);
	test_eq_u32("single word in erased B half is rejected", STATUS_ILLEGAL_WORD, status);
	test_eq_u32("rejected word leaves B erased", 0xFFFF, MMIO16(erased + HALF_SIZE));

	status = cfi_program_word(flash, control + 2 * HALF_SIZE, 0x1234, false);
	test_eq_u32("word in second A half selects control mode", STATUS_READY, status);
	status = cfi_program_word(flash, control + HALF_SIZE, 0, false);
	test_eq_u32("single word in control B half is illegal", STATUS_ILLEGAL_WORD, status);
	status = program_buffer(flash, control, data, ARRAY_SIZE(data));
	test_eq_u32("object data in control region is rejected", STATUS_CONTROL_ERROR, status);
	test_eq_u32("rejected buffer preserves A half", 0xFFFF, MMIO16(control));
	test_eq_u32("rejected buffer preserves B half", 0xFFFF, MMIO16(control + HALF_SIZE));
	if (FLASH_VENDOR == 0x0020)
		test_latched_error(control, STATUS_CONTROL_ERROR);

	data[8] = 0xFFFF;
	status = program_buffer(flash, control, data, ARRAY_SIZE(data));
	test_eq_u32("erased B padding permits another control write", STATUS_READY, status);
	test_eq_u32("control data reads back", 0xFFFE, MMIO16(control));
	test_eq_u32("first control word survives", 0x1234, MMIO16(control + 2 * HALF_SIZE));

	data[8] = 0x7FFF;
	status = program_buffer(flash, object, data, ARRAY_SIZE(data));
	test_eq_u32("adjacent region accepts object data", STATUS_READY, status);
	test_eq_u32("object B half reads back", 0x7FFF, MMIO16(object + HALF_SIZE));
	status = cfi_program_word(flash, object + REGION_SIZE - 2 * HALF_SIZE, 0, false);
	test_eq_u32("word in unused object segment is rejected", STATUS_OBJECT_ERROR, status);
	test_eq_u32("unused object segment stays erased", 0xFFFF, MMIO16(object + REGION_SIZE - 2 * HALF_SIZE));
	status = cfi_program_word(flash, object + 3 * HALF_SIZE, 0, false);
	test_eq_u32("single word in object B half is illegal", STATUS_ILLEGAL_WORD, status);
	data[0] = 0;
	status = program_buffer(flash, object, data, ARRAY_SIZE(data));
	test_eq_u32("object buffer rewrite is rejected", STATUS_OBJECT_ERROR, status);
	test_eq_u32("object rewrite preserves original word", 0xFFFE, MMIO16(object));

	if (FLASH_VENDOR == 0x0020) {
		test_latched_error(object, STATUS_OBJECT_ERROR);
		status = program_buffer(flash, object, data, 1);
		test_eq_u32("A-only buffer cannot rewrite an object", STATUS_OBJECT_ERROR, status);
		test_eq_u32("rejected A-only buffer preserves object", 0xFFFE, MMIO16(object));
	}

	test_buffer_count(erased + 5 * REGION_SIZE);

	status = program_buffer(flash, erased + 2, data, ARRAY_SIZE(data));
	test_eq_u32("unaligned object program completes", STATUS_READY, status);
	test_eq_u32("unaligned first word reads back", 0, MMIO16(erased + 2));
	test_eq_u32("unaligned B word reads back", 0x7FFF, MMIO16(erased + HALF_SIZE + 2));
	status = cfi_program_word(flash, erased, 0, false);
	test_eq_u32("unaligned buffer selected object mode", STATUS_OBJECT_ERROR, status);

	uint32_t padding = erased + REGION_SIZE;
	status = cfi_program_word(flash, padding + HALF_SIZE, 0xFFFF, false);
	test_eq_u32("all ones in erased B word", STATUS_ERASED_B_ONES, status);
	uint16_t ones = 0xFFFF;
	status = program_buffer(flash, padding, &ones, 1);
	test_eq_u32("erased A buffer accepts all ones", STATUS_READY, status);
	status = program_buffer(flash, padding, data, ARRAY_SIZE(data));
	test_eq_u32("all ones leave the region available for object data", STATUS_READY, status);
	status = program_buffer(flash, padding, &ones, 1);
	test_eq_u32("all ones in object mode", STATUS_OBJECT_ONES, status);

	uint32_t boundary = padding + 2 * REGION_SIZE;
	uint16_t pair[] = { 0xA55A, 0x5AA5 };
	status = program_buffer(flash, boundary - 2, pair, ARRAY_SIZE(pair));
	test_eq_u32("buffer wraps within one program region", STATUS_READY, status);
	test_eq_u32("last region word reads back", 0xA55A, MMIO16(boundary - 2));
	test_eq_u32("next word wraps to region start", 0x5AA5, MMIO16(boundary - REGION_SIZE));
	test_eq_u32("next region stays erased", 0xFFFF, MMIO16(boundary));

	if (FLASH_VENDOR == 0x0020) {
		test_buffer_read_mode(erased + 7 * REGION_SIZE);
		test_command_errors(flash, erased + 8 * REGION_SIZE);
		test_erase_suspend(control);
	}
}

int main(void) {
	test_start("CFI program regions");
	EBU_CLC = 1 << MOD_CLC_RMC_SHIFT;

	struct flash_device flash;
	if (!cfi_probe(0, &flash)) {
		test_skip("program regions", "no Intel flash on CS0");
		return test_finish();
	}

	printf("# CS0 %04lX:%04lX\n", flash.manufacturer, flash.device);
	if (flash.manufacturer != FLASH_VENDOR || flash.device != FLASH_DEVICE) {
		test_skip("program regions", "requires " FLASH_NAME);
		return test_finish();
	}

	bool found = cfi_find_blank_block(&flash, 1u << 20);
	test_check("blank block available", found);
	if (!found)
		return test_finish();

	uint32_t block = flash.test_block;
	printf("# block=%08lX size=%lu\n", block, flash.test_block_size);
	uint16_t lock = cfi_read_lock_status(block) & 3;
	test_eq_u32("test block starts locked", 1, lock);
	if (lock != 1)
		return test_finish();

	uint16_t status = cfi_blank_check(block);
	test_eq_u32("blank check before programming", STATUS_READY, status);
	if (status != STATUS_READY)
		return test_finish();

	if (FLASH_VENDOR == 0x0020)
		test_locked_block(&flash);

	status = cfi_unlock_block(block, false);
	test_eq_u32("unlock blank block", STATUS_READY, status);
	if (status == STATUS_READY) {
		test_regions(&flash);
		status = cfi_erase_block(block, false);
		test_eq_u32("erase programmed regions", STATUS_READY, status);
		if (status == STATUS_READY) {
			status = cfi_program_word(&flash, block + REGION_SIZE, 0x1357, false);
			test_eq_u32("erase releases object region for control data", STATUS_READY, status);
			test_eq_u32("new control word reads back", 0x1357, MMIO16(block + REGION_SIZE));
		}
		test_eq_u32("cleanup erase", STATUS_READY, cfi_erase_block(block, false));
	}
	test_eq_u32("restore block protection", STATUS_READY, cfi_lock_block(block, false));
	test_eq_u32("block is locked", 1, cfi_read_lock_status(block) & 3);
	test_check("whole block is blank after cleanup", cfi_range_is_blank(block, flash.test_block_size));
	return test_finish();
}
