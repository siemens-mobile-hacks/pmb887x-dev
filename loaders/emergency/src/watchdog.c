#include "watchdog.h"

#include <pmb887x.h>

#define WATCHDOG_PMIC_MIN_MS	450
#define WATCHDOG_TIMER_COUNTS	1300000
#define WATCHDOG_TIMER_RELOAD	(0xFFFFFFFF - WATCHDOG_TIMER_COUNTS + 1)
#define WATCHDOG_T2_RC_RELOAD	6

static void watchdog_handle_timer(void) {
	wdt_serve();
	GPTU_SRC(GPTU0, 6) = MOD_SRC_CLRR | MOD_SRC_SRE;
}

void watchdog_start(void) {
	wdt_init();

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

void watchdog_stop(void) {
	cpu_enable_irq(false);
	GPTU_T012RUN(GPTU0) = GPTU_T012RUN_T2ACLRR;
	VIC_CON(VIC_GPTU0_SRC6_IRQ) = 0;
}

void watchdog_stop_pmic(void) {
	wdt_set_interval(WATCHDOG_PMIC_MIN_MS);
	wdt_serve();
	uint32_t min_us = WATCHDOG_PMIC_MIN_MS * 1000;
	uint32_t elapsed_us = wdt_get_elapsed_us();
	if (elapsed_us < min_us)
		stopwatch_usleep(min_us - elapsed_us);
	if (gpio_get(GPIO_PM_WADOG)) {
		gpio_toggle(GPIO_PM_WADOG);
		stopwatch_usleep(min_us);
	}
}
