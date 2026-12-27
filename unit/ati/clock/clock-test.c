#include <pmb887x.h>

#include "ati/clock/clock-test.h"
#include "ati/common/ati.h"
#include "test.h"

#define RATE_WINDOW_US 10000U
#define COUNT_TIME_US 20U

uint32_t clock_test_measure_timer_khz(void) {
	stopwatch_t started = stopwatch_get();
	uint32_t first = ati_mm_read(W218X_TIMER_COUNT);
	stopwatch_usleep_wd(RATE_WINDOW_US);
	uint32_t last = ati_mm_read(W218X_TIMER_COUNT);
	uint32_t us = stopwatch_elapsed_us(started);
	return (uint64_t) (last - first) * 1000 / us;
}

uint32_t clock_test_count(uint32_t select) {
	uint32_t saved = ati_mm_read(W218X_CLK_TEST_CNTL);
	uint32_t control = (saved & ~(W218X_CLK_TEST_CNTL_TESTCLK_SEL | W218X_CLK_TEST_CNTL_START_CHECK_FREQ |
		W218X_CLK_TEST_CNTL_TSTCOUNT_RST)) | select;
	ati_mm_write(W218X_CLK_TEST_CNTL, control | W218X_CLK_TEST_CNTL_TSTCOUNT_RST);
	ati_mm_write(W218X_CLK_TEST_CNTL, control);
	ati_mm_write(W218X_CLK_TEST_CNTL, control | W218X_CLK_TEST_CNTL_START_CHECK_FREQ);
	stopwatch_usleep_wd(COUNT_TIME_US);
	bool invalid = (ati_mm_read(W218X_CLK_TEST_STATUS) & W218X_CLK_TEST_STATUS_TEST_COUNT_INVALID) != 0;
	uint32_t test_cntl = ati_mm_read(W218X_CLK_TEST_CNTL);
	uint32_t count = (test_cntl & W218X_CLK_TEST_CNTL_TEST_COUNT) >> W218X_CLK_TEST_CNTL_TEST_COUNT_SHIFT;
	uint32_t restored = (control & ~W218X_CLK_TEST_CNTL_TESTCLK_SEL) | (saved & W218X_CLK_TEST_CNTL_TESTCLK_SEL);
	ati_mm_write(W218X_CLK_TEST_CNTL, restored);
	return invalid ? CLOCK_TEST_INVALID : count;
}

void clock_test_set_window(uint32_t periods) {
	ati_mm_update(W218X_PLL_REF_FB_DIV, W218X_PLL_REF_FB_DIV_PLL_LOCK_TIME,
		(periods - 1) << W218X_PLL_REF_FB_DIV_PLL_LOCK_TIME_SHIFT);
}

void clock_test_start_pll2(void) {
	ati_soft_reset();
	ati_pll2_start();
	ati_mm_update(W218X_PLL_CNTL, 0, W218X_PLL_CNTL_PLL_IOFFSET);
	stopwatch_usleep_wd(PLL2_SETTLE_US);
}

void clock_test_check_rate(const char *name, uint32_t expected_khz, uint32_t actual_khz) {
	printf("# %s: %lu kHz, expected %lu kHz\n", name, actual_khz, expected_khz);
	test_check(name, test_u32_in_interval(actual_khz, expected_khz * 97 / 100, expected_khz * 103 / 100));
}

void clock_test_check_count(const char *name, uint32_t expected, uint32_t tolerance, uint32_t actual) {
	printf("# %s: count %lu, expected %lu +- %lu\n", name, actual, expected, tolerance);
	test_check(name, test_u32_in_interval(actual, expected - tolerance, expected + tolerance));
}
