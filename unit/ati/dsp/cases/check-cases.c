/* Host tool: runs the cases of a corpus on the reference model and compares the result with the hardware golden. */
#include <stdio.h>
#include <string.h>

#include "ati/dsp/cases/case-stream.h"
#include "ati/dsp/xtensa-model.h"

#include DSP_CASES_INCLUDE
#include DSP_CASES_GOLDEN_INCLUDE

#define MAX_STEPS 2000U

static struct hifi_model hifi;

static bool case_predict(struct dsp_case *test, size_t slot) {
	struct xtensa_model model = {
		.code_address = DSP_STATE_CODE_BASE + slot * DSP_CASE_BLOCK_BYTES,
		.code = (uint8_t *) test->code,
		.data = hifi.memory,
		.hifi = test->words[DSP_CASE_WORD(DSP_STATE_USE_HIFI)] != 0 ? &hifi : NULL,
	};
	uint32_t *hifi_words = test->words + DSP_CASE_HIFI_WORD;
	for (size_t i = 0; i < DSP_HIFI_REGISTER_COUNT; i++)
		hifi.ur[HIFI_USER_REGISTERS[i]] = hifi_words[i] & (UINT32_MAX >> (32 - HIFI_USER_REGISTER_WIDTHS[i]));
	uint32_t *data = hifi.memory + slot * DSP_CASE_DATA_WORDS;
	memcpy(&model.state, test->words, sizeof(model.state));
	memcpy(data, test->words + DSP_CASE_DATA_WORD, DSP_CASE_DATA_WORDS * 4);
	bool is_predicted = xtensa_model_run(&model, MAX_STEPS);
	memcpy(test->words, &model.state, sizeof(model.state));
	memcpy(test->words + DSP_CASE_DATA_WORD, data, DSP_CASE_DATA_WORDS * 4);
	for (size_t i = 0; i < DSP_HIFI_REGISTER_COUNT; i++)
		hifi_words[i] = hifi.ur[HIFI_USER_REGISTERS[i]];
	case_normalize(test->words);
	return is_predicted;
}

int main(void) {
	const uint8_t *input = DSP_CASE_INPUTS;
	const uint8_t *golden = DSP_CASE_GOLDEN;
	size_t unpredicted = 0;
	size_t different = 0;
	for (size_t i = 0; i < DSP_CASE_COUNT; i++) {
		struct dsp_case test;
		uint32_t expected[DSP_CASE_WORDS];
		input = case_read_input(input, DSP_CASE_BASE, &test);
		memcpy(expected, test.words, sizeof(expected));
		if (!case_predict(&test, i % DSP_CASES_PER_SHARD)) {
			printf("unpredicted: %s\n", DSP_CASE_NAMES[i]);
			unpredicted++;
		}
		if (DSP_CASE_GOLDEN_COUNT == 0)
			continue;
		golden = case_read_changes(golden, expected);
		if (memcmp(expected, test.words, sizeof(expected)) == 0)
			continue;
		different++;
		printf("different: %s\n", DSP_CASE_NAMES[i]);
		for (size_t word = 0; word < DSP_CASE_WORDS; word++) {
			if (expected[word] != test.words[word])
				printf("\tword %zu: hardware %08X, model %08X\n", word, expected[word], test.words[word]);
		}
	}
	printf("%zu cases, %zu without a prediction, %zu different\n", (size_t) DSP_CASE_COUNT, unpredicted, different);
	return unpredicted + different != 0;
}
