#include <pmb887x.h>
#include <stdlib.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "dsp/audio/board.h"
#include "dsp/runtime.h"
#include "test.h"

#define RX_BUFFER ATI_SRAM_BASE
#define BUFFER_WORDS 8192U
#define BUFFER_COUNT 4U
#define SAMPLE_RATE_HZ 44100U
#define PLAY_FRAMES (SAMPLE_RATE_HZ * 3 / 10)
#define SETTLE_FRAMES 8192U
#define DSP_FADE_IN_FRAMES (SAMPLE_RATE_HZ * 4)
#define CHECK_FRAMES 1024U
#define LEFT_PERIOD 100U
#define RIGHT_PERIOD 63U
#define PATTERN_FRAMES (LEFT_PERIOD * RIGHT_PERIOD)
#define AMPLITUDE 4000
#define SIGNAL_LEVEL 256
#define PERIOD_TOLERANCE 64
#define TICKS_PER_BUFFER ((uint64_t) ATI_BOARD_REFERENCE_KHZ * 1000 * BUFFER_WORDS / SAMPLE_RATE_HZ)
#define TICKS_TOLERANCE (TICKS_PER_BUFFER / 50)
#define FORMAT_ALIGNED W218X_PORT2_FORMAT_UNK16
#define FORMAT_ONE_BIT_LATER (W218X_PORT2_FORMAT_UNK16 | (1U << W218X_PORT2_FORMAT_MODE_SHIFT))

struct sample_layout {
	const char *name;
	uint32_t format;
	uint32_t clock;
	uint32_t shift;
	bool swap_bytes;
	bool swap_channels;
};

static const struct sample_layout LAYOUTS[] = {
	{ "Left sample in the upper half", FORMAT_ALIGNED, 0, 0, false, false },
	{ "Swapped bytes", FORMAT_ALIGNED, W218X_PORT2_CLOCK_SWAP_BYTES, 0, true, false },
	{ "Swapped channels", FORMAT_ALIGNED, W218X_PORT2_CLOCK_SWAP_CHANNELS, 0, false, true },
	{ "Samples taken one bit clock later", FORMAT_ONE_BIT_LATER, 0, 1, false, false },
};

static int16_t left_pattern[PATTERN_FRAMES];
static int16_t right_pattern[PATTERN_FRAMES];
static uint32_t frames[CHECK_FRAMES];

static void rx_start(uint32_t route, uint32_t format, uint32_t clock) {
	ati_mm_write(W218X_AUDIO_ENABLE, 0);
	ati_mm_update(W218X_RBBM_SOFT_RESET, 0, W218X_RBBM_SOFT_RESET_AUDIO);
	ati_mm_update(W218X_RBBM_SOFT_RESET, W218X_RBBM_SOFT_RESET_AUDIO, 0);
	ati_mm_write(W218X_AUDIO_PORT2_ROUTE, W218X_AUDIO_PORT2_ROUTE_EXT_CLOCK);
	ati_mm_write(W218X_AUDIO_ROUTE_CNTL, route);

	ati_mm_write(W218X_PORT2_FORMAT, format);
	ati_mm_write(W218X_PORT2_CLOCK, clock);
	ati_mm_write(
		W218X_AUDIO_RX_BUF_SIZE,
		(BUFFER_WORDS - 1) | ((BUFFER_COUNT - 1) << W218X_AUDIO_RX_BUF_SIZE_COUNT_SHIFT)
	);
	ati_mm_write(W218X_AUDIO_RX_BUF_ADDR, RX_BUFFER);
	ati_mm_write(W218X_AUDIO_ENABLE, W218X_AUDIO_ENABLE_PORT2_EN);
}

static uint32_t route_make(uint32_t route0, uint32_t route4) {
	return W218X_AUDIO_ROUTE_CNTL_ROUTE_EN | (route0 << W218X_AUDIO_ROUTE_CNTL_ROUTE0_SHIFT) |
		(route4 << W218X_AUDIO_ROUTE_CNTL_ROUTE4_SHIFT);
}

static void tones_play(uint32_t frame_count) {
	const struct dsp_audio_pcm PCM = {
		.samples = left_pattern,
		.right_samples = right_pattern,
		.sample_count = PATTERN_FRAMES,
		.sample_rate_hz = SAMPLE_RATE_HZ,
	};
	size_t frames_played = 0;
	test_check(
		"the audio processor plays the tones",
		audio_output_play(AUDIO_OUTPUT_I2S, &PCM, frame_count, &frames_played)
	);
}

static int16_t sample_unpack(uint32_t frame, bool is_left, const struct sample_layout *layout) {
	bool is_upper = is_left != layout->swap_channels;
	uint16_t sample = is_upper ? frame >> 16 : frame;
	if (layout->swap_bytes)
		sample = (sample << 8) | (sample >> 8);
	return (int16_t) sample;
}

static uint32_t rx_count_buffers(void) {
	return ati_mm_read(W218X_AUDIO_RX_LEVEL) & W218X_AUDIO_RX_LEVEL_DONE;
}

