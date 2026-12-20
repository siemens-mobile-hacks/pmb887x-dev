#include <pmb887x.h>

#include "test.h"

#define CLC_POLLS 100000
#define CLC_ENABLED (1 << MOD_CLC_RMC_SHIFT)
#define CLC_DISABLED (CLC_ENABLED | MOD_CLC_DISR)
#define CLC_STOPPED 0
#define CLC_RESET (MOD_CLC_DISR | MOD_CLC_DISS)
#define IRDA_BASE 0xF7400000
#define FCDP_BASE 0xF7200000
#define AMBA_PERIPH_ID0 0xFE0

enum access {
	ACCESS_FULL,
	ACCESS_READ_ONLY,
	ACCESS_READ_ZERO,
	ACCESS_NONE,
};

struct clock_state {
	const char *name;
	uint32_t written_clc;
	uint32_t clc;
	enum access access;
};

struct clock_control {
	struct clock_state states[3];
};

struct module {
	const char *name;
	const struct clock_control *control;
	volatile uint32_t *clc;
	volatile uint32_t *id;
	volatile uint32_t *reg;
	uint32_t pattern;
	uint32_t reset_request;
	uint32_t clc_after_reset;
};

static const struct clock_control STANDARD_RULES = { {
	{ "DISR", CLC_DISABLED, CLC_DISABLED | MOD_CLC_DISS, ACCESS_READ_ONLY },
	{ "RMC=0", CLC_STOPPED, MOD_CLC_DISS, ACCESS_READ_ONLY },
	{ "reset CLC", CLC_RESET, CLC_RESET, ACCESS_READ_ONLY },
} };

static const struct clock_control USB_RULES = { {
	{ "DISR", CLC_DISABLED, CLC_DISABLED, ACCESS_FULL },
	{ "RMC=0", CLC_STOPPED, MOD_CLC_DISS, ACCESS_NONE },
	{ "reset CLC", CLC_RESET, CLC_RESET, ACCESS_NONE },
} };

static const struct clock_control SCU_RULES = { {
	{ "DISR", CLC_DISABLED, CLC_DISABLED | MOD_CLC_EDIS, ACCESS_FULL },
	{ "RMC=0", CLC_STOPPED, MOD_CLC_DISS | MOD_CLC_EDIS, ACCESS_READ_ONLY },
	{ "reset CLC", CLC_RESET, CLC_RESET | MOD_CLC_EDIS, ACCESS_READ_ONLY },
} };

static const struct clock_control EBU_RULES = { {
	{ "DISR", CLC_DISABLED, MOD_CLC_DISR, ACCESS_FULL },
	{ "RMC=0", CLC_STOPPED, 0, ACCESS_FULL },
	{ "reset CLC", CLC_RESET, MOD_CLC_DISR, ACCESS_FULL },
} };

static const struct clock_control NO_CLC_RULES = { {
	{ "DISR", CLC_DISABLED, 0, ACCESS_FULL },
	{ "RMC=0", CLC_STOPPED, 0, ACCESS_FULL },
	{ "reset CLC", CLC_RESET, 0, ACCESS_FULL },
} };

#ifdef PMB8876
static const struct clock_control MCI_RULES = { {
	{ "DISR", CLC_DISABLED, CLC_DISABLED | MOD_CLC_DISS, ACCESS_READ_ZERO },
	{ "RMC=0", CLC_STOPPED, MOD_CLC_DISS, ACCESS_READ_ZERO },
	{ "reset CLC", CLC_RESET, CLC_RESET, ACCESS_READ_ZERO },
} };

static const struct clock_control CIF_RULES = { {
	{ "DISR", CLC_DISABLED, CLC_DISABLED | MOD_CLC_DISS, ACCESS_FULL },
	{ "RMC=0", CLC_STOPPED, 0, ACCESS_NONE },
	{ "reset CLC", CLC_RESET, MOD_CLC_DISR, ACCESS_NONE },
} };
#endif

