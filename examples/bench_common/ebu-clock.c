#include "ebu-clock.h"

#include <pmb887x.h>

#include "cgu/clock.h"

#define PHASE_K1_WEIGHT 6

void ebu_clock_select_pll(void) {
	CGU_CON2 = (CGU_CON2 & ~CGU_CON2_EBU_CLKSEL) | CGU_CON2_EBU_CLKSEL_PLL;
	SCU_EBUCLC2 |= 1 << SCU_EBUCLC2_FLAG1_SHIFT;
	while ((SCU_EBUCLC2 & (1 << SCU_EBUCLC2_READY_SHIFT)) == 0);
}

void ebu_clock_set_divider(uint32_t divider) {
	CGU_CON2 = (CGU_CON2 & ~CGU_CON2_EBU_CLKSEL) | CGU_CON2_EBU_CLKSEL_PLL;
	if (divider == EBU_CLOCK_PLL_DIVIDER)
		return;
	cgu_phase_set_divider(1, divider / PHASE_K1_WEIGHT, divider % PHASE_K1_WEIGHT);
	CGU_CON2 = (CGU_CON2 & ~CGU_CON2_EBU_CLKSEL) | CGU_CON2_EBU_CLKSEL_PHASE1;
}
