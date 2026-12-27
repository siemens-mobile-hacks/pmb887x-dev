#include <pmb887x.h>

#include "cgu/clock.h"
#include "test.h"

#define PRESCALER_RMC 64
#define PRESCALER_CLOCKS 1024
#define PRESCALER_ACTION_US 650
#define PRESCALER_STOP_US 1000
#define PRESCALER_TOLERANCE_US 40

enum prescaler_action {
	PRESCALER_ACTION_NONE,
	PRESCALER_ACTION_WRITE_T0,
	PRESCALER_ACTION_RESTART,
	PRESCALER_ACTION_HALVE_DIVIDER,
	PRESCALER_ACTION_DISABLE_STAGGER,
	PRESCALER_ACTION_HALVE_RMC,
	PRESCALER_ACTION_STOP_MODULE,
};

struct timer_counts {
	uint32_t t0;
	uint32_t t1;
};

static const struct {
	const char *name;
	uint32_t expected_hz;
} CLOCK_CASES[] = {
	{ "CAPCOM timers run at oscillator / 8", 3250000 },
	{ "fSYS PLL does not change CAPCOM timers", 3250000 },
#ifdef PMB8876
	{ "AHB_PER PLL/2 does not change CAPCOM timers", 3250000 },
#endif
	{ "FPI2 PLL /2 selects 6.5 MHz CAPCOM timers", 6500000 },
	{ "CAPCOM RMC/2 halves the timer clock", 1625000 },
	{ "CAPCOM RMC/4 quarters the timer clock", 812500 },
	{ "CAPCOM RMC/8 divides the timer clock by eight", 406250 },
	{ "CAPCOM RMC/4 divides the selected FPI2 PLL /4 clock", 812500 },
};

static struct timer_counts measure_timers(uint32_t capcom) {
	CAPCOM_T01CON(capcom) = 0;
	CAPCOM_PISEL(capcom) = 0;
	CAPCOM_CCM0(capcom) = 0;
	CAPCOM_CCM1(capcom) = 0;
	CAPCOM_IOC(capcom) = 0;
	CAPCOM_SEM(capcom) = 0;
	CAPCOM_SEE(capcom) = 0;
	CAPCOM_DRM(capcom) = CAPCOM_DRM_DR0M_DIS | CAPCOM_DRM_DR1M_DIS |
		CAPCOM_DRM_DR2M_DIS | CAPCOM_DRM_DR3M_DIS;
	CAPCOM_T0(capcom) = 0;
	CAPCOM_T1(capcom) = 0;
	CAPCOM_T0REL(capcom) = 0;
	CAPCOM_T1REL(capcom) = 0;
	test_rtc_init();
	CAPCOM_T01CON(capcom) = CAPCOM_T01CON_T0R_ENABLED | CAPCOM_T01CON_T1R_ENABLED;
	/* Count 16-bit overflows during the RTC measurement window. */
	uint32_t previous_t0 = 0;
	uint32_t previous_t1 = 0;
	uint32_t wraps_t0 = 0;
	uint32_t wraps_t1 = 0;
	while (!test_rtc_second_elapsed()) {
		uint32_t t0 = CAPCOM_T0(capcom) & CAPCOM_T0_T0;
		uint32_t t1 = CAPCOM_T1(capcom) & CAPCOM_T1_T1;
		wraps_t0 += t0 < previous_t0;
		wraps_t1 += t1 < previous_t1;
		previous_t0 = t0;
		previous_t1 = t1;
	}
	CAPCOM_T01CON(capcom) = 0;
	uint32_t t0 = CAPCOM_T0(capcom) & CAPCOM_T0_T0;
	uint32_t t1 = CAPCOM_T1(capcom) & CAPCOM_T1_T1;
	wraps_t0 += t0 < previous_t0;
	wraps_t1 += t1 < previous_t1;
	test_watchdog_serve();

	struct timer_counts counts = {
		(wraps_t0 << 16) | t0,
		(wraps_t1 << 16) | t1,
	};
	return counts;
}

static uint32_t stm_ticks_to_us(uint32_t ticks) {
	return ticks / (cpu_get_stm_freq() / 1000000);
}

static uint32_t wait_t0_change(uint32_t capcom, uint32_t start) {
	uint32_t initial = CAPCOM_T0(capcom);
	uint32_t elapsed_us;
	do {
		elapsed_us = stm_ticks_to_us(STM_TIM0 - start);
	} while (CAPCOM_T0(capcom) == initial && elapsed_us < 20000);
	return elapsed_us;
}

