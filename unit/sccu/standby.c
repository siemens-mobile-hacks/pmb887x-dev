#include <pmb887x.h>

#include "sccu/sccu-hw.h"
#include "test.h"

#define SPIN_ITERATIONS 64
#define MAX_POLL_TICKS 12
#define SLEEP_REPEATS 10
#define RTC_TOLERANCE_TICKS 3
#define CLOCK_SWITCH_TICKS 1000
#define CAPCOM_DIVIDER 8
#define CGU_STAT_STANDBY_CLOCK BIT(0)

struct counters {
	uint32_t rtc;
	uint32_t stm;
	uint32_t gptu;
	uint32_t capcom;
	uint32_t tpu;
};

struct wait_case {
	const char *name;
	uint32_t wait;
	uint32_t prewakeup;
};

struct stop_case {
	const char *name;
	uint32_t prewakeup;
	bool stop_before_sleep;
};

static const struct wait_case WAIT_CASES[] = {
	{ "Longest VCXO wait", 63, 3 },
	{ "No VCXO wait", 0, 3 },
	{ "Short VCXO wait, one prewakeup frame", 16, 0 },
	{ "Longest VCXO wait, one prewakeup frame", 63, 0 },
};

static const struct stop_case STOP_CASES[] = {
	{ "SLPSTP pending before the standby", 1, true },
	{ "SLPSTP pending before the standby, early wakeup", 3, true },
	{ "SLPSTP in standby", 1, false },
	{ "SLPSTP in standby, early wakeup", 3, false },
};

static uint32_t elapsed_rtc_ticks(uint32_t start) {
	return (sccu_hw_rtc_ticks() - start) & 0xFFFF;
}

static struct counters read_counters(void) {
	struct counters counters = {
		.rtc = sccu_hw_rtc_ticks(),
		.stm = STM_TIM0,
		.gptu = GPTU_T2(GPTU0),
		.capcom = CAPCOM_T0(CAPCOM0) & CAPCOM_T0_T0,
		.tpu = TPU_COUNTER & TPU_COUNTER_VALUE,
	};
	return counters;
}

static void start_counters(void) {
	GPTU_CLC(GPTU0) = 1 << MOD_CLC_RMC_SHIFT;
	GPTU_T2CON(GPTU0) = 0;
	GPTU_T2RCCON(GPTU0) = 0;
	GPTU_T2(GPTU0) = 0;
	GPTU_T012RUN(GPTU0) = GPTU_T012RUN_T2ASETR;
	CAPCOM_CLC(CAPCOM0) = 1 << MOD_CLC_RMC_SHIFT;
	CAPCOM_T0REL(CAPCOM0) = 0;
	CAPCOM_T01CON(CAPCOM0) = CAPCOM_T01CON_T0R_ENABLED;
}

static void set_wait(uint32_t wait, uint32_t prewakeup) {
	SCCU_WAIT = (prewakeup << SCCU_WAIT_PREWUP_SHIFT) | (wait << SCCU_WAIT_WAIT_SHIFT);
}

static uint32_t measure_spin(void) {
	uint32_t start = sccu_hw_rtc_ticks();
	test_spin(SPIN_ITERATIONS);
	return elapsed_rtc_ticks(start);
}

static bool runs_on_standby_clock(uint32_t count, uint32_t divider, uint32_t rtc_ticks) {
	uint32_t expected = rtc_ticks * SCCU_HW_RTC_TICK_CLOCKS / divider;
	return test_u32_in_interval(count, expected * 95 / 100, expected * 105 / 100);
}

