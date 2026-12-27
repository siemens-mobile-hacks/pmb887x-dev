#include <pmb887x.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "test.h"

#define DISCHARGE_US 3000U
#define PWM_SETTLE_US 30000U
#define PWM_SAMPLES 4000U
#define PWM_SAMPLE_US 7U
#define PWM_SAMPLE_JITTER_US 11U
#define PWM_PERIOD 0x40U
#define PWM_DUTY_STEPS 16U
#define PWM_DUTY_CODES 32U
#define DUTY_TOLERANCE_PERMILLE 30U
#define FUNCTIONS 4U
#define FUNCTION_BITS 2U
#define ALL_PINS 0xFFFFU
#define GROUP_PINS 16U
#define LEVEL_OVERRIDE_PIN 6U
#define LEVEL_FUNCTION 3U
#define LEVEL_FUNCTION_PINS (BIT(2) | BIT(LEVEL_OVERRIDE_PIN))
#define PWM3_PIN 2U
#define PWM_EDGE_TIMEOUT_US 1000000U
#define PWM_CLOCKS 16U
#define PERIOD_TOLERANCE_PERCENT 2U

struct pin_group {
	const char *name;
	uint32_t data;
	uint32_t pad_control;
	uint32_t input;
	uint32_t pins;
};

struct pull_up_control {
	const struct pin_group *group;
	uint32_t control;
	uint32_t all_off;
	uint32_t first_pin_bit;
};

struct pwm_channel {
	const char *name;
	uint32_t control;
	uint32_t function;
	uint32_t period_high_shift;
	uint32_t pin_in_group_b;
};

struct pin_function {
	uint32_t driven_high;
	uint32_t follows_out;
};

static const struct pin_group GROUPS[] = {
	{ "GPIO0-15", W218X_GPIO_DATA, W218X_GPIO_CNTL1, W218X_GPIO_CNTL2, ATI_BOARD_FREE_PINS_A },
	{ "GPIO16-31", W218X_GPIO_DATA2, W218X_GPIO_CNTL3, W218X_GPIO_CNTL4, ATI_BOARD_FREE_PINS_B },
	{ "GPIO20-35", W218X_GPIO_DATA3, W218X_GPIO_CNTL5, W218X_GPIO_CNTL7, ATI_BOARD_FREE_PINS_D },
	{ "GPIOC", W218X_GPIOC_DATA, W218X_GPIOC_CNTL1, W218X_GPIOC_CNTL2, ATI_BOARD_FREE_PINS_C },
};

static const struct pwm_channel PWM_CHANNELS[] = {
	{ "PWM2 on GPIO17", W218X_PWM_CNTL2, W218X_GPIO_FUNC2_GPIO17_FUNC_PWM,
		W218X_PWM_PERIOD_HI_PWM2_PERIOD_HI_SHIFT, 1 },
	{ "PWM3 on GPIO18", W218X_PWM_CNTL3, W218X_GPIO_FUNC2_GPIO18_FUNC_PWM,
		W218X_PWM_PERIOD_HI_PWM3_PERIOD_HI_SHIFT, 2 },
	{ "PWM4 on GPIO19", W218X_PWM_CNTL4, W218X_GPIO_FUNC2_GPIO19_FUNC_PWM,
		W218X_PWM_PERIOD_HI_PWM4_PERIOD_HI_SHIFT, 3 },
};

static const struct pull_up_control PULL_UPS[] = {
	{ &GROUPS[0], W218X_MMREG_480, W218X_MMREG_480_PULL_UP_OFF, 0 },
	{ &GROUPS[1], W218X_MMREG_480, W218X_MMREG_480_PULL_UP_OFF, 16 },
	{ &GROUPS[2], W218X_MMREG_488, W218X_MMREG_488_PULL_UP_OFF, 0 },
};

static const struct pin_function GROUP_A_FUNCTIONS[FUNCTIONS] = {
	{ .driven_high = 0x00, .follows_out = 0xFF },
	{ .driven_high = 0x80, .follows_out = 0x40 },
	{ .driven_high = 0x70, .follows_out = 0x00 },
	{ .driven_high = 0x00, .follows_out = 0xB3 },
};

