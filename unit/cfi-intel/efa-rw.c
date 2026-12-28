#include <pmb887x.h>

#include <string.h>

#include "intel.h"
#include "test.h"

static bool find_test_flash(struct flash_device *flash) {
	for (uint32_t i = 0; i < FLASH_CHIP_SELECT_COUNT; i++) {
		printf("# probing CS%lu for EFA\n", cfi_chip_selects[i]);
		if (!cfi_probe(cfi_chip_selects[i], flash)) {
			continue;
		}
		if (!flash->efa_size) {
			continue;
		}
		printf(
			"# CS%lu %04lX:%04lX EFA=%lu KiB in %lu erase regions\n",
			flash->cs,
			flash->manufacturer,
			flash->device,
			flash->efa_size >> 10,
			flash->efa_regions
		);
		return true;
	}
	cfi_disable_chip_selects();
	return false;
}

static void test_operation(const char *name, uint16_t status) {
	test_check(name, (status & STATUS_READY) != 0 && (status & STATUS_ERRORS) == 0);
	if ((status & STATUS_READY) == 0 || (status & STATUS_ERRORS) != 0) {
		printf("# status=%04X\n", status);
	}
}

static const uint32_t PROGRAM_OFFSETS[] = { 0, 2, 4, 1024, 1026 };

static uint32_t ticks_to_us(uint32_t ticks) {
	return (uint64_t) ticks * 1000000 / CPU_OSC_FREQ;
}

static uint16_t program_word_timed(uint32_t address, uint16_t value) {
	uint16_t status;
	MMIO16(address) = CFI_CMD_CLEAR_STATUS_REGISTER;
	MMIO16(address) = CFI_CMD_EFA_PROGRAM_SETUP;
	uint32_t elapsed = cfi_write_timed(address, value, &status);
	cfi_enter_read_array(address);
	printf("# EFA word program at %lX: %lu us\n", address, ticks_to_us(elapsed));
	return status;
}

static uint16_t erase_block_timed(uint32_t address) {
	uint32_t start = STM_TIM0;
	uint16_t status = cfi_erase_block(address, true);
	printf("# EFA block erase: %lu us\n", ticks_to_us(STM_TIM0 - start));
	return status;
}

static void test_efa_program_and_cleanup(const struct flash_device *flash, uint32_t address, uint32_t block_size) {
	uint16_t main_array[MAP_SAMPLE_WORDS];
	memcpy(main_array, (const void *) flash->base, sizeof(main_array));

	test_eq_u32("EFA block starts locked", 1, cfi_read_efa_lock_status(address));
	test_eq_u32("locked EFA word program is rejected", STATUS_READY | BIT(4) | BIT(1),
		cfi_program_word(flash, address, 0xA55A, true));
	test_eq_u32("locked EFA erase is rejected", STATUS_READY | BIT(5) | BIT(1), cfi_erase_block(address, true));
	test_eq_u32("locked EFA word stays erased", 0xFFFF, cfi_read_efa_word(address));
	cfi_clear_status(address);
	test_operation("EFA block unlock completes", cfi_unlock_block(address, true));
	test_eq_u32("EFA block is unlocked", 0, cfi_read_efa_lock_status(address));
	for (uint32_t i = 0; i < ARRAY_SIZE(PROGRAM_OFFSETS); i++) {
		test_operation("EFA word program completes", program_word_timed(address + PROGRAM_OFFSETS[i], 0xA55A));
		test_eq_u32("EFA word reads back", 0xA55A, cfi_read_efa_word(address + PROGRAM_OFFSETS[i]));
	}
	test_eq_memory("main array is unchanged", main_array, (const void *) flash->base, sizeof(main_array));

	test_operation("EFA block lock completes", cfi_lock_block(address, true));
	test_eq_u32("EFA block is locked again", 1, cfi_read_efa_lock_status(address));
	test_operation("EFA block unlock completes", cfi_unlock_block(address, true));
	test_operation("EFA cleanup erase completes", erase_block_timed(address));
	test_watchdog_reset();
	test_operation("erase of a blank EFA block completes", erase_block_timed(address));
	test_watchdog_reset();
	test_check("EFA cleanup erased the complete block", cfi_efa_range_is_blank(address, block_size));
	test_operation("EFA block lock completes", cfi_lock_block(address, true));
	test_eq_u32("clean EFA block is locked", 1, cfi_read_efa_lock_status(address));
	test_eq_memory("cleanup preserves main array", main_array, (const void *) flash->base, sizeof(main_array));
	test_operation("EFA block lock-down completes", cfi_lock_down_block(address, true));
	test_eq_u32("clean EFA block is locked-down", 3, cfi_read_efa_lock_status(address));
	test_operation("locked-down EFA block unlock completes", cfi_unlock_block(address, true));
	uint32_t unlocked_state = cfi_read_efa_lock_status(address);
	test_check("locked-down EFA block unlock state is valid", unlocked_state == 0 || unlocked_state == 2);
	test_operation("EFA block final lock completes", cfi_lock_block(address, true));
	uint32_t final_state = unlocked_state == 0 ? 1 : 3;
	test_eq_u32("clean EFA block final lock state", final_state, cfi_read_efa_lock_status(address));
}

int main(void) {
	test_start("Intel/ST CFI EFA read/write test");
	EBU_CLC = 1 << MOD_CLC_RMC_SHIFT;

	struct flash_device flash = {0};
	test_category("Discovery");
	bool found = find_test_flash(&flash);
	if (!found) {
		test_skip("EFA flash is found", "no flash with EFA support");
		return test_finish();
	}
	test_check("EFA flash is found", true);
	uint32_t address = 0;
	uint32_t block_size = 0;
	bool blank = cfi_find_blank_efa_block(&flash, &address, &block_size);
	if (!blank) {
		test_skip("blank EFA block is found", "all EFA blocks contain data");
		return test_finish();
	}
	test_check("blank EFA block is found", true);
	printf("# selected EFA block: %08lX..%08lX\n", address, address + block_size - 1);

	test_category("Program and cleanup");
	test_efa_program_and_cleanup(&flash, address, block_size);
	return test_finish();
}
