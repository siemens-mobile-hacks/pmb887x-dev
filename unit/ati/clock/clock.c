#include <pmb887x.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "test.h"

#define PLL2_COARSE_DACTAL 0xDU
#define PLL2_IOFFSET_STEPS 3U
#define PLL2_PVG_STEPS 7U
#define PLL2_TARGET_COUNT 152U
#define PLL2_FAST_FB_DIV_INT 31U
#define PLL2_FAST_LOCK_TIME 9U
#define PLL2_FAST_COUNT 160U
#define PLL2_FAST_PVG 2U
#define PLL2_FAST_IOFFSET 1U
#define CLOCK_TEST_INVALID 0x100U
#define PLL32_FB_DIV 365U

static uint32_t timer_rate_khz(void) {
	stopwatch_t started = stopwatch_get();
	uint32_t first = ati_mm_read(W218X_TIMER_COUNT);
	stopwatch_usleep_wd(10000);
	uint32_t last = ati_mm_read(W218X_TIMER_COUNT);
	uint32_t us = stopwatch_elapsed_us(started);
	return (uint64_t) (last - first) * 1000 / us;
}

static uint32_t clock_test_count(uint32_t select) {
	uint32_t saved = ati_mm_read(W218X_CLK_TEST_CNTL);
	uint32_t control = (saved & ~(W218X_CLK_TEST_CNTL_TESTCLK_SEL | W218X_CLK_TEST_CNTL_START_CHECK_FREQ |
		W218X_CLK_TEST_CNTL_TSTCOUNT_RST)) | select;
	ati_mm_write(W218X_CLK_TEST_CNTL, control | W218X_CLK_TEST_CNTL_TSTCOUNT_RST);
	ati_mm_write(W218X_CLK_TEST_CNTL, control);
	ati_mm_write(W218X_CLK_TEST_CNTL, control | W218X_CLK_TEST_CNTL_START_CHECK_FREQ);
	stopwatch_usleep_wd(20);
	bool invalid = (ati_mm_read(W218X_CLK_TEST_STATUS) & W218X_CLK_TEST_STATUS_TEST_COUNT_INVALID) != 0;
	uint32_t test_cntl = ati_mm_read(W218X_CLK_TEST_CNTL);
	uint32_t count = (test_cntl & W218X_CLK_TEST_CNTL_TEST_COUNT) >> W218X_CLK_TEST_CNTL_TEST_COUNT_SHIFT;
	uint32_t restored = (control & ~W218X_CLK_TEST_CNTL_TESTCLK_SEL) | (saved & W218X_CLK_TEST_CNTL_TESTCLK_SEL);
	ati_mm_write(W218X_CLK_TEST_CNTL, restored);
	return invalid ? CLOCK_TEST_INVALID : count;
}

static void check_rate(const char *name, uint32_t expected_khz, uint32_t actual_khz) {
	printf("# %s: %lu kHz, expected %lu kHz\n", name, actual_khz, expected_khz);
	test_check(name, test_u32_in_interval(actual_khz, expected_khz * 97 / 100, expected_khz * 103 / 100));
}

static void check_count(const char *name, uint32_t expected, uint32_t tolerance, uint32_t actual) {
	printf("# %s: count %lu, expected %lu +- %lu\n", name, actual, expected, tolerance);
	test_check(name, test_u32_in_interval(actual, expected - tolerance, expected + tolerance));
}

static uint32_t abs_diff(uint32_t a, uint32_t b) {
	return a > b ? a - b : b - a;
}

static uint32_t pll2_count_with(uint32_t pll_cntl) {
	ati_mm_write(W218X_PLL_CNTL, pll_cntl);
	stopwatch_usleep_wd(400);
	return clock_test_count(W218X_CLK_TEST_CNTL_TESTCLK_SEL_PLL2);
}

