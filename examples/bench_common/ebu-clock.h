#pragma once

#include <stdint.h>

/* The EBU runs at 1248 MHz / divider. The PLL output gives the 104 MHz of the firmware, phase 1 the other clocks. */
#define EBU_CLOCK_PARENT_MHZ 1248
#define EBU_CLOCK_PLL_DIVIDER 12
#define EBU_CLOCK_FASTEST_DIVIDER 10

void ebu_clock_select_pll(void);
void ebu_clock_set_divider(uint32_t divider);
