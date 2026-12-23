#include <pmb887x.h>
#include <pmic/D1094XX.h>

#include "host.h"
#include "test.h"

#if !defined(PMB8876)
#error MMICIF is available only on PMB8876
#endif

#define TIMING_SET 1U
#define IRQ_SETTLE_US 5U

struct interrupt_event {
	const char *name;
	uint32_t mask;
	uint32_t vic_irq;
	bool is_dma_request;
};

static const struct interrupt_event INTERRUPT_EVENTS[] = {
	{ "LSREQ", MMICIF_RIS_LSREQ, VIC_MMICIF_SINGLE_REQ_IRQ, true },
	{ "SREQ", MMICIF_RIS_SREQ, VIC_MMICIF_SINGLE_REQ_IRQ, true },
	{ "LBREQ", MMICIF_RIS_LBREQ, VIC_MMICIF_SINGLE_REQ_IRQ, true },
	{ "BREQ", MMICIF_RIS_BREQ, VIC_MMICIF_BURST_REQ_IRQ, true },
	{ "TIMEOUT", MMICIF_RIS_TIMEOUT, VIC_MMICIF_ERROR_IRQ, false },
	{ "TXF_OFL", MMICIF_RIS_TXF_OFL, VIC_MMICIF_ERROR_IRQ, false },
	{ "RXF_UFL", MMICIF_RIS_RXF_UFL, VIC_MMICIF_ERROR_IRQ, false },
	{ "UNK7", MMICIF_RIS_UNK7, VIC_MMICIF_ERROR_IRQ, false },
};

#if defined(BOARD_SIEMENS_C81)

static void enable_ati_endpoint(void) {
	static const uint32_t DATA_PINS[] = {
		GPIO_CIF_D0,
		GPIO_CIF_D1,
		GPIO_CIF_D2,
		GPIO_CIF_D3,
		GPIO_CIF_D4,
		GPIO_CIF_D5,
		GPIO_CIF_D6,
		GPIO_CIF_D7,
		GPIO_DIF_D0,
		GPIO_DIF_D1,
		GPIO_DIF_D2,
		GPIO_DIF_D3,
		GPIO_DIF_D4,
		GPIO_DIF_D5,
		GPIO_DIF_D6,
		GPIO_DIF_D7,
	};
	static const uint32_t CONTROL_PINS[] = {
		GPIO_DIF_CD,
		GPIO_DIF_CS1,
		GPIO_DIF_CS2,
		GPIO_DIF_WR,
		GPIO_DIF_RD,
	};

	GPIO_CLC = 1U << MOD_CLC_RMC_SHIFT;
	i2c_init();
	GPIO_PIN(GPIO_CLK32) = GPIO_OS_ALT1 | GPIO_PS_ALT;
	CGU_CON2 |= CGU_CON2_CLK32K_EN;
	gpio_init_output(
		GPIO_MM_EN,
		GPIO_OS_NONE,
		GPIO_PS_MANUAL,
		false,
		GPIO_PPEN_PUSHPULL,
		GPIO_PDPU_NONE,
		GPIO_ENAQ_OFF
	);
	gpio_init_output(
		GPIO_CLKOUT2,
		GPIO_OS_NONE,
		GPIO_PS_MANUAL,
		false,
		GPIO_PPEN_PUSHPULL,
		GPIO_PDPU_NONE,
		GPIO_ENAQ_OFF
	);
	gpio_init_output(
		GPIO_DIF_BYPASS,
		GPIO_OS_NONE,
		GPIO_PS_MANUAL,
		false,
		GPIO_PPEN_PUSHPULL,
		GPIO_PDPU_NONE,
		GPIO_ENAQ_OFF
	);
	gpio_init_output(
		GPIO_CIF_PD,
		GPIO_OS_NONE,
		GPIO_PS_MANUAL,
		false,
		GPIO_PPEN_PUSHPULL,
		GPIO_PDPU_NONE,
		GPIO_ENAQ_OFF
	);
	for (uint32_t i = 0; i < ARRAY_SIZE(DATA_PINS); i++)
		gpio_init_input(DATA_PINS[i], GPIO_IS_NONE, GPIO_PS_MANUAL, GPIO_PDPU_PULLDOWN, GPIO_ENAQ_ON);
	for (uint32_t i = 0; i < ARRAY_SIZE(CONTROL_PINS); i++) {
		gpio_init_output(
			CONTROL_PINS[i],
			GPIO_OS_NONE,
			GPIO_PS_MANUAL,
			true,
			GPIO_PPEN_PUSHPULL,
			GPIO_PDPU_NONE,
			GPIO_ENAQ_OFF
		);
	}
	gpio_init_input(GPIO_CIF_PCLK, GPIO_IS_NONE, GPIO_PS_MANUAL, GPIO_PDPU_PULLDOWN, GPIO_ENAQ_ON);
	gpio_init_input(GPIO_CIF_VSYNC, GPIO_IS_NONE, GPIO_PS_MANUAL, GPIO_PDPU_PULLDOWN, GPIO_ENAQ_ON);

	i2c_smbus_write_byte(D1094XX_I2C_ADDR, D1094XX_CHARGE_CONTROL, D1094XX_CHARGE_CONTROL_CHARGE_EN);
	stopwatch_usleep_wd(10000);
	gpio_set(GPIO_MM_EN, true);
	stopwatch_usleep_wd(40000);
	gpio_set(GPIO_CLKOUT2, true);
	stopwatch_usleep_wd(40000);
	for (uint32_t i = 0; i < ARRAY_SIZE(DATA_PINS); i++)
		GPIO_PIN(DATA_PINS[i]) = GPIO_IS_ALT2 | GPIO_OS_ALT2 | GPIO_PS_ALT;
	for (uint32_t i = 0; i < ARRAY_SIZE(CONTROL_PINS); i++)
		GPIO_PIN(CONTROL_PINS[i]) = GPIO_OS_ALT2 | GPIO_PS_ALT;
	GPIO_PIN(GPIO_CIF_PCLK) = GPIO_IS_ALT2 | GPIO_PS_ALT | GPIO_PDPU_PULLUP | GPIO_ENAQ_ON;
}

