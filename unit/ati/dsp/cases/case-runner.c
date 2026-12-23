#include "ati/dsp/cases/case-runner.h"

#include <pmb887x.h>
#include <string.h>

#define START_TIMEOUT_US 50000U
#define SHARD_TIMEOUT_US 200000U
#define SCRATCH_CODE DSP_SCRATCH_CHIP_ADDRESS
#define SCRATCH_DATA (DSP_SCRATCH_CHIP_ADDRESS + (DSP_STATE_CODE_END - DSP_STATE_CODE_BASE))
#define WORD_WINDOWBASE DSP_CASE_WORD(DSP_STATE_WINDOWBASE)
#define WORD_USE_HIFI DSP_CASE_WORD(DSP_STATE_USE_HIFI)
#define RECORD_WORDS (WORD_USE_HIFI + 1U)

_Static_assert(DSP_CASE_WORD(DSP_STATE_HIFI) == DSP_CASE_HIFI_WORD, "HiFi registers of a state record");
_Static_assert(DSP_CASES_PER_SHARD <= DSP_STATE_RECORD_COUNT, "records of a shard");

static const uint32_t STATE_IMAGE[] = {
#include "ati/dsp/state.inc"
};

static uint32_t context_read(const struct dsp_core *core, uint32_t offset) {
	return ati_read(core->monitor_chip_address + DSP_STATE_CONTEXT + offset);
}

static void context_write(const struct dsp_core *core, uint32_t offset, uint32_t value) {
	ati_write32(core->monitor_chip_address + DSP_STATE_CONTEXT + offset, value);
}

static bool context_wait(const struct dsp_core *core, uint32_t offset, uint32_t value, uint32_t timeout_us) {
	stopwatch_t started = stopwatch_get();
	while (context_read(core, offset) != value) {
		if (stopwatch_elapsed_us(started) > timeout_us)
			return false;
	}
	return true;
}

bool case_monitor_start(const struct dsp_core *core) {
	dsp_reset_assert(core);
	dsp_window_set(core, DSP_WINDOW_CW1, core->monitor_chip_address);
	dsp_window_set(core, DSP_WINDOW_CW2, DSP_SCRATCH_CHIP_ADDRESS);
	dsp_window_set(core, DSP_WINDOW_NCW1, DSP_SCRATCH_CHIP_ADDRESS);
	ati_write_words(core->monitor_chip_address, STATE_IMAGE, ARRAY_SIZE(STATE_IMAGE));
	for (uint32_t offset = DSP_STATE_CONTEXT; offset < DSP_STATE_RECORDS; offset += 4)
		ati_write32(core->monitor_chip_address + offset, 0);
	ati_mm_write(dsp_register(core, W218X_DSP0_CTRL_RUN), W218X_DSP0_CTRL_RUN_RUN);
	dsp_reset_release(core);
	return context_wait(core, DSP_STATE_BOOTS, 1, START_TIMEOUT_US);
}

static uint32_t record_get_address(const struct dsp_core *core, size_t slot) {
	return core->monitor_chip_address + DSP_STATE_RECORDS + slot * DSP_STATE_RECORD_BYTES;
}

/* The AR registers of a record start at a0 of the current window. */
static uint32_t ar_get_physical(uint32_t windowbase, uint32_t number) {
	return (windowbase * 4 + number) % DSP_CASE_AR_WORDS;
}

void case_write(const struct dsp_core *core, size_t slot, const struct dsp_case *test) {
	const uint32_t *words = test->words;
	uint32_t record[RECORD_WORDS];
	memcpy(record, words, sizeof(record));
	for (uint32_t i = 0; i < DSP_CASE_AR_WORDS; i++)
		record[i] = words[ar_get_physical(words[WORD_WINDOWBASE], i)];
	uint32_t address = record_get_address(core, slot);
	ati_write_words(address, record, RECORD_WORDS);
	if (words[WORD_USE_HIFI] != 0)
		ati_write_words(address + DSP_STATE_HIFI, words + DSP_CASE_HIFI_WORD, DSP_HIFI_REGISTER_COUNT);
	ati_write_words(SCRATCH_DATA + slot * DSP_CASE_DATA_WORDS * 4, words + DSP_CASE_DATA_WORD, DSP_CASE_DATA_WORDS);
	ati_write_words(SCRATCH_CODE + slot * DSP_CASE_BLOCK_BYTES, test->code, ARRAY_SIZE(test->code));
}

void case_read_result(const struct dsp_core *core, size_t slot, const struct dsp_case *test, uint32_t *words) {
	uint32_t record[DSP_STATE_CORE_WORDS];
	memcpy(words, test->words, sizeof(test->words));
	uint32_t address = record_get_address(core, slot);
	ati_read_words(address, record, DSP_STATE_CORE_WORDS);
	memcpy(words, record, sizeof(record));
	for (uint32_t i = 0; i < DSP_CASE_AR_WORDS; i++)
		words[ar_get_physical(record[WORD_WINDOWBASE], i)] = record[i];
	if (words[WORD_USE_HIFI] != 0)
		ati_read_words(address + DSP_STATE_HIFI, words + DSP_CASE_HIFI_WORD, DSP_HIFI_REGISTER_COUNT);
	ati_read_words(SCRATCH_DATA + slot * DSP_CASE_DATA_WORDS * 4, words + DSP_CASE_DATA_WORD, DSP_CASE_DATA_WORDS);
	case_normalize(words);
}

bool case_run(const struct dsp_core *core, size_t count, size_t *stopped) {
	context_write(core, DSP_STATE_RECORD, DSP_CW1_BASE + DSP_STATE_RECORDS);
	context_write(core, DSP_STATE_COUNT, count);
	uint32_t request = context_read(core, DSP_STATE_REQUEST) + 1;
	context_write(core, DSP_STATE_REQUEST, request);
	if (context_wait(core, DSP_STATE_DONE, request, SHARD_TIMEOUT_US))
		return true;
	size_t started = count - context_read(core, DSP_STATE_COUNT);
	*stopped = started > 0 ? started - 1 : 0;
	return false;
}
