#include <pmb887x.h>

#include "amd.h"
#include "test.h"

#define FIRST_EXTRA_BIT 11
#define FIRST_BANK_BIT 20
#define COMPARED_BITS BIT(11)

enum command_cycle {
	CYCLE_UNLOCK1,
	CYCLE_UNLOCK2,
	CYCLE_COMMAND,
};

static bool is_autoselect_accepted(
	const struct amd_flash *flash,
	uint32_t bank,
	enum command_cycle cycle,
	uint32_t extra_bits
) {
	uint32_t word_addresses[] = { AMD_UNLOCK1_ADDRESS, AMD_UNLOCK2_ADDRESS, AMD_UNLOCK1_ADDRESS };
	word_addresses[cycle] |= extra_bits;

	MMIO16(bank + word_addresses[CYCLE_UNLOCK1] * 2) = AMD_CMD_UNLOCK1;
	MMIO16(bank + word_addresses[CYCLE_UNLOCK2] * 2) = AMD_CMD_UNLOCK2;
	MMIO16(bank + word_addresses[CYCLE_COMMAND] * 2) = AMD_CMD_AUTOSELECT;
	bool is_accepted =
		cfi_read_word(bank, AMD_AUTOSELECT_MANUFACTURER) == flash->manufacturer &&
		cfi_read_word(bank, AMD_AUTOSELECT_DEVICE1) == flash->device[0];
	amd_reset(bank);
	return is_accepted;
}

static uint32_t find_compared_bits(const struct amd_flash *flash, uint32_t bank, enum command_cycle cycle) {
	uint32_t compared_bits = 0;
	for (uint32_t bit = FIRST_EXTRA_BIT; bit < FIRST_BANK_BIT; bit++) {
		if (!is_autoselect_accepted(flash, bank, cycle, BIT(bit)))
			compared_bits |= BIT(bit);
	}
	return compared_bits;
}

int main(void) {
	test_start("S29WS256N command address");
	EBU_CLC = 1 << MOD_CLC_RMC_SHIFT;
	struct amd_flash flash;
	if (!amd_find_flash(&flash)) {
		test_skip("command address", "no AMD flash");
		return test_finish();
	}

	if (flash.manufacturer != 1 || flash.device[0] != 0x227E || flash.device[1] != 0x2230 || flash.device[2] != 0x2200) {
		test_skip("command address", "requires S29WS256N");
		return test_finish();
	}

	uint32_t bank = amd_bank_base(&flash, 1);
	bool is_array_different = cfi_read_word(bank, AMD_AUTOSELECT_DEVICE1) != flash.device[0];
	if (!test_check("array data differs from the device ID", is_array_different))
		return test_finish();

	test_check("plain command is accepted", is_autoselect_accepted(&flash, bank, CYCLE_UNLOCK1, 0));
	test_eq_u32("address bits compared in the first unlock cycle", COMPARED_BITS,
		find_compared_bits(&flash, bank, CYCLE_UNLOCK1));
	test_eq_u32("address bits compared in the second unlock cycle", COMPARED_BITS,
		find_compared_bits(&flash, bank, CYCLE_UNLOCK2));
	test_eq_u32("address bits compared in the command cycle", COMPARED_BITS,
		find_compared_bits(&flash, bank, CYCLE_COMMAND));
	return test_finish();
}