static uint32_t read_pins(const struct pin_group *group) {
	return ati_mm_read(group->input) & group->pins;
}

static void drive_pins(const struct pin_group *group, uint32_t enabled, uint32_t levels) {
	ati_mm_write(group->data, ((group->pins & enabled) << W218X_GPIO_DATA_GIO_OE_SHIFT) |
		((group->pins & levels) << W218X_GPIO_DATA_GIO_OUT_SHIFT));
}

static void configure_pads(const struct pin_group *group, uint32_t pull_downs) {
	ati_mm_write(group->pad_control, (group->pins << W218X_GPIO_CNTL1_GIO_SCHMEN_SHIFT) |
		((group->pins & pull_downs) << W218X_GPIO_CNTL1_GIO_PD_SHIFT));
}

static uint32_t release_high_pins(const struct pin_group *group, uint32_t pull_downs) {
	configure_pads(group, pull_downs);
	drive_pins(group, ALL_PINS, ALL_PINS);
	uint32_t driven = read_pins(group);
	test_eq_u32("the pins are driven high", group->pins, driven);
	drive_pins(group, 0, ALL_PINS);
	stopwatch_usleep_wd(DISCHARGE_US);
	return read_pins(group);
}

static void set_all_pulls(uint32_t pull_ups, uint32_t pull_downs) {
	ati_mm_write(W218X_MMREG_480, ~pull_ups & W218X_MMREG_480_PULL_UP_OFF);
	ati_mm_write(W218X_MMREG_488, ~pull_ups & W218X_MMREG_488_PULL_UP_OFF);
	for (uint32_t i = 0; i < ARRAY_SIZE(PULL_UPS); i++)
		configure_pads(PULL_UPS[i].group, pull_downs);
}

static uint32_t count_wrong_released_pins(uint32_t driven, uint32_t expected) {
	uint32_t errors = 0;
	for (uint32_t i = 0; i < ARRAY_SIZE(PULL_UPS); i++) {
		drive_pins(PULL_UPS[i].group, ALL_PINS, driven);
		drive_pins(PULL_UPS[i].group, 0, 0);
	}
	stopwatch_usleep_wd(DISCHARGE_US);
	for (uint32_t i = 0; i < ARRAY_SIZE(PULL_UPS); i++)
		errors += read_pins(PULL_UPS[i].group) != (PULL_UPS[i].group->pins & expected);
	return errors;
}

static void test_pull_up(void) {
	test_category("MMREG_480 and MMREG_488: pull-ups");
	set_all_pulls(0, 0);
	for (uint32_t i = 0; i < ARRAY_SIZE(PULL_UPS); i++) {
		const struct pull_up_control *pull_up = &PULL_UPS[i];
		const struct pin_group *group = pull_up->group;
		uint32_t errors = 0;
		for (uint32_t pin = 0; pin < GROUP_PINS; pin++) {
			uint32_t mask = BIT(pin);
			if ((group->pins & mask) == 0)
				continue;
			drive_pins(group, ALL_PINS, 0);
			ati_mm_write(pull_up->control, pull_up->all_off & ~BIT(pull_up->first_pin_bit + pin));
			drive_pins(group, 0, 0);
			stopwatch_usleep_wd(DISCHARGE_US);
			uint32_t released = read_pins(group);
			if (released == mask)
				continue;
			printf("# pin %lu: released pins read 0x%04lX\n", pin, released);
			errors++;
		}
		printf("# %s\n", group->name);
		test_eq_u32("a clear bit pulls only its released pin high", 0, errors);
		ati_mm_write(pull_up->control, pull_up->all_off);
	}
}

static void test_both_pulls(void) {
	test_category("Pull-up and pull-down together");
	set_all_pulls(UINT32_MAX, 0);
	test_eq_u32("the pull-up alone pulls low pins high", 0, count_wrong_released_pins(0, ALL_PINS));
	set_all_pulls(0, ALL_PINS);
	test_eq_u32("the pull-down alone pulls high pins low", 0, count_wrong_released_pins(ALL_PINS, 0));
	set_all_pulls(UINT32_MAX, ALL_PINS);
	test_eq_u32("both together leave a low pin low", 0, count_wrong_released_pins(0, 0));
	test_eq_u32("both together leave a high pin high", 0, count_wrong_released_pins(ALL_PINS, ALL_PINS));
	set_all_pulls(0, 0);
}

