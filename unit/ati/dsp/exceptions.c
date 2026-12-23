#include <pmb887x.h>

#include "ati/dsp/monitor.h"
#include "test.h"

#include "ati/dsp/exceptions-code.inc"

#define TESTED_INSTRUCTION (DSP_CW1_BASE + DSP_MONITOR_SLOT + 6U)
#define ILLEGAL_WITH_EPC1_INSTRUCTION (DSP_CW1_BASE + DSP_MONITOR_SLOT + 9U)
#define OLD_EPC1 0x61234567U
#define PS_EXCEPTION (DSP_PS_MONITOR | DSP_PS_EXCM)

struct exception_case {
	const char *name;
	const uint8_t *code;
	size_t size;
	enum dsp_exception_cause cause;
};

struct return_case {
	const char *name;
	const uint8_t *code;
	size_t size;
	uint32_t ps;
	uint32_t saved_ps;
	uint32_t expected_ps;
};

static bool execute(
	const struct dsp_core *core,
	const char *name,
	const uint8_t *code,
	size_t size,
	const struct dsp_input *input,
	struct dsp_output *output
) {
	return test_check_invariant(name, dsp_execute(core, code, size, input, output));
}

static void test_causes(const struct dsp_core *core) {
	static const struct exception_case CASES[] = {
		{ "ill", DSP_CODE(ILLEGAL), DSP_CAUSE_ILLEGAL },
		{ "ill.n", DSP_CODE(ILLEGAL_NARROW), DSP_CAUSE_ILLEGAL },
		{ "nop is absent", DSP_CODE(ABSENT_NOP), DSP_CAUSE_ILLEGAL },
		{ "extw is absent", DSP_CODE(ABSENT_EXTW), DSP_CAUSE_ILLEGAL },
		{ "mul16u is absent", DSP_CODE(ABSENT_MUL16U), DSP_CAUSE_ILLEGAL },
		{ "mull is absent", DSP_CODE(ABSENT_MULL), DSP_CAUSE_ILLEGAL },
		{ "quou is absent", DSP_CODE(ABSENT_QUOU), DSP_CAUSE_ILLEGAL },
		{ "clamps is absent", DSP_CODE(ABSENT_CLAMPS), DSP_CAUSE_ILLEGAL },
		{ "s32c1i is absent", DSP_CODE(ABSENT_S32C1I), DSP_CAUSE_ILLEGAL },
		{ "user register 10 is absent", DSP_CODE(ABSENT_USER_REGISTER), DSP_CAUSE_ILLEGAL },
		{ "entry with PS.WOE 0", DSP_CODE(ENTRY_WITHOUT_WOE), DSP_CAUSE_ILLEGAL },
		{ "syscall", DSP_CODE(SYSCALL_REQUEST), DSP_CAUSE_SYSCALL },
		{ "movsp without a live caller window", DSP_CODE(ALLOCA_REQUEST), DSP_CAUSE_ALLOCA },
	};
	for (size_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		const struct exception_case *test = &CASES[i];
		struct dsp_input input = { .ar[2] = DSP_PS_MONITOR };
		struct dsp_output output = { 0 };
		if (!execute(core, test->name, test->code, test->size, &input, &output))
			continue;
		test_eq_u32(test->name, DSP_VECTOR_KERNEL, output.vector);
		test_eq_u32("EXCCAUSE", test->cause, output.cause);
		test_eq_u32("EPC1 is the instruction", TESTED_INSTRUCTION, output.epc1);
		test_eq_u32("PS.EXCM is set", PS_EXCEPTION, output.ps);
	}
}

static void test_vectors(const struct dsp_core *core) {
	struct dsp_input input = { .ar[2] = DSP_PS_MONITOR | DSP_PS_UM };
	struct dsp_output output = { 0 };
	if (execute(core, "syscall with PS.UM", DSP_CODE(SYSCALL_REQUEST), &input, &output))
		test_eq_u32("PS.UM selects the user vector", DSP_VECTOR_USER, output.vector);

	input.ar[2] = PS_EXCEPTION;
	input.ar[3] = OLD_EPC1;
	if (!execute(core, "ill with PS.EXCM", DSP_CODE(ILLEGAL_WITH_EPC1), &input, &output))
		return;
	test_eq_u32("PS.EXCM selects the double exception vector", DSP_VECTOR_DOUBLE, output.vector);
	test_eq_u32("DEPC is the instruction", ILLEGAL_WITH_EPC1_INSTRUCTION, output.depc);
	test_eq_u32("EPC1 keeps its value", OLD_EPC1, output.epc1);
	test_eq_u32("EXCCAUSE is written", DSP_CAUSE_ILLEGAL, output.cause);
}