#endif

static void test_reset_values(void) {
	test_category("Reset values");
	test_eq_u32("CLC reset value", MOD_CLC_DISR | MOD_CLC_DISS, MMICIF_CLC);
	MMICIF_CLC = 1U << MOD_CLC_RMC_SHIFT;
	test_module_clock("module clock is enabled", MMICIF_CLC);
	test_module_id("module ID", 0xF053C000U, MMICIF_ID);
	test_eq_u32("CONFIG reset value", 0, MMICIF_CONFIG);
	test_eq_u32("FIFOADDR reset value", 0, MMICIF_FIFOADDR);
	test_eq_u32("BUSCON reset value", 0, MMICIF_BUSCON(TIMING_SET));
	test_eq_u32("TIMA reset value", 0, MMICIF_TIMA(TIMING_SET));
	test_eq_u32("TIMB reset value", 0, MMICIF_TIMB(TIMING_SET));
	test_eq_u32("TIMC reset value", 0, MMICIF_TIMC(TIMING_SET));
	test_eq_u32("TIMD reset value", 0, MMICIF_TIMD(TIMING_SET));
	test_eq_u32("IMSC reset value", 0, MMICIF_IMSC);
	test_eq_u32("MIS reset value", 0, MMICIF_MIS);
	test_eq_u32("DMAE reset value", 0, MMICIF_DMAE);
}