static void test_function_gpio20(void) {
	test_category("GPIO_FUNC2.GPIO20_FUNC");
	const struct pin_group *group = &GROUPS[2];
	drive_pins(group, ALL_PINS, ALL_PINS);
	test_eq_u32("function 0 follows GIO3_OUT", group->pins, read_pins(group));
	ati_mm_update(W218X_GPIO_FUNC2, 0, 1U << W218X_GPIO_FUNC2_GPIO20_FUNC_SHIFT);
	test_eq_u32("function 1 takes only GPIO20 and keeps it low", group->pins & ~1U, read_pins(group));
	ati_mm_update(W218X_GPIO_FUNC2, W218X_GPIO_FUNC2_GPIO20_FUNC, 0);
	drive_pins(group, 0, 0);
}

static void test_pull_down(void) {
	test_category("GIO_PD");
	for (uint32_t i = 0; i < ARRAY_SIZE(GROUPS); i++) {
		const struct pin_group *group = &GROUPS[i];
		printf("# %s\n", group->name);
		test_eq_u32("released pins keep their level without the pull-down", group->pins, release_high_pins(group, 0));
		test_eq_u32("the pull-down pulls released pins low", 0, release_high_pins(group, ALL_PINS));
		drive_pins(group, 0, 0);
	}
}

static uint32_t spread_function(uint32_t pins, uint32_t function) {
	uint32_t value = 0;
	for (uint32_t pin = 0; pin < GROUP_PINS; pin++)
		value |= (pins & BIT(pin)) != 0 ? function << (pin * FUNCTION_BITS) : 0;
	return value;
}

static void test_functions(void) {
	test_category("GPIO0-7 functions of idle blocks");
	const struct pin_group *group = &GROUPS[0];
	configure_pads(group, ALL_PINS);
	for (uint32_t i = 0; i < FUNCTIONS; i++) {
		const struct pin_function *function = &GROUP_A_FUNCTIONS[i];
		printf("# function %lu\n", i);
		ati_mm_write(W218X_GPIO_FUNC1, spread_function(group->pins, i));
		drive_pins(group, 0, ALL_PINS);
		test_eq_u32("GIO_OE = 0 releases the pins", 0, read_pins(group));
		drive_pins(group, ALL_PINS, 0);
		test_eq_u32("GIO_OUT = 0", function->driven_high & group->pins, read_pins(group));
		drive_pins(group, ALL_PINS, ALL_PINS);
		test_eq_u32("GIO_OUT = 1", (function->driven_high | function->follows_out) & group->pins, read_pins(group));
	}
	drive_pins(group, 0, 0);
	ati_mm_write(W218X_GPIO_FUNC1, 0);
}

static uint32_t get_overridden_level(uint32_t function, uint32_t control, uint32_t driven) {
	bool is_high = (control & W218X_MMREG_4A4_GPIO6_LEVEL) != 0;
	uint32_t pins = 0;
	if (function == LEVEL_FUNCTION) {
		pins = LEVEL_FUNCTION_PINS;
	} else if ((control & W218X_MMREG_4A4_GPIO6_OVERRIDE) != 0) {
		pins = BIT(LEVEL_OVERRIDE_PIN);
	}
	return is_high ? driven | pins : driven & ~pins;
}

