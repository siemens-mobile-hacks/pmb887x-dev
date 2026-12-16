#include <pmb887x.h>

#include "sccu/sccu-hw.h"
#include "test.h"

#define FRAME_TOLERANCE_TICKS 200
#define STOP_LATENCY_TPU_TICKS 400
#define RESET_REFOUT 0x5E0
#define REFIN_OFFSET 160

struct sleep_case {
	const char *name;
	uint32_t frames;
	uint32_t start_counter;
	uint32_t stop_at_tdmout;
};

static const struct sleep_case SLEEP_CASES[] = {
	{ "One frame", 1, 100, 0 },
	{ "Start at the frame beginning", 10, 100, 0 },
	{ "Start in the middle of a frame", 10, 6000, 0 },
	{ "Stop by SLPSTP", 20, 100, 3 },
	{ "Stop by SLPSTP after a start in the middle of a frame", 20, 6000, 6 },
};

static uint32_t wait_frame_irq(void) {
	TPU_SRC(0) = MOD_SRC_CLRR;
	while ((TPU_SRC(0) & MOD_SRC_SRR) == 0)
		;
	return STM_TIM0;
}

static uint32_t measure_frozen_ticks(uint32_t frames) {
	sccu_hw_drain_console();
	uint32_t start = wait_frame_irq();
	sccu_hw_wait_tpu_counter(100);
	test_check("GSM clock stops", sccu_hw_start_timer(frames));
	test_check("sleep timer ends", sccu_hw_wait_timer_end());
	uint32_t ticks = wait_frame_irq() - start - SCCU_HW_STM_TICKS_PER_FRAME;
	test_watchdog_reset();
	return ticks;
}

static void check_frozen_ticks(const char *name, uint32_t expected, uint32_t actual) {
	printf("# frozen for %lu STM ticks, expected %lu\n", actual, expected);
	test_check(name, test_u32_in_interval(actual, expected - FRAME_TOLERANCE_TICKS, expected + FRAME_TOLERANCE_TICKS));
}

static void test_sleep(const struct sleep_case *test_case) {
	test_category(test_case->name);
	sccu_hw_drain_console();
	uint32_t start = wait_frame_irq();
	sccu_hw_wait_tpu_counter(test_case->start_counter);
	TPU_SRC(0) = MOD_SRC_CLRR;
	TPU_SRC(1) = MOD_SRC_CLRR;
	bool clock_stopped = sccu_hw_start_timer(test_case->frames);

	uint32_t stopped_counter = TPU_COUNTER & TPU_COUNTER_VALUE;
	stopwatch_msleep(3);
	uint32_t later_counter = TPU_COUNTER & TPU_COUNTER_VALUE;
	if (test_case->stop_at_tdmout) {
		while ((SCCU_TDMOUT & SCCU_TDMOUT_TDMAOUT) < test_case->stop_at_tdmout)
			test_watchdog_serve();
		stopwatch_usleep(2000);
		SCCU_SLPCTRL = SCCU_SLPCTRL_HWACTDI | SCCU_SLPCTRL_SLPSTP;
	}
	uint32_t requests = 0;
	while ((SCCU_SCCUCLKSTA & SCCU_SCCUCLKSTA_GSMCLK) == 0) {
		requests |= (TPU_SRC(0) | TPU_SRC(1)) & MOD_SRC_SRR;
		test_watchdog_serve();
	}
	uint32_t resumed_counter = TPU_COUNTER & TPU_COUNTER_VALUE;
	while ((TPU_SRC(0) & MOD_SRC_SRR) == 0)
		;
	uint32_t elapsed = STM_TIM0 - start;
	uint32_t slpctrl = SCCU_SLPCTRL;
	uint32_t slept_frames = (SCCU_TDMOUT & SCCU_TDMOUT_TDMAOUT) + 1;

	printf("# counter: stopped at %lu, later %lu, resumed at %lu\n", stopped_counter, later_counter, resumed_counter);
	test_check("GSM clock stops", clock_stopped);
	uint32_t latest_stop = test_case->start_counter + STOP_LATENCY_TPU_TICKS;
	test_check(
		"counter runs until the clock stops",
		test_u32_in_interval(stopped_counter, test_case->start_counter, latest_stop)
	);
	test_eq_u32("counter stands still", stopped_counter, later_counter);
	test_eq_u32("no TPU request during the sleep", 0, requests);
	test_check(
		"counter resumes from the stopped value",
		test_u32_in_interval(resumed_counter, stopped_counter, stopped_counter + STOP_LATENCY_TPU_TICKS)
	);
	test_eq_u32(
		"TDMOUT reports the slept frames",
		test_case->stop_at_tdmout ? test_case->stop_at_tdmout + 1 : test_case->frames,
		slept_frames
	);
	test_eq_u32("SLPEN and SLPSTP are clear at the next frame", SCCU_SLPCTRL_HWACTDI, slpctrl);
	check_frozen_ticks(
		"next frame keeps the network timing",
		slept_frames * SCCU_HW_STM_TICKS_PER_FRAME,
		elapsed - SCCU_HW_STM_TICKS_PER_FRAME
	);
	test_watchdog_reset();
}

