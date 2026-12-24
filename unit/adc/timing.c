#include <pmb887x.h>
#include <stdlib.h>

#include "cgu/clock.h"
#include "test.h"

#define CONVERSION_CYCLES 449
#define WAKEUP_CYCLES 373
#define SAMPLE_CYCLES_PER_DIVIDER 32
#define REPETITIVE_DIVIDER 80
#define REPETITIVE_PERIODS 12
#define POWER_DOWN_US 100
#define BAND_GAP_US 2000
#define POLL_TICKS 150
#define BUSY_STARTS 32
#define SETTLE_US 200
#define INPUT_DISTANCE 250
#define TYPICAL_K 4
#define TYPICAL_L 13

#define SINGLE_SHOT (ADC_CTRL_ADCON | ADC_CTRL_ENSTOP | ADC_CTRL_MX_M1)
#define REPETITIVE (ADC_CTRL_ADCON | ADC_CTRL_MX_M1 | ADC_CTRL_FREQ_DIV_80 | ADC_CTRL_BUFSIZE_4)

#define DIRECT_INPUT (ADC_CTRL_ADCON | ADC_CTRL_ENSTOP | ADC_CTRL_MX_M9 | ADC_CTRL_TC_I_30)
#define INVERTED_INPUT (DIRECT_INPUT | ADC_CTRL_INV)

struct clock_case {
	const char *name;
	uint32_t con1_mask;
	uint32_t con1;
	uint32_t rmc;
	uint32_t k;
	uint32_t l;
};

struct write_case {
	const char *name;
	uint32_t ctrl;
	bool stops;
};

static const struct clock_case CLOCK_CASES[] = {
	{ "K=4 L=13", 0, 0, 1, 4, 13 },
	{ "K=2 L=13", 0, 0, 1, 2, 13 },
	{ "K=1 L=50", 0, 0, 1, 1, 50 },
	{ "K=4 L=13 RMC=4", 0, 0, 4, 4, 13 },
	{ "fSYS PLL", CGU_CON1_FSYS_CLKSEL, CGU_CON1_FSYS_CLKSEL_PLL, 1, 2, 13 },
	{ "FPI2 PLL/2", CGU_CON1_FPI2_CLKSEL | CGU_CON1_FPI2_CLKDIV, CGU_CON1_FPI2_CLKSEL_PLL, 1, 2, 13 },
};

static const struct write_case WRITE_CASES[] = {
	{ "the same value", SINGLE_SHOT, false },
	{ "another START", SINGLE_SHOT | ADC_CTRL_START, false },
	{ "ENSTOP", SINGLE_SHOT & ~ADC_CTRL_ENSTOP, false },
	{ "INV", SINGLE_SHOT | ADC_CTRL_INV, true },
	{ "INV with START", SINGLE_SHOT | ADC_CTRL_INV | ADC_CTRL_START, true },
	{ "TC", SINGLE_SHOT | ADC_CTRL_TC_I_30, true },
	{ "BUFSIZE", SINGLE_SHOT | ADC_CTRL_BUFSIZE_2, true },
	{ "FREQ", SINGLE_SHOT | ADC_CTRL_FREQ_DIV_80, true },
	{ "ADCON off", SINGLE_SHOT & ~ADC_CTRL_ADCON, true },
};

static void wait_until(uint32_t start, uint32_t ticks) {
	while (STM_TIM0 - start < ticks)
		continue;
}

static void wait_ticks(uint32_t ticks) {
	wait_until(STM_TIM0, ticks);
}

static uint32_t cycles_to_ticks(const struct clock_case *clock, uint32_t cycles) {
	return (uint64_t) cycles * clock->rmc * clock->l * cpu_get_stm_freq() / clock->k / cpu_get_fpi2_freq();
}

static void select_clock(const struct clock_case *clock) {
	ADC_CTRL = 0;
	ADC_CLC = clock->rmc << MOD_CLC_RMC_SHIFT;
	ADC_CLK = (clock->k << ADC_CLK_K_SHIFT) | (clock->l << ADC_CLK_L_SHIFT);
}

static void power_up(uint32_t ctrl, uint32_t wait) {
	ADC_CTRL = 0;
	stopwatch_usleep(POWER_DOWN_US);
	(void) ADC_DATA(0);
	ADC_CTRL = ctrl;
	wait_ticks(wait);
}

static uint32_t start_conversion(uint32_t ctrl) {
	uint32_t start = STM_TIM0;
	ADC_CTRL = ctrl | ADC_CTRL_START;
	return start;
}

static uint32_t wait_ready(uint32_t start, uint32_t timeout) {
	while ((ADC_STAT & ADC_STAT_READY) == 0) {
		if (STM_TIM0 - start > timeout)
			return 0;
	}
	return STM_TIM0 - start;
}

static uint32_t convert_until_idle(uint32_t ctrl) {
	ADC_CTRL = ctrl | ADC_CTRL_START;
	while ((ADC_STAT & ADC_STAT_BUSY) != 0)
		continue;
	return ADC_DATA(0);
}

