#include "watchdog.h"

#include <pmb887x.h>

/* STM_TIM4 counts 2^16 timer ticks; 0xDA is about 550 ms at the 26 MHz the boot ROM leaves. */
#define RELOAD_TIM4_TICKS		0xDA
#define CPU_WATCHDOG_TIMEOUT_MS	2200

static uint32_t reload_start;

void watchdog_init(void) {
	cpu_wdt_enable(CPU_WATCHDOG_TIMEOUT_MS);
	reload_start = STM_TIM4;
}

void watchdog_serve(void) {
	uint32_t now = STM_TIM4;
	if (now - reload_start < RELOAD_TIM4_TICKS)
		return;

	cpu_wdt_reload();
	reload_start = now;
}