static bool tones_find(const struct sample_layout *layout) {
	uint32_t captured = rx_count_buffers() * BUFFER_WORDS;
	for (uint32_t i = 0; i < captured; i++) {
		int16_t sample = sample_unpack(ati_read(RX_BUFFER + i * 4), true, layout);
		if (sample < SIGNAL_LEVEL && sample > -SIGNAL_LEVEL)
			continue;
		uint32_t start = i + SETTLE_FRAMES;
		if (start + CHECK_FRAMES > captured)
			return false;
		ati_read_words(RX_BUFFER + start * 4, frames, CHECK_FRAMES);
		return true;
	}
	return false;
}

static int32_t tone_check(const char *name, uint32_t period, bool is_left, const struct sample_layout *layout) {
	int32_t peak = 0;
	int32_t error = 0;
	for (uint32_t i = 0; i < CHECK_FRAMES; i++) {
		int32_t sample = sample_unpack(frames[i], is_left, layout);
		peak = MAX(peak, abs(sample));
		if (i >= period)
			error = MAX(error, abs(sample - sample_unpack(frames[i - period], is_left, layout)));
	}
	printf("# %s: peak %ld, largest difference between periods %ld\n", name, peak, error);
	test_check(name, peak >= SIGNAL_LEVEL && error <= PERIOD_TOLERANCE);
	return peak;
}

static void test_sample_rate(void) {
	test_category("Clock of the audio processor");
	rx_start(route_make(3, 3), FORMAT_ALIGNED, 0);
	tones_play(PLAY_FRAMES);
	uint32_t first = ati_mm_read(W218X_AUDIO_RX_DONE_TIME);
	ati_mm_read(W218X_AUDIO_RX_DONE_FIFO);
	uint32_t ticks = ati_mm_read(W218X_AUDIO_RX_DONE_TIME) - first;
	printf("# %lu timer ticks per buffer, %lu expected\n", ticks, (uint32_t) TICKS_PER_BUFFER);
	test_check(
		"the external word select sets the sample rate",
		test_u32_in_interval(ticks, TICKS_PER_BUFFER - TICKS_TOLERANCE, TICKS_PER_BUFFER + TICKS_TOLERANCE)
	);
}

static void test_sample_layouts(void) {
	int32_t aligned_peak = 0;
	for (size_t i = 0; i < ARRAY_SIZE(LAYOUTS); i++) {
		const struct sample_layout *layout = &LAYOUTS[i];
		test_category(layout->name);
		rx_start(route_make(3, 3), layout->format, layout->clock);
		tones_play(PLAY_FRAMES);
		if (!test_check("the tones arrive", tones_find(layout)))
			continue;
		int32_t peak = tone_check("left tone", LEFT_PERIOD, true, layout);
		tone_check("right tone", RIGHT_PERIOD, false, layout);
		if (i == 0)
			aligned_peak = peak;
		int32_t expected_peak = aligned_peak << layout->shift;
		test_check("the sample keeps its bit position", abs(peak - expected_peak) <= PERIOD_TOLERANCE * 2);
	}
}

static void test_route_gates(void) {
	static const struct {
		const char *name;
		uint32_t route0;
		uint32_t route4;
	} GATES[] = {
		{ "ROUTE0 disconnects the data", 2, 3 },
		{ "ROUTE4 disconnects the data", 3, 2 },
	};
	test_category("Route gates");
	for (size_t i = 0; i < ARRAY_SIZE(GATES); i++) {
		rx_start(route_make(GATES[i].route0, GATES[i].route4), FORMAT_ALIGNED, 0);
		tones_play(PLAY_FRAMES);
		test_check(GATES[i].name, !tones_find(&LAYOUTS[0]));
		test_check("the clock still arrives", rx_count_buffers() != 0);
	}
}

int main(void) {
	test_start("ATI audio input");
	DSP_CLC = 1 << MOD_CLC_RMC_SHIFT;
	const struct dsp_user_rom *user_rom;
	if (!test_check("audio processor starts", dsp_runtime_start(&user_rom) && audio_board_configure_clocks()))
		return test_finish();
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	if (!test_check("board I2S output configures", audio_output_configure(AUDIO_OUTPUT_I2S)))
		return test_finish();

	pcm_waveform_generate(
		left_pattern, PATTERN_FRAMES, SAMPLE_RATE_HZ, SAMPLE_RATE_HZ / LEFT_PERIOD, AMPLITUDE, PCM_WAVEFORM_TRIANGLE);
	pcm_waveform_generate(
		right_pattern, PATTERN_FRAMES, SAMPLE_RATE_HZ, SAMPLE_RATE_HZ / RIGHT_PERIOD, AMPLITUDE, PCM_WAVEFORM_TRIANGLE);

	test_category("The audio processor fades in to its volume");
	tones_play(DSP_FADE_IN_FRAMES);
	test_sample_rate();
	test_sample_layouts();
	test_route_gates();

	ati_mm_write(W218X_AUDIO_ENABLE, 0);
	test_check("board audio output stops", audio_output_stop(AUDIO_OUTPUT_I2S));
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
