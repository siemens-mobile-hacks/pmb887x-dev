#include <pmb887x.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "test.h"

#define PULL_SETTLE_US 3000U
#define PWM_SETTLE_US 300000U
#define PWM_MEASURE_TIMEOUT_US 200000U
#define PWM_COUNTER_KHZ (ATI_BOARD_REFERENCE_KHZ / 16)
#define PWM_EDGES 4U

enum gpio_group_id {
	GPIO_GROUP_A,
	GPIO_GROUP_B,
	GPIO_GROUP_C,
	GPIO_GROUP_COUNT,
};

struct gpio_group {
	const char *name;
	uint16_t data;
	uint16_t pad_control;
	uint16_t input;
};

struct pwm_route {
	const char *name;
	uint16_t control;
	uint32_t pin;
	uint32_t function_select;
	uint32_t function_pwm;
};

struct gpio_board {
	uint16_t free_pins[GPIO_GROUP_COUNT];
	uint32_t pwm_routes;
	uint32_t pwm_waveform_route;
};

struct pwm_waveform {
	uint32_t period_us;
	uint32_t high_us;
};

static const struct gpio_group GROUPS[GPIO_GROUP_COUNT] = {
	[GPIO_GROUP_A] = { "GPIO0-15", W218X_GPIO_DATA, W218X_GPIO_CNTL1, W218X_GPIO_CNTL2 },
	[GPIO_GROUP_B] = { "GPIO16-31", W218X_GPIO_DATA2, W218X_GPIO_CNTL3, W218X_GPIO_CNTL4 },
	[GPIO_GROUP_C] = { "GPIOC", W218X_GPIOC_DATA, W218X_GPIOC_CNTL1, W218X_GPIOC_CNTL2 },
};

static const struct pwm_route PWM_ROUTES[] = {
	{ "PWM channel 2 on GPIO17", W218X_PWM_CNTL2, 1, W218X_GPIO_FUNC2_GPIO17_FUNC, W218X_GPIO_FUNC2_GPIO17_FUNC_PWM },
	{ "PWM channel 3 on GPIO18", W218X_PWM_CNTL3, 2, W218X_GPIO_FUNC2_GPIO18_FUNC, W218X_GPIO_FUNC2_GPIO18_FUNC_PWM },
	{ "PWM channel 4 on GPIO19", W218X_PWM_CNTL4, 3, W218X_GPIO_FUNC2_GPIO19_FUNC, W218X_GPIO_FUNC2_GPIO19_FUNC_PWM },
};

static const struct gpio_group HIGH_GROUP = { "GPIO20-35", W218X_GPIO_DATA3, W218X_GPIO_CNTL5, W218X_GPIO_CNTL7 };

#if defined(BOARD_SIEMENS_C81)
/* Schematic sheet 27: only these pins are unconnected; GPIO17 (LED_FL_TRIG), GPIO18 (EXT_FL_TRIG) and the
 * GPIO19 test point only drive inputs, so PWM shows on all three. */
static const struct gpio_board BOARD = {
	.free_pins = { [GPIO_GROUP_A] = 0x00F7, [GPIO_GROUP_B] = 0x0008, [GPIO_GROUP_C] = 0x0001 },
	.pwm_routes = BIT(0) | BIT(1),
	.pwm_waveform_route = 2,
};
#else
#error No ATI GPIO wiring for this board
#endif

static uint32_t pwm_control(uint32_t period, uint32_t duty) {
	return W218X_PWM_CNTL_EN_PWM | (duty << W218X_PWM_CNTL_PWM_DUTY_CNTL_SHIFT) |
		(period << W218X_PWM_CNTL_PWM_REF_DIV_SHIFT);
}

