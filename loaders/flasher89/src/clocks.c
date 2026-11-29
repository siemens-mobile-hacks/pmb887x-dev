#include "clocks.h"

#include <pmb887x.h>

#include "chip.h"

#define EBUCLC2_EBU_PLL			(1 << SCU_EBUCLC2_FLAG1_SHIFT)
#define EBUCLC2_EBU_PLL_READY	(1 << SCU_EBUCLC2_READY_SHIFT)
#define PLL_NDIV				3
#define PLL_MDIV				0
#define STM_FPI2_DIVIDER		26

/* PMB8876 has CGU_CON3 and divides the 96 MHz PHASE4 by two for CLK48M; PMB8875 has neither. */
#define PMB8875_PHASE4_K1		4
#define PMB8875_PHASE4_K2		2
#define PMB8876_PHASE4_K1		2
#define PMB8876_PHASE4_K2		1
#define PHASE2_208MHZ_K1		1
#define PHASE2_208MHZ_K2		0

/* The EBU clock switch puts the SDRAM into self-refresh. */
static __SRAM void clocks_select_osc(void) {
	bool is_ebu_on_pll = (CGU_CON2 & CGU_CON2_EBU_CLKSEL) == CGU_CON2_EBU_CLKSEL_PLL;
	uint32_t con1_mask = (
		CGU_CON1_AHB_CLKSEL |
		CGU_CON1_FSYS_CLKSEL |
		CGU_CON1_FPI1_CLKSEL |
		CGU_CON1_FPI1_CLKDIV |
		CGU_CON1_FPI2_OSC_DISABLE |
		CGU_CON1_FPI2_CLKSEL |
		CGU_CON1_FPI2_CLKDIV
	);
	uint32_t con1 = (
		CGU_CON1_AHB_CLKSEL_BYPASS |
		CGU_CON1_FSYS_CLKSEL_BYPASS |
		CGU_CON1_FPI1_CLKSEL_OSC |
		CGU_CON1_FPI1_CLKDIV_DIV1 |
		CGU_CON1_FPI2_CLKSEL_OSC |
		CGU_CON1_FPI2_CLKDIV_DIV1
	);
	uint32_t con2_mask = (
		CGU_CON2_DSP_CLKSEL |
		CGU_CON2_EBU_CLKSEL |
		CGU_CON2_CPU_DIV_EN |
		CGU_CON2_CPU_DIV |
		CGU_CON2_MS_CLKSEL
	);
	uint32_t con2 = CGU_CON2_DSP_CLKSEL_OSC | CGU_CON2_EBU_CLKSEL_OSC | CGU_CON2_MS_CLKSEL_CLK_IN;

	EBU_SDRMREF(0) |= EBU_SDRMREF_SELFREN;
	EBU_SDRMREF(0) &= ~EBU_SDRMREF_SELFREN;
	CGU_CON1 = (CGU_CON1 & ~con1_mask) | con1;
	if (is_ebu_on_pll) {
		SCU_EBUCLC2 &= ~EBUCLC2_EBU_PLL;
		while ((SCU_EBUCLC2 & EBUCLC2_EBU_PLL_READY) == 0);
	}
	CGU_CON2 = (CGU_CON2 & ~con2_mask) | con2;
	EBU_SDRMREF(0) |= EBU_SDRMREF_SELFREX;
	EBU_SDRMREF(0) &= ~EBU_SDRMREF_SELFREX;

	if (!chip_is_pmb8875()) {
		uint32_t con3_mask = (
			CGU_CON3_AHB_PER_CLKSEL |
			CGU_CON3_AHB_PER_CLKDIV |
			CGU_CON3_MMCI_CLKSEL |
			CGU_CON3_MMCI_CLKDIV
		);
		uint32_t con3 = (
			CGU_CON3_AHB_PER_CLKSEL_OSC |
			CGU_CON3_AHB_PER_CLKDIV_DIV1 |
			CGU_CON3_MMCI_CLKSEL_OSC |
			CGU_CON3_MMCI_CLKDIV_DIV1
		);
		CGU_CON3 = (CGU_CON3 & ~con3_mask) | con3;
	}

	uint32_t phases_1_3 = (
		CGU_OSC_PHASE1_POWER_UP |
		CGU_OSC_PHASE2_POWER_UP |
		CGU_OSC_PHASE3_POWER_UP |
		CGU_OSC_PHASE1_BYPASS_N |
		CGU_OSC_PHASE2_BYPASS_N |
		CGU_OSC_PHASE3_BYPASS_N
	);
	CGU_OSC &= ~(CGU_OSC_PLL_BYPASS_N | phases_1_3);
}

/*
 * The DWD USB boot loader leaves the same PLL core and PHASE4 divider, so on a USB link these
 * writes change nothing and CLK48M never stops.
 */