static void pll2_calibrate(void) {
	uint32_t control = (ati_mm_read(W218X_PLL_CNTL) & ~(W218X_PLL_CNTL_PLL_DACTAL | W218X_PLL_CNTL_PLL_PVG |
		W218X_PLL_CNTL_PLL_IOFFSET)) | (PLL2_COARSE_DACTAL << W218X_PLL_CNTL_PLL_DACTAL_SHIFT);
	uint32_t count = pll2_count_with(control);
	for (uint32_t step = 0; count < PLL2_TARGET_COUNT && step < PLL2_IOFFSET_STEPS + PLL2_PVG_STEPS; step++) {
		if (step < PLL2_IOFFSET_STEPS) {
			control += 1U << W218X_PLL_CNTL_PLL_IOFFSET_SHIFT;
		} else {
			control += 1U << W218X_PLL_CNTL_PLL_PVG_SHIFT;
		}
		count = pll2_count_with(control);
	}
	printf("# PLL2 coarse: PLL_CNTL %08lX, count %lu at DACTAL 0x%X\n", control, count, PLL2_COARSE_DACTAL);
	uint32_t best_count = 0;
	uint32_t best_control = control;
	printf("# PLL2 count per DACTAL:");
	for (uint32_t dactal = 0; dactal < 16; dactal++) {
		uint32_t candidate = (control & ~W218X_PLL_CNTL_PLL_DACTAL) | (dactal << W218X_PLL_CNTL_PLL_DACTAL_SHIFT);
		count = pll2_count_with(candidate);
		printf(" %lu", count);
		bool closer = best_count == 0 || abs_diff(count, PLL2_TARGET_COUNT) < abs_diff(best_count, PLL2_TARGET_COUNT);
		if (count != CLOCK_TEST_INVALID && closer) {
			best_count = count;
			best_control = candidate;
		}
	}
	printf("\n");
	ati_mm_write(W218X_PLL_CNTL, best_control);
	stopwatch_usleep_wd(400);
}

static void test_reference(void) {
	test_category("Reference clock");
	test_eq_u32("strap selects the 32 kHz PLL32 reference", 0, ati_mm_read(W218X_STRAPS) & W218X_STRAPS_XCLK_SRC);
	check_rate("timer counts the reset PLL32 output", ATI_BOARD_REFERENCE_KHZ, timer_rate_khz());
	check_count("clock test: XTAL count at reset", 141, 3, clock_test_count(W218X_CLK_TEST_CNTL_TESTCLK_SEL_REFERENCE));
	test_eq_u32("clock test: PLL2 is stopped at reset", 0, clock_test_count(W218X_CLK_TEST_CNTL_TESTCLK_SEL_PLL2));

	ati_mm_update(W218X_PLL_32_REF_FB_DIV,
		W218X_PLL_32_REF_FB_DIV_PLL_32_FB_DIV | W218X_PLL_32_REF_FB_DIV_PLL_32_RESET_TIME |
			W218X_PLL_32_REF_FB_DIV_PLL_32_REF_DIV | W218X_PLL_32_REF_FB_DIV_UNK28 | W218X_PLL_32_REF_FB_DIV_PLL_32_FB_DIV_HI,
		((PLL32_FB_DIV << W218X_PLL_32_REF_FB_DIV_PLL_32_FB_DIV_SHIFT) & W218X_PLL_32_REF_FB_DIV_PLL_32_FB_DIV) |
			((PLL32_FB_DIV >> 8) << W218X_PLL_32_REF_FB_DIV_PLL_32_FB_DIV_HI_SHIFT) |
			(1 << W218X_PLL_32_REF_FB_DIV_UNK28_SHIFT));
	ati_mm_update(W218X_PLL_32_CNTL,
		W218X_PLL_32_CNTL_PLL_32_PWDN | W218X_PLL_32_CNTL_PLL_32_PM_EN | W218X_PLL_32_CNTL_PLL_32_PCP |
			W218X_PLL_32_CNTL_PLL_32_PDC | W218X_PLL_32_CNTL_PLL_32_PVG,
		(1 << W218X_PLL_32_CNTL_PLL_32_PCP_SHIFT) | (2 << W218X_PLL_32_CNTL_PLL_32_PDC_SHIFT) |
			(4 << W218X_PLL_32_CNTL_PLL_32_PVG_SHIFT));
	stopwatch_usleep_wd(5000);
	check_rate("timer follows the firmware PLL32 setting", 11873, timer_rate_khz());
	check_count("clock test: XTAL count is relative to the reference", 141, 3, clock_test_count(W218X_CLK_TEST_CNTL_TESTCLK_SEL_REFERENCE));
}

static void test_pll2(void) {
	test_category("PLL2");
	ati_pll2_start();
	stopwatch_usleep_wd(400);
	pll2_calibrate();
	check_count("calibrated clock test: PLL2 at reference / 2 * 16", 152, 3, clock_test_count(W218X_CLK_TEST_CNTL_TESTCLK_SEL_PLL2));
	check_count("clock test: XTAL count with PLL2 running", 19, 1, clock_test_count(W218X_CLK_TEST_CNTL_TESTCLK_SEL_REFERENCE));
	test_eq_u32("STATUS reports Normal mode before SCLK moves", 1U << W218X_CFG_STATUS_SYSTEM_PWM_MODE_SHIFT,
		ati_cfg_read(W218X_CFG_STATUS) & W218X_CFG_STATUS_SYSTEM_PWM_MODE);
	ati_mm_update(W218X_SCLK_CNTL, W218X_SCLK_CNTL_SCLK_SRC_SEL, W218X_SCLK_CNTL_SCLK_SRC_SEL_PLL2);
	stopwatch_usleep_wd(1000);
	test_eq_u32("STATUS reports Fast mode with SCLK from PLL2", 0U << W218X_CFG_STATUS_SYSTEM_PWM_MODE_SHIFT,
		ati_cfg_read(W218X_CFG_STATUS) & W218X_CFG_STATUS_SYSTEM_PWM_MODE);
	check_rate("timer keeps counting the reference", 11873, timer_rate_khz());
}

