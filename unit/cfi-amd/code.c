#include <pmb887x.h>

#include "amd.h"
#include "test.h"

static const uint16_t first_code[] = {
	0x2001, /* movs r0, #1 */
	0x4770, /* bx lr */
};
static const uint16_t second_code[] = {
	0x2002, /* movs r0, #2 */
	0x4770, /* bx lr */
};

static void program_code(const struct amd_flash *flash, uint32_t sector, const uint16_t *code) {
	uint32_t toggles;
	for (uint32_t word = 0; word < ARRAY_SIZE(first_code); word++) {
		uint32_t address = sector + word * 2;
		amd_start_program_word(flash, address, code[word]);
		test_eq_u32("code word program completes", AMD_OPERATION_DONE,
			amd_wait_ready(address, flash->program_timeout_ms, &toggles));
	}
}

static void erase(const struct amd_flash *flash, uint32_t sector) {
	uint32_t toggles;
	amd_start_erase_sector(flash, sector);
	test_eq_u32("erase completes", AMD_OPERATION_DONE, amd_wait_ready(sector, flash->erase_timeout_ms, &toggles));
}

int main(void) {
	test_start("AMD CFI flash code rewrite test");
	EBU_CLC = 1 << MOD_CLC_RMC_SHIFT;

	struct amd_flash flash;
	uint32_t sector;
	uint32_t size;
	if (!amd_find_flash(&flash) || !amd_find_blank_sector(&flash, flash.base, &sector, &size)) {
		test_skip("AMD code rewrite", "no blank sector outside the first bank");
		return test_finish();
	}
	printf("# test sector %08lX, %lu KiB\n", sector, size >> 10);

	amd_write_dyb(&flash, sector, AMD_CMD_DYB_CLEAR);
	program_code(&flash, sector, first_code);
	test_check("code runs from the sector", cfi_code_returns(sector, 1));
	erase(&flash, sector);
	program_code(&flash, sector, second_code);
	test_check("new code runs after the rewrite", cfi_code_returns(sector, 2));
	erase(&flash, sector);
	test_check("cleanup erase blanks the sector", cfi_range_is_blank(sector, size));
	amd_write_dyb(&flash, sector, AMD_CMD_DYB_SET);
	return test_finish();
}