static void test_clocks(void) {
	test_category("Clocks in standby");
	start_counters();
	set_wait(63, 3);
	uint32_t normal_stat = CGU_STAT;
	uint32_t normal_spin = measure_spin();
	struct counters before = read_counters();
	sccu_hw_enter_standby(64);
	bool standby = sccu_hw_wait_state(SCCU_SCCUMSTA_TCXO_OFF);
	uint32_t standby_stat = CGU_STAT;
	uint32_t standby_spin = measure_spin();
	struct counters first = read_counters();
	while (elapsed_rtc_ticks(first.rtc) < 600)
		;
	struct counters last = read_counters();
	uint32_t state = SCCU_SCCUMSTA;
	sccu_hw_wait_state(SCCU_SCCUMSTA_UC_ON);
	uint32_t final_stat = CGU_STAT;
	sccu_hw_wait_timer_end();
	struct counters after = read_counters();

	uint32_t rtc = last.rtc - first.rtc;
	uint32_t stm = last.stm - first.stm;
	uint32_t gptu = last.gptu - first.gptu;
	uint32_t capcom = (last.capcom - first.capcom) & CAPCOM_T0_T0;
	printf("# %lu RTC ticks in standby: STM %lu, GPTU %lu, CAPCOM %lu\n", rtc, stm, gptu, capcom);
	printf("# spin: normal %lu, standby %lu RTC ticks\n", normal_spin, standby_spin);
	printf("# CGU_STAT: normal %lX, standby %lX, final %lX\n", normal_stat, standby_stat, final_stat);
	test_check("state machine reaches TCXO_OFF", standby);
	test_eq_u32("the window lies in TCXO_OFF", SCCU_SCCUMSTA_TCXO_OFF, state);
	test_check("STM counts the standby clock", runs_on_standby_clock(stm, 1, rtc));
	test_check("GPTU counts the standby clock", runs_on_standby_clock(gptu, 1, rtc));
	test_check("CAPCOM counts the standby clock / 8", runs_on_standby_clock(capcom, CAPCOM_DIVIDER, rtc));
	uint32_t total_stm = after.stm - before.stm;
	uint32_t total_gptu = after.gptu - before.gptu;
	uint32_t total_capcom = (after.capcom - before.capcom) & CAPCOM_T0_T0;
	uint32_t expected_capcom = (total_stm / CAPCOM_DIVIDER) & CAPCOM_T0_T0;
	printf("# whole sleep: STM %lu, GPTU %lu, CAPCOM %lu\n", total_stm, total_gptu, total_capcom);
	test_check(
		"GPTU and STM agree after the wakeup",
		test_u32_in_interval(total_gptu, total_stm - CLOCK_SWITCH_TICKS, total_stm + CLOCK_SWITCH_TICKS)
	);
	test_check(
		"CAPCOM and STM agree after the wakeup",
		test_u32_in_interval(total_capcom, expected_capcom - CLOCK_SWITCH_TICKS, expected_capcom + CLOCK_SWITCH_TICKS)
	);
	test_eq_u32("TPU counter stands still", first.tpu, last.tpu);
	test_check("CPU runs on the standby clock", standby_spin >= SPIN_ITERATIONS * 2 / SCCU_HW_RTC_TICK_CLOCKS);
	test_check("CPU is fast before the standby", normal_spin <= 1);
	test_check("CGU_STAT reports the standby clock", (standby_stat & CGU_STAT_STANDBY_CLOCK) != 0);
	test_check("PLL loses its lock", (standby_stat & CGU_STAT_LOCK) == 0);
	test_eq_u32("CGU_STAT returns to its normal value", normal_stat, final_stat);
	GPTU_T012RUN(GPTU0) = 0;
	CAPCOM_T01CON(CAPCOM0) = 0;
	test_watchdog_reset();
}