static void test_frame_length(void) {
	const uint32_t frames = 100;
	uint32_t calibrated_ticks = frames * SCCU_HW_STM_TICKS_PER_FRAME;

	test_category("Calibrated frame");
	test_check("calibration succeeds", sccu_hw_calibrate());
	uint32_t refout = SCCU_REF & SCCU_REF_REFOUT;
	check_frozen_ticks("calibrated sleep", calibrated_ticks, measure_frozen_ticks(frames));
	test_eq_u32("sleep keeps REFOUT", refout, SCCU_REF & SCCU_REF_REFOUT);

	test_category("REFIN override");
	SCCU_REFIN = refout + REFIN_OFFSET;
	test_eq_u32("REFIN write does not change REFOUT", refout, SCCU_REF & SCCU_REF_REFOUT);
	uint32_t stm_ticks_per_reference = CPU_OSC_FREQ / SCCU_HW_REFERENCE_HZ;
	uint32_t refin_ticks = REFIN_OFFSET / SCCU_HW_CALIBRATION_FRAMES * stm_ticks_per_reference * frames;
	check_frozen_ticks("REFIN extends every frame", calibrated_ticks + refin_ticks, measure_frozen_ticks(frames));
	test_eq_u32("sleep copies REFIN to REFOUT", refout + REFIN_OFFSET, SCCU_REF & SCCU_REF_REFOUT);

	test_category("New calibration");
	test_check("calibration succeeds", sccu_hw_calibrate());
	check_frozen_ticks("calibration replaces REFIN", calibrated_ticks, measure_frozen_ticks(frames));

	test_category("Shorter NQTZ");
	SCCU_NQTZ = SCCU_HW_NQTZ - 1;
	uint32_t standby_clock_ticks = (uint64_t) CPU_OSC_FREQ * frames / CPU_CLK32K_FREQ;
	uint32_t shorter_ticks = calibrated_ticks - standby_clock_ticks;
	check_frozen_ticks("NQTZ counts standby clocks", shorter_ticks, measure_frozen_ticks(frames));
	SCCU_NQTZ = SCCU_HW_NQTZ;

	test_category("Calibration reset");
	sccu_hw_reset_timer();
	test_eq_u32("SLPRST restores the REF reset value", RESET_REFOUT, SCCU_REF);
	test_check("calibration succeeds", sccu_hw_calibrate());
}

static void test_frame_aligned_start(uint32_t start_counter) {
	SCCU_TDMINI = 4;
	SCCU_SLPCTRL = 0;
	sccu_hw_drain_console();
	sccu_hw_wait_tpu_counter(start_counter);
	TPU_SRC(0) = MOD_SRC_CLRR;
	SCCU_SLPCTRL = SCCU_SLPCTRL_SLPEN;
	uint32_t slpctrl = SCCU_SLPCTRL;
	stopwatch_usleep(1000);
	uint32_t clksta = SCCU_SCCUCLKSTA;
	while ((SCCU_SCCUCLKSTA & SCCU_SCCUCLKSTA_GSMCLK) != 0)
		test_watchdog_serve();
	uint32_t stopped_counter = TPU_COUNTER & TPU_COUNTER_VALUE;
	uint32_t request = TPU_SRC(0) & MOD_SRC_SRR;
	sccu_hw_wait_timer_end();
	SCCU_SLPCTRL = SCCU_SLPCTRL_HWACTDI;

	printf("# SLPEN at %lu, stopped at %lu\n", start_counter, stopped_counter);
	test_check("SLPEN stays set while waiting", (slpctrl & SCCU_SLPCTRL_SLPEN) != 0);
	test_check("GSM clock runs while waiting", (clksta & SCCU_SCCUCLKSTA_GSMCLK) != 0);
	test_eq_u32("next frame begins before the stop", MOD_SRC_SRR, request);
	test_check("clock stops at the frame beginning", stopped_counter < STOP_LATENCY_TPU_TICKS);
	test_watchdog_reset();
}