static void test_level_override(void) {
	test_category("MMREG_4A4: level of GPIO2 and GPIO6");
	const struct pin_group *group = &GROUPS[0];
	static const uint32_t CONTROLS[] = {
		W218X_MMREG_4A4_GPIO6_OVERRIDE,
		W218X_MMREG_4A4_GPIO6_LEVEL,
		W218X_MMREG_4A4_GPIO6_OVERRIDE | W218X_MMREG_4A4_GPIO6_LEVEL,
	};
	for (uint32_t i = 0; i < FUNCTIONS * ARRAY_SIZE(CONTROLS); i++) {
		uint32_t function = i / ARRAY_SIZE(CONTROLS);
		uint32_t control = CONTROLS[i % ARRAY_SIZE(CONTROLS)];
		const struct pin_function *levels = &GROUP_A_FUNCTIONS[function];
		printf("# function %lu, MMREG_4A4 0x%06lX\n", function, control);
		ati_mm_write(W218X_GPIO_FUNC1, spread_function(group->pins, function));
		ati_mm_write(W218X_MMREG_4A4, control);
		drive_pins(group, 0, ALL_PINS);
		test_eq_u32("released pins stay low", 0, read_pins(group));
		drive_pins(group, ALL_PINS, 0);
		uint32_t low = get_overridden_level(function, control, levels->driven_high);
		test_eq_u32("GIO_OUT = 0", low & group->pins, read_pins(group));
		drive_pins(group, ALL_PINS, ALL_PINS);
		uint32_t high = get_overridden_level(function, control, levels->driven_high | levels->follows_out);
		test_eq_u32("GIO_OUT = 1", high & group->pins, read_pins(group));
	}
	drive_pins(group, 0, 0);
	ati_mm_write(W218X_MMREG_4A4, 0);
	ati_mm_write(W218X_GPIO_FUNC1, 0);
}

static uint32_t measure_high_permille(uint32_t period, uint32_t control) {
	ati_mm_write(W218X_PWM_CNTL3, 0);
	ati_mm_write(W218X_PWM_CNTL3, control | (period << W218X_PWM_CNTL3_PWM_REF_DIV_SHIFT));
	stopwatch_usleep_wd(PWM_SETTLE_US);
	uint32_t high = 0;
	for (uint32_t i = 0; i < PWM_SAMPLES; i++) {
		high += gpio_get(ATI_BOARD_GPIO18_CPU_PIN) ? 1 : 0;
		uint32_t jitter_us = i % PWM_SAMPLE_JITTER_US;
		stopwatch_usleep(PWM_SAMPLE_US + jitter_us);
	}
	test_watchdog_serve();
	return high * 1000 / PWM_SAMPLES;
}

static bool is_duty_right(uint32_t permille, uint32_t sixteenths) {
	uint32_t expected = MIN(sixteenths, PWM_DUTY_STEPS) * 1000 / PWM_DUTY_STEPS;
	if (expected == 0 || expected == 1000)
		return permille == expected;
	return test_u32_in_interval(permille, expected - DUTY_TOLERANCE_PERMILLE, expected + DUTY_TOLERANCE_PERMILLE);
}

static void check_duty(const char *name, uint32_t period, uint32_t control, uint32_t sixteenths) {
	uint32_t permille = measure_high_permille(period, control);
	printf("# period 0x%lX, control 0x%08lX: high %lu of 1000\n", period, control, permille);
	test_check(name, is_duty_right(permille, sixteenths));
}

static void test_pwm(void) {
	test_category("PWM duty and period limits");
	const uint32_t enable = W218X_PWM_CNTL3_EN_PWM;
	gpio_init_input(ATI_BOARD_GPIO18_CPU_PIN, GPIO_IS_NONE, GPIO_PS_MANUAL, GPIO_PDPU_NONE, GPIO_ENAQ_OFF);
	ati_mm_write(W218X_GPIO_DATA2, BIT(PWM3_PIN) << W218X_GPIO_DATA2_GIO2_OE_SHIFT);
	ati_mm_update(W218X_CLI_CNTL, 0, W218X_CLI_CNTL_EN_CLI);
	ati_mm_update(W218X_GPIO_FUNC2, W218X_GPIO_FUNC2_GPIO18_FUNC, W218X_GPIO_FUNC2_GPIO18_FUNC_PWM);
	uint32_t errors = 0;
	for (uint32_t duty = 0; duty < PWM_DUTY_CODES; duty++) {
		uint32_t permille = measure_high_permille(PWM_PERIOD, enable | (duty << W218X_PWM_CNTL3_PWM_DUTY_CNTL_SHIFT));
		if (is_duty_right(permille, duty))
			continue;
		printf("# duty %lu: high %lu of 1000\n", duty, permille);
		errors++;
	}
	test_eq_u32("duty 0 to 15 is in sixteenths, 16 to 31 keep the pin high", 0, errors);
	check_duty("duty bits 7:5 are ignored", PWM_PERIOD, enable | (0xE4U << W218X_PWM_CNTL3_PWM_DUTY_CNTL_SHIFT), 4);
	for (uint32_t period = 0; period < 4; period++)
		check_duty("a short period keeps the duty", period, enable | (4U << W218X_PWM_CNTL3_PWM_DUTY_CNTL_SHIFT), 4);
	check_duty("a disabled modulator holds the first phase: high", PWM_PERIOD,
		8U << W218X_PWM_CNTL3_PWM_DUTY_CNTL_SHIFT, PWM_DUTY_STEPS);
	check_duty("and low with duty 0", PWM_PERIOD, 0, 0);
}

