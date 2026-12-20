#include <pmb887x.h>

#include "test.h"

static const struct cif_reset_value {
	const char *name;
	volatile uint32_t *reg;
	uint32_t value;
} RESET_VALUES[] = {
	{ "UNK10", &CIF_UNK10, 0 },
	{ "UNK1C", &CIF_UNK1C, 0 },
	{ "CTRL", &CIF_CTRL, 0 },
	{ "INPUT_CONFIG", &CIF_INPUT_CONFIG, 0x106 },
	{ "STAT", &CIF_STAT, 0 },
	{ "BUF_Y", &CIF_BUF_Y, 0 },
	{ "BUF_CB", &CIF_BUF_CB, 0 },
	{ "BUF_CR", &CIF_BUF_CR, 0 },
	{ "BUF_SIZE", &CIF_BUF_SIZE, 0 },
	{ "OUT_WIDTH0", &CIF_OUT_WIDTH0, 0 },
	{ "UNK60", &CIF_UNK60, 0 },
	{ "HSCALE", &CIF_HSCALE, 0 },
	{ "VSCALE", &CIF_VSCALE, 0 },
	{ "UNK78", &CIF_UNK78, 0 },
	{ "OUT_WIDTH1", &CIF_OUT_WIDTH1, 0 },
	{ "WIN_X", &CIF_WIN_X, 0 },
	{ "WIN_Y", &CIF_WIN_Y, 0 },
	{ "WIN_W", &CIF_WIN_W, 0 },
	{ "WIN_H", &CIF_WIN_H, 0 },
	{ "UNK90", &CIF_UNK90, 0x7 },
	{ "UNK94", &CIF_UNK94, 0 },
	{ "UNK98", &CIF_UNK98, 0 },
	{ "UNKA0", &CIF_UNKA0, 0 },
	{ "IMSC", &CIF_IMSC, 0 },
	{ "MIS", &CIF_MIS, 0 },
};

static const uint32_t UNMAPPED_OFFSETS[] = {
	0x0C, 0x14, 0x18, 0x3C, 0x40, 0x44, 0x4C, 0x50, 0x54, 0x58, 0x5C, 0x64, 0x68, 0x6C, 0x9C,
};

static bool read_faults(volatile uint32_t *reg) {
	bool fault = test_fault_guard();
	if (!fault)
		(void) *reg;
	test_fault_guard_end();
	return fault;
}

static void test_reset_values(void) {
	test_category("Reset values");
	test_eq_u32("CLC reset value", MOD_CLC_DISR | MOD_CLC_DISS, CIF_CLC);
	test_check("ID read with the module disabled aborts", read_faults(&CIF_ID));

	CIF_CLC = 1 << MOD_CLC_RMC_SHIFT;
	test_module_id("module ID", 0xF052C012, CIF_ID);
	for (uint32_t i = 0; i < ARRAY_SIZE(RESET_VALUES); i++)
		test_eq_u32(RESET_VALUES[i].name, RESET_VALUES[i].value, *RESET_VALUES[i].reg);
}

static void test_unmapped_offsets(void) {
	test_category("Unmapped offsets");
	bool is_aborting = true;
	for (uint32_t i = 0; i < ARRAY_SIZE(UNMAPPED_OFFSETS); i++) {
		if (!read_faults(&MMIO32(CIF_BASE + UNMAPPED_OFFSETS[i]))) {
			printf("# offset 0x%02lX does not abort\n", UNMAPPED_OFFSETS[i]);
			is_aborting = false;
		}
	}
	test_check("reads of unmapped offsets abort", is_aborting);
}

int main(void) {
	test_start("CIF test");
	test_reset_values();
	test_unmapped_offsets();
	return test_finish();
}
