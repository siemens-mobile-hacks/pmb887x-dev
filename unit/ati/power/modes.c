#include <pmb887x.h>

#include "ati/clock/clock-test.h"
#include "ati/common/2d-engine.h"
#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "test.h"

#define MODE_WINDOW 24U
#define PLL2_MULTIPLIER 8U
#define COUNT_TOLERANCE 1U
#define FAST_DIVIDER 2U
#define SLOW_DIVIDER 4U
#define IGNORE_BITS (W218X_PWRMGT_CNTL_2_SCLK_SEL_IGNORE_PWM | W218X_PWRMGT_CNTL_2_PCLK_SEL_IGNORE_PWM | \
	W218X_PWRMGT_CNTL_2_VCLK_SEL_IGNORE_PWM | W218X_PWRMGT_CNTL_2_CCLK_SEL_IGNORE_PWM)
#define FILL_SURFACE 0x110000U
#define FILL_WIDTH 256U
#define FILL_HEIGHT 1024U
#define FILL_SCLK_DIVIDER 8U
#define IDLE_US 3000U

struct sclk_case {
	const char *name;
	uint32_t source;
	uint32_t control_2;
	uint32_t counts[3];
};

static uint32_t get_mode(void) {
	return ati_cfg_read(W218X_CFG_STATUS) & W218X_CFG_STATUS_SYSTEM_PWM_MODE;
}

static void request_mode(uint32_t mode, uint32_t enable) {
	ati_mm_update(W218X_PWRMGT_CNTL, W218X_PWRMGT_CNTL_PWM_MODE_REQ | W218X_PWRMGT_CNTL_PWM_ENABLE, mode | enable);
	stopwatch_usleep_wd(PLL2_SETTLE_US);
}

static void test_sclk_modes(void) {
	test_category("SCLK in the power modes");
	const uint32_t reference = MODE_WINDOW;
	const uint32_t pll2 = MODE_WINDOW * PLL2_MULTIPLIER;
	const struct sclk_case CASES[] = {
		{ "reference source", 0, 0,
			{ reference / SLOW_DIVIDER, reference / SLOW_DIVIDER, reference / SLOW_DIVIDER } },
		{ "reference source, SCLK_FREQ_CHANGE_ONLY_PLL_SRC", 0, W218X_PWRMGT_CNTL_2_SCLK_FREQ_CHANGE_ONLY_PLL_SRC,
			{ reference / FAST_DIVIDER, reference / SLOW_DIVIDER, reference } },
		{ "source 2 is the reference", 2U << W218X_SCLK_CNTL_SCLK_SRC_SEL_SHIFT, 0,
			{ reference / SLOW_DIVIDER, reference / SLOW_DIVIDER, reference / SLOW_DIVIDER } },
		{ "source 3 is the reference", 3U << W218X_SCLK_CNTL_SCLK_SRC_SEL_SHIFT, 0,
			{ reference / SLOW_DIVIDER, reference / SLOW_DIVIDER, reference / SLOW_DIVIDER } },
		{ "PLL2 source", W218X_SCLK_CNTL_SCLK_SRC_SEL_PLL2, 0,
			{ pll2 / FAST_DIVIDER, reference / SLOW_DIVIDER, pll2 } },
		{ "PLL2 source, SCLK_SEL_IGNORE_PWM", W218X_SCLK_CNTL_SCLK_SRC_SEL_PLL2,
			W218X_PWRMGT_CNTL_2_SCLK_SEL_IGNORE_PWM,
			{ pll2 / FAST_DIVIDER, pll2 / SLOW_DIVIDER, pll2 } },
	};
	static const struct {
		const char *name;
		uint32_t request;
	} MODES[] = {
		{ "Fast", W218X_PWRMGT_CNTL_PWM_MODE_REQ_FAST },
		{ "Normal", W218X_PWRMGT_CNTL_PWM_MODE_REQ_NORMAL },
		{ "Turbo", W218X_PWRMGT_CNTL_PWM_MODE_REQ_TURBO },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		for (uint32_t mode = 0; mode < ARRAY_SIZE(MODES); mode++) {
			clock_test_start_pll2();
			clock_test_set_window(MODE_WINDOW);
			ati_mm_update(W218X_PWRMGT_CNTL_2, W218X_PWRMGT_CNTL_2_SCLK_FREQ_CHANGE_ONLY_PLL_SRC |
				W218X_PWRMGT_CNTL_2_SCLK_SEL_IGNORE_PWM, CASES[i].control_2);
			ati_mm_write(W218X_SCLK_CNTL, CASES[i].source |
				((FAST_DIVIDER - 1) << W218X_SCLK_CNTL_SCLK_POST_DIV_FAST_SHIFT) |
				((SLOW_DIVIDER - 1) << W218X_SCLK_CNTL_SCLK_POST_DIV_SLOW_SHIFT));
			request_mode(MODES[mode].request, W218X_PWRMGT_CNTL_PWM_ENABLE);
			char name[96];
			snprintf(name, sizeof(name), "%s: %s", CASES[i].name, MODES[mode].name);
			clock_test_check_count(name, CASES[i].counts[mode], COUNT_TOLERANCE,
				clock_test_count(W218X_CLK_TEST_CNTL_TESTCLK_SEL_SCLK));
			test_watchdog_reset();
		}
	}
	ati_soft_reset();
}