static void execute_prescaler_action(uint32_t capcom, enum prescaler_action action) {
	uint32_t t0i = 7 << CAPCOM_T01CON_T0I_SHIFT;
	switch (action) {
		case PRESCALER_ACTION_NONE:
			break;
		case PRESCALER_ACTION_WRITE_T0:
			CAPCOM_T0(capcom) = 0x100;
			break;
		case PRESCALER_ACTION_RESTART:
			CAPCOM_T01CON(capcom) = t0i;
			CAPCOM_T01CON(capcom) = t0i | CAPCOM_T01CON_T0R_ENABLED;
			break;
		case PRESCALER_ACTION_HALVE_DIVIDER:
			CAPCOM_T01CON(capcom) = (6 << CAPCOM_T01CON_T0I_SHIFT) | CAPCOM_T01CON_T0R_ENABLED;
			break;
		case PRESCALER_ACTION_DISABLE_STAGGER:
			CAPCOM_IOC(capcom) = CAPCOM_IOC_STAG;
			break;
		case PRESCALER_ACTION_HALVE_RMC:
			CAPCOM_CLC(capcom) = (PRESCALER_RMC / 2) << MOD_CLC_RMC_SHIFT;
			break;
		case PRESCALER_ACTION_STOP_MODULE:
			CAPCOM_CLC(capcom) = MOD_CLC_DISR | (PRESCALER_RMC << MOD_CLC_RMC_SHIFT);
			stopwatch_usleep_wd(PRESCALER_STOP_US);
			CAPCOM_CLC(capcom) = PRESCALER_RMC << MOD_CLC_RMC_SHIFT;
			break;
	}
}

static void test_prescaler_phase(uint32_t capcom) {
	test_category(capcom == CAPCOM0 ? "CAPCOM0 prescaler phase" : "CAPCOM1 prescaler phase");
	uint32_t period_us = PRESCALER_RMC * PRESCALER_CLOCKS / (cpu_get_fpi2_freq() / 1000000);
	const struct {
		const char *name;
		enum prescaler_action action;
		uint32_t expected_us;
	} CASES[] = {
		{ "T0 counts at the end of the period", PRESCALER_ACTION_NONE, period_us },
		{ "a T0 write keeps the prescaler", PRESCALER_ACTION_WRITE_T0, period_us },
		{ "a timer restart keeps the prescaler", PRESCALER_ACTION_RESTART, period_us },
		{ "a new T0I takes another prescaler tap", PRESCALER_ACTION_HALVE_DIVIDER, period_us / 2 },
		{ "STAG takes another prescaler tap", PRESCALER_ACTION_DISABLE_STAGGER, period_us * 3 / 8 },
		{ "a new RMC keeps the elapsed part", PRESCALER_ACTION_HALVE_RMC, (period_us + PRESCALER_ACTION_US) / 2 },
		{ "a disabled module holds the prescaler", PRESCALER_ACTION_STOP_MODULE, period_us },
	};
	for (uint32_t index = 0; index < ARRAY_SIZE(CASES); index++) {
		CAPCOM_CLC(capcom) = PRESCALER_RMC << MOD_CLC_RMC_SHIFT;
		CAPCOM_IOC(capcom) = 0;
		CAPCOM_T0(capcom) = 0;
		CAPCOM_T01CON(capcom) = (7 << CAPCOM_T01CON_T0I_SHIFT) | CAPCOM_T01CON_T0R_ENABLED;
		wait_t0_change(capcom, STM_TIM0);
		uint32_t start = STM_TIM0;
		while (stm_ticks_to_us(STM_TIM0 - start) < PRESCALER_ACTION_US);
		uint32_t action_start = STM_TIM0;
		execute_prescaler_action(capcom, CASES[index].action);
		uint32_t action_us = stm_ticks_to_us(STM_TIM0 - action_start);
		uint32_t elapsed_us = wait_t0_change(capcom, start);

		uint32_t expected_us = CASES[index].expected_us;
		if (CASES[index].action == PRESCALER_ACTION_STOP_MODULE)
			expected_us += action_us;
		printf("# next T0 count after %lu us, expected %lu us\n", elapsed_us, expected_us);
		test_check(CASES[index].name, test_u32_in_interval(elapsed_us,
			expected_us - PRESCALER_TOLERANCE_US, expected_us + PRESCALER_TOLERANCE_US));
		test_watchdog_serve();
	}
	CAPCOM_T01CON(capcom) = 0;
	CAPCOM_IOC(capcom) = 0;
	CAPCOM_CLC(capcom) = 1 << MOD_CLC_RMC_SHIFT;
}

