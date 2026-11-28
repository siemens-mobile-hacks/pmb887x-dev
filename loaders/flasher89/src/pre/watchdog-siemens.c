#include "watchdog.h"

#include <pmb887x.h>

/* STM_TIM4 counts 2^16 timer ticks; 0xDA is about 550 ms at the 26 MHz the boot ROM leaves. */
#define WADOG_TOGGLE_TIM4_TICKS	0xDA

static uint32_t wadog_toggle_start;

void watchdog_init(void) {
	cpu_wdt_disable();

	uint32_t pin = GPIO_PIN(GPIO_PM_WADOG);
	// Keep the boot ROM's output level; changing it here can reset the PMIC.
	if ((pin & (GPIO_PS | GPIO_DIR)) != (GPIO_PS_MANUAL | GPIO_DIR_OUT))
		GPIO_PIN(GPIO_PM_WADOG) = GPIO_PS_MANUAL | GPIO_DIR_OUT | GPIO_DATA_HIGH;
	wadog_toggle_start = STM_TIM4;
}

void watchdog_serve(void) {
	uint32_t now = STM_TIM4;
	if (now - wadog_toggle_start < WADOG_TOGGLE_TIM4_TICKS)
		return;

	gpio_toggle(GPIO_PM_WADOG);
	wadog_toggle_start = now;
}