static void test_mode_request(void) {
	test_category("PWM_MODE_REQ");
	ati_soft_reset();
	request_mode(W218X_PWRMGT_CNTL_PWM_MODE_REQ_FAST, W218X_PWRMGT_CNTL_PWM_ENABLE);
	test_eq_u32("Fast mode does not start without PLL2", W218X_CFG_STATUS_SYSTEM_PWM_MODE_NORMAL, get_mode());
	request_mode(W218X_PWRMGT_CNTL_PWM_MODE_REQ_TURBO, W218X_PWRMGT_CNTL_PWM_ENABLE);
	test_eq_u32("Turbo mode does not start without PLL2", W218X_CFG_STATUS_SYSTEM_PWM_MODE_NORMAL, get_mode());

	clock_test_start_pll2();
	request_mode(W218X_PWRMGT_CNTL_PWM_MODE_REQ_FAST, 0);
	test_eq_u32("a request without PWM_ENABLE has no effect", W218X_CFG_STATUS_SYSTEM_PWM_MODE_NORMAL, get_mode());
	request_mode(W218X_PWRMGT_CNTL_PWM_MODE_REQ_FAST, W218X_PWRMGT_CNTL_PWM_ENABLE);
	test_eq_u32("Fast mode starts with PLL2", W218X_CFG_STATUS_SYSTEM_PWM_MODE_FAST, get_mode());
	request_mode(W218X_PWRMGT_CNTL_PWM_MODE_REQ_TURBO, W218X_PWRMGT_CNTL_PWM_ENABLE);
	test_eq_u32("Turbo mode starts with PLL2", W218X_CFG_STATUS_SYSTEM_PWM_MODE_TURBO, get_mode());
	request_mode(W218X_PWRMGT_CNTL_PWM_MODE_REQ_NORMAL, W218X_PWRMGT_CNTL_PWM_ENABLE);
	test_eq_u32("Normal mode comes back", W218X_CFG_STATUS_SYSTEM_PWM_MODE_NORMAL, get_mode());

	request_mode(W218X_PWRMGT_CNTL_PWM_MODE_REQ_SUSPEND, W218X_PWRMGT_CNTL_PWM_ENABLE);
	test_eq_u32("Suspend mode does not start after Turbo and Normal", W218X_CFG_STATUS_SYSTEM_PWM_MODE_NORMAL,
		get_mode());
	request_mode(W218X_PWRMGT_CNTL_PWM_MODE_REQ_NORMAL, 0);
	request_mode(W218X_PWRMGT_CNTL_PWM_MODE_REQ_SUSPEND, W218X_PWRMGT_CNTL_PWM_ENABLE);
	test_eq_u32("it starts after PWM_ENABLE was cleared", W218X_CFG_STATUS_SYSTEM_PWM_MODE_SUSPEND, get_mode());
	ati_mm_read(W218X_CHIP_ID);
	stopwatch_usleep_wd(PLL2_SETTLE_US);
	test_eq_u32("a register read wakes the chip to Normal mode", W218X_CFG_STATUS_SYSTEM_PWM_MODE_NORMAL, get_mode());

	clock_test_start_pll2();
	request_mode(W218X_PWRMGT_CNTL_PWM_MODE_REQ_TURBO, W218X_PWRMGT_CNTL_PWM_ENABLE);
	request_mode(W218X_PWRMGT_CNTL_PWM_MODE_REQ_NORMAL, W218X_PWRMGT_CNTL_PWM_ENABLE);
	ati_mm_update(W218X_PLL_CNTL, 0, W218X_PLL_CNTL_PLL_PWDN);
	request_mode(W218X_PWRMGT_CNTL_PWM_MODE_REQ_SUSPEND, W218X_PWRMGT_CNTL_PWM_ENABLE);
	test_eq_u32("Suspend mode starts after Turbo and Normal when PLL2 is powered down",
		W218X_CFG_STATUS_SYSTEM_PWM_MODE_SUSPEND, get_mode());
	ati_soft_reset();
	test_id_u32("the chip answers after the last mode", ATI_CHIP_ID, ati_mm_read(W218X_CHIP_ID));
}

