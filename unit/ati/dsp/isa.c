#include <pmb887x.h>

#include "ati/dsp/monitor.h"
#include "test.h"

#include "ati/dsp/isa-code.inc"

#define SIGN_BIT 0x80000000U
#define VALUE_COUNT ARRAY_SIZE(VALUES)
#define VECTOR_COUNT (VALUE_COUNT * VALUE_COUNT)
#define SHIFT_COUNT 33U
#define SHIFT_STEP 7U
#define MISMATCHES_SHOWN 3U

typedef uint32_t (*isa_expected_t)(uint32_t a, uint32_t b, uint32_t sar);

struct isa_case {
	const char *name;
	const uint8_t *code;
	size_t size;
	isa_expected_t get_expected;
};

static const uint32_t VALUES[] = {
	0x00000000, 0x00000001, 0xFFFFFFFF, 0x80000000, 0x7FFFFFFF, 0x12345678, 0x8000FF80, 0x0000807F,
};

/* Expected values follow the Xtensa ISA Reference Manual. */
#define ISA_CASE(name, expression) \
	static uint32_t get_expected_##name( \
		uint32_t a __attribute__((unused)), \
		uint32_t b __attribute__((unused)), \
		uint32_t sar __attribute__((unused)) \
	) { \
		return expression; \
	}
#include "ati/dsp/isa-cases.inc"
#undef ISA_CASE

#define ISA_CASE(name, expression) { #name, DSP_CODE(name), get_expected_##name },
static const struct isa_case CASES[] = {
#include "ati/dsp/isa-cases.inc"
};
#undef ISA_CASE

static struct dsp_input inputs[VECTOR_COUNT];

static void inputs_init(void) {
	for (size_t i = 0; i < VECTOR_COUNT; i++) {
		inputs[i].ar[2] = VALUES[i % VALUE_COUNT];
		inputs[i].ar[3] = VALUES[i / VALUE_COUNT];
		inputs[i].sar = (i * SHIFT_STEP) % SHIFT_COUNT;
	}
}

static void test_instruction(const struct dsp_core *core, const struct isa_case *test) {
	dsp_code_write(core, test->code, test->size);
	dsp_run_start(core, inputs, VECTOR_COUNT, false);
	if (!test_check_invariant(test->name, dsp_run_wait(core)))
		return;
	uint32_t errors = 0;
	for (size_t i = 0; i < VECTOR_COUNT; i++) {
		uint32_t result = dsp_run_get_word(core, i, offsetof(struct dsp_output, ar[4]));
		uint32_t vector = dsp_run_get_word(core, i, offsetof(struct dsp_output, vector));
		uint32_t expected = test->get_expected(inputs[i].ar[2], inputs[i].ar[3], inputs[i].sar);
		if (vector == DSP_VECTOR_NONE && result == expected)
			continue;
		if (errors < MISMATCHES_SHOWN) {
			printf("# %s a2 %08lX a3 %08lX sar %lu: expected %08lX, got %08lX, vector %lu\n", test->name,
				inputs[i].ar[2], inputs[i].ar[3], inputs[i].sar, expected, result, vector);
		}
		errors++;
	}
	test_eq_u32(test->name, 0, errors);
}

int main(void) {
	test_start("ATI media DSP base instruction set");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	inputs_init();
	for (size_t i = 0; i < ARRAY_SIZE(DSP_CORES); i++) {
		const struct dsp_core *core = &DSP_CORES[i];
		test_category(core->name);
		if (!test_check("the monitor starts", dsp_monitor_start(core)))
			continue;
		dsp_window_set(core, DSP_WINDOW_NCW1, DSP_SCRATCH_CHIP_ADDRESS);
		for (size_t test = 0; test < ARRAY_SIZE(CASES); test++)
			test_instruction(core, &CASES[test]);
		dsp_reset_assert(core);
	}
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
