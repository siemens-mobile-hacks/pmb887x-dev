#include <pmb887x.h>

#include "ati/dsp/cases/case-runner.h"
#include "test.h"

#define PROGRAM_CODE_WORDS 10U
#define PROGRAM_PS ((1U << 18) | DSP_PS_UM)

struct reach_case {
	const char *name;
	uint32_t base;
	uint32_t entry;
	uint32_t stop;
	uint32_t literal;
	/* Expected result, also the value of the literal. */
	uint32_t a4;
	uint32_t a5;
	uint32_t a7;
	uint32_t code[PROGRAM_CODE_WORDS];
};

static const struct reach_case CASES[] = {
#include "ati/dsp/cases/reach-cases.inc"
};

static uint32_t sdram_get_chip_address(uint32_t address) {
	return address - DSP_CW3_BASE + ATI_SDRAM_BASE;
}

/* Zeros are an illegal instruction, it stops the program at the address it reaches. */
static void programs_write(void) {
	for (size_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		uint32_t stop = sdram_get_chip_address(CASES[i].stop & ~3U);
		ati_write32(stop, 0);
		ati_write32(stop + 4, 0);
	}
	for (size_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		if (CASES[i].literal != 0)
			ati_write32(sdram_get_chip_address(CASES[i].literal), CASES[i].a4);
		uint32_t code = sdram_get_chip_address(CASES[i].base);
		for (size_t word = 0; word < PROGRAM_CODE_WORDS; word++) {
			if (CASES[i].literal != CASES[i].base + word * 4)
				ati_write32(code + word * 4, CASES[i].code[word]);
		}
	}
}

static void case_prepare(const struct reach_case *program, struct dsp_case *test) {
	*test = (struct dsp_case) { 0 };
	test->words[DSP_CASE_WORD(DSP_STATE_AR) + 5] = program->a5;
	test->words[DSP_CASE_WORD(DSP_STATE_AR) + 7] = program->a7;
	test->words[DSP_CASE_WORD(DSP_STATE_PC)] = program->entry;
	test->words[DSP_CASE_WORD(DSP_STATE_PS)] = PROGRAM_PS;
	test->words[DSP_CASE_WORD(DSP_STATE_WINDOWSTART)] = 1;
}

static void test_core(const struct dsp_core *core) {
	static struct dsp_case tests[DSP_CASES_PER_SHARD];
	test_category(core->name);
	if (!test_check("the monitor starts", case_monitor_start(core)))
		return;
	dsp_window_set(core, DSP_WINDOW_CW3, ATI_SDRAM_BASE);
	programs_write();
	for (size_t first = 0; first < ARRAY_SIZE(CASES); first += DSP_CASES_PER_SHARD) {
		size_t count = MIN(DSP_CASES_PER_SHARD, ARRAY_SIZE(CASES) - first);
		for (size_t slot = 0; slot < count; slot++) {
			case_prepare(&CASES[first + slot], &tests[slot]);
			case_write(core, slot, &tests[slot]);
		}
		size_t stopped;
		if (!case_run(core, count, &stopped)) {
			test_check(CASES[first + stopped].name, false);
			dsp_reset_assert(core);
			return;
		}
		for (size_t slot = 0; slot < count; slot++) {
			const struct reach_case *program = &CASES[first + slot];
			uint32_t words[DSP_CASE_WORDS];
			case_read_result(core, slot, &tests[slot], words);
			test_eq_u32(program->name, program->stop, words[DSP_CASE_WORD(DSP_STATE_EPC1)]);
			test_eq_u32("the program gives the result", program->a4, words[DSP_CASE_WORD(DSP_STATE_AR) + 4]);
		}
	}
	dsp_reset_assert(core);
}

int main(void) {
	test_start("ATI media DSP reach of jumps, calls and literals");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	ati_sdram_start();
	for (size_t i = 0; i < ARRAY_SIZE(DSP_CORES); i++)
		test_core(&DSP_CORES[i]);
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