static const struct module MODULES[] = {
	{ "EBU", &EBU_RULES, &EBU_CLC, &EBU_ID, &EBU_EMUAS, 0xDE001031, 0, 0 },
	{ "USART0", &STANDARD_RULES, &USART_CLC(USART0), &USART_ID(USART0), &USART_PMW(USART0), 0x55, SCU_RST_REQ_USART0, CLC_RESET },
	{ "SSC", &STANDARD_RULES, &SSC_CLC, &SSC_ID, &SSC_BR, 0x1234, SCU_RST_REQ_SSC0, CLC_RESET },
	{ "SIM", &STANDARD_RULES, &SIM_CLC, &SIM_ID, &SIM_BRF, 0x2A, SCU_RST_REQ_SIM, CLC_RESET },
	{ "USART1", &STANDARD_RULES, &USART_CLC(USART1), &USART_ID(USART1), &USART_BG(USART1), 0x155, SCU_RST_REQ_USART1, CLC_RESET },
	{ "CAPCOM0", &STANDARD_RULES, &CAPCOM_CLC(CAPCOM0), &CAPCOM_ID(CAPCOM0), &CAPCOM_T0REL(CAPCOM0), 0x1234, 0, 0 },
	{ "CAPCOM1", &STANDARD_RULES, &CAPCOM_CLC(CAPCOM1), &CAPCOM_ID(CAPCOM1), &CAPCOM_T0REL(CAPCOM1), 0x1234, 0, 0 },
	{ "GPIO", &STANDARD_RULES, &GPIO_CLC, &GPIO_ID, &GPIO_MON_CR1, 0, 0, 0 },
	{ "SCU", &SCU_RULES, &SCU_CLC, &SCU_ID, &SCU_EXTI_FILTER, 0x1, 0, 0 },
	{ "RTC", &STANDARD_RULES, &RTC_CLC, &RTC_ID, &RTC_ALARM, 0x1234, SCU_RST_REQ_RTC, CLC_ENABLED },
	{ "GPTU0", &STANDARD_RULES, &GPTU_CLC(GPTU0), &GPTU_ID(GPTU0), &GPTU_T01IRS(GPTU0), 0x11, 0, 0 },
	{ "GPTU1", &STANDARD_RULES, &GPTU_CLC(GPTU1), &GPTU_ID(GPTU1), &GPTU_T01IRS(GPTU1), 0x11, 0, 0 },
	{ "STM", &STANDARD_RULES, &STM_CLC, &STM_ID, NULL, 0, 0, 0 },
	{ "ADC", &STANDARD_RULES, &ADC_CLC, &ADC_ID, &ADC_CLK, 0, 0, 0 },
	{ "KEYPAD", &NO_CLC_RULES, &MMIO32(KEYPAD_BASE), &KEYPAD_ID, &KEYPAD_CON, 0x6401, 0, 0 },
	{ "DSP", &STANDARD_RULES, &DSP_CLC, &DSP_ID, &DSP_SEM_STATUS, 0, SCU_RST_REQ_DSP, CLC_ENABLED },
	{ "DSP RAM", &STANDARD_RULES, &DSP_CLC, &DSP_ID, &MMIO32(DSP_RAM_BASE), 0x1234, 0, 0 },
	{ "GPRSCU", &STANDARD_RULES, &GPRSCU_CLC, &GPRSCU_ID, &GPRSCU_POLYNOM, 0x123456, 0, 0 },
	{ "AFC", &STANDARD_RULES, &AFC_CLC, &AFC_ID, &AFC_AFCVAL, 0x123, 0, 0 },
	{ "TPU", &STANDARD_RULES, &TPU_CLC, &TPU_ID, &TPU_OFFSET, 0x123, 0, 0 },
	{ "TPU RAM", &STANDARD_RULES, &TPU_CLC, &TPU_ID, &MMIO32(TPU_RAM_BASE + 0x200), 0x234, 0, 0 },
#ifdef PMB8876
	{ "USB", &USB_RULES, &USB_CLC, &USB_ID, &USB_EP_ENABLE_LOW, 0x1, SCU_RST_REQ_USB, CLC_ENABLED },
	{ "CIF", &CIF_RULES, &CIF_CLC, &CIF_ID, &CIF_CTRL, 0x1, 0, 0 },
	{ "DIF", &STANDARD_RULES, &DIF_CLC, &DIF_ID, &DIF_LCDTIM1, 0x13, SCU_RST_REQ_DISP, CLC_RESET },
	{ "FCDP", &STANDARD_RULES, &MMIO32(FCDP_BASE), &MMIO32(FCDP_BASE + 0x08), &MMIO32(FCDP_BASE + 0x10), 0x1, 0, 0 },
	{ "MMCI", &STANDARD_RULES, &MMCI_CLC, &MMCI_ID, NULL, 0, SCU_RST_REQ_MMCI, CLC_RESET },
	{ "MCI", &MCI_RULES, &MMCI_CLC, &MMIO32(MCI_BASE + AMBA_PERIPH_ID0), &MCI_CLOCK, 0x55, 0, 0 },
	{ "IRDA", &STANDARD_RULES, &MMIO32(IRDA_BASE), &MMIO32(IRDA_BASE + 0x08), &MMIO32(IRDA_BASE + 0x10), 0x1, SCU_RST_REQ_FIRDA, CLC_RESET },
	{ "USIF", &STANDARD_RULES, &USIF_CLC, &USIF_ID, &USIF_FDIV_CFG, 0x02290011, 0, 0 },
	{ "I2C", &STANDARD_RULES, &I2C_CLC, &I2C_ID, &I2C_FDIVCFG, 0x00010002, SCU_RST_REQ_I2C, CLC_RESET },
	{ "MMICIF", &STANDARD_RULES, &MMICIF_CLC, &MMICIF_ID, &MMICIF_CONFIG, 0x1, 0, 0 },
#else
	{ "USB", &USB_RULES, &USB_CLC, &USB_ID, &USB_EP_ENABLE_LOW, 0x1, SCU_RST_REQ_USB, CLC_RESET },
	{ "DIF", &STANDARD_RULES, &DIF_CLC, &DIF_ID, &DIF_BR, 0x12, SCU_RST_REQ_DISP, CLC_RESET },
	{ "I2C", &STANDARD_RULES, &I2C_CLC, &I2C_ID, &I2C_BUSCON, 0x10, SCU_RST_REQ_I2C, CLC_ENABLED },
#endif
};

