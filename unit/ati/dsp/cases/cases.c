#include <pmb887x.h>

#include "ati/dsp/cases/case-runner.h"
#include "test.h"

#include DSP_CASES_INCLUDE
#include DSP_CASES_GOLDEN_INCLUDE

static struct dsp_case shard[DSP_CASES_PER_SHARD];

static void capture_print(size_t core, size_t index, const uint32_t *input, const uint32_t *result) {
	printf("# DSPCASE %u %u \"%s\"", (unsigned int) core, (unsigned int) index, DSP_CASE_NAMES[index]);
	for (uint32_t i = 0; i < DSP_CASE_WORDS; i++) {
		if (result[i] != input[i])
			printf(" %lX=%08lX", i, result[i]);
	}
	printf("\n");
}

static void test_core(size_t core_index) {
	const struct dsp_core *core = &DSP_CORES[core_index];
	const uint8_t *input = DSP_CASE_INPUTS;
	const uint8_t *golden = DSP_CASE_GOLDEN;
	bool is_captured = DSP_CASE_GOLDEN_COUNT == 0;
	test_category(core->name);
	if (!test_check("the monitor starts", case_monitor_start(core)))
		return;
	for (size_t first = 0; first < DSP_CASE_COUNT; first += DSP_CASES_PER_SHARD) {
		size_t count = MIN(DSP_CASES_PER_SHARD, DSP_CASE_COUNT - first);
		for (size_t slot = 0; slot < count; slot++) {
			input = case_read_input(input, DSP_CASE_BASE, &shard[slot]);
			case_write(core, slot, &shard[slot]);
		}
		size_t stopped;
		if (!case_run(core, count, &stopped)) {
			test_check(DSP_CASE_NAMES[first + stopped], false);
			dsp_reset_assert(core);
			return;
		}
		for (size_t slot = 0; slot < count; slot++) {
			uint32_t result[DSP_CASE_WORDS];
			uint32_t *expected = shard[slot].words;
			case_read_result(core, slot, &shard[slot], result);
			if (is_captured) {
				capture_print(core_index, first + slot, expected, result);
				continue;
			}
			golden = case_read_changes(golden, expected);
			test_eq_memory(DSP_CASE_NAMES[first + slot], expected, result, sizeof(result));
		}
		test_watchdog_reset();
	}
	if (is_captured)
		test_skip("results match the hardware golden", "no golden has been imported");
	dsp_reset_assert(core);
}

int main(void) {
	test_start(DSP_CASES_TITLE);
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	for (size_t i = 0; i < ARRAY_SIZE(DSP_CORES); i++)
		test_core(i);
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