static bool wait_level(uint32_t pin, bool is_high) {
	stopwatch_t started = stopwatch_get();
	while (((ati_mm_read(W218X_GPIO_CNTL4) & BIT(pin)) != 0) != is_high) {
		if (stopwatch_elapsed_us(started) > PWM_EDGE_TIMEOUT_US)
			return false;
	}
	return true;
}

static bool wait_pwm_rise(uint32_t pin) {
	return wait_level(pin, false) && wait_level(pin, true);
}

static void test_pwm_long_period(const struct pwm_channel *channel) {
	static const uint32_t PERIODS[] = { 0x4000, 0xFFFF, 0x10000, 0x18000, 0x30000 };
	const uint32_t enable = W218X_PWM_CNTL_EN_PWM | (4U << W218X_PWM_CNTL_PWM_DUTY_CNTL_SHIFT);
	printf("# %s\n", channel->name);
	ati_mm_write(W218X_GPIO_CNTL3, BIT(channel->pin_in_group_b) << W218X_GPIO_CNTL3_GIO2_SCHMEN_SHIFT);
	ati_mm_write(W218X_GPIO_DATA2, BIT(channel->pin_in_group_b) << W218X_GPIO_DATA2_GIO2_OE_SHIFT);
	ati_mm_write(W218X_GPIO_FUNC2, channel->function);
	uint32_t errors = 0;
	for (uint32_t i = 0; i < ARRAY_SIZE(PERIODS); i++) {
		ati_mm_write(channel->control, 0);
		ati_mm_write(W218X_PWM_PERIOD_HI, (PERIODS[i] >> 16) << channel->period_high_shift);
		ati_mm_write(channel->control, enable | (PERIODS[i] & W218X_PWM_CNTL_PWM_REF_DIV));
		test_watchdog_reset();
		bool is_running = wait_pwm_rise(channel->pin_in_group_b);
		stopwatch_t started = stopwatch_get();
		is_running = is_running && wait_pwm_rise(channel->pin_in_group_b);
		uint32_t period_us = stopwatch_elapsed_us(started);
		uint32_t expected_us = PERIODS[i] * PWM_CLOCKS * 100 / (ATI_BOARD_REFERENCE_KHZ / 10);
		if (is_running && test_u32_in_interval(period_us, expected_us * (100 - PERIOD_TOLERANCE_PERCENT) / 100,
				expected_us * (100 + PERIOD_TOLERANCE_PERCENT) / 100)) {
			continue;
		}
		printf("# period 0x%lX: %lu us, expected %lu us\n", PERIODS[i], period_us, expected_us);
		errors++;
	}
	test_eq_u32("the byte of the channel holds bits 23:16 of its period", 0, errors);
	ati_mm_write(channel->control, 0);
	ati_mm_write(W218X_PWM_PERIOD_HI, 0);
}

static void test_pwm_long_periods(void) {
	test_category("PWM_PERIOD_HI");
	for (uint32_t i = 0; i < ARRAY_SIZE(PWM_CHANNELS); i++)
		test_pwm_long_period(&PWM_CHANNELS[i]);
}

int main(void) {
	test_start("ATI pin functions");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	test_pull_down();
	test_pull_up();
	test_both_pulls();
	test_function_gpio20();
	test_functions();
	test_level_override();
	test_pwm();
	test_pwm_long_periods();
	test_check("no read timed out", ati_read_timeouts == 0);
	ati_soft_reset();
	return test_finish();
}
