#include "watchdog.h"

#include <pmb887x.h>

#include "platform.h"

#define WATCHDOG_TIMER_COUNTS			1300000
#define WATCHDOG_TIMER_RELOAD			(0xFFFFFFFF - WATCHDOG_TIMER_COUNTS + 1)
#define WATCHDOG_T2_RC_RELOAD			6
#define WATCHDOG_PROGRESS_TIMEOUT_MS	10000

static stopwatch_t watchdog_progress_start;

static void watchdog_handle_timer(void) {
	if (stopwatch_elapsed_ms(watchdog_progress_start) < WATCHDOG_PROGRESS_TIMEOUT_MS)
		platform_watchdog_serve();
	GPTU_SRC(GPTU0, 6) = MOD_SRC_CLRR | MOD_SRC_SRE;
}

void watchdog_report_progress(void) {
	bool irq_was_disabled = cpu_enable_irq(false);
	watchdog_progress_start = stopwatch_get();
	cpu_enable_irq(!irq_was_disabled);
}

void watchdog_start(void) {
	stopwatch_init();
	platform_watchdog_init();
	watchdog_progress_start = stopwatch_get();

	GPTU_CLC(GPTU0) = 1 << MOD_CLC_RMC_SHIFT;
	GPTU_T012RUN(GPTU0) = GPTU_T012RUN_T2ACLRR | GPTU_T012RUN_T2BCLRR;
	GPTU_T2CON(GPTU0) = 0;
	GPTU_T2RCCON(GPTU0) = WATCHDOG_T2_RC_RELOAD << GPTU_T2RCCON_T2AMRC0_SHIFT;
	GPTU_T2RC0(GPTU0) = WATCHDOG_TIMER_RELOAD;
	GPTU_T2(GPTU0) = WATCHDOG_TIMER_RELOAD;
	GPTU_SRSEL(GPTU0) = GPTU_SRSEL_SSR6_OUV_T2A;
	GPTU_SRC(GPTU0, 6) = MOD_SRC_CLRR | MOD_SRC_SRE;

	irq_set_handler(VIC_GPTU0_SRC6_IRQ, watchdog_handle_timer);
	VIC_CON(VIC_GPTU0_SRC6_IRQ) = 1;
	cpu_enable_irq(true);
	GPTU_T012RUN(GPTU0) = GPTU_T012RUN_T2ASETR;
}

void watchdog_halt(void) {
	cpu_enable_irq(false);
	GPTU_T012RUN(GPTU0) = GPTU_T012RUN_T2ACLRR;
	VIC_CON(VIC_GPTU0_SRC6_IRQ) = 0;
	while (true);
}
