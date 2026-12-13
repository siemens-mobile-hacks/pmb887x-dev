#include "flash-ebu.h"

#include <pmb887x.h>

#include <common/flash/flash.h>

#define FLASH_BASE					0xA0000000
#define FLASH_MAX_WINDOW_SIZE_LOG2	26
#define FLASH_EBU_MASK0_SIZE_LOG2	27
#define FLASH_BUSAP_MAX_DELAYS		0xFFFFFFFF

static const uint8_t FLASH_CHIP_SELECTS[] = { 0, 2, 3 };

static void flash_cs_mount(uint32_t cs, uint32_t address, uint32_t size_log2) {
	EBU_ADDRSEL(cs) = EBU_ADDRSEL_REGENAB | ((FLASH_EBU_MASK0_SIZE_LOG2 - size_log2) << EBU_ADDRSEL_MASK_SHIFT) |
		((address >> 12) << EBU_ADDRSEL_BASE_SHIFT);
	EBU_BUSCON(cs) = EBU_BUSCON_AALIGN | (1 << EBU_BUSCON_CTYPE_SHIFT) | (1 << EBU_BUSCON_CMULT_SHIFT) |
		EBU_BUSCON_DLOAD | (1 << EBU_BUSCON_BCGEN_SHIFT) | (1 << EBU_BUSCON_PORTW_SHIFT);
	EBU_BUSAP(cs) = FLASH_BUSAP_MAX_DELAYS;
}

static void flash_cs_unmount(uint32_t cs) {
	EBU_ADDRSEL(cs) = 0;
	EBU_BUSCON(cs) = 0;
}

void flash_ebu_mount_chips(void) {
	for (uint32_t i = 0; i < ARRAY_SIZE(FLASH_CHIP_SELECTS); i++)
		flash_cs_unmount(FLASH_CHIP_SELECTS[i]);

	uint32_t max_window_size = 1 << FLASH_MAX_WINDOW_SIZE_LOG2;
	uint32_t next_address = FLASH_BASE;
	const flash_chip_t *previous = NULL;
	uint32_t previous_die_offset = 0;
	for (uint32_t i = 0; i < ARRAY_SIZE(FLASH_CHIP_SELECTS); i++) {
		flash_chip_t chip = {
			.cs = FLASH_CHIP_SELECTS[i],
			.address = (next_address + max_window_size - 1) & ~(max_window_size - 1),
		};
		flash_die_t die;

		flash_cs_mount(chip.cs, chip.address, FLASH_MAX_WINDOW_SIZE_LOG2);
		if (!flash_chip_probe(&chip, &die)) {
			flash_cs_unmount(chip.cs);
			continue;
		}

		uint32_t window_size_log2 = MIN(die.size_log2, FLASH_MAX_WINDOW_SIZE_LOG2);
		uint64_t die_size = (uint64_t) 1 << die.size_log2;
		uint32_t die_offset = 0;
		if (previous != NULL) {
			uint64_t previous_end = (uint64_t) previous_die_offset + previous->size;
			if (previous_end < die_size && flash_chip_is_same_die(previous, &chip))
				die_offset = previous_end;
		}

		chip.size = 1 << window_size_log2;
		chip.address = (next_address + chip.size - 1) & ~(chip.size - 1);
		flash_cs_mount(chip.cs, chip.address, window_size_log2);
		flash_chip_set_window_regions(&chip, &die, die_offset);

		next_address = chip.address + chip.size;
		previous = flash_add_chip(&chip);
		previous_die_offset = die_offset;
	}
}