static void test_firmware_configuration(void) {
	test_category("Firmware configuration");
	MMICIF_CLC = (MMICIF_CLC & 0xFF0000C2U) | 0x00010100U;
	test_eq_u32("CLC accepts the firmware configuration", 0x00010100U, MMICIF_CLC);

	MMICIF_CONFIG = MMICIF_CONFIG_BURST_CLK_4;
	test_eq_u32("CONFIG accepts the firmware value", MMICIF_CONFIG_BURST_CLK_4, MMICIF_CONFIG);

	MMICIF_FIFOADDR = MMICIF_MMAP_BASE - MMICIF_BASE;
	test_eq_u32("FIFOADDR accepts the firmware value", MMICIF_MMAP_BASE - MMICIF_BASE, MMICIF_FIFOADDR);

	uint32_t buscon = MMICIF_BUSCON_BURST_SHORT_SINGLE | MMICIF_BUSCON_BURST_LEN_BEATS4;
	MMICIF_BUSCON(TIMING_SET) = buscon;
	test_eq_u32("BUSCON accepts the firmware value", buscon, MMICIF_BUSCON(TIMING_SET));

	uint32_t tima = (10U << MMICIF_TIMA_CYCLE_SHIFT) | (9U << MMICIF_TIMA_RD_SAMPLE_SHIFT) |
		(4U << MMICIF_TIMA_WR_DATA_END_SHIFT);
	MMICIF_TIMA(TIMING_SET) = tima;
	test_eq_u32("TIMA accepts the firmware value", tima, MMICIF_TIMA(TIMING_SET));
	MMICIF_TIMA(TIMING_SET) = (tima & ~MMICIF_TIMA_CYCLE) | (3U << MMICIF_TIMA_CYCLE_SHIFT);
	test_eq_u32("TIMA takes the firmware write cycle", 3U, MMICIF_TIMA(TIMING_SET) & MMICIF_TIMA_CYCLE);
	MMICIF_TIMA(TIMING_SET) = tima;
	test_eq_u32("TIMA takes the firmware read cycle back", 10U, MMICIF_TIMA(TIMING_SET) & MMICIF_TIMA_CYCLE);

	uint32_t timc = (31U << MMICIF_TIMC_CSDEACT_SHIFT) | (31U << MMICIF_TIMC_ADVACT_SHIFT) |
		(31U << MMICIF_TIMC_ADVDEACT_SHIFT);
	uint32_t timd = (2U << MMICIF_TIMD_WRDEACT_SHIFT) | (9U << MMICIF_TIMD_RDDEACT_SHIFT);
	MMICIF_TIMB(TIMING_SET) = 0;
	MMICIF_TIMC(TIMING_SET) = timc;
	MMICIF_TIMD(TIMING_SET) = timd;
	test_eq_u32("TIMB accepts the firmware value", 0, MMICIF_TIMB(TIMING_SET));
	test_eq_u32("TIMC accepts the firmware value", timc, MMICIF_TIMC(TIMING_SET));
	test_eq_u32("TIMD accepts the firmware value", timd, MMICIF_TIMD(TIMING_SET));

	MMICIF_ICR = 0xFFU;
	MMICIF_IMSC = 0xFFU;
	MMICIF_DMAE = 0;
	test_eq_u32("IMSC accepts the firmware mask", 0xFFU, MMICIF_IMSC);
	test_eq_u32("ICR is write-only", 0, MMICIF_ICR);
	test_eq_u32("DMAE accepts the firmware value", 0, MMICIF_DMAE);
}

static void test_dmae_write_mask(void) {
	test_category("DMAE write mask");
	MMICIF_DMAE = UINT32_MAX;
	test_eq_u32("only bits 0-3 are writable", 0x0FU, MMICIF_DMAE);
	MMICIF_DMAE = 0;
	test_eq_u32("writable bits clear", 0, MMICIF_DMAE);
}

static uint32_t vic_get_pending_irq(void) {
	stopwatch_usleep_wd(IRQ_SETTLE_US);
	return VIC_IRQ_CON & VIC_IRQ_CON_NUM;
}

static void test_interrupt_lines(void) {
	static const uint32_t DMA_REQUESTS = MMICIF_DMAE_LSREQ | MMICIF_DMAE_SREQ | MMICIF_DMAE_LBREQ | MMICIF_DMAE_BREQ;
	static const uint32_t LINES[] = { VIC_MMICIF_SINGLE_REQ_IRQ, VIC_MMICIF_BURST_REQ_IRQ, VIC_MMICIF_ERROR_IRQ };
	test_category("Interrupt lines");
	bool irq_was_disabled = cpu_enable_irq(false);
	for (uint32_t i = 0; i < ARRAY_SIZE(LINES); i++)
		VIC_CON(LINES[i]) = 1;
	MMICIF_DMAE = 0;
	MMICIF_IMSC = 0;
	MMICIF_ICR = UINT32_MAX;

	for (uint32_t i = 0; i < ARRAY_SIZE(INTERRUPT_EVENTS); i++) {
		const struct interrupt_event *event = &INTERRUPT_EVENTS[i];
		uint32_t irq_with_dmae = event->is_dma_request ? 0 : event->vic_irq;
		printf("# %s\n", event->name);
		MMICIF_ISR = event->mask;
		test_eq_u32("a masked event raises no line", 0, vic_get_pending_irq());
		MMICIF_IMSC = event->mask;
		test_eq_u32("the event raises its line", event->vic_irq, vic_get_pending_irq());
		MMICIF_DMAE = DMA_REQUESTS;
		test_eq_u32("DMAE takes only DMA requests off the line", irq_with_dmae, vic_get_pending_irq());
		MMICIF_DMAE = DMA_REQUESTS & ~event->mask;
		test_eq_u32("DMAE bits of other events leave the line", event->vic_irq, vic_get_pending_irq());
		MMICIF_ICR = event->mask;
		test_eq_u32("ICR drops the line", 0, vic_get_pending_irq());
		MMICIF_IMSC = 0;
		MMICIF_DMAE = 0;
	}

	for (uint32_t i = 0; i < ARRAY_SIZE(LINES); i++)
		VIC_CON(LINES[i]) = 0;
	cpu_enable_irq(!irq_was_disabled);
}