static void test_group(const struct gpio_group *group, uint32_t pins) {
	test_category(group->name);
	ati_mm_write(group->pad_control, 0);
	ati_mm_write(group->data, (pins << W218X_GPIO_DATA_GIO_OE_SHIFT) | (pins << W218X_GPIO_DATA_GIO_OUT_SHIFT));
	test_eq_u32("IN reads 0 while the receiver is disabled", 0, ati_mm_read(group->input) & W218X_GPIO_CNTL2_GIO_IN);
	ati_mm_write(group->pad_control, pins << W218X_GPIO_CNTL1_GIO_SCHMEN_SHIFT);
	test_eq_u32("the receiver enable lets IN follow high pins", pins, ati_mm_read(group->input) & W218X_GPIO_CNTL2_GIO_IN);
	ati_mm_write(group->data, pins << W218X_GPIO_DATA_GIO_OE_SHIFT);
	test_eq_u32("IN follows driven low pins", 0, ati_mm_read(group->input) & W218X_GPIO_CNTL2_GIO_IN);
	ati_mm_write(group->data, 0);
}

static void test_last_pins(void) {
	test_category("GPIO36-37");
	const uint32_t pins = ATI_BOARD_FREE_PINS_E;
	const uint32_t enabled = pins << W218X_GPIO_DATA4_GIO4_OE_SHIFT;
	const uint32_t receivers = pins << W218X_GPIO_CNTL6_GIO4_SCHMEN_SHIFT;
	ati_mm_write(W218X_GPIO_CNTL6, 0);
	ati_mm_write(W218X_GPIO_DATA4, enabled | (pins << W218X_GPIO_DATA4_GIO4_OUT_SHIFT));
	test_eq_u32("IN reads 0 while the receiver is disabled", 0, ati_mm_read(W218X_GPIO_CNTL8));
	ati_mm_write(W218X_GPIO_CNTL6, receivers);
	test_eq_u32("the receiver enable lets IN follow high pins", pins, ati_mm_read(W218X_GPIO_CNTL8));
	ati_mm_write(W218X_GPIO_DATA4, enabled | (1U << W218X_GPIO_DATA4_GIO4_OUT_SHIFT));
	test_eq_u32("each bit drives its own pin", 1, ati_mm_read(W218X_GPIO_CNTL8));
	for (uint32_t pin = 0; pin < 2; pin++) {
		ati_mm_write(W218X_GPIO_CNTL6, receivers | (BIT(pin) << W218X_GPIO_CNTL6_GIO4_PD_SHIFT));
		ati_mm_write(W218X_GPIO_DATA4, enabled | (pins << W218X_GPIO_DATA4_GIO4_OUT_SHIFT));
		ati_mm_write(W218X_GPIO_DATA4, 0);
		stopwatch_usleep_wd(PULL_SETTLE_US);
		test_eq_u32("each pull-down bit pulls its own released pin low", pins & ~BIT(pin),
			ati_mm_read(W218X_GPIO_CNTL8));
	}
}

static bool pwm_pin_is_high(const struct pwm_route *route) {
	return (ati_mm_read(W218X_GPIO_CNTL4) & (BIT(route->pin) << W218X_GPIO_CNTL4_GIO2_IN_SHIFT)) != 0;
}

static bool pwm_measure_route(
	const struct pwm_route *route,
	uint32_t period,
	uint32_t duty,
	struct pwm_waveform *waveform
) {
	ati_mm_write(route->control, pwm_control(period, duty));
	stopwatch_usleep_wd(PWM_SETTLE_US);
	uint32_t rises[PWM_EDGES];
	uint32_t falls[PWM_EDGES];
	uint32_t rise_count = 0;
	uint32_t fall_count = 0;
	bool last = pwm_pin_is_high(route);
	stopwatch_t started = stopwatch_get();
	while (rise_count < PWM_EDGES || fall_count < PWM_EDGES) {
		if (stopwatch_elapsed_us(started) > PWM_MEASURE_TIMEOUT_US)
			return false;
		bool high = pwm_pin_is_high(route);
		uint32_t us = stopwatch_elapsed_us(started);
		if (high && !last && rise_count < PWM_EDGES)
			rises[rise_count++] = us;
		if (!high && last && fall_count < PWM_EDGES && rise_count > 0)
			falls[fall_count++] = us;
		last = high;
	}
	uint32_t high_us = 0;
	for (uint32_t i = 0; i < PWM_EDGES - 1; i++)
		high_us += falls[i] - rises[i];
	waveform->period_us = (rises[PWM_EDGES - 1] - rises[0]) / (PWM_EDGES - 1);
	waveform->high_us = high_us / (PWM_EDGES - 1);
	printf("# %s, period %lu, duty %lu: %lu us period, %lu us high\n", route->name, period, duty, waveform->period_us,
		waveform->high_us);
	return true;
}