static bool read_faults(volatile uint32_t *reg) {
	bool fault = test_fault_guard();
	if (!fault)
		(void) *reg;
	test_fault_guard_end();
	return fault;
}

static bool write_faults(volatile uint32_t *reg, uint32_t value) {
	bool fault = test_fault_guard();
	if (!fault)
		*reg = value;
	test_fault_guard_end();
	return fault;
}

static void test_stopped_access(void) {
	const uint32_t frames = 6;

	test_category("Register access while the clock is stopped");
	sccu_hw_drain_console();
	sccu_hw_wait_tpu_counter(1000);
	sccu_hw_start_timer(frames);
	bool counter_read_fault = read_faults(&TPU_COUNTER);
	bool clc_write_fault = write_faults(&TPU_CLC, 1 << MOD_CLC_RMC_SHIFT);
	bool int1_read_fault = read_faults(&TPU_INT(1));
	bool write_fault = write_faults(&TPU_INT(1), 3000);
	bool read_after_write_fault = read_faults(&TPU_INT(1));
	bool clc_after_write_fault = read_faults(&TPU_CLC);
	bool still_stopped = (SCCU_SCCUCLKSTA & SCCU_SCCUCLKSTA_GSMCLK) == 0;
	sccu_hw_wait_timer_end();

	test_check("checks end before the sleep", still_stopped);
	test_check("COUNTER is readable", !counter_read_fault);
	test_check("CLC is writable", !clc_write_fault);
	test_check("INT1 is readable", !int1_read_fault);
	test_check("INT1 write is accepted", !write_fault);
	test_check("read after the write aborts", read_after_write_fault);
	test_check("CLC read after the write aborts", clc_after_write_fault);
	test_eq_u32("write takes effect after the sleep", 3000, TPU_INT(1));

	test_category("Event RAM while the clock is stopped");
	sccu_hw_start_timer(frames);
	bool ram_read_fault = read_faults(&TPU_RAM(0));
	sccu_hw_wait_timer_end();
	test_check("event RAM read aborts", ram_read_fault);
	test_check("event RAM is readable after the sleep", !read_faults(&TPU_RAM(0)));
}

static void test_stop_without_sleep(void) {
	test_category("SLPSTP without a sleep");
	SCCU_SLPCTRL = SCCU_SLPCTRL_HWACTDI | SCCU_SLPCTRL_SLPSTP;
	stopwatch_usleep(10000);
	test_eq_u32("SLPSTP stays set", SCCU_SLPCTRL_HWACTDI | SCCU_SLPCTRL_SLPSTP, SCCU_SLPCTRL);
	test_eq_u32("clocks stay on", SCCU_SCCUCLKSTA_CPUCLK | SCCU_SCCUCLKSTA_GSMCLK, SCCU_SCCUCLKSTA);
	SCCU_SLPCTRL = SCCU_SLPCTRL_HWACTDI;
	test_eq_u32("writing zero keeps SLPSTP", SCCU_SLPCTRL_HWACTDI | SCCU_SLPCTRL_SLPSTP, SCCU_SLPCTRL);

	test_check("next sleep starts", sccu_hw_start_timer(10));
	test_check("next sleep ends", sccu_hw_wait_timer_end());
	test_eq_u32("pending SLPSTP ends it after one frame", 0, SCCU_TDMOUT & SCCU_TDMOUT_TDMAOUT);
	test_eq_u32("the sleep clears SLPSTP", SCCU_SLPCTRL_HWACTDI, SCCU_SLPCTRL);
	sccu_hw_start_timer(10);
	sccu_hw_wait_timer_end();
	test_eq_u32("the following sleep runs to its end", 9, SCCU_TDMOUT & SCCU_TDMOUT_TDMAOUT);
}

int main(void) {
	test_start("SCCU sleep timer and the GSM timer");
	sccu_hw_init();
	sccu_hw_start_tpu();
	test_check("calibration succeeds", sccu_hw_calibrate());

	for (uint32_t i = 0; i < ARRAY_SIZE(SLEEP_CASES); i++)
		test_sleep(&SLEEP_CASES[i]);
	test_frame_length();

	test_category("HWACTDI=0 while SLPSTART is high");
	test_frame_aligned_start(700);
	test_category("HWACTDI=0 while SLPSTART is low");
	test_frame_aligned_start(5000);

	test_stopped_access();
	test_stop_without_sleep();
	TPU_PARAM = 0;
	return test_finish();
}