static uint32_t convert_until_ready(uint32_t ctrl) {
	ADC_CTRL = ctrl | ADC_CTRL_START;
	while ((ADC_STAT & ADC_STAT_READY) == 0)
		continue;
	return ADC_DATA(0);
}

static uint32_t count_previous_results(uint32_t (*convert)(uint32_t ctrl), uint32_t conversion) {
	uint32_t previous_results = 0;
	for (uint32_t i = 0; i < BUSY_STARTS; i++) {
		uint32_t ctrl = (i % 2) != 0 ? INVERTED_INPUT : DIRECT_INPUT;
		ADC_CTRL = ctrl;
		stopwatch_usleep(SETTLE_US);
		wait_ticks(i);
		uint32_t early = convert(ctrl);
		wait_ticks(conversion * 2);
		uint32_t settled = ADC_DATA(0);
		previous_results += abs((int32_t) early - (int32_t) settled) > INPUT_DISTANCE;
		test_watchdog_serve();
	}
	return previous_results;
}

static void test_result_polling(const struct clock_case *clock) {
	uint32_t conversion = cycles_to_ticks(clock, CONVERSION_CYCLES);
	select_clock(clock);
	power_up(DIRECT_INPUT, cycles_to_ticks(clock, WAKEUP_CYCLES) * 2);
	test_eq_u32("polling BUSY right after START gives the previous result", BUSY_STARTS,
		count_previous_results(convert_until_idle, conversion));
	test_eq_u32("polling READY gives the new result", 0, count_previous_results(convert_until_ready, conversion));
}

static void test_busy_delay(const struct clock_case *clock) {
	uint32_t conversion = cycles_to_ticks(clock, CONVERSION_CYCLES);
	uint32_t cycle = cycles_to_ticks(clock, 1);
	uint32_t shortest = UINT32_MAX;
	uint32_t longest = 0;

	select_clock(clock);
	power_up(SINGLE_SHOT, cycles_to_ticks(clock, WAKEUP_CYCLES) * 2);
	for (uint32_t i = 0; i < BUSY_STARTS; i++) {
		wait_ticks(conversion * 2 + i * cycle / BUSY_STARTS);
		uint32_t start = start_conversion(SINGLE_SHOT);
		while ((ADC_STAT & ADC_STAT_BUSY) == 0 && STM_TIM0 - start < conversion)
			continue;
		uint32_t elapsed = STM_TIM0 - start;
		shortest = MIN(shortest, elapsed);
		longest = MAX(longest, elapsed);
		test_watchdog_serve();
	}
	printf("# BUSY after %lu to %lu STM ticks, one ADC cycle is %lu\n", shortest, longest, cycle);
	test_check("BUSY comes one to two ADC cycles after START",
		shortest >= cycle && longest <= cycle * 2 + POLL_TICKS);
}

static void test_clock_case(const struct clock_case *clock) {
	uint32_t initial_con1 = CGU_CON1;
	CGU_CON1 = (initial_con1 & ~clock->con1_mask) | clock->con1;
	uint32_t conversion = cycles_to_ticks(clock, CONVERSION_CYCLES);
	uint32_t wakeup = cycles_to_ticks(clock, WAKEUP_CYCLES);
	test_category(clock->name);
	select_clock(clock);

	ADC_CTRL = SINGLE_SHOT & ~ADC_CTRL_ADCON;
	wait_ticks(conversion);
	uint32_t power_down_status = ADC_STAT;
	power_up(SINGLE_SHOT, wakeup * 2);
	uint32_t idle_status = ADC_STAT;
	uint32_t start = start_conversion(SINGLE_SHOT);
	wait_ticks(conversion / 2);
	uint32_t status = ADC_STAT;
	uint32_t elapsed = wait_ready(start, conversion * 4);
	uint32_t final_status = ADC_STAT;
	printf("# conversion takes %lu STM ticks, expected %lu\n", elapsed, conversion);
	test_eq_u32("BUSY while the ADC is powered down", ADC_STAT_BUSY, power_down_status & ADC_STAT_BUSY);
	test_eq_u32("ADC is idle before START", 0, idle_status);
	test_eq_u32("ADC is busy during the conversion", ADC_STAT_BUSY, status);
	test_check("conversion time follows the ADC clock",
		test_u32_in_interval(elapsed, conversion * 98 / 100, conversion * 102 / 100 + POLL_TICKS));
	test_eq_u32("conversion ends with READY", ADC_STAT_READY, final_status);

	power_up(SINGLE_SHOT, wakeup * 3 / 4);
	start = start_conversion(SINGLE_SHOT);
	test_eq_u32("START before the end of the wake-up is lost", 0, wait_ready(start, conversion * 4));
	power_up(SINGLE_SHOT, wakeup * 5 / 4);
	start = start_conversion(SINGLE_SHOT);
	test_check("START after the wake-up works", wait_ready(start, conversion * 4) != 0);
	CGU_CON1 = initial_con1;
	test_watchdog_serve();
}

