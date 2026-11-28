#include "../platform.h"

#include <pmb887x.h>

#define CPU_WATCHDOG_TIMEOUT_MS	2200

void platform_watchdog_init(void) {
	cpu_wdt_enable(CPU_WATCHDOG_TIMEOUT_MS);
}

void platform_watchdog_serve(void) {
	cpu_wdt_reload();
}
