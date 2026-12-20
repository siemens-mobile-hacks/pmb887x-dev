#include <pmb887x.h>

#include "test.h"

static const struct cif_reset_value {
	const char *name;
	volatile uint32_t *reg;
	uint32_t value;
} RESET_VALUES[] = {
	{ "UNK10", &CIF_UNK10, 0 },
	{ "INPUT_PINS", &CIF_INPUT_PINS, 0 },
	{ "CTRL", &CIF_CTRL, 0 },
	{
		"INPUT_CONFIG",
		&CIF_INPUT_CONFIG,
		CIF_INPUT_CONFIG_HREF_POL_LOW | CIF_INPUT_CONFIG_VSYNC_POL_HIGH | CIF_INPUT_CONFIG_MODE_YUV
	},
	{ "STAT", &CIF_STAT, 0 },
	{ "BUF_Y", &CIF_BUF_Y, 0 },
	{ "BUF_CB", &CIF_BUF_CB, 0 },
	{ "BUF_CR", &CIF_BUF_CR, 0 },
	{ "BUF_SIZE", &CIF_BUF_SIZE, 0 },
	{ "OUT_WIDTH0", &CIF_OUT_WIDTH0, 0 },
	{ "END_ADDR", &CIF_END_ADDR, 0 },
	{ "HSCALE", &CIF_HSCALE, 0 },
	{ "VSCALE", &CIF_VSCALE, 0 },
	{ "PAD", &CIF_PAD, 0 },
	{ "OUT_WIDTH1", &CIF_OUT_WIDTH1, 0 },
	{ "WIN_X", &CIF_WIN_X, 0 },
	{ "WIN_Y", &CIF_WIN_Y, 0 },
	{ "WIN_W", &CIF_WIN_W, 0 },
	{ "WIN_H", &CIF_WIN_H, 0 },
	{ "ERRIRQSM", &CIF_ERRIRQSM, CIF_ERRIRQSM_INPUT_END | CIF_ERRIRQSM_OVERRUN | CIF_ERRIRQSM_UNK2 },
	{ "ERRIRQSS", &CIF_ERRIRQSS, 0 },
	{ "RIS", &CIF_RIS, 0 },
	{ "IMSC", &CIF_IMSC, 0 },
	{ "MIS", &CIF_MIS, 0 },
};

static const uint32_t UNMAPPED_OFFSETS[] = {
	0x0C, 0x14, 0x18, 0x3C, 0x40, 0x44, 0x4C, 0x50, 0x54, 0x58, 0x5C, 0x64, 0x68, 0x6C, 0x9C, 0xB4,
};

static const struct cif_read_only {
	const char *name;
	volatile uint32_t *reg;
} READ_ONLY_REGISTERS[] = {
	{ "END_ADDR write aborts", &CIF_END_ADDR },
	{ "ERRIRQSS write aborts", &CIF_ERRIRQSS },
	{ "RIS write aborts", &CIF_RIS },
};

static bool write_faults(volatile uint32_t *reg) {
	bool fault = test_fault_guard();
	if (!fault)
		*reg = 0;
	test_fault_guard_end();
	return fault;
}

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

static void test_read_only(void) {
	test_category("Read-only registers");
	for (uint32_t i = 0; i < ARRAY_SIZE(READ_ONLY_REGISTERS); i++)
		test_check(READ_ONLY_REGISTERS[i].name, write_faults(READ_ONLY_REGISTERS[i].reg));
}

static void test_interrupt_set(void) {
	test_category("Interrupt set");
	CIF_IMSC = 0;
	CIF_ICR = CIF_ICR_MBL | CIF_ICR_FRAME | CIF_ICR_ERR;
	CIF_ISR = CIF_ISR_MBL | CIF_ISR_FRAME | CIF_ISR_ERR;
	test_eq_u32("ISR sets the raw status", CIF_RIS_MBL | CIF_RIS_FRAME | CIF_RIS_ERR, CIF_RIS);
	CIF_IMSC = CIF_IMSC_FRAME;
	test_eq_u32("IMSC passes only the unmasked set status", CIF_MIS_FRAME, CIF_MIS);
	CIF_ICR = CIF_ICR_MBL | CIF_ICR_FRAME | CIF_ICR_ERR;
	test_eq_u32("ICR clears the set status", 0, CIF_RIS);
}

int main(void) {
	test_start("CIF test");
	test_reset_values();
	test_unmapped_offsets();
	test_read_only();
	test_interrupt_set();
	return test_finish();
}