static void test_write_case(const struct clock_case *clock, const struct write_case *write) {
	uint32_t conversion = cycles_to_ticks(clock, CONVERSION_CYCLES);
	power_up(SINGLE_SHOT, cycles_to_ticks(clock, WAKEUP_CYCLES) * 2);
	uint32_t start = start_conversion(SINGLE_SHOT);
	wait_ticks(conversion / 2);
	ADC_CTRL = write->ctrl;
	uint32_t elapsed = wait_ready(start, conversion * 4);

	printf("# write of %s: ready after %lu STM ticks\n", write->name, elapsed);
	if (write->stops) {
		test_eq_u32("write stops the conversion", 0, elapsed);
	} else {
		test_check("write does not disturb the conversion",
			test_u32_in_interval(elapsed, conversion * 98 / 100, conversion * 102 / 100 + POLL_TICKS));
	}
	test_watchdog_serve();
}

static void test_repetitive_mode(const struct clock_case *clock) {
	uint32_t conversion = cycles_to_ticks(clock, CONVERSION_CYCLES);
	uint32_t period = cycles_to_ticks(clock, SAMPLE_CYCLES_PER_DIVIDER * REPETITIVE_DIVIDER);
	bool sample_times_match = true;
	bool idle_between_samples = true;
	uint32_t ready_after = 0;

	test_category("Repetitive mode");
	power_up(REPETITIVE, cycles_to_ticks(clock, WAKEUP_CYCLES) * 2);
	uint32_t start = start_conversion(REPETITIVE);
	for (uint32_t sample = 0; sample < REPETITIVE_PERIODS; sample++) {
		uint32_t sample_start = sample * period;
		wait_until(start, sample_start + conversion / 2);
		bool is_busy = (ADC_STAT & ADC_STAT_BUSY) != 0;
		wait_until(start, sample_start + (conversion + period) / 2);
		uint32_t status = ADC_STAT;
		sample_times_match = sample_times_match && is_busy && (status & ADC_STAT_WPTR) == sample % 4;
		idle_between_samples = idle_between_samples && (status & ADC_STAT_BUSY) == 0;
		if (ready_after == 0 && (status & ADC_STAT_READY) != 0)
			ready_after = sample + 1;
		test_watchdog_serve();
	}
	test_check("samples follow the sampling rate and wrap in the buffer", sample_times_match);
	test_check("ADC is idle between the samples", idle_between_samples);
	test_eq_u32("READY comes when the buffer is full", 4, ready_after);

	ADC_CTRL = SINGLE_SHOT;
	wait_ticks(conversion);
	uint32_t stopped_status = ADC_STAT;
	wait_ticks(period * 2);
	test_eq_u32("single-shot mode stops the sampling", stopped_status, ADC_STAT);

	power_up(REPETITIVE | ADC_CTRL_ENSTOP, cycles_to_ticks(clock, WAKEUP_CYCLES) * 2);
	start = start_conversion(REPETITIVE | ADC_CTRL_ENSTOP);
	uint32_t elapsed = wait_ready(start, period * 8);
	uint32_t expected = period * 3 + conversion;
	printf("# four samples take %lu STM ticks, expected %lu\n", elapsed, expected);
	test_check("ENSTOP fills the buffer once",
		test_u32_in_interval(elapsed, expected * 98 / 100, expected * 102 / 100 + POLL_TICKS));
	wait_ticks(period * 2);
	test_eq_u32("ENSTOP stops after the last sample", ADC_STAT_READY | 3, ADC_STAT);
}

int main(void) {
	static const struct clock_case TYPICAL_CLOCK = { "typical clock", 0, 0, 1, TYPICAL_K, TYPICAL_L };
	static const struct clock_case SLOW_CLOCK = { "slow clock", 0, 0, 8, 1, 50 };

	test_start("ADC timing");
	cpu_enable_irq(false);
	cgu_pll_enable();
	ADC_CLC = 1 << MOD_CLC_RMC_SHIFT;
	ADC_ANA_CTRL = ADC_ANA_CTRL_BG_PWUP;
	stopwatch_usleep(BAND_GAP_US);
	for (uint32_t i = 0; i < ARRAY_SIZE(CLOCK_CASES); i++)
		test_clock_case(&CLOCK_CASES[i]);

	test_category("BUSY after START");
	test_busy_delay(&SLOW_CLOCK);
	test_result_polling(&SLOW_CLOCK);

	test_category("CTRL writes during a conversion");
	select_clock(&TYPICAL_CLOCK);
	for (uint32_t i = 0; i < ARRAY_SIZE(WRITE_CASES); i++)
		test_write_case(&TYPICAL_CLOCK, &WRITE_CASES[i]);
	test_repetitive_mode(&TYPICAL_CLOCK);

	test_category("Stopped clock");
	ADC_CLK = TYPICAL_L << ADC_CLK_L_SHIFT;
	power_up(SINGLE_SHOT, cpu_get_stm_freq() / 1000);
	uint32_t start = start_conversion(SINGLE_SHOT);
	test_eq_u32("K=0 stops the ADC", 0, wait_ready(start, cpu_get_stm_freq() / 1000));
	ADC_CTRL = 0;
	return test_finish();
}