static void test_wakeup_time(const struct wait_case *test_case) {
	const uint32_t frames = 12;
	uint32_t wakeup_clocks = (frames - 1 - test_case->prewakeup) * SCCU_HW_NQTZ + 4 * test_case->wait + 1;

	test_category(test_case->name);
	set_wait(test_case->wait, test_case->prewakeup);
	sccu_hw_drain_console();
	uint32_t start = sccu_hw_rtc_ticks();
	sccu_hw_start_timer(frames);
	SCCU_SCCTRL = SCCU_SCCTRL_UCSLP;
	while ((SCCU_SCCUMSTA & SCCU_SCCUMSTA_TCXO_OFF) == 0)
		;
	uint32_t seen_states = 0;
	uint32_t state;
	do {
		state = SCCU_SCCUMSTA;
		seen_states |= state;
	} while ((state & SCCU_SCCUMSTA_UC_ON) == 0);
	uint32_t wakeup_ticks = elapsed_rtc_ticks(start);
	uint32_t clksta = SCCU_SCCUCLKSTA;
	uint32_t tdmout = SCCU_TDMOUT & SCCU_TDMOUT_TDMAOUT;
	sccu_hw_wait_timer_end();

	uint32_t expected_ticks = wakeup_clocks / SCCU_HW_RTC_TICK_CLOCKS;
	printf("# UC_ON after %lu RTC ticks, expected %lu\n", wakeup_ticks, expected_ticks);
	test_check(
		"UC_ON follows PREWUP and WAIT",
		test_u32_in_interval(wakeup_ticks, expected_ticks, expected_ticks + MAX_POLL_TICKS)
	);
	test_check("CPU clock returns with UC_ON", (clksta & SCCU_SCCUCLKSTA_CPUCLK) != 0);
	if ((test_case->prewakeup + 1) * SCCU_HW_NQTZ > 4 * test_case->wait + 1)
		test_check("CPU wakes before the sleep ends", tdmout < frames - 1 || (clksta & SCCU_SCCUCLKSTA_GSMCLK) == 0);
	if (test_case->wait)
		test_check("TCXO_ON lasts for the VCXO wait", (seen_states & SCCU_SCCUMSTA_TCXO_ON) != 0);
	test_watchdog_reset();
}

static void test_command_in_standby(const char *name, uint32_t command, uint32_t wait) {
	const uint32_t frames = 30;

	test_category(name);
	set_wait(wait, 1);
	sccu_hw_enter_standby(frames);
	sccu_hw_wait_state(SCCU_SCCUMSTA_TCXO_OFF);
	uint32_t start = sccu_hw_rtc_ticks();
	SCCU_SCCTRL = command;
	while ((SCCU_SCCUMSTA & SCCU_SCCUMSTA_UC_ON) == 0)
		;
	uint32_t ticks = elapsed_rtc_ticks(start);
	uint32_t slpctrl = SCCU_SLPCTRL;
	uint32_t clksta = SCCU_SCCUCLKSTA;
	uint32_t tdmout = SCCU_TDMOUT & SCCU_TDMOUT_TDMAOUT;
	uint32_t hwwup = SCCU_HWWUP_SRC & MOD_SRC_SRR;
	sccu_hw_wait_timer_end();

	uint32_t wait_ticks = command == SCCU_SCCTRL_UCWUP ? (4 * wait + 1) / SCCU_HW_RTC_TICK_CLOCKS : 0;
	printf("# UC_ON after %lu RTC ticks, expected %lu\n", ticks, wait_ticks);
	test_check("command returns the CPU clock", test_u32_in_interval(ticks, wait_ticks, wait_ticks + MAX_POLL_TICKS));
	test_check("sleep timer keeps running", (slpctrl & SCCU_SLPCTRL_SLPEN) != 0 && tdmout < frames / 2);
	test_eq_u32("GSM clock stays off", SCCU_SCCUCLKSTA_CPUCLK, clksta);
	test_eq_u32("no hardware wakeup request", 0, hwwup);
	test_eq_u32("sleep timer runs to its end", frames - 1, SCCU_TDMOUT & SCCU_TDMOUT_TDMAOUT);
	test_watchdog_reset();
}

static void test_standby_without_timer(const char *name, uint32_t command) {
	test_category(name);
	SCCU_SCCTRL = SCCU_SCCTRL_UCSLP;
	stopwatch_usleep_wd(50000);
	test_eq_u32("state machine stays in UC_OFF", SCCU_SCCUMSTA_UC_OFF, SCCU_SCCUMSTA);
	test_eq_u32("clocks stay on", SCCU_SCCUCLKSTA_CPUCLK | SCCU_SCCUCLKSTA_GSMCLK, SCCU_SCCUCLKSTA);
	SCCU_SCCTRL = command;
	stopwatch_usleep_wd(1000);
	test_eq_u32("command returns to UC_ON", SCCU_SCCUMSTA_UC_ON, SCCU_SCCUMSTA);
}

