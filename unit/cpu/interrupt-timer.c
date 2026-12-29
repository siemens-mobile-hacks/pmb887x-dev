#include "cpu/interrupt-timer.h"

#include <pmb887x.h>

void interrupt_timer_start(uint32_t ticks) {
	CAPCOM_CLC(CAPCOM0) = 1 << MOD_CLC_RMC_SHIFT;
	CAPCOM_T01CON(CAPCOM0) = 0;
	CAPCOM_T0REL(CAPCOM0) = 0;
	CAPCOM_T0(CAPCOM0) = 0x10000 - ticks;
	CAPCOM_T0_SRC(CAPCOM0) = MOD_SRC_CLRR | MOD_SRC_SRE;
	CAPCOM_T01CON(CAPCOM0) = CAPCOM_T01CON_T0R_ENABLED;
}

void interrupt_timer_stop(void) {
	CAPCOM_T01CON(CAPCOM0) = 0;
	CAPCOM_T0_SRC(CAPCOM0) = MOD_SRC_CLRR;
}

void interrupt_timer_route(enum cpu_exit exit) {
	VIC_CON(VIC_CAPCOM0_T0_IRQ) = 1 | (exit == CPU_EXIT_FIQ ? VIC_CON_FIQ : 0);
}

void interrupt_timer_acknowledge(enum cpu_exit exit) {
	if (exit == CPU_EXIT_FIQ) {
		VIC_FIQ_ACK = 1;
	} else {
		VIC_IRQ_ACK = 1;
	}
}