static void vclk_configure(bool vipclko, uint32_t post_div, uint32_t source) {
	uint32_t output = vipclko ? W218X_VCLK_CNTL_VIPCLKO_EN : 0;
	ati_mm_write(W218X_VCLK_CNTL, output | (post_div << W218X_VCLK_CNTL_VCLK_POST_DIV_SHIFT) | source);
	stopwatch_usleep_wd(1000);
}

static void test_vclk(void) {
	test_category("VCLK");
	check_count("clock test: VCLK follows XTAL at reset", 19, 1, clock_test_count(W218X_CLK_TEST_CNTL_TESTCLK_SEL_VCLK));
	vclk_configure(true, 3, W218X_VCLK_CNTL_VCLK_SRC_SEL_PLL2);
	check_count("clock test: VCLK source is PLL2", 152, 3, clock_test_count(W218X_CLK_TEST_CNTL_TESTCLK_SEL_VCLK_SOURCE));
	check_count("clock test: VCLK = PLL2 / (divider field 3 + 1)", 38, 2, clock_test_count(W218X_CLK_TEST_CNTL_TESTCLK_SEL_VCLK));
	vclk_configure(true, 1, W218X_VCLK_CNTL_VCLK_SRC_SEL_PLL2);
	check_count("clock test: divider field 1 gives PLL2 / 2", 76, 3, clock_test_count(W218X_CLK_TEST_CNTL_TESTCLK_SEL_VCLK));
	vclk_configure(false, 1, W218X_VCLK_CNTL_VCLK_SRC_SEL_PLL2);
	check_count("clock test: VCLK counts before the VIPCLKO output gate", 76, 3, clock_test_count(W218X_CLK_TEST_CNTL_TESTCLK_SEL_VCLK));
	vclk_configure(true, 1, W218X_VCLK_CNTL_VCLK_SRC_SEL_XTAL);
	check_count("clock test: source field 0 selects XTAL, divided by the same field", 9, 1,
		clock_test_count(W218X_CLK_TEST_CNTL_TESTCLK_SEL_VCLK));
}

static void test_pll2_range(void) {
	test_category("PLL2 at 16 times the reference");
	ati_mm_update(W218X_SCLK_CNTL, W218X_SCLK_CNTL_SCLK_SRC_SEL, 0);
	ati_mm_update(W218X_PLL_CNTL, W218X_PLL_CNTL_PLL_DACTAL | W218X_PLL_CNTL_PLL_PVG | W218X_PLL_CNTL_PLL_IOFFSET, 0);
	ati_mm_update(W218X_PLL_REF_FB_DIV, W218X_PLL_REF_FB_DIV_PLL_FB_DIV_INT | W218X_PLL_REF_FB_DIV_PLL_LOCK_TIME,
		(PLL2_FAST_FB_DIV_INT << W218X_PLL_REF_FB_DIV_PLL_FB_DIV_INT_SHIFT) |
			(PLL2_FAST_LOCK_TIME << W218X_PLL_REF_FB_DIV_PLL_LOCK_TIME_SHIFT));
	stopwatch_usleep_wd(1000);
	check_count("clock test: the lock time field 9 makes the window 10 reference periods", 10, 1,
		clock_test_count(W218X_CLK_TEST_CNTL_TESTCLK_SEL_REFERENCE));
	uint32_t count = clock_test_count(W218X_CLK_TEST_CNTL_TESTCLK_SEL_PLL2);
	printf("# PLL2 count with VCO gain 0: %lu\n", count);
	test_check("VCO gain 0 cannot reach the frequency", count > 0 && count < PLL2_FAST_COUNT * 9 / 10);
	ati_mm_update(W218X_PLL_CNTL, 0, (PLL2_FAST_PVG << W218X_PLL_CNTL_PLL_PVG_SHIFT) |
		(PLL2_FAST_IOFFSET << W218X_PLL_CNTL_PLL_IOFFSET_SHIFT));
	stopwatch_usleep_wd(1000);
	check_count("clock test: a higher VCO gain lets PLL2 reach it", PLL2_FAST_COUNT, 3,
		clock_test_count(W218X_CLK_TEST_CNTL_TESTCLK_SEL_PLL2));
}

int main(void) {
	test_start("ATI clocks");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	test_reference();
	test_pll2();
	test_vclk();
	test_pll2_range();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
