#include <pmb887x.h>

#include "ati/common/ati.h"
#include "dsp/audio/board.h"
#include "dsp/audio/level.h"
#include "dsp/audio/recorder.h"
#include "dsp/runtime.h"
#include "test.h"

#define TONE_HZ 1000
#define TONE_LEVEL_DB -30
#define SETTLE_MS 480
#define MEASURE_MS 400
#define TONE_MS (SETTLE_MS + MEASURE_MS + 200)
/* The ADC of the audio chip is silent for about 0.7 s after its clock appears. */
#define ADC_START_MS 1500
#define MIN_TONE_RISE_DB 20.0f
#define SOURCE_AUDIO_CHIP 1U
#define GATE_TO_HOST_1 (2U << W218X_AUDIO_ROUTE_CNTL_ROUTE0_SHIFT)
#define GATE_AUDIO_CHIP_DATA (1U << W218X_AUDIO_ROUTE_CNTL_ROUTE6_SHIFT)
#define GATES_ALL (W218X_AUDIO_ROUTE_CNTL_ROUTE0 | W218X_AUDIO_ROUTE_CNTL_ROUTE4 | W218X_AUDIO_ROUTE_CNTL_ROUTE6)

static int16_t samples[MEASURE_MS * DSP_RECORDER_SAMPLE_RATE_HZ / 1000];
static const struct dsp_recorder *recorder;

static bool recording_read(size_t block_count) {
	size_t block_frames = dsp_recorder_get_block_frames(recorder);
	size_t buffer_blocks = ARRAY_SIZE(samples) / block_frames;
	for (size_t i = 0; i < block_count; i++) {
		if (!dsp_recorder_read(recorder, &samples[(i % buffer_blocks) * block_frames]))
			return false;
		test_watchdog_reset();
	}
	return true;
}

static size_t recording_get_block_count(uint32_t duration_ms) {
	return duration_ms * DSP_RECORDER_SAMPLE_RATE_HZ / 1000 / dsp_recorder_get_block_frames(recorder);
}

static bool tone_measure(const char *name, float *tone_dbfs) {
	size_t block_count = recording_get_block_count(MEASURE_MS);
	if (!recording_read(recording_get_block_count(SETTLE_MS)) || !recording_read(block_count))
		return false;
	size_t sample_count = block_count * dsp_recorder_get_block_frames(recorder);
	struct audio_level level = audio_level_measure(samples, sample_count, DSP_RECORDER_SAMPLE_RATE_HZ, TONE_HZ);
	printf("# %s:", name);
	audio_level_print_db(" tone ", level.tone_dbfs);
	audio_level_print_db(", RMS ", level.rms_dbfs);
	printf("\n");
	*tone_dbfs = level.tone_dbfs;
	return true;
}

static bool route_start(uint32_t gates) {
	ati_soft_reset();
	ati_mm_write(W218X_AUDIO_PORT2_ROUTE, W218X_AUDIO_PORT2_ROUTE_EXT_CLOCK);
	ati_mm_write(W218X_AUDIO_PORT1_ROUTE, W218X_AUDIO_PORT1_ROUTE_EXT_CLOCK);
	ati_mm_write(W218X_AUDIO_PORT0_ROUTE, SOURCE_AUDIO_CHIP << W218X_AUDIO_PORT0_ROUTE_SRC_SEL_SHIFT);
	ati_mm_write(W218X_AUDIO_ROUTE_CNTL, W218X_AUDIO_ROUTE_CNTL_ROUTE_EN | gates);
	ati_mm_write(W218X_AUDIO_CLK_CNTL, 0);
	return recording_read(recording_get_block_count(ADC_START_MS));
}

static void test_microphone(void) {
	static const struct {
		const char *name;
		uint32_t gates;
		bool open;
	} ROUTES[] = {
		{ "the tone reaches the processor", GATES_ALL, true },
		{ "no tone with ROUTE6 bit 6 off", GATES_ALL & ~GATE_AUDIO_CHIP_DATA, false },
		{ "no tone with ROUTE0 bit 1 off", GATES_ALL & ~GATE_TO_HOST_1, false },
	};
	float silence_dbfs;
	test_category("Microphone tone through the ATI");
	if (!test_check("silence is recorded", route_start(GATES_ALL) && tone_measure("silence", &silence_dbfs)))
		return;
	for (size_t i = 0; i < ARRAY_SIZE(ROUTES); i++) {
		float tone_dbfs;
		bool started = route_start(ROUTES[i].gates);
		test_audio_play_tone(TONE_HZ, TONE_MS, TONE_LEVEL_DB);
		if (!test_check("the route is recorded", started && tone_measure(ROUTES[i].name, &tone_dbfs)))
			return;
		test_check(ROUTES[i].name, (tone_dbfs >= silence_dbfs + MIN_TONE_RISE_DB) == ROUTES[i].open);
		recording_read(recording_get_block_count(TONE_MS - SETTLE_MS - MEASURE_MS));
	}
}

int main(void) {
	test_start("Microphone through the ATI");
	DSP_CLC = 1 << MOD_CLC_RMC_SHIFT;
	const struct dsp_user_rom *user_rom;
	if (!test_check("DSP starts", dsp_runtime_start(&user_rom) && audio_board_configure_clocks()))
		return test_finish();
	recorder = user_rom->recorder;
	if (!test_check("the DSP has a recorder", recorder != NULL))
		return test_finish();
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	if (!test_check("recording starts", audio_input_start(AUDIO_INPUT_MICROPHONE, recorder)))
		return test_finish();
	test_microphone();
	ati_soft_reset();
	test_check("recording stops", audio_input_stop());
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
