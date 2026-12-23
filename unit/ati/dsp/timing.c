#include <pmb887x.h>

#include "ati/common/ati-board.h"
#include "ati/dsp/monitor.h"
#include "test.h"

#include "ati/dsp/timing-code.inc"

#define LOOP_PASSES 64U
#define MEMORY_ADDRESS (DSP_NCW1_BASE + 0x100U)
#define OWN_REGISTER DSP_OWN_REGISTER(W218X_DSP0_MAILBOX(1))
#define MM_REGISTER (DSP_MMREG_BASE + W218X_DSP0_MAILBOX(1))
#define RATE_WINDOW_US 100000U
#define SLOW_CLOCK_DIVIDER 4U
#define TIMING_CASE(code, address, cycles) { #code " " #address, DSP_CODE(code), address, cycles }

struct timing_case {
	const char *name;
	const uint8_t *code;
	size_t size;
	uint32_t address;
	/* Measured cycles of one pass of the loop, without instruction cache misses. */
	uint32_t cycles;
};

static const struct timing_case CASES[] = {
	TIMING_CASE(ADD, 0, 8),
	TIMING_CASE(JUMP, 0, 15),
	TIMING_CASE(BRANCH_NOT_TAKEN, 0, 9),
	TIMING_CASE(BRANCH_TAKEN, 0, 15),
	TIMING_CASE(LOAD, MEMORY_ADDRESS, 14),
	TIMING_CASE(LOAD, OWN_REGISTER, 7),
	TIMING_CASE(LOAD, MM_REGISTER, 16),
	TIMING_CASE(LOAD_TWICE, MEMORY_ADDRESS, 26),
	TIMING_CASE(STORE, OWN_REGISTER, 6),
	TIMING_CASE(STORE, MM_REGISTER, 4),
	TIMING_CASE(HIFI_ADD, 0, 16),
	TIMING_CASE(HIFI_SHIFT, 0, 16),
	TIMING_CASE(HIFI_BIT, 0, 8),
	TIMING_CASE(HIFI_MAC_LOAD, MEMORY_ADDRESS, 14),
	TIMING_CASE(HIFI_MAC_UNUSED_LOAD, MEMORY_ADDRESS, 104),
	TIMING_CASE(HIFI_MAC_UNUSED_LOAD, OWN_REGISTER, 48),
};

static void test_instruction_times(const struct dsp_core *core) {
	for (size_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		const struct timing_case *test = &CASES[i];
		struct dsp_input input = { .ar = { [2] = DSP_MONITOR_SLOT, [9] = test->address } };
		struct dsp_output output = { 0 };
		bool completes = dsp_execute(core, test->code, test->size, &input, &output);
		if (!test_check_invariant(test->name, completes && output.vector == DSP_VECTOR_NONE))
			continue;
		uint32_t expected = test->cycles * LOOP_PASSES;
		printf("# %s: %lu cycles, expected %lu\n", test->name, output.ar[4], expected);
		test_check(test->name, test_u32_in_interval(output.ar[4], expected * 3 / 4, expected * 5 / 4));
	}
}

static uint32_t cycle_count_read(const struct dsp_core *core) {
	struct dsp_input input = { 0 };
	struct dsp_output output = { 0 };
	test_check_invariant("CCOUNT is read", dsp_execute(core, DSP_CODE(CYCLE_COUNT), &input, &output));
	return output.ar[4];
}

static uint32_t cycle_rate_khz(const struct dsp_core *core) {
	uint32_t first = cycle_count_read(core);
	stopwatch_t started = stopwatch_get();
	stopwatch_usleep_wd(RATE_WINDOW_US);
	uint32_t last = cycle_count_read(core);
	return (uint64_t) (last - first) * 1000 / stopwatch_elapsed_us(started);
}

static void cycle_rate_check(const char *name, uint32_t expected_khz, uint32_t actual_khz) {
	printf("# %s: %lu kHz, expected %lu kHz\n", name, actual_khz, expected_khz);
	test_check(name, test_u32_in_interval(actual_khz, expected_khz * 95 / 100, expected_khz * 105 / 100));
}

static void test_clock(const struct dsp_core *core) {
	cycle_rate_check("CCOUNT runs at SCLK", ATI_BOARD_REFERENCE_KHZ, cycle_rate_khz(core));
	ati_mm_update(W218X_SCLK_CNTL, W218X_SCLK_CNTL_SCLK_POST_DIV_SLOW,
		(SLOW_CLOCK_DIVIDER - 1) << W218X_SCLK_CNTL_SCLK_POST_DIV_SLOW_SHIFT);
	cycle_rate_check("CCOUNT follows the SCLK divider", ATI_BOARD_REFERENCE_KHZ / SLOW_CLOCK_DIVIDER,
		cycle_rate_khz(core));
	ati_mm_update(W218X_SCLK_CNTL, W218X_SCLK_CNTL_SCLK_POST_DIV_SLOW, 0);
}

int main(void) {
	test_start("ATI media DSP timing");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	for (size_t i = 0; i < ARRAY_SIZE(DSP_CORES); i++) {
		const struct dsp_core *core = &DSP_CORES[i];
		test_category(core->name);
		if (!test_check("the monitor starts", dsp_monitor_start(core)))
			continue;
		dsp_window_set(core, DSP_WINDOW_NCW1, DSP_SCRATCH_CHIP_ADDRESS);
		test_instruction_times(core);
		test_clock(core);
		dsp_reset_assert(core);
	}
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
