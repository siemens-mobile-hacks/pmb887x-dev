#include "../platform.h"

#include <pmb887x.h>

#define WADOG_TOGGLE_INTERVAL_MS	550

static stopwatch_t wadog_toggle_start;

void platform_watchdog_init(void) {
	cpu_wdt_disable();

	uint32_t pin = GPIO_PIN(GPIO_PM_WADOG);
	// Keep the preloader's output level; changing it here can reset the PMIC.
	if ((pin & (GPIO_PS | GPIO_DIR)) != (GPIO_PS_MANUAL | GPIO_DIR_OUT))
		GPIO_PIN(GPIO_PM_WADOG) = GPIO_PS_MANUAL | GPIO_DIR_OUT | GPIO_DATA_HIGH;
	wadog_toggle_start = stopwatch_get();
}

void platform_watchdog_serve(void) {
	if (stopwatch_elapsed_ms(wadog_toggle_start) < WADOG_TOGGLE_INTERVAL_MS)
		return;

	gpio_toggle(GPIO_PM_WADOG);
	wadog_toggle_start = stopwatch_get();
}
