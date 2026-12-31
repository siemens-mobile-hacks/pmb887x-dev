#include <pmb887x.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "test.h"

#define RUN_US 50000U
#define PHASE_RUN_US 10000U
#define START_COUNT 0x100U
#define TOLERANCE_PERCENT 3U
#define LONG_PERIOD 0xFFFFFU
#define SHORT_PERIOD 1027U
#define PHASE_READS 1000U
#define COUNT_BEFORE_WRAP 0xFFFFFFF0U

static uint32_t count_for(uint32_t run_us, uint32_t *elapsed_us) {
	uint32_t before = ati_mm_read(W218X_TIMER_COUNT);
	stopwatch_t started = stopwatch_get();
	stopwatch_usleep_wd(run_us);
	uint32_t after = ati_mm_read(W218X_TIMER_COUNT);
	*elapsed_us = stopwatch_elapsed_us(started);
	return after - before;
}

static void start_timer(uint32_t period) {
	ati_soft_reset();
	ati_mm_write(W218X_TIMER_PERIOD, period);
	ati_mm_write(W218X_TIMER_COUNT, START_COUNT);
}

static void test_period(void) {
	test_category("Period");
	static const uint32_t PERIODS[] = { 0, 1, 9, 99, 1027 };
	for (uint32_t i = 0; i < ARRAY_SIZE(PERIODS); i++) {
		uint32_t elapsed_us;
		start_timer(PERIODS[i]);
		uint32_t count = count_for(RUN_US, &elapsed_us);
		uint32_t expected = (uint32_t) ((uint64_t) elapsed_us * ATI_BOARD_REFERENCE_KHZ / 1000 / (PERIODS[i] + 1));
		uint32_t tolerance = expected * TOLERANCE_PERCENT / 100 + 1;
		char name[80];
		snprintf(name, sizeof(name), "TIMER_PERIOD %lu counts every %lu reference clocks", PERIODS[i], PERIODS[i] + 1);
		if (!test_check(name, count + tolerance >= expected && count <= expected + tolerance))
			printf("# expected %lu, got %lu\n", expected, count);
	}
}

static void test_phase(void) {
	test_category("Phase");
	start_timer(LONG_PERIOD);
	uint32_t first = ati_mm_read(W218X_TIMER_PERIOD);
	stopwatch_t started = stopwatch_get();
	stopwatch_usleep_wd(PHASE_RUN_US);
	uint32_t second = ati_mm_read(W218X_TIMER_PERIOD);
	uint32_t elapsed_us = stopwatch_elapsed_us(started);
	uint32_t expected = (uint32_t) ((uint64_t) elapsed_us * ATI_BOARD_REFERENCE_KHZ / 1000);
	uint32_t tolerance = expected * TOLERANCE_PERCENT / 100;
	printf("# %lu clocks, expected %lu\n", second - first, expected);
	test_check("TIMER_PERIOD reads the clocks passed since the last count",
		test_u32_in_interval(second - first, expected - tolerance, expected + tolerance));

	start_timer(SHORT_PERIOD);
	uint32_t largest = 0;
	for (uint32_t i = 0; i < PHASE_READS; i++) {
		uint32_t phase = ati_mm_read(W218X_TIMER_PERIOD);
		largest = MAX(largest, phase);
	}
	printf("# largest phase %lu\n", largest);
	test_check("the clocks start again at every count", largest > SHORT_PERIOD / 2 && largest <= SHORT_PERIOD);
}

static void test_enable(void) {
	test_category("Enable");
	uint32_t elapsed_us;
	start_timer(0);
	ati_mm_write(W218X_TIMER_CNTL, 0);
	ati_mm_write(W218X_TIMER_COUNT, START_COUNT);
	test_eq_u32("a stopped timer keeps its count", 0, count_for(RUN_US, &elapsed_us));
	test_eq_u32("a stopped timer takes a written count", START_COUNT, ati_mm_read(W218X_TIMER_COUNT));
	ati_mm_write(W218X_TIMER_CNTL, W218X_TIMER_CNTL_TIMER_EN);
	test_check("TIMER_EN starts it again", count_for(RUN_US, &elapsed_us) != 0);
	ati_mm_write(W218X_TIMER_CNTL, 0);
	ati_mm_write(W218X_TIMER_COUNT, COUNT_BEFORE_WRAP);
	test_eq_u32("the counter has 32 bits", COUNT_BEFORE_WRAP, ati_mm_read(W218X_TIMER_COUNT));
	ati_mm_write(W218X_TIMER_CNTL, W218X_TIMER_CNTL_TIMER_EN);
	stopwatch_usleep_wd(RUN_US);
	uint32_t wrapped = ati_mm_read(W218X_TIMER_COUNT);
	test_check("and wraps to 0", wrapped != 0 && wrapped < COUNT_BEFORE_WRAP);
}

int main(void) {
	test_start("ATI W218x timer");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	test_eq_u32("the timer runs after reset", W218X_TIMER_CNTL_TIMER_EN, ati_mm_read(W218X_TIMER_CNTL));
	test_period();
	test_phase();
	test_enable();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
