#include <pmb887x.h>
#include <stopwatch.h>

#include "intel.h"
#include "test.h"

#define SEARCH_ALIGNMENT (1u << 19)
#define READY_TIMEOUT_FACTOR 2
#define OTHER_PARTITION_VALUE 0x1234

static uint32_t find_blank_block_in_other_partition(const struct flash_device *flash) {
	uint32_t partition_size = flash->cfi.size / flash->partitions;
	uint32_t test_partition = (flash->test_block - flash->base) / partition_size;
	for (uint32_t offset = 0; offset + flash->test_block_size <= flash->cfi.size; offset += flash->test_block_size) {
		if (offset / partition_size == test_partition)
			continue;
		if (cfi_range_is_blank(flash->base + offset, flash->test_block_size))
			return flash->base + offset;
	}
	return 0;
}

static uint16_t wait_ready(uint32_t address, uint32_t timeout_us) {
	stopwatch_t start = stopwatch_get();
	uint16_t status = MMIO16(address);
	while ((status & STATUS_READY) == 0 && stopwatch_elapsed_us(start) < timeout_us) {
		test_watchdog_serve();
		status = MMIO16(address);
	}
	return status;
}

static void test_program_while_erasing(const struct flash_device *flash, uint32_t other_block) {
	test_category("Program another partition while erasing");
	printf("# programming %08lX while erasing %08lX\n", other_block, flash->test_block);
	test_check("other partition block unlocks", (cfi_unlock_block(other_block, false) & STATUS_ERRORS) == 0);

	MMIO16(flash->test_block) = CFI_CMD_CLEAR_STATUS_REGISTER;
	MMIO16(flash->test_block) = CFI_CMD_BLOCK_ERASE_SETUP;
	MMIO16(flash->test_block) = CFI_CMD_CONFIRM;
	MMIO16(other_block) = flash->cfi.command_set == P_ID_INTEL_PERFORMANCE ? CFI_CMD_PROGRAM_SETUP :
		CFI_CMD_WORD_PROGRAM_SETUP;
	MMIO16(other_block) = OTHER_PARTITION_VALUE;
	uint16_t other_status = MMIO16(other_block);
	uint16_t erase_status = wait_ready(flash->test_block, flash->cfi.block_erase_max_ms * 1000 * READY_TIMEOUT_FACTOR);
	cfi_enter_read_array(flash->test_block);
	cfi_enter_read_array(other_block);
	uint16_t other_word = MMIO16(other_block);

	printf("# other partition status %04X, erase status %04X\n", other_status, erase_status);
	test_eq_u32("other partition reports an operation in another partition (SR7 clear, SR0 set)",
		STATUS_OTHER_PARTITION, other_status & (STATUS_READY | STATUS_OTHER_PARTITION));
	test_check("erase completes without errors", (erase_status & (STATUS_READY | STATUS_ERRORS)) == STATUS_READY);
	test_eq_u32("word program to another partition while erasing is ignored", 0xFFFF, other_word);
	if (other_word != 0xFFFF)
		test_check("other partition block erase completes", (cfi_erase_block(other_block, false) & STATUS_ERRORS) == 0);
	cfi_lock_block(other_block, false);
}

int main(void) {
	test_start("Intel flash simultaneous operations test");
	struct flash_device flash = { 0 };
	bool found = cfi_find_test_flash(&flash, SEARCH_ALIGNMENT);
	test_check("blank test block exists", found);
	if (!found)
		return test_finish();

	printf("# %lu partitions\n", flash.partitions);
	uint32_t other_block = flash.partitions > 1 ? find_blank_block_in_other_partition(&flash) : 0;
	if (other_block) {
		test_check("test block unlocks", (cfi_unlock_block(flash.test_block, false) & STATUS_ERRORS) == 0);
		test_program_while_erasing(&flash, other_block);
		test_check("test block is blank", cfi_range_is_blank(flash.test_block, flash.test_block_size));
		cfi_lock_block(flash.test_block, false);
	} else {
		test_skip("word program to another partition while erasing",
			flash.partitions > 1 ? "no blank block in another partition" : "single partition");
	}
	cfi_disable_chip_selects();
	return test_finish();
}
