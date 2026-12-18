#include <pmb887x.h>

#include <string.h>

#include "amd.h"
#include "test.h"

#define OTHER_BANK_VALUE 0x1234

static bool find_blank_sector_in_other_bank(
	const struct amd_flash *flash,
	uint32_t sector,
	uint32_t size,
	uint32_t *other_sector,
	uint32_t *other_size
) {
	uint32_t start = sector + size;
	while (amd_find_blank_sector(flash, start, other_sector, other_size)) {
		if (amd_bank_of(flash, *other_sector) != amd_bank_of(flash, sector))
			return true;
		start = *other_sector + *other_size;
	}
	return false;
}

static void test_other_bank_while_erasing(const struct amd_flash *flash, uint32_t sector, uint32_t other_sector) {
	uint32_t other_bank = amd_bank_of(flash, other_sector);
	uint16_t sample[AMD_SAMPLE_WORDS];
	memcpy(sample, (const void *) other_bank, sizeof(sample));

	test_category("Another bank while erasing");
	printf("# erasing %08lX, other bank %08lX, programming %08lX\n", sector, other_bank, other_sector);
	amd_start_erase_sector(flash, sector);
	bool is_array = memcmp((const void *) other_bank, sample, sizeof(sample)) == 0;
	amd_start_program_word(flash, other_sector, OTHER_BANK_VALUE);
	uint32_t toggles;
	enum amd_operation_result erase = amd_wait_ready(sector, flash->erase_timeout_ms, &toggles);
	amd_reset(other_bank);
	uint16_t other_word = MMIO16(other_sector);

	printf("# erase toggled %lu times, other sector word %04X\n", toggles, other_word);
	test_check("another bank reads array data while erasing", is_array);
	test_eq_u32("erase completes", AMD_OPERATION_DONE, erase);
	test_eq_u32("word program to another bank while erasing is ignored", 0xFFFF, other_word);
	if (other_word != 0xFFFF) {
		amd_start_erase_sector(flash, other_sector);
		test_eq_u32("other bank sector erase completes", AMD_OPERATION_DONE,
			amd_wait_ready(other_sector, flash->erase_timeout_ms, &toggles));
	}
}

int main(void) {
	test_start("AMD CFI flash simultaneous operations test");
	EBU_CLC = 1 << MOD_CLC_RMC_SHIFT;

	struct amd_flash flash;
	if (!amd_find_flash(&flash)) {
		test_skip("AMD CFI flash", "no AMD CFI flash found");
		return test_finish();
	}
	uint32_t sector;
	uint32_t size;
	uint32_t other_sector;
	uint32_t other_size;
	bool found = (
		amd_find_blank_sector(&flash, flash.base, &sector, &size) &&
		find_blank_sector_in_other_bank(&flash, sector, size, &other_sector, &other_size)
	);
	if (!found) {
		test_skip("another bank while erasing", "no blank sectors in two banks");
		return test_finish();
	}
	printf("# %lu banks\n", flash.banks);
	amd_write_dyb(&flash, sector, AMD_CMD_DYB_CLEAR);
	amd_write_dyb(&flash, other_sector, AMD_CMD_DYB_CLEAR);
	test_other_bank_while_erasing(&flash, sector, other_sector);
	amd_write_dyb(&flash, other_sector, AMD_CMD_DYB_SET);
	amd_write_dyb(&flash, sector, AMD_CMD_DYB_SET);
	return test_finish();
}
