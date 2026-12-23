#include <pmb887x.h>

#include "ati/dsp/monitor.h"
#include "test.h"

#include "ati/dsp/flow-code.inc"

#define STACK_ADDRESS (DSP_NCW1_BASE + 0x8000U)
#define ENTRY_FRAME_BYTES 32U
#define DYNAMIC_FRAME_BYTES 64U
#define LOOP_BODY_BYTES 6U
#define RECURSION_DEPTH 20U
#define RECURSION_FUNCTION (DSP_CW1_BASE + DSP_MONITOR_SLOT + 4U)
#define PS_WOE BIT(18)
#define PS_CALLINC_CALL8 BIT(17)
#define CALL_SIZE_MASK (3U << 30)
#define CALL_SIZE_CALL8 (2U << 30)

struct recursion_case {
	const char *name;
	const uint8_t *code;
	size_t size;
	uint32_t live_frames;
};

struct loop_case {
	const char *name;
	const uint8_t *code;
	size_t size;
	uint32_t count;
	uint32_t ps;
	uint32_t passes;
	uint32_t lcount;
};

static bool execute(
	const struct dsp_core *core,
	const char *name,
	const uint8_t *code,
	size_t size,
	const struct dsp_input *input,
	struct dsp_output *output
) {
	bool completed = dsp_execute(core, code, size, input, output);
	return test_check_invariant(name, completed && output->vector == DSP_VECTOR_NONE);
}

static void test_recursion(const struct dsp_core *core) {
	static const struct recursion_case CASES[] = {
		{ "call4", DSP_CODE(RECURSION4), 8 },
		{ "call8", DSP_CODE(RECURSION8), 4 },
		{ "call12", DSP_CODE(RECURSION12), 3 },
		{ "callx4", DSP_CODE(RECURSION_REGISTER4), 8 },
		{ "callx8", DSP_CODE(RECURSION_REGISTER8), 4 },
		{ "callx12", DSP_CODE(RECURSION_REGISTER12), 3 },
	};
	for (size_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		const struct recursion_case *test = &CASES[i];
		uint32_t wrong_results = 0;
		uint32_t wrong_windows = 0;
		for (uint32_t depth = 1; depth <= RECURSION_DEPTH; depth++) {
			struct dsp_input input = { .ar = { [1] = STACK_ADDRESS, [2] = depth, [3] = RECURSION_FUNCTION } };
			struct dsp_output output = { 0 };
			if (!execute(core, test->name, test->code, test->size, &input, &output))
				return;
			uint32_t overflows = output.window_events % DSP_WINDOW_UNDERFLOW_EVENT;
			uint32_t underflows = output.window_events / DSP_WINDOW_UNDERFLOW_EVENT;
			uint32_t frames = depth + 2;
			uint32_t expected = frames > test->live_frames ? frames - test->live_frames : 0;
			if (output.ar[4] != depth * (depth + 1) / 2)
				wrong_results++;
			if (overflows != expected || underflows != expected || output.windowbase != 0 || output.windowstart != 1)
				wrong_windows++;
		}
		printf("# %s\n", test->name);
		test_eq_u32("recursion returns the sums", 0, wrong_results);
		test_eq_u32("only frames beyond the register file spill, each returns once", 0, wrong_windows);
	}
}

static void test_entry(const struct dsp_core *core) {
	struct dsp_input input = { .ar[1] = STACK_ADDRESS };
	struct dsp_output output = { 0 };
	if (!execute(core, "entry", DSP_CODE(ENTRY_STATE), &input, &output))
		return;
	test_eq_u32("call8 puts the window size into a0 bits 31:30", CALL_SIZE_CALL8, output.ar[4] & CALL_SIZE_MASK);
	test_eq_u32("entry lowers a1 by the frame size", STACK_ADDRESS - ENTRY_FRAME_BYTES, output.ar[5]);
	test_eq_u32("entry moves WINDOWBASE by 2", 2, output.ar[6]);
	test_eq_u32("and marks the frame in WINDOWSTART", 0x5, output.ar[7]);
	test_eq_u32("PS.CALLINC keeps the call size", PS_WOE | PS_CALLINC_CALL8 | DSP_PS_MONITOR, output.ar[3]);

	input.ar[2] = 0x1000;
	if (execute(core, "rotw", DSP_CODE(ROTATE), &input, &output))
		test_eq_u32("rotw 1 turns a4 into a0", 0x1001, output.ar[4]);

	input.ar[5] = -DYNAMIC_FRAME_BYTES;
	if (execute(core, "movsp", DSP_CODE(MOVE_STACK), &input, &output)) {
		test_eq_u32("movsp moves a1 while the caller window is live",
			STACK_ADDRESS - ENTRY_FRAME_BYTES - DYNAMIC_FRAME_BYTES, output.ar[4]);
	}
}