static bool read_faults(volatile uint32_t *reg, uint32_t *value) {
	volatile uint32_t loaded = 0;
	bool fault = test_fault_guard();
	if (!fault)
		loaded = *reg;
	test_fault_guard_end();
	*value = loaded;
	return fault;
}

static bool write_faults(volatile uint32_t *reg, uint32_t value) {
	bool fault = test_fault_guard();
	if (!fault)
		*reg = value;
	test_fault_guard_end();
	return fault;
}

static void set_clc(volatile uint32_t *clc, uint32_t value, uint32_t status) {
	*clc = value;
	for (uint32_t poll = 0; poll < CLC_POLLS && (*clc & MOD_CLC_DISS) != status; poll++)
		continue;
}

static void test_clock_state(const struct module *module, const struct clock_state *state) {
	bool reads_fault = state->access == ACCESS_NONE;
	bool writes_fault = state->access != ACCESS_FULL;
	bool reads_zero = reads_fault || state->access == ACCESS_READ_ZERO;
	volatile uint32_t *written_reg = module->reg ?: module->id;

	if (module->pattern)
		*module->reg = module->pattern;
	uint32_t enabled_id = *module->id;
	uint32_t enabled_value = *written_reg;
	uint32_t written_value = enabled_value ^ 1;

	set_clc(module->clc, state->written_clc, state->clc & MOD_CLC_DISS);
	uint32_t clc = *module->clc;
	uint32_t id;
	uint32_t value;
	bool id_faults = read_faults(module->id, &id);
	bool value_faults = read_faults(written_reg, &value);
	bool write_is_rejected = write_faults(written_reg, written_value);
	set_clc(module->clc, CLC_ENABLED, 0);

	printf("# %s\n", state->name);
	test_eq_u32("CLC value", state->clc, clc);
	test_check("module is present", enabled_id != 0);
	test_eq_u32("ID read faults", reads_fault, id_faults);
	test_eq_u32("ID value", reads_zero ? 0 : enabled_id, id);
	test_eq_u32("register read faults", reads_fault, value_faults);
	if (module->pattern)
		test_eq_u32("register holds the pattern", module->pattern, enabled_value);
	test_eq_u32("register value", reads_zero ? 0 : enabled_value, value);
	test_eq_u32("register write faults", writes_fault, write_is_rejected);
	test_eq_u32("register after the write", writes_fault ? enabled_value : written_value, *written_reg);
}

static void test_software_reset(const struct module *module) {
	uint32_t console_divider = USART_BG(USART0);
	uint32_t console_fractional_divider = USART_FDV(USART0);
	usart_flush(USART0);
	SCU_RST_REQ |= module->reset_request;
	SCU_RST_REQ &= ~module->reset_request;
	uint32_t clc = *module->clc;
	if (module->reset_request == SCU_RST_REQ_USART0)
		test_console_restore(console_divider, console_fractional_divider);

	test_eq_u32("CLC after the software reset", module->clc_after_reset, clc);
}

static void test_module(const struct module *module) {
	test_category(module->name);
	uint32_t initial_clc = *module->clc;
	set_clc(module->clc, CLC_ENABLED, 0);
	uint32_t initial_value = module->reg ? *module->reg : 0;
	for (uint32_t index = 0; index < ARRAY_SIZE(module->control->states); index++)
		test_clock_state(module, &module->control->states[index]);
	if (module->pattern)
		*module->reg = initial_value;
	if (module->reset_request)
		test_software_reset(module);
	*module->clc = initial_clc & ~MOD_CLC_DISS;
	test_watchdog_reset();
}

static void open_rtc_access(void) {
	SCU_RTCIF = 0xAA;
	RTC_CLC = CLC_ENABLED;
	RTC_CTRL = RTC_CTRL_PU32K | RTC_CTRL_CLK32KEN | RTC_CTRL_CLK_SEL;
	while ((RTC_CON & RTC_CON_ACCPOS) == 0)
		continue;
}

int main(void) {
	test_start("Module access with a disabled clock");
	open_rtc_access();
	for (uint32_t index = 0; index < ARRAY_SIZE(MODULES); index++)
		test_module(&MODULES[index]);
	return test_finish();
}