static void test_ignored_modes(void) {
	test_category("Clocks that keep PLL2 in Normal mode");
	static const struct {
		const char *name;
		uint32_t ignore_bit;
		uint32_t select;
	} CASES[] = {
		{ "SCLK", W218X_PWRMGT_CNTL_2_SCLK_SEL_IGNORE_PWM, W218X_CLK_TEST_CNTL_TESTCLK_SEL_SCLK },
		{ "PCLK", W218X_PWRMGT_CNTL_2_PCLK_SEL_IGNORE_PWM, W218X_CLK_TEST_CNTL_TESTCLK_SEL_PCLK },
		{ "VCLK", W218X_PWRMGT_CNTL_2_VCLK_SEL_IGNORE_PWM, W218X_CLK_TEST_CNTL_TESTCLK_SEL_VCLK },
		{ "CCLK", W218X_PWRMGT_CNTL_2_CCLK_SEL_IGNORE_PWM, W218X_CLK_TEST_CNTL_TESTCLK_SEL_CCLK },
	};
	const uint32_t reference = MODE_WINDOW;
	const uint32_t pll2 = MODE_WINDOW * PLL2_MULTIPLIER;
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		clock_test_start_pll2();
		clock_test_set_window(MODE_WINDOW);
		ati_mm_write(W218X_SCLK_CNTL, W218X_SCLK_CNTL_SCLK_SRC_SEL_PLL2);
		ati_mm_update(W218X_PCLK_SCLK_CNTL, W218X_PCLK_SCLK_CNTL_PCLK_SRC_SEL,
			W218X_PCLK_SCLK_CNTL_PCLK_SRC_SEL_PLL2);
		ati_mm_write(W218X_CCLK_CNTL, W218X_CCLK_CNTL_CCLK_SRC_SEL_PLL2);
		ati_mm_write(W218X_VCLK_CNTL, W218X_VCLK_CNTL_VCLK_SRC_SEL_PLL2 | W218X_VCLK_CNTL_VIPCLKO_EN);
		ati_mm_update(W218X_PWRMGT_CNTL_2, IGNORE_BITS, CASES[i].ignore_bit);
		request_mode(W218X_PWRMGT_CNTL_PWM_MODE_REQ_NORMAL, W218X_PWRMGT_CNTL_PWM_ENABLE);
		printf("# only the ignore bit of %s is set\n", CASES[i].name);
		for (uint32_t clock = 0; clock < ARRAY_SIZE(CASES); clock++)
			clock_test_check_count(CASES[clock].name, clock == i ? pll2 : reference, COUNT_TOLERANCE,
				clock_test_count(CASES[clock].select));
		request_mode(W218X_PWRMGT_CNTL_PWM_MODE_REQ_FAST, W218X_PWRMGT_CNTL_PWM_ENABLE);
		clock_test_check_count("PCLK follows PLL2 in Fast mode", pll2, COUNT_TOLERANCE,
			clock_test_count(W218X_CLK_TEST_CNTL_TESTCLK_SEL_PCLK));
		test_watchdog_reset();
	}
	ati_soft_reset();
}

static void start_long_fill(void) {
	ati_2d_patcopy_start(GMC_SOLID_FILL_16BPP, FILL_SURFACE, FILL_WIDTH, 0, FILL_WIDTH, FILL_HEIGHT);
}