static void test_loops(const struct dsp_core *core) {
	static const struct loop_case CASES[] = {
		{ "loop 5", DSP_CODE(LOOP_PLAIN), 5, DSP_PS_MONITOR, 5, 0 },
		{ "loop 1", DSP_CODE(LOOP_PLAIN), 1, DSP_PS_MONITOR, 1, 0 },
		{ "loopnez 3", DSP_CODE(LOOP_NOT_ZERO), 3, DSP_PS_MONITOR, 3, 0 },
		{ "loopnez 0 skips the body, LCOUNT = -1", DSP_CODE(LOOP_NOT_ZERO), 0, DSP_PS_MONITOR, 0, UINT32_MAX },
		{ "loopgtz 3", DSP_CODE(LOOP_GREATER_ZERO), 3, DSP_PS_MONITOR, 3, 0 },
		{ "loopgtz 0 skips the body, LCOUNT = -1", DSP_CODE(LOOP_GREATER_ZERO), 0, DSP_PS_MONITOR, 0, UINT32_MAX },
		{ "loopgtz -5 skips the body, LCOUNT = -6", DSP_CODE(LOOP_GREATER_ZERO), (uint32_t) -5, DSP_PS_MONITOR, 0,
			(uint32_t) -6 },
		{ "PS.EXCM disables the loop back", DSP_CODE(LOOP_PLAIN), 5, DSP_PS_MONITOR | DSP_PS_EXCM, 1, 4 },
	};
	for (size_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		const struct loop_case *test = &CASES[i];
		struct dsp_input input = { .ar = { [2] = test->count, [3] = test->ps } };
		struct dsp_output output = { 0 };
		if (!execute(core, test->name, test->code, test->size, &input, &output))
			continue;
		test_eq_u32(test->name, test->passes, output.ar[4]);
		test_eq_u32("LCOUNT", test->lcount, output.ar[5]);
		test_eq_u32("LEND - LBEG", LOOP_BODY_BYTES, output.ar[6]);
	}

	struct dsp_input input = { .ar = { [2] = 10, [3] = 4 } };
	struct dsp_output output = { 0 };
	if (execute(core, "branch to LEND", DSP_CODE(LOOP_BREAK), &input, &output)) {
		test_eq_u32("a taken branch to LEND leaves the loop", 4, output.ar[4]);
		test_eq_u32("LCOUNT keeps the passes left", 6, output.ar[5]);
	}
	input.ar[2] = 7;
	input.ar[6] = DSP_CW1_BASE + DSP_MONITOR_SLOT + sizeof(DSP_CODE_LOOP_REGISTERS);
	input.ar[5] = input.ar[6] - LOOP_BODY_BYTES;
	if (execute(core, "loop registers", DSP_CODE(LOOP_REGISTERS), &input, &output))
		test_eq_u32("LBEG, LEND and LCOUNT = 7 run the body 8 times", 8, output.ar[4]);
}

int main(void) {
	test_start("ATI media DSP register windows and loops");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	for (size_t i = 0; i < ARRAY_SIZE(DSP_CORES); i++) {
		const struct dsp_core *core = &DSP_CORES[i];
		test_category(core->name);
		if (!test_check("the monitor starts", dsp_monitor_start(core)))
			continue;
		dsp_window_set(core, DSP_WINDOW_NCW1, DSP_SCRATCH_CHIP_ADDRESS);
		test_recursion(core);
		test_entry(core);
		test_loops(core);
		dsp_reset_assert(core);
	}
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