static __SRAM void clocks_configure_pll_clk48m(void) {
	uint32_t pll_core_mask = CGU_OSC_NDIV | CGU_OSC_MDIV | CGU_OSC_PLL_POWER_UP;
	uint32_t pll_core = (PLL_NDIV << CGU_OSC_NDIV_SHIFT) | (PLL_MDIV << CGU_OSC_MDIV_SHIFT) | CGU_OSC_PLL_POWER_UP;
	bool is_pll_core_ready = (CGU_OSC & pll_core_mask) == pll_core && (CGU_STAT & CGU_STAT_LOCK) != 0;
	if (!is_pll_core_ready) {
		uint32_t osc = (CGU_OSC & ~pll_core_mask) | pll_core;
		CGU_OSC = osc & ~CGU_OSC_PLL_POWER_UP;
		CGU_OSC = osc;
		while ((CGU_STAT & CGU_STAT_LOCK) == 0);
	}

	bool is_pmb8875 = chip_is_pmb8875();
	uint32_t phase4_k1 = is_pmb8875 ? PMB8875_PHASE4_K1 : PMB8876_PHASE4_K1;
	uint32_t phase4_k2 = is_pmb8875 ? PMB8875_PHASE4_K2 : PMB8876_PHASE4_K2;
	uint32_t phase4 = (phase4_k1 << CGU_CON0_PHASE4_K1_SHIFT) | (phase4_k2 << CGU_CON0_PHASE4_K2_SHIFT);
	CGU_CON0 = (CGU_CON0 & ~CGU_CON0_PHASE4_CONFIG) | phase4;
	CGU_OSC |= CGU_OSC_PHASE4_POWER_UP | CGU_OSC_PHASE4_BYPASS_N;
	CGU_CON2 = (CGU_CON2 & ~CGU_CON2_CLK48M_CLKSEL) | CGU_CON2_CLK48M_CLKSEL_PHASE4;
	if (!is_pmb8875)
		CGU_CON3 = (CGU_CON3 & ~CGU_CON3_CLK48M_CLKDIV) | CGU_CON3_CLK48M_CLKDIV_DIV2;
}

/* The EBU clock switch puts the SDRAM into self-refresh. */
static __SRAM void clocks_select_pll(void) {
	uint32_t con1_mask = (
		CGU_CON1_AHB_CLKSEL |
		CGU_CON1_FSYS_CLKSEL |
		CGU_CON1_FPI1_CLKSEL |
		CGU_CON1_FPI1_CLKDIV |
		CGU_CON1_FPI2_OSC_DISABLE |
		CGU_CON1_FPI2_CLKSEL |
		CGU_CON1_FPI2_CLKDIV
	);
	uint32_t con1 = (
		CGU_CON1_AHB_CLKSEL_PLL |
		CGU_CON1_FSYS_CLKSEL_PLL |
		CGU_CON1_FPI1_CLKSEL_PLL_DIV_2 |
		CGU_CON1_FPI1_CLKDIV_DIV1 |
		CGU_CON1_FPI2_CLKSEL_PLL |
		CGU_CON1_FPI2_CLKDIV_DIV1
	);

	CGU_OSC |= CGU_OSC_PLL_BYPASS_N;
	EBU_SDRMREF(0) |= EBU_SDRMREF_SELFREN;
	EBU_SDRMREF(0) &= ~EBU_SDRMREF_SELFREN;
	CGU_CON1 = (CGU_CON1 & ~con1_mask) | con1;
	CGU_CON2 = (CGU_CON2 & ~CGU_CON2_EBU_CLKSEL) | CGU_CON2_EBU_CLKSEL_PLL;
	SCU_EBUCLC2 |= EBUCLC2_EBU_PLL;
	while ((SCU_EBUCLC2 & EBUCLC2_EBU_PLL_READY) == 0);
	EBU_SDRMREF(0) |= EBU_SDRMREF_SELFREX;
	EBU_SDRMREF(0) &= ~EBU_SDRMREF_SELFREX;
	if (!chip_is_pmb8875()) {
		uint32_t con3_mask = CGU_CON3_AHB_PER_CLKSEL | CGU_CON3_AHB_PER_CLKDIV;
		CGU_CON3 = (CGU_CON3 & ~con3_mask) | CGU_CON3_AHB_PER_CLKSEL_PLL_DIV_2 | CGU_CON3_AHB_PER_CLKDIV_DIV1;
	}
	STM_CLC = (STM_FPI2_DIVIDER << MOD_CLC_RMC_SHIFT) | (STM_FPI2_DIVIDER << STM_CLC_RMC2_SHIFT);
}

/* The firmware's 208 MHz mode: only the AHB and the CPU move to PHASE2, the EBU stays on the 104 MHz PLL output. */
static __SRAM void clocks_select_phase2_ahb(void) {
	uint32_t phase2 = (
		(PHASE2_208MHZ_K1 << CGU_CON0_PHASE2_K1_SHIFT) |
		(PHASE2_208MHZ_K2 << CGU_CON0_PHASE2_K2_SHIFT)
	);
	CGU_CON0 = (CGU_CON0 & ~CGU_CON0_PHASE2_CONFIG) | phase2;
	CGU_OSC |= CGU_OSC_PHASE2_POWER_UP | CGU_OSC_PHASE2_BYPASS_N;
	CGU_CON1 = (CGU_CON1 & ~CGU_CON1_AHB_CLKSEL) | CGU_CON1_AHB_CLKSEL_PHASE2;
}

/* With ENDINIT left cleared the CPU watchdog stays in its time-out mode and resets the CPU. */
__SRAM void clocks_reset_cpu(void) {
	cpu_enable_irq(false);
	cpu_enable_fiq(false);
	cpu_wdt_clear_endinit();
	CGU_CON1 = 0;
	CGU_CON2 = 0;
	if (!chip_is_pmb8875())
		CGU_CON3 = 0;
	while (true);
}

void clocks_init(void) {
	clocks_select_osc();
	clocks_configure_pll_clk48m();
	clocks_select_pll();
	if (!chip_is_pmb8875())
		clocks_select_phase2_ahb();
}
