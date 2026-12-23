#include <pmb887x.h>

#include "ati/dsp/monitor.h"
#include "test.h"

#include "ati/dsp/irq-code.inc"

#define ALL_INTERRUPTS (DSP_INTERRUPT_TIMER0 | DSP_INTERRUPT_TIMER1 | DSP_INTERRUPT_SOFTWARE)
#define TIMER_DELAY_CLOCKS 100U
#define WAIT_DELAY_CLOCKS 2000U
#define WAITI_NEXT_INSTRUCTION 21U

struct take_case {
	const char *name;
	uint32_t enable;
	uint32_t ps;
	uint32_t vector;
	uint32_t ps_after;
};

static void interrupts_release(const struct dsp_core *core) {
	struct dsp_input input = { 0 };
	struct dsp_output output = { 0 };
	bool completed = dsp_execute(core, DSP_CODE(INTERRUPT_RELEASE_ALL), &input, &output);
	if (test_check_invariant("the interrupts are released", completed))
		test_eq_u32("no interrupt is left pending", 0, output.ar[3]);
}

static void test_take(
	const struct dsp_core *core,
	const uint8_t *code,
	size_t size,
	const struct take_case *cases,
	size_t count
) {
	for (size_t i = 0; i < count; i++) {
		const struct take_case *test = &cases[i];
		struct dsp_input input = { .ar = { [2] = test->enable, [3] = DSP_INTERRUPT_SOFTWARE, [4] = test->ps } };
		struct dsp_output output = { 0 };
		if (!test_check_invariant(test->name, dsp_execute(core, code, size, &input, &output)))
			continue;
		test_eq_u32(test->name, test->vector, output.vector);
		test_eq_u32("PS in the handler", test->ps_after, output.ps);
		if (output.vector == DSP_VECTOR_KERNEL || output.vector == DSP_VECTOR_USER)
			test_eq_u32("EXCCAUSE", DSP_CAUSE_LEVEL1_INTERRUPT, output.cause);
	}
}

static void test_software_interrupt(const struct dsp_core *core) {
	static const struct take_case CASES[] = {
		{ "an enabled interrupt enters the kernel vector", DSP_INTERRUPT_SOFTWARE, 0, DSP_VECTOR_KERNEL, DSP_PS_EXCM },
		{ "PS.UM selects the user vector", DSP_INTERRUPT_SOFTWARE, DSP_PS_UM, DSP_VECTOR_USER,
			DSP_PS_UM | DSP_PS_EXCM },
		{ "PS.INTLEVEL 1 masks it", DSP_INTERRUPT_SOFTWARE, 1, DSP_VECTOR_NONE, 1 },
		{ "PS.EXCM masks it", DSP_INTERRUPT_SOFTWARE, DSP_PS_EXCM, DSP_VECTOR_NONE, DSP_PS_EXCM },
		{ "INTENABLE masks it", 0, 0, DSP_VECTOR_NONE, 0 },
	};
	test_take(core, DSP_CODE(SOFTWARE_INTERRUPT), CASES, ARRAY_SIZE(CASES));

	struct dsp_input input = { .ar[2] = 0, .ar[3] = UINT32_MAX, .ar[4] = DSP_PS_MONITOR };
	struct dsp_output output = { 0 };
	test_check("INTSET with all ones completes", dsp_execute(core, DSP_CODE(SOFTWARE_INTERRUPT), &input, &output));
	test_eq_u32("INTSET sets only the software interrupt", DSP_INTERRUPT_SOFTWARE, output.ar[5]);
	input.ar[2] = DSP_INTERRUPT_SOFTWARE;
	test_check("INTCLEAR completes", dsp_execute(core, DSP_CODE(INTERRUPT_CLEAR), &input, &output));
	test_eq_u32("INTCLEAR clears it", 0, output.ar[3]);
}

static void test_timer(
	const struct dsp_core *core,
	const char *name,
	const uint8_t *code,
	size_t size,
	uint32_t interrupt
) {
	struct dsp_input input = { .ar[2] = TIMER_DELAY_CLOCKS };
	struct dsp_output output = { 0 };
	if (!test_check(name, dsp_execute(core, code, size, &input, &output)))
		return;
	test_eq_u32("nothing is pending before the match", 0, output.ar[5]);
	test_eq_u32("the match sets the timer bit", interrupt, output.ar[6]);
	test_eq_u32("a write to CCOMPARE clears it", 0, output.ar[7]);
}

static void test_priority(const struct dsp_core *core) {
	static const struct take_case CASES[] = {
		{ "CCOMPARE1 is level 2 and wins over level 1", ALL_INTERRUPTS, 0, DSP_VECTOR_LEVEL2, DSP_PS_EXCM | 2 },
		{ "PS.INTLEVEL 1 lets level 2 through", ALL_INTERRUPTS, 1, DSP_VECTOR_LEVEL2, DSP_PS_EXCM | 2 },
		{ "PS.INTLEVEL 2 masks both levels", ALL_INTERRUPTS, 2, DSP_VECTOR_NONE, 2 },
		{ "CCOMPARE0 is level 1", DSP_INTERRUPT_TIMER0, 0, DSP_VECTOR_KERNEL, DSP_PS_EXCM },
		{ "PS.INTLEVEL 1 masks CCOMPARE0", DSP_INTERRUPT_TIMER0, 1, DSP_VECTOR_NONE, 1 },
	};
	test_take(core, DSP_CODE(ALL_PENDING), CASES, ARRAY_SIZE(CASES));

	struct dsp_input input = { .ar[3] = DSP_INTERRUPT_SOFTWARE, .ar[4] = DSP_PS_MONITOR };
	struct dsp_output output = { 0 };
	test_check("the masked run completes", dsp_execute(core, DSP_CODE(ALL_PENDING), &input, &output));
	test_eq_u32("three sources are pending together", ALL_INTERRUPTS, output.ar[6]);
}

static void test_wait(const struct dsp_core *core) {
	struct dsp_input input = { .ar[2] = DSP_INTERRUPT_TIMER0, .ar[3] = WAIT_DELAY_CLOCKS };
	struct dsp_output output = { 0 };
	if (!test_check("waiti returns", dsp_execute(core, DSP_CODE(TIMER0_WAIT), &input, &output)))
		return;
	test_eq_u32("waiti 0 lets the timer interrupt in", DSP_VECTOR_KERNEL, output.vector);
	test_eq_u32("EXCCAUSE", DSP_CAUSE_LEVEL1_INTERRUPT, output.cause);
	test_eq_u32("EPC1 is the instruction after waiti", DSP_CW1_BASE + DSP_MONITOR_SLOT + WAITI_NEXT_INSTRUCTION,
		output.epc1);
	test_eq_u32("which has not run", 0, output.ar[7]);
	test_check("the core waited for the match", output.cycles >= WAIT_DELAY_CLOCKS);
}

int main(void) {
	test_start("ATI media DSP interrupts");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	for (size_t i = 0; i < ARRAY_SIZE(DSP_CORES); i++) {
		const struct dsp_core *core = &DSP_CORES[i];
		test_category(core->name);
		if (!test_check("the monitor starts", dsp_monitor_start(core)))
			continue;
		interrupts_release(core);
		test_software_interrupt(core);
		test_timer(core, "CCOMPARE0 run completes", DSP_CODE(TIMER0_PENDING), DSP_INTERRUPT_TIMER0);
		test_timer(core, "CCOMPARE1 run completes", DSP_CODE(TIMER1_PENDING), DSP_INTERRUPT_TIMER1);
		test_priority(core);
		interrupts_release(core);
		test_wait(core);
		dsp_reset_assert(core);
	}
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