static void check_us(const char *name, uint32_t expected_us, uint32_t actual_us) {
	test_check(name, test_u32_in_interval(actual_us, expected_us * 85 / 100, expected_us * 115 / 100));
}

static uint32_t pwm_us(uint32_t period, uint32_t sixteenths) {
	return period * sixteenths / 16 * 1000 / PWM_COUNTER_KHZ;
}

static void pwm_route_select(const struct pwm_route *route) {
	uint32_t pin = BIT(route->pin);
	ati_mm_write(W218X_GPIO_CNTL3, pin << W218X_GPIO_CNTL3_GIO2_SCHMEN_SHIFT);
	ati_mm_write(W218X_GPIO_DATA2, pin << W218X_GPIO_DATA2_GIO2_OE_SHIFT);
	ati_mm_update(W218X_CLI_CNTL, 0, W218X_CLI_CNTL_EN_CLI);
	ati_mm_update(W218X_GPIO_FUNC2, route->function_select, route->function_pwm);
}

static void pwm_route_release(const struct pwm_route *route) {
	ati_mm_write(route->control, 0);
	ati_mm_update(W218X_GPIO_FUNC2, route->function_select, 0);
	ati_mm_write(W218X_GPIO_DATA2, 0);
}

static void test_pwm_route(const struct pwm_route *route) {
	test_category(route->name);
	pwm_route_select(route);
	struct pwm_waveform waveform;
	if (test_check("function select 1 routes the modulator: period 0x1000, duty 4 toggles",
			pwm_measure_route(route, 0x1000, 4, &waveform))) {
		check_us("period = 0x1000 counts of reference / 16", pwm_us(0x1000, 16), waveform.period_us);
		check_us("duty 4: high for 4/16 of the period", pwm_us(0x1000, 4), waveform.high_us);
	}
	pwm_route_release(route);
}

static void test_pwm_waveform(const struct pwm_route *route) {
	test_category(route->name);
	pwm_route_select(route);
	struct pwm_waveform waveform;
	if (test_check("function select 1 routes PWM: period 0x1000, duty 8 toggles",
			pwm_measure_route(route, 0x1000, 8, &waveform))) {
		check_us("period = 0x1000 counts of reference / 16", pwm_us(0x1000, 16), waveform.period_us);
		check_us("duty 8: high for 8/16 of the period", pwm_us(0x1000, 8), waveform.high_us);
	}
	if (test_check("period 0x2000, duty 4 toggles", pwm_measure_route(route, 0x2000, 4, &waveform))) {
		check_us("period doubles", pwm_us(0x2000, 16), waveform.period_us);
		check_us("duty 4: high for 4/16 of the period", pwm_us(0x2000, 4), waveform.high_us);
	}
	ati_mm_write(route->control, pwm_control(0x1000, 0x80));
	stopwatch_usleep_wd(PWM_SETTLE_US);
	test_check("duty 0x80: bit 23 is ignored, duty 0 keeps the pin low", !pwm_pin_is_high(route));
	ati_mm_update(W218X_GPIO_FUNC2, route->function_select, 0);
	test_check("function select 0 returns the pin to its GPIO output", !pwm_pin_is_high(route));
	pwm_route_release(route);
}

int main(void) {
	test_start("ATI GPIO");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	for (uint32_t i = 0; i < GPIO_GROUP_COUNT; i++)
		test_group(&GROUPS[i], BOARD.free_pins[i]);
	test_group(&HIGH_GROUP, ATI_BOARD_FREE_PINS_D);
	test_last_pins();
	test_pwm_waveform(&PWM_ROUTES[BOARD.pwm_waveform_route]);
	for (uint32_t i = 0; i < ARRAY_SIZE(PWM_ROUTES); i++) {
		if (BOARD.pwm_routes & BIT(i))
			test_pwm_route(&PWM_ROUTES[i]);
	}
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
