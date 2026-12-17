#include <pmb887x.h>

#include "cgu/clock.h"
#include "test.h"

#define T2_RC_RELOAD_DIRECTIONAL 6
#define RELOAD_PERIOD_COUNTS 260000
#define RELOAD_VALUE (0xFFFFFFFFu - RELOAD_PERIOD_COUNTS + 1u)
#define LOW_WORD_CARRIES_PER_PERIOD 4
#define RELOAD_LATENCY_COUNTS 26000
#define RELOAD_PERIODS 5
#define EVENT_TIMEOUT_MS 100

struct reload_measurement {
	uint32_t t2_hz;
	uint32_t stm_hz;
	uint32_t reloaded;
	uint32_t periods;
	uint32_t periods_stm;
	uint32_t low_word_carries;
};

static void measure_t2_rate(struct reload_measurement *result) {
	GPTU_T012RUN(GPTU0) = 0;
	GPTU_T2CON(GPTU0) = 0;
	GPTU_T2RCCON(GPTU0) = 0;
	GPTU_T2(GPTU0) = 0;
	test_rtc_init();
	uint32_t first_stm = STM_TIM0;
	GPTU_T012RUN(GPTU0) = GPTU_T012RUN_T2ASETR;
	test_rtc_wait_second();
	GPTU_T012RUN(GPTU0) = GPTU_T012RUN_T2ACLRR;
	result->stm_hz = STM_TIM0 - first_stm;
	result->t2_hz = GPTU_T2(GPTU0);
}

static bool wait_t2b_overflow(void) {
	stopwatch_t start = stopwatch_get();

	while ((GPTU_SRC(GPTU0, 7) & MOD_SRC_SRR) == 0) {
		if (stopwatch_elapsed_ms(start) >= EVENT_TIMEOUT_MS)
			return false;
	}
	return true;
}

static void count_reload_periods(struct reload_measurement *result) {
	stopwatch_t start = stopwatch_get();
	uint32_t first_stm = STM_TIM0;

	while (result->periods < RELOAD_PERIODS && stopwatch_elapsed_ms(start) < EVENT_TIMEOUT_MS) {
		if (GPTU_SRC(GPTU0, 7) & MOD_SRC_SRR) {
			GPTU_SRC(GPTU0, 7) = MOD_SRC_CLRR;
			result->periods++;
		}
		if (GPTU_SRC(GPTU0, 6) & MOD_SRC_SRR) {
			GPTU_SRC(GPTU0, 6) = MOD_SRC_CLRR;
			result->low_word_carries++;
		}
	}
	result->periods_stm = STM_TIM0 - first_stm;
}

static void measure_reload_period(struct reload_measurement *result) {
	GPTU_T012RUN(GPTU0) = 0;
	GPTU_T2CON(GPTU0) = 0;
	GPTU_T2RCCON(GPTU0) = T2_RC_RELOAD_DIRECTIONAL << GPTU_T2RCCON_T2AMRC0_SHIFT;
	GPTU_T2RC0(GPTU0) = RELOAD_VALUE;
	GPTU_T2(GPTU0) = RELOAD_VALUE;
	GPTU_SRSEL(GPTU0) = GPTU_SRSEL_SSR6_OUV_T2A | GPTU_SRSEL_SSR7_OUV_T2B;
	GPTU_SRC(GPTU0, 6) = MOD_SRC_CLRR;
	GPTU_SRC(GPTU0, 7) = MOD_SRC_CLRR;
	GPTU_T012RUN(GPTU0) = GPTU_T012RUN_T2ASETR;

	if (wait_t2b_overflow()) {
		result->reloaded = GPTU_T2(GPTU0);
		GPTU_SRC(GPTU0, 6) = MOD_SRC_CLRR;
		GPTU_SRC(GPTU0, 7) = MOD_SRC_CLRR;
		count_reload_periods(result);
	}

	GPTU_T012RUN(GPTU0) = GPTU_T012RUN_T2ACLRR;
	GPTU_SRC(GPTU0, 6) = MOD_SRC_CLRR;
	GPTU_SRC(GPTU0, 7) = MOD_SRC_CLRR;
	GPTU_SRSEL(GPTU0) = 0;
	GPTU_T2RCCON(GPTU0) = 0;
}

static void test_reload(const char *name) {
	struct reload_measurement result = { 0 };

	test_category(name);
	GPTU_CLC(GPTU0) = 1 << MOD_CLC_RMC_SHIFT;
	measure_t2_rate(&result);
	measure_reload_period(&result);
	test_watchdog_reset();

	uint32_t period_counts = result.stm_hz ?
		(uint64_t) result.periods_stm * result.t2_hz / result.stm_hz / RELOAD_PERIODS : 0;
	printf("# T2 %lu Hz, STM %lu Hz, T2 after overflow %08lX, %lu periods of %lu counts, %lu T2A events\n",
		result.t2_hz, result.stm_hz, result.reloaded, result.periods, period_counts, result.low_word_carries);
	test_check("32-bit overflow reloads T2 from T2RC0",
		test_u32_in_interval(result.reloaded, RELOAD_VALUE, RELOAD_VALUE + RELOAD_LATENCY_COUNTS));
	test_eq_u32("every 32-bit overflow raises T2B", RELOAD_PERIODS, result.periods);
	test_check("reload period is 2^32 - T2RC0 T2 counts",
		test_u32_in_interval(period_counts, RELOAD_PERIOD_COUNTS * 98 / 100, RELOAD_PERIOD_COUNTS * 102 / 100));
	test_eq_u32("32-bit T2 raises T2A at every low-word carry",
		RELOAD_PERIODS * LOW_WORD_CARRIES_PER_PERIOD, result.low_word_carries);
}

int main(void) {
	test_start("GPTU T2 reload test");

	test_reload("T2 reload with the start-up clocks");
	cgu_firmware_pll_enable();
	cgu_fsys_select(CGU_FSYS_PLL);
	test_reload("T2 reload with AHB and fSYS on the PLL");

	return test_finish();
}