static void test_break(const struct dsp_core *core) {
	struct dsp_input input = { .ar[2] = 0 };
	struct dsp_output output = { 0 };
	if (execute(core, "break", DSP_CODE(BREAK_WIDE), &input, &output)) {
		test_eq_u32("break enters the debug vector", DSP_VECTOR_DEBUG, output.vector);
		test_eq_u32("EPC3 is the instruction", TESTED_INSTRUCTION, output.epc3);
		test_eq_u32("DEBUGCAUSE", DSP_DEBUG_BREAK, output.debugcause);
		test_eq_u32("PS has EXCM and debug level 3", DSP_PS_EXCM | 3, output.ps);
	}
	if (execute(core, "break.n", DSP_CODE(BREAK_NARROW), &input, &output)) {
		test_eq_u32("break.n enters the debug vector", DSP_VECTOR_DEBUG, output.vector);
		test_eq_u32("DEBUGCAUSE", DSP_DEBUG_BREAK_NARROW, output.debugcause);
	}
	input.ar[2] = 3;
	if (execute(core, "break at level 3", DSP_CODE(BREAK_WIDE), &input, &output))
		test_eq_u32("PS.INTLEVEL 3 turns break into a no-op", DSP_VECTOR_NONE, output.vector);
}

static void test_returns(const struct dsp_core *core) {
	static const struct return_case CASES[] = {
		{ "rfe clears EXCM", DSP_CODE(RETURN_RFE), PS_EXCEPTION, 0, DSP_PS_MONITOR },
		{ "rfde keeps EXCM", DSP_CODE(RETURN_RFDE), PS_EXCEPTION, 0, PS_EXCEPTION },
		{ "rfi 2 restores EPS2", DSP_CODE(RETURN_RFI2), PS_EXCEPTION, 5, 5 },
		{ "rfi 3 restores EPS3", DSP_CODE(RETURN_RFI3), PS_EXCEPTION, DSP_PS_UM | PS_EXCEPTION, DSP_PS_UM | PS_EXCEPTION },
		{ "rfi 4 restores EPS4", DSP_CODE(RETURN_RFI4), PS_EXCEPTION, 7, 7 },
	};
	const uint32_t TARGET_INSTRUCTION_BYTES = 3;
	for (size_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		const struct return_case *test = &CASES[i];
		uint32_t target = DSP_CW1_BASE + DSP_MONITOR_SLOT + test->size - TARGET_INSTRUCTION_BYTES;
		struct dsp_input input = { .ar = { [2] = test->ps, [3] = target, [5] = test->saved_ps } };
		struct dsp_output output = { 0 };
		if (!execute(core, test->name, test->code, test->size, &input, &output))
			continue;
		test_eq_u32(test->name, test->expected_ps, output.ar[4]);
		test_eq_u32("the skipped instruction has not run", 0, output.ar[6]);
	}
}

static void test_rsil(const struct dsp_core *core) {
	struct dsp_input input = { .ar[2] = DSP_PS_UM | 5 };
	struct dsp_output output = { 0 };
	if (!execute(core, "rsil", DSP_CODE(SET_LEVEL), &input, &output))
		return;
	test_eq_u32("rsil returns the old PS", DSP_PS_UM | 5, output.ar[4]);
	test_eq_u32("and changes only INTLEVEL", DSP_PS_UM | 3, output.ar[5]);
}

int main(void) {
	test_start("ATI media DSP exceptions");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	for (size_t i = 0; i < ARRAY_SIZE(DSP_CORES); i++) {
		const struct dsp_core *core = &DSP_CORES[i];
		test_category(core->name);
		if (!test_check("the monitor starts", dsp_monitor_start(core)))
			continue;
		test_causes(core);
		test_vectors(core);
		test_break(core);
		test_returns(core);
		test_rsil(core);
		dsp_reset_assert(core);
	}
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