static void start_automatic_mode(uint32_t mode, uint32_t control, uint32_t control_2) {
	clock_test_start_pll2();
	ati_mm_write(W218X_SCLK_CNTL, (FILL_SCLK_DIVIDER - 1) << W218X_SCLK_CNTL_SCLK_POST_DIV_SLOW_SHIFT);
	ati_mm_update(W218X_PWRMGT_CNTL_2, W218X_PWRMGT_CNTL_2_UNK12 | W218X_PWRMGT_CNTL_2_UNK15, control_2);
	ati_mm_write(W218X_PWRMGT_CNTL, W218X_PWRMGT_CNTL_PWM_ENABLE | W218X_PWRMGT_CNTL_PWM_IDLE_TIMER |
		mode | control);
	stopwatch_usleep_wd(IDLE_US);
}

static uint32_t find_fast_conditions(uint32_t shift, uint32_t control) {
	uint32_t conditions = 0;
	for (uint32_t condition = 0; condition < 16; condition++) {
		start_automatic_mode(W218X_PWRMGT_CNTL_PWM_MODE_REQ_NORMAL, control | (condition << shift), 0);
		start_long_fill();
		stopwatch_usleep_wd(IDLE_US);
		conditions |= get_mode() == W218X_CFG_STATUS_SYSTEM_PWM_MODE_FAST ? BIT(condition) : 0;
		test_watchdog_reset();
	}
	return conditions;
}

static void test_automatic_conditions(void) {
	test_category("Conditions of the automatic mode");
	const uint32_t enables = W218X_PWRMGT_CNTL_PWM_FAST_NOML_HW_EN | W218X_PWRMGT_CNTL_PWM_NOML_FAST_HW_EN;
	test_eq_u32("PWM_NOML_FAST_COND values that enter Fast mode for the 2D engine", 0x05D0,
		find_fast_conditions(W218X_PWRMGT_CNTL_PWM_NOML_FAST_COND_SHIFT, enables));
	test_eq_u32("PWM_FAST_NOML_COND values that hold it", 0x0585,
		find_fast_conditions(W218X_PWRMGT_CNTL_PWM_FAST_NOML_COND_SHIFT,
			enables | W218X_PWRMGT_CNTL_PWM_NOML_FAST_COND_ACTIVITY));

	start_automatic_mode(W218X_PWRMGT_CNTL_PWM_MODE_REQ_NORMAL,
		enables | W218X_PWRMGT_CNTL_PWM_NOML_FAST_COND_ACTIVITY, 0);
	test_eq_u32("an idle chip is in Normal mode", W218X_CFG_STATUS_SYSTEM_PWM_MODE_NORMAL, get_mode());
	start_automatic_mode(W218X_PWRMGT_CNTL_PWM_MODE_REQ_FAST, W218X_PWRMGT_CNTL_PWM_FAST_NOML_HW_EN, 0);
	test_eq_u32("PWM_FAST_NOML_HW_EN alone leaves the requested Fast mode", W218X_CFG_STATUS_SYSTEM_PWM_MODE_NORMAL,
		get_mode());
	start_automatic_mode(W218X_PWRMGT_CNTL_PWM_MODE_REQ_NORMAL,
		W218X_PWRMGT_CNTL_PWM_NOML_FAST_HW_EN | W218X_PWRMGT_CNTL_PWM_NOML_FAST_COND_ACTIVITY, 0);
	test_eq_u32("PWM_NOML_FAST_HW_EN alone never leaves Fast mode", W218X_CFG_STATUS_SYSTEM_PWM_MODE_FAST, get_mode());
}