static bool window_read_faults(uint32_t size) {
	bool fault = test_fault_guard();
	if (!fault) {
		if (size == sizeof(uint8_t)) {
			(void) MMIO8(MMICIF_MMAP_BASE);
		} else if (size == sizeof(uint16_t)) {
			(void) MMIO16(MMICIF_MMAP_BASE);
		} else {
			(void) MMIO32(MMICIF_MMAP_BASE);
		}
	}
	test_fault_guard_end();
	return fault;
}

static bool window_write_faults(uint32_t size) {
	bool fault = test_fault_guard();
	if (!fault) {
		if (size == sizeof(uint8_t)) {
			MMIO8(MMICIF_MMAP_BASE) = 0;
		} else if (size == sizeof(uint16_t)) {
			MMIO16(MMICIF_MMAP_BASE) = 0;
		} else {
			MMIO32(MMICIF_MMAP_BASE) = 0;
		}
	}
	test_fault_guard_end();
	return fault;
}

static void test_window_access(const char *state, uint32_t clc, bool faults) {
	uint32_t enabled_clc = MMICIF_CLC;
	MMICIF_CLC = clc;
	test_category(state);
	for (uint32_t size = sizeof(uint8_t); size <= sizeof(uint32_t); size *= 2) {
		printf("# %lu-byte access\n", size);
		test_eq_u32("window read faults", faults, window_read_faults(size));
		test_eq_u32("window write faults", faults, window_write_faults(size));
	}
	MMICIF_CLC = enabled_clc;
}

#if defined(BOARD_SIEMENS_C81)
static void test_ati_host_window(void) {
	test_category("ATI host window");
	enable_ati_endpoint();

	uint32_t chip_id = UINT32_MAX;
	bool success = mmicif_host_read32(0x00010000U, &chip_id);
	test_check("ATI chip ID read completes", success);
	if (!success)
		return;
	if (!test_id_u32("ATI chip ID", 0x574B1002U, chip_id))
		return;

	uint32_t original = UINT32_MAX;
	uint32_t actual = UINT32_MAX;
	success = mmicif_host_read32(0x00010058U, &original);
	test_check("ATI MMReg read completes", success);
	if (!success)
		return;
	uint32_t expected = (original & ~BIT(TIMING_SET)) | BIT(2);
	mmicif_host_write32(0x00010058U, expected);
	stopwatch_usleep_wd(1000);
	success = mmicif_host_read32(0x00010058U, &actual);
	test_check("ATI MMReg write/read completes", success);
	test_eq_u32("ATI MMReg write reaches the endpoint", expected, actual);
	mmicif_host_write32(0x00010058U, original);
}

#endif

int main(void) {
	test_start("MMICIF");
	test_reset_values();
	test_firmware_configuration();
	test_dmae_write_mask();
	test_interrupt_lines();
	test_window_access("Window with the module clock", 1 << MOD_CLC_RMC_SHIFT, false);
	test_window_access("Window with DISR", (1 << MOD_CLC_RMC_SHIFT) | MOD_CLC_DISR, true);
	test_window_access("Window with RMC=0", 0, true);
#if defined(BOARD_SIEMENS_C81)
	test_ati_host_window();
#endif

	return test_finish();
}
