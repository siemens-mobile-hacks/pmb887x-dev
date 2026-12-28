#include <pmb887x.h>

#include "intel.h"
#include "test.h"

#define SEARCH_ALIGNMENT (1u << 20)

static const uint16_t first_code[] = {
	0x2001, /* movs r0, #1 */
	0x4770, /* bx lr */
};
static const uint16_t second_code[] = {
	0x2002, /* movs r0, #2 */
	0x4770, /* bx lr */
};

static void test_operation(const char *name, uint16_t status) {
	test_eq_u32(name, STATUS_READY, status & (STATUS_READY | STATUS_ERRORS));
}

static void program_code(const struct flash_device *flash, const uint16_t *code) {
	uint16_t buffer_status;
	test_operation("code program completes",
		cfi_program_buffer(flash, flash->test_block, code, ARRAY_SIZE(first_code), &buffer_status));
}

int main(void) {
	test_start("Intel/ST CFI flash code rewrite test");
	EBU_CLC = 1 << MOD_CLC_RMC_SHIFT;

	struct flash_device flash = {0};
	if (!cfi_has_intel_flash() || !cfi_find_test_flash(&flash, SEARCH_ALIGNMENT)) {
		test_skip("Intel/ST code rewrite", "no blank erase block");
		return test_finish();
	}
	uint32_t block = flash.test_block;
	printf("# test block %08lX, %lu KiB\n", block, flash.test_block_size >> 10);

	test_operation("block unlock completes", cfi_unlock_block(block, false));
	program_code(&flash, first_code);
	test_check("code runs from the block", cfi_code_returns(block, 1));
	test_operation("erase completes", cfi_erase_block(block, false));
	program_code(&flash, second_code);
	test_check("new code runs after the rewrite", cfi_code_returns(block, 2));
	test_operation("erase completes", cfi_erase_block(block, false));
	test_check("cleanup erase blanks the block", cfi_range_is_blank(block, flash.test_block_size));
	test_operation("block lock completes", cfi_lock_block(block, false));
	return test_finish();
}
