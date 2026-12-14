#include <pmb887x.h>

#include "intel.h"
#include "test.h"

#define REGION_SIZE 1024
#define HALF_SIZE 16
#define STATUS_ILLEGAL_WORD (STATUS_READY | BIT(4) | BIT(8) | BIT(9))
#define STATUS_CONTROL_ERROR (STATUS_READY | BIT(4) | BIT(9))
#define STATUS_OBJECT_ERROR (STATUS_READY | BIT(4) | BIT(8))

static uint16_t program_buffer(const struct flash_device *flash, uint32_t address, const uint16_t *data, uint32_t words) {
	uint16_t ready;
	uint16_t status = cfi_program_buffer(flash, address, data, words, &ready);
	test_eq_u32("buffer accepts setup", STATUS_READY, ready);
	return status;
}

static void test_m18_buffer_count(uint32_t address) {
	MMIO16(address) = CFI_CMD_CLEAR_STATUS_REGISTER;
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
	test_eq_u32("second word instead of confirm aborts the buffer", STATUS_READY | BIT(5) | BIT(4), status);
	test_check("excess data leaves the region blank", cfi_range_is_blank(address, REGION_SIZE));

	uint32_t retry = address + REGION_SIZE;
	MMIO16(retry) = CFI_CMD_CLEAR_STATUS_REGISTER;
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

	test_m18_buffer_count(erased + 5 * REGION_SIZE);

	status = program_buffer(flash, erased + 2, data, ARRAY_SIZE(data));
	test_eq_u32("unaligned object program completes", STATUS_READY, status);
	test_eq_u32("unaligned first word reads back", 0, MMIO16(erased + 2));
	test_eq_u32("unaligned B word reads back", 0x7FFF, MMIO16(erased + HALF_SIZE + 2));
	status = cfi_program_word(flash, erased, 0, false);
	test_eq_u32("unaligned buffer selected object mode", STATUS_OBJECT_ERROR, status);

	uint32_t padding = erased + REGION_SIZE;
	status = cfi_program_word(flash, padding + HALF_SIZE, 0xFFFF, false);
	test_eq_u32("erased B word accepts all ones", STATUS_READY, status);
	uint16_t ones = 0xFFFF;
	status = program_buffer(flash, padding, &ones, 1);
	test_eq_u32("erased A buffer accepts all ones", STATUS_READY, status);
	status = program_buffer(flash, padding, data, ARRAY_SIZE(data));
	test_eq_u32("all ones leave the region available for object data", STATUS_READY, status);
	status = program_buffer(flash, padding, &ones, 1);
	test_eq_u32("all ones are a no-op in object mode", STATUS_READY, status);

	uint32_t boundary = padding + 2 * REGION_SIZE;
	uint16_t pair[] = { 0xA55A, 0x5AA5 };
	status = program_buffer(flash, boundary - 2, pair, ARRAY_SIZE(pair));
	test_eq_u32("buffer wraps within one program region", STATUS_READY, status);
	test_eq_u32("last region word reads back", 0xA55A, MMIO16(boundary - 2));
	test_eq_u32("next word wraps to region start", 0x5AA5, MMIO16(boundary - REGION_SIZE));
	test_eq_u32("next region stays erased", 0xFFFF, MMIO16(boundary));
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
	if (flash.manufacturer != 0x0089 || flash.device != 0x887E) {
		test_skip("program regions", "requires Intel M18");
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
