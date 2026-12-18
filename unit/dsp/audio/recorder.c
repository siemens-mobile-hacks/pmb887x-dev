#include <pmb887x.h>
#include <stopwatch.h>
#include <string.h>
#include <gen/dsp.h>

#include "dsp/audio/ima-adpcm.h"
#include "dsp/audio/recorder.h"
#include "dsp/dsp-hw.h"
#include "test.h"

#define FRAME_TIMEOUT_MS		1000
#define ADPCM_BLOCK_FRAMES		160
#define ADPCM_PAYLOAD_WORDS_MAX	42
#define ADPCM_CODES_PER_WORD	4
#define ADPCM_BLOCK_CODE_WORDS	126
#define ADPCM_STREAM_MARGIN		4
#define ADPCM_FRAMES_PER_READ_MAX	5

enum adpcm_frame_word {
	ADPCM_FRAME_BLOCK_HEADER_OFFSET,
	ADPCM_FRAME_PAYLOAD_WORDS,
	ADPCM_FRAME_PAYLOAD,
};

enum adpcm_part {
	ADPCM_PART_SYNC,
	ADPCM_PART_PREDICTOR,
	ADPCM_PART_STEP_INDEX,
	ADPCM_PART_CODES,
};

static struct adpcm_stream {
	enum adpcm_part part;
	struct ima_adpcm_decoder decoder;
	size_t code_words_left;
	int16_t samples[ADPCM_BLOCK_FRAMES + ADPCM_STREAM_MARGIN + ADPCM_PAYLOAD_WORDS_MAX * ADPCM_CODES_PER_WORD];
	size_t sample_count;
	bool primed;
} adpcm_stream;

void dsp_recorder_reset(const struct dsp_recorder *recorder) {
	adpcm_stream = (struct adpcm_stream) { .part = ADPCM_PART_SYNC };
	DSP_COM_CLEAR = recorder->ready_flag;
}

size_t dsp_recorder_get_block_frames(const struct dsp_recorder *recorder) {
	return recorder->format == DSP_RECORDER_IMA_ADPCM ? ADPCM_BLOCK_FRAMES : recorder->block_frames;
}

static bool recorder_frame_wait(const struct dsp_recorder *recorder) {
	stopwatch_t start = stopwatch_get();
	while ((DSP_COM_STATUS & recorder->ready_flag) == 0) {
		if (stopwatch_elapsed_ms(start) >= FRAME_TIMEOUT_MS) {
			printf("# Recorded block did not arrive: communication=%04lX\n", (uint32_t) DSP_COM_STATUS);
			return false;
		}
		test_watchdog_serve();
	}
	DSP_COM_CLEAR = recorder->ready_flag;
	return true;
}

static void adpcm_stream_decode_word(uint16_t word, bool block_header) {
	if (block_header)
		adpcm_stream.part = ADPCM_PART_PREDICTOR;
	switch (adpcm_stream.part) {
		case ADPCM_PART_SYNC:
			break;
		case ADPCM_PART_PREDICTOR:
			adpcm_stream.decoder.predictor = (int16_t) word;
			adpcm_stream.samples[adpcm_stream.sample_count++] = adpcm_stream.decoder.predictor;
			adpcm_stream.part = ADPCM_PART_STEP_INDEX;
			break;
		case ADPCM_PART_STEP_INDEX:
			if ((word & 0xFF) > IMA_ADPCM_STEP_INDEX_MAX) {
				adpcm_stream.part = ADPCM_PART_SYNC;
				break;
			}
			adpcm_stream.decoder.step_index = word & 0xFF;
			adpcm_stream.code_words_left = ADPCM_BLOCK_CODE_WORDS;
			adpcm_stream.part = ADPCM_PART_CODES;
			break;
		case ADPCM_PART_CODES:
			for (size_t i = 0; i < ADPCM_CODES_PER_WORD; i++) {
				int16_t sample = ima_adpcm_decode(&adpcm_stream.decoder, (word >> (4 * i)) & 0xF);
				adpcm_stream.samples[adpcm_stream.sample_count++] = sample;
			}
			adpcm_stream.code_words_left--;
			if (adpcm_stream.code_words_left == 0)
				adpcm_stream.part = ADPCM_PART_SYNC;
			break;
	}
}

static bool adpcm_frame_decode(const struct dsp_recorder *recorder) {
	volatile uint16_t *frame = dsp_hw_shared_memory + (recorder->frame_address - TEAK_SHARED_RAM_BASE);
	uint16_t header_offset = frame[ADPCM_FRAME_BLOCK_HEADER_OFFSET];
	uint16_t payload_words = frame[ADPCM_FRAME_PAYLOAD_WORDS];
	if (payload_words > ADPCM_PAYLOAD_WORDS_MAX) {
		printf("# Recorded frame has %u payload words\n", payload_words);
		return false;
	}
	uint16_t payload[ADPCM_PAYLOAD_WORDS_MAX];
	for (size_t i = 0; i < payload_words; i++)
		payload[i] = frame[ADPCM_FRAME_PAYLOAD + i];

	for (size_t i = 0; i < payload_words; i++)
		adpcm_stream_decode_word(payload[i], i == header_offset);
	return true;
}

static bool adpcm_read(const struct dsp_recorder *recorder, int16_t *samples) {
	size_t needed = adpcm_stream.primed ? ADPCM_BLOCK_FRAMES : ADPCM_BLOCK_FRAMES + ADPCM_STREAM_MARGIN;
	size_t frames = 0;
	do {
		if (frames == ADPCM_FRAMES_PER_READ_MAX) {
			printf("# Recorded frames carry no ADPCM block header\n");
			return false;
		}
		if (!recorder_frame_wait(recorder) || !adpcm_frame_decode(recorder))
			return false;
		frames++;
	} while (adpcm_stream.sample_count < needed);
	adpcm_stream.primed = true;

	memcpy(samples, adpcm_stream.samples, ADPCM_BLOCK_FRAMES * sizeof(samples[0]));
	adpcm_stream.sample_count -= ADPCM_BLOCK_FRAMES;
	memmove(adpcm_stream.samples, &adpcm_stream.samples[ADPCM_BLOCK_FRAMES],
		adpcm_stream.sample_count * sizeof(samples[0]));
	return true;
}

bool dsp_recorder_read(const struct dsp_recorder *recorder, int16_t *samples) {
	if (recorder->format == DSP_RECORDER_IMA_ADPCM)
		return adpcm_read(recorder, samples);

	if (!recorder_frame_wait(recorder))
		return false;
	volatile uint16_t *block = dsp_hw_shared_memory + (recorder->frame_address - TEAK_SHARED_RAM_BASE);
	for (size_t i = 0; i < recorder->block_frames; i++)
		samples[i] = (int16_t) block[i];
	return true;
}
