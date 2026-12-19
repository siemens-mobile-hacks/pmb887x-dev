#include <math.h>
#include <pmb887x.h>
#include <stopwatch.h>

#include "dsp/audio/board.h"
#include "dsp/audio/level.h"
#include "dsp/audio/recorder.h"
#include "dsp/runtime.h"
#include "test.h"

#define TONE_HZ				1000
/* Measured on CX75: the recording route compresses above about -20 dBFS. */
#define LOUD_TONE_DB		-16
#define SOFT_TONE_DB		-36
#define SETTLE_MS			480
#define MEASURE_MS			800
#define TONE_MS				(SETTLE_MS + MEASURE_MS + 200)
#define MIN_TONE_RISE_DB	20.0f
#define STEP_TOLERANCE_DB	3.0f
#define SINE_CREST_DB		3.01f
#define PURITY_TOLERANCE_DB	1.0f

#if defined(BOARD_AUDIO_SCRIPT) || defined(BOARD_PLATFORM_APOXI)
static int16_t samples[MEASURE_MS * DSP_RECORDER_SAMPLE_RATE_HZ / 1000];
static const struct dsp_recorder *recorder;

static size_t recording_get_block_count(uint32_t duration_ms) {
	return duration_ms * DSP_RECORDER_SAMPLE_RATE_HZ / 1000 / dsp_recorder_get_block_frames(recorder);
}

static bool recording_read(size_t block_count) {
	size_t block_frames = dsp_recorder_get_block_frames(recorder);
	if (block_count * block_frames > ARRAY_SIZE(samples))
		return false;

	for (size_t i = 0; i < block_count; i++) {
		if (!dsp_recorder_read(recorder, &samples[i * block_frames]))
			return false;
		test_watchdog_reset();
	}
	return true;
}

static bool recording_measure(const char *name, struct audio_level *level, uint32_t *elapsed_ms) {
	size_t block_count = recording_get_block_count(MEASURE_MS);
	size_t frames = block_count * dsp_recorder_get_block_frames(recorder);

	stopwatch_t start = stopwatch_get();
	if (!recording_read(block_count))
		return false;
	*elapsed_ms = stopwatch_elapsed_ms(start);

	*level = audio_level_measure(samples, frames, DSP_RECORDER_SAMPLE_RATE_HZ, TONE_HZ);
	printf("# %s: %lu frames in %lu ms,", name, (uint32_t) frames, *elapsed_ms);
	audio_level_print_db(" 1 kHz tone ", level->tone_dbfs);
	audio_level_print_db("FS, RMS without DC ", level->rms_dbfs);
	printf("FS, DC offset %ld\n", (long) level->dc_offset);
	return true;
}

static bool tone_measure(const char *name, int level_db, struct audio_level *level) {
	uint32_t elapsed_ms;

	test_audio_play_tone(TONE_HZ, TONE_MS, level_db);
	if (!recording_read(recording_get_block_count(SETTLE_MS)))
		return false;
	if (!recording_measure(name, level, &elapsed_ms))
		return false;
	return recording_read(recording_get_block_count(SETTLE_MS));
}
#endif

int main(void) {
	test_start("DSP runtime microphone recording test");
#if !defined(BOARD_AUDIO_SCRIPT) && !defined(BOARD_PLATFORM_APOXI)
	test_skip("PCM recording through the board microphone route", "the board has no audio script or DSP recorder");
#else
	DSP_CLC = 1 << MOD_CLC_RMC_SHIFT;

	test_category("Original User ROM PCM recording through the board microphone route");
	const struct dsp_user_rom *user_rom;
	bool runtime_started = dsp_runtime_start(&user_rom);
	bool clocks_ready = runtime_started && audio_board_configure_clocks();
	if (!test_check("platform User ROM and board clocks start for recording", clocks_ready))
		return test_finish();
	if (!test_check("board audio driver supports the DSP Mask ROM",
		audio_board_has_mask_rom(user_rom->mask_id))) {
		return test_finish();
	}
	recorder = user_rom->recorder;
	if (recorder == NULL) {
		test_skip("PCM recording through the board microphone route", "the DSP User ROM has no known recorder");
		return test_finish();
	}

	printf("# Board: %s\n", audio_board_get_name());
	bool started = audio_input_start(AUDIO_INPUT_MICROPHONE, recorder);
	if (!test_check("original firmware starts the PCM recorder on the microphone route", started))
		return test_finish();
	if (!test_check("recorder delivers the first blocks", recording_read(recording_get_block_count(SETTLE_MS))))
		return test_finish();

	struct audio_level quiet;
	uint32_t quiet_ms;
	bool quiet_measured = recording_measure("quiet room", &quiet, &quiet_ms);
	if (!test_check("recorder delivers blocks without the host tone", quiet_measured))
		return test_finish();
	uint32_t expected_ms = recording_get_block_count(MEASURE_MS) * dsp_recorder_get_block_frames(recorder) * 1000 /
		DSP_RECORDER_SAMPLE_RATE_HZ;
	test_check("recorder delivers blocks at the 8 kHz sample rate",
		test_u32_in_interval(quiet_ms, expected_ms * 98 / 100, expected_ms * 102 / 100));

	test_category("Host tone through the microphone");
	struct audio_level loud;
	struct audio_level soft;
	if (!test_check("recorder delivers blocks with the loud host tone", tone_measure("loud tone", LOUD_TONE_DB, &loud)))
		return test_finish();
	if (!test_check("recorder delivers blocks with the soft host tone", tone_measure("soft tone", SOFT_TONE_DB, &soft)))
		return test_finish();

	float rise_db = loud.tone_dbfs - quiet.tone_dbfs;
	float step_db = loud.tone_dbfs - soft.tone_dbfs;
	audio_level_print_db("# loud tone above the quiet room: ", rise_db);
	audio_level_print_db(", loud over soft: ", step_db);
	printf(" for a %d dB host step\n", LOUD_TONE_DB - SOFT_TONE_DB);
	float sine_power = powf(10.0f, (loud.tone_dbfs - SINE_CREST_DB) / 10.0f);
	float room_power = powf(10.0f, quiet.rms_dbfs / 10.0f);
	float excess_db = loud.rms_dbfs - 10.0f * log10f(sine_power + room_power);
	audio_level_print_db("# loud tone RMS above a pure 1 kHz sine and the quiet room: ", excess_db);
	printf("\n");
	test_check("microphone picks up the host tone", rise_db >= MIN_TONE_RISE_DB);
	test_check("recorded level follows the host level linearly",
		fabsf(step_db - (LOUD_TONE_DB - SOFT_TONE_DB)) <= STEP_TOLERANCE_DB);
	test_check("loud host tone is recorded as a clean 1 kHz sine over the room noise", excess_db <= PURITY_TOLERANCE_DB);

	test_check("recorder stops", audio_input_stop());
#endif
	return test_finish();
}