int main(void) {
	test_start("CGU CAPCOM timer clock test");

	uint32_t capcoms[] = { CAPCOM0, CAPCOM1 };
	struct timer_counts counts[2][ARRAY_SIZE(CLOCK_CASES)] = { 0 };
	uint32_t bypass_con1 = CGU_CON1 & ~CGU_CON1_FSYS_CLKSEL;
	uint32_t fpi2_con1 = bypass_con1 &
		~(CGU_CON1_FPI2_OSC_DISABLE | CGU_CON1_FPI2_CLKSEL | CGU_CON1_FPI2_CLKDIV);
#ifdef PMB8876
	uint32_t osc_con3 = CGU_CON3 & ~(CGU_CON3_AHB_PER_CLKSEL | CGU_CON3_AHB_PER_CLKDIV);
	uint32_t pll_con3 = osc_con3 | CGU_CON3_AHB_PER_CLKSEL_PLL_DIV_2;
#endif
	cgu_pll_enable();

	for (uint32_t index = 0; index < ARRAY_SIZE(capcoms); index++) {
		uint32_t mode = 0;
		CAPCOM_CLC(capcoms[index]) = (1 << MOD_CLC_RMC_SHIFT);
		CGU_CON1 = bypass_con1;
#ifdef PMB8876
		CGU_CON3 = osc_con3;
#endif
		counts[index][mode++] = measure_timers(capcoms[index]);
		CGU_CON1 = bypass_con1 | CGU_CON1_FSYS_CLKSEL_PLL;
		counts[index][mode++] = measure_timers(capcoms[index]);
#ifdef PMB8876
		CGU_CON1 = bypass_con1;
		CGU_CON3 = pll_con3;
		counts[index][mode++] = measure_timers(capcoms[index]);
		CGU_CON3 = osc_con3;
#endif
		CGU_CON1 = fpi2_con1 | CGU_CON1_FPI2_CLKSEL_PLL | CGU_CON1_FPI2_CLKDIV_DIV1;
		counts[index][mode++] = measure_timers(capcoms[index]);
		CGU_CON1 = bypass_con1;
		CAPCOM_CLC(capcoms[index]) = (2 << MOD_CLC_RMC_SHIFT);
		counts[index][mode++] = measure_timers(capcoms[index]);
		CAPCOM_CLC(capcoms[index]) = (4 << MOD_CLC_RMC_SHIFT);
		counts[index][mode++] = measure_timers(capcoms[index]);
		CAPCOM_CLC(capcoms[index]) = (8 << MOD_CLC_RMC_SHIFT);
		counts[index][mode++] = measure_timers(capcoms[index]);
		CGU_CON1 = fpi2_con1 | CGU_CON1_FPI2_CLKSEL_PLL | CGU_CON1_FPI2_CLKDIV_DIV2;
		CAPCOM_CLC(capcoms[index]) = (4 << MOD_CLC_RMC_SHIFT);
		counts[index][mode] = measure_timers(capcoms[index]);
	}

	for (uint32_t mode = 0; mode < ARRAY_SIZE(CLOCK_CASES); mode++) {
		uint32_t expected_hz = CLOCK_CASES[mode].expected_hz;
		bool matched = true;
		for (uint32_t index = 0; index < ARRAY_SIZE(capcoms); index++) {
			struct timer_counts result = counts[index][mode];
			uint32_t t0_hz = result.t0;
			uint32_t t1_hz = result.t1;
			printf("# CAPCOM%lu %s: T0=%lu Hz T1=%lu Hz\n", index,
				CLOCK_CASES[mode].name, t0_hz, t1_hz);
			matched = matched && test_u32_in_interval(t0_hz, expected_hz * 97 / 100, expected_hz * 103 / 100) &&
				test_u32_in_interval(t1_hz, expected_hz * 97 / 100, expected_hz * 103 / 100);
		}
		test_check(CLOCK_CASES[mode].name, matched);
	}

	CGU_CON1 = bypass_con1;
	for (uint32_t index = 0; index < ARRAY_SIZE(capcoms); index++)
		test_prescaler_phase(capcoms[index]);
	return test_finish();
}
