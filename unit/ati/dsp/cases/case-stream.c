#include "ati/dsp/cases/case-stream.h"

#include <string.h>

#define WORD_VECTOR DSP_CASE_WORD(DSP_STATE_PC)
#define WORD_INTERRUPT DSP_CASE_WORD(DSP_STATE_INTERRUPT)
#define WORD_DEBUGCAUSE DSP_CASE_WORD(DSP_STATE_DEBUGCAUSE)

static uint32_t read_u16(const uint8_t *stream) {
	return stream[0] | (stream[1] << 8);
}

const uint8_t *case_read_changes(const uint8_t *stream, uint32_t *words) {
	uint32_t count = *stream++;
	for (uint32_t i = 0; i < count; i++) {
		words[stream[0]] = read_u16(stream + 1) | (read_u16(stream + 3) << 16);
		stream += 5;
	}
	return stream;
}

const uint8_t *case_read_input(const uint8_t *stream, const uint32_t *base, struct dsp_case *test) {
	memcpy(test->words, base, sizeof(test->words));
	memset(test->code, 0, sizeof(test->code));
	stream = case_read_changes(stream, test->words);
	uint32_t offset = read_u16(stream);
	uint32_t size = read_u16(stream + 2);
	memcpy((uint8_t *) test->code + offset, stream + 4, size);
	return stream + 4 + size;
}

void case_normalize(uint32_t *words) {
	words[WORD_INTERRUPT] &= DSP_INTERRUPT_SOFTWARE;
	if (words[WORD_VECTOR] != DSP_STATE_DEBUG)
		words[WORD_DEBUGCAUSE] = 0;
}