static void test_turbo(void) {
	test_category("Automatic mode with a Turbo request");
	const uint32_t enter_fast = W218X_PWRMGT_CNTL_PWM_NOML_FAST_HW_EN | W218X_PWRMGT_CNTL_PWM_NOML_FAST_COND_ACTIVITY;
	start_automatic_mode(W218X_PWRMGT_CNTL_PWM_MODE_REQ_TURBO, 0, 0);
	test_eq_u32("Turbo stays without the automatic mode", W218X_CFG_STATUS_SYSTEM_PWM_MODE_TURBO, get_mode());
	start_automatic_mode(W218X_PWRMGT_CNTL_PWM_MODE_REQ_TURBO, enter_fast, 0);
	test_eq_u32("PWM_NOML_FAST_HW_EN replaces it with Fast", W218X_CFG_STATUS_SYSTEM_PWM_MODE_FAST, get_mode());
	start_automatic_mode(W218X_PWRMGT_CNTL_PWM_MODE_REQ_TURBO, enter_fast, W218X_PWRMGT_CNTL_2_UNK12);
	test_eq_u32("PWRMGT_CNTL_2.UNK12 keeps it", W218X_CFG_STATUS_SYSTEM_PWM_MODE_TURBO, get_mode());
	start_automatic_mode(W218X_PWRMGT_CNTL_PWM_MODE_REQ_TURBO, 0, W218X_PWRMGT_CNTL_2_UNK15);
	test_eq_u32("PWRMGT_CNTL_2.UNK15 replaces it with Fast", W218X_CFG_STATUS_SYSTEM_PWM_MODE_FAST, get_mode());
	start_automatic_mode(W218X_PWRMGT_CNTL_PWM_MODE_REQ_TURBO, W218X_PWRMGT_CNTL_PWM_FAST_NOML_HW_EN,
		W218X_PWRMGT_CNTL_2_UNK15);
	test_eq_u32("and PWM_FAST_NOML_HW_EN then goes on to Normal", W218X_CFG_STATUS_SYSTEM_PWM_MODE_NORMAL, get_mode());
	ati_soft_reset();
}

static uint32_t get_mode_after_access(uint32_t idle_timer, uint32_t step, uint32_t delay_us) {
	ati_mm_update(W218X_PWRMGT_CNTL_2, W218X_PWRMGT_CNTL_2_PWM_TIMER_EXTENDED,
		step << W218X_PWRMGT_CNTL_2_PWM_TIMER_EXTENDED_SHIFT);
	ati_mm_update(W218X_PWRMGT_CNTL, W218X_PWRMGT_CNTL_PWM_IDLE_TIMER,
		idle_timer << W218X_PWRMGT_CNTL_PWM_IDLE_TIMER_SHIFT);
	stopwatch_usleep_wd(IDLE_US);
	ati_mm_write(W218X_SCRATCH_REG0, 0);
	stopwatch_usleep(delay_us);
	return get_mode();
}

static void test_idle_timer(void) {
	test_category("PWM_IDLE_TIMER");
	static const struct {
		uint32_t idle_timer;
		uint32_t step;
	} CASES[] = { { 255, 8 }, { 255, 4 }, { 128, 8 }, { 255, 15 } };
	const uint32_t control = W218X_PWRMGT_CNTL_PWM_FAST_NOML_HW_EN | W218X_PWRMGT_CNTL_PWM_NOML_FAST_HW_EN |
		W218X_PWRMGT_CNTL_PWM_NOML_FAST_COND_ACTIVITY;
	start_automatic_mode(W218X_PWRMGT_CNTL_PWM_MODE_REQ_NORMAL, control, 0);
	ati_mm_write(W218X_SCLK_CNTL, 0);
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		uint32_t expected_us = CASES[i].idle_timer * (2 * CASES[i].step + 1) * 1000 / ATI_BOARD_REFERENCE_KHZ;
		printf("# PWM_IDLE_TIMER %lu, PWM_TIMER_EXTENDED %lu: %lu us\n", CASES[i].idle_timer, CASES[i].step,
			expected_us);
		test_eq_u32("Fast mode holds before that time", W218X_CFG_STATUS_SYSTEM_PWM_MODE_FAST,
			get_mode_after_access(CASES[i].idle_timer, CASES[i].step, expected_us * 7 / 10));
		test_eq_u32("and is over after it", W218X_CFG_STATUS_SYSTEM_PWM_MODE_NORMAL,
			get_mode_after_access(CASES[i].idle_timer, CASES[i].step, expected_us * 12 / 10));
	}
	ati_soft_reset();
}

int main(void) {
	test_start("ATI power modes");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	test_sclk_modes();
	test_mode_request();
	test_ignored_modes();
	test_automatic_conditions();
	test_turbo();
	test_idle_timer();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