static void test_standby_in_prewakeup(void) {
	test_category("UCSLP during the prewakeup phase");
	set_wait(63, 3);
	sccu_hw_drain_console();
	sccu_hw_start_timer(4);
	SCCU_SCCTRL = SCCU_SCCTRL_UCSLP;
	uint32_t seen_states = 0;
	while ((SCCU_SLPCTRL & SCCU_SLPCTRL_SLPEN) != 0)
		seen_states |= SCCU_SCCUMSTA;
	test_eq_u32("state machine stays in UC_ON", SCCU_SCCUMSTA_UC_ON, seen_states);
	test_eq_u32("UCSLP is cleared", 0, SCCU_SCCTRL);
}

static void test_stop_in_standby(const struct stop_case *test_case) {
	const uint32_t frames = 20;
	const uint32_t stop = SCCU_SLPCTRL_HWACTDI | SCCU_SLPCTRL_SLPSTP;

	test_category(test_case->name);
	set_wait(63, test_case->prewakeup);
	if (test_case->stop_before_sleep)
		SCCU_SLPCTRL = stop;
	sccu_hw_enter_standby(frames);
	bool standby = sccu_hw_wait_state(SCCU_SCCUMSTA_TCXO_OFF);
	if (!test_case->stop_before_sleep)
		SCCU_SLPCTRL = stop;
	uint32_t standby_frame;
	do {
		standby_frame = SCCU_TDMOUT & SCCU_TDMOUT_TDMAOUT;
	} while ((SCCU_SCCUMSTA & SCCU_SCCUMSTA_TCXO_OFF) != 0);
	uint32_t wakeup_request = SCCU_WAKE_SRC & MOD_SRC_SRR;
	while ((SCCU_SCCUMSTA & SCCU_SCCUMSTA_UC_ON) == 0)
		;
	uint32_t slpctrl = SCCU_SLPCTRL;
	uint32_t awake_frame = SCCU_TDMOUT & SCCU_TDMOUT_TDMAOUT;
	sccu_hw_wait_timer_end();

	uint32_t prewakeup_frame = frames - 1 - test_case->prewakeup;
	printf("# standby ends in frame %lu, CPU returns in frame %lu\n", standby_frame, awake_frame);
	test_check("system enters standby", standby);
	test_check(
		"standby lasts until the prewakeup",
		test_u32_in_interval(standby_frame, prewakeup_frame - 1, prewakeup_frame)
	);
	test_eq_u32("sleep timer requests the wakeup", MOD_SRC_SRR, wakeup_request);
	test_eq_u32("SLPSTP waits for the CPU clock", stop | SCCU_SLPCTRL_SLPEN, slpctrl);
	test_eq_u32("SLPSTP ends the sleep in the frame of the CPU return", awake_frame, SCCU_TDMOUT & SCCU_TDMOUT_TDMAOUT);
	test_eq_u32("the sleep clears SLPSTP", SCCU_SLPCTRL_HWACTDI, SCCU_SLPCTRL);
	test_watchdog_reset();
}

static void test_consecutive_sleeps(void) {
	const uint32_t frames = 20;

	test_category("Consecutive sleeps as the phone firmware runs them");
	set_wait(63, 1);
	VIC_CON(VIC_SCCU_WAKE_IRQ) = 1;
	VIC_CON(VIC_TPU_INT0_IRQ) = 1;
	sccu_hw_drain_console();
	SCCU_WAKE_SRC = MOD_SRC_SRE | MOD_SRC_CLRR;
	TPU_SRC(0) = MOD_SRC_SRE | MOD_SRC_CLRR;
	sccu_hw_wait_for_interrupt();
	TPU_SRC(0) |= MOD_SRC_CLRR;
	uint32_t start = sccu_hw_rtc_ticks();
	uint32_t timer_wakeups = 0;
	uint32_t frame_wakeups = 0;
	uint32_t slept_frames = 0;
	for (uint32_t i = 0; i < SLEEP_REPEATS; i++) {
		SCCU_TDMINI = frames - 1;
		SCCU_SLPCTRL |= SCCU_SLPCTRL_SLPEN;
		while ((SCCU_SCCUCLKSTA & SCCU_SCCUCLKSTA_GSMCLK) != 0)
			;
		SCCU_SCCTRL = SCCU_SCCTRL_UCSLP;
		while ((SCCU_SCCUCLKSTA & SCCU_SCCUCLKSTA_CPUCLK) != 0)
			;
		sccu_hw_wait_for_interrupt();
		SCCU_SCCTRL = SCCU_SCCTRL_UCWUP;
		while ((SCCU_SCCUCLKSTA & SCCU_SCCUCLKSTA_CPUCLK) == 0)
			;
		timer_wakeups += (SCCU_WAKE_SRC & MOD_SRC_SRR) != 0 && (TPU_SRC(0) & MOD_SRC_SRR) == 0;
		SCCU_WAKE_SRC |= MOD_SRC_CLRR;
		sccu_hw_wait_for_interrupt();
		frame_wakeups += (TPU_SRC(0) & MOD_SRC_SRR) != 0 && (SCCU_SLPCTRL & SCCU_SLPCTRL_SLPEN) == 0;
		TPU_SRC(0) |= MOD_SRC_CLRR;
		slept_frames += (SCCU_TDMOUT & SCCU_TDMOUT_TDMAOUT) + 1;
	}
	uint32_t ticks = elapsed_rtc_ticks(start);
	VIC_CON(VIC_SCCU_WAKE_IRQ) = 0;
	VIC_CON(VIC_TPU_INT0_IRQ) = 0;
	SCCU_WAKE_SRC = MOD_SRC_CLRR;
	TPU_SRC(0) = MOD_SRC_CLRR;

	uint32_t total_frames = (frames + 1) * SLEEP_REPEATS;
	uint32_t expected_ticks = (uint64_t) total_frames * SCCU_HW_STM_TICKS_PER_FRAME * CPU_CLK32K_FREQ /
		SCCU_HW_RTC_TICK_CLOCKS / CPU_OSC_FREQ;
	printf("# %lu frames took %lu RTC ticks, expected %lu\n", total_frames, ticks, expected_ticks);
	test_eq_u32("sleep timer wakes the CPU", SLEEP_REPEATS, timer_wakeups);
	test_eq_u32("next interrupt is the TPU frame after the sleep", SLEEP_REPEATS, frame_wakeups);
	test_eq_u32("every sleep reports its own length", frames * SLEEP_REPEATS, slept_frames);
	test_check(
		"frames keep the network timing",
		test_u32_in_interval(ticks, expected_ticks - RTC_TOLERANCE_TICKS, expected_ticks + RTC_TOLERANCE_TICKS)
	);
	test_watchdog_reset();
}

int main(void) {
	test_start("SCCU standby state machine");
	sccu_hw_init();
	sccu_hw_start_tpu();
	test_check("calibration succeeds", sccu_hw_calibrate());

	test_clocks();
	for (uint32_t i = 0; i < ARRAY_SIZE(WAIT_CASES); i++)
		test_wakeup_time(&WAIT_CASES[i]);
	test_command_in_standby("UCWUP in standby", SCCU_SCCTRL_UCWUP, 63);
	test_command_in_standby("UCWUP in standby without a VCXO wait", SCCU_SCCTRL_UCWUP, 0);
	test_command_in_standby("SSCRST in standby", SCCU_SCCTRL_SSCRST, 63);
	test_standby_without_timer("UCSLP without the sleep timer, UCWUP", SCCU_SCCTRL_UCWUP);
	test_standby_without_timer("UCSLP without the sleep timer, SSCRST", SCCU_SCCTRL_SSCRST);
	test_standby_in_prewakeup();
	for (uint32_t i = 0; i < ARRAY_SIZE(STOP_CASES); i++)
		test_stop_in_standby(&STOP_CASES[i]);
	test_consecutive_sleeps();
	TPU_PARAM = 0;
	return test_finish();
}
