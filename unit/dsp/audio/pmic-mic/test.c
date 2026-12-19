#include <math.h>
#include <pmb887x.h>
#include <stopwatch.h>
#include <gen/peripheral/pmic/D1094XX.h>
#include <siemens/pasic.h>

#include "dsp/audio/board.h"
#include "dsp/audio/level.h"
#include "dsp/audio/recorder.h"
#include "dsp/runtime.h"
#include "test.h"

#define TONE_HZ				1000
/* Measured on CX75: the recording route compresses above about -20 dBFS; the strongest gain here stays below. */
#define TONE_LEVEL_DB		-36
#define SETTLE_MS			480
#define MEASURE_MS			800
#define TONE_MS				(SETTLE_MS + MEASURE_MS + 200)
#define MIN_TONE_RISE_DB	20.0f
#define GAIN_TOLERANCE_DB	1.5f
#define KEEP_TOLERANCE_DB	3.0f
#define MIN_CUT_DB			20.0f
#define PP_GAIN_STEP_DB		6
#define PP_GAIN_MAX			4
#define ROUTE_GAIN_STEP_DB	3
#define ROUTE_GAIN_MAX		8

#if defined(BOARD_AUDIO_SCRIPT) && defined(BOARD_PMIC_TYPE_D1094XX) && !defined(BOARD_MICROPHONE_PORT_OUT_DSP)
#define PP_PATHS_EN		(D1094XX_PP_AMPLIFIER_1_PATH_1_EN | D1094XX_PP_AMPLIFIER_1_PATH_2_EN)

struct route_change {
	const char *name;
	uint8_t reg;
	uint8_t mask;
	uint8_t value;
	bool keeps_signal;
};

/* Measured on CX75 against the firmware recording route: 48=CC 49=22 4A=03 4B=50, MICBIAS on. */
static const struct route_change ROUTE_CHANGES[] = {
	{ "the microphone needs the first push-pull path", D1094XX_PP_AMPLIFIER_1,
		D1094XX_PP_AMPLIFIER_1_PATH_1_EN, 0, false },
	{ "the microphone does not need the second path input", D1094XX_SWITCH_MUX_1,
		D1094XX_SWITCH_MUX_1_PATH_2_INPUT, 0, true },
	{ "the first path input selects MIC1", D1094XX_SWITCH_MUX_1, D1094XX_SWITCH_MUX_1_PATH_1_INPUT, 0, false },
	{ "ADC_CONTROL bit 4 does not enable the ADC", D1094XX_ADC_CONTROL, 0xFF, 0x10, false },
	{ "ADC_CONTROL.EN enables the ADC", D1094XX_ADC_CONTROL, 0xFF, D1094XX_ADC_CONTROL_EN, true },
};

static const uint8_t ROUTE_REGISTERS[] = {
	D1094XX_PP_AMPLIFIER_1, D1094XX_SWITCH_MUX_1, D1094XX_PP_ROUTE_1, D1094XX_ADC_CONTROL, D1094XX_SWITCH_MUX_2,
	D1094XX_SUPPLY_ENABLE_2,
};

static int16_t samples[MEASURE_MS * DSP_RECORDER_SAMPLE_RATE_HZ / 1000];
static const struct dsp_recorder *recorder;
static uint8_t route_values[ARRAY_SIZE(ROUTE_REGISTERS)];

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

static bool route_save(void) {
	printf("# Recording route registers:");
	for (size_t i = 0; i < ARRAY_SIZE(ROUTE_REGISTERS); i++) {
		if (!pasic_register_read(ROUTE_REGISTERS[i], &route_values[i]))
			return false;
		printf(" %02X=%02X", ROUTE_REGISTERS[i], route_values[i]);
	}
	printf("\n");
	return true;
}

static bool route_restore(void) {
	for (size_t i = 0; i < ARRAY_SIZE(ROUTE_REGISTERS); i++) {
		if (!pasic_register_write(ROUTE_REGISTERS[i], route_values[i]))
			return false;
	}
	return true;
}

static uint8_t route_get_value(uint8_t reg) {
	for (size_t i = 0; i < ARRAY_SIZE(ROUTE_REGISTERS); i++) {
		if (ROUTE_REGISTERS[i] == reg)
			return route_values[i];
	}
	return 0;
}

static bool tone_measure(const char *name, bool tone, struct audio_level *level) {
	if (tone)
		test_audio_play_tone(TONE_HZ, TONE_MS, TONE_LEVEL_DB);

	size_t block_count = recording_get_block_count(MEASURE_MS);
	bool recorded = recording_read(recording_get_block_count(SETTLE_MS)) && recording_read(block_count);
	if (recorded) {
		size_t frames = block_count * dsp_recorder_get_block_frames(recorder);
		*level = audio_level_measure(samples, frames, DSP_RECORDER_SAMPLE_RATE_HZ, TONE_HZ);
		printf("# %s:", name);
		audio_level_print_db(" 1 kHz tone ", level->tone_dbfs);
		audio_level_print_db("FS, RMS without DC ", level->rms_dbfs);
		printf("FS\n");
	}
	if (tone)
		recorded = recording_read(recording_get_block_count(SETTLE_MS)) && recorded;
	return recorded;
}

static bool register_measure(const char *name, uint8_t reg, uint8_t value, struct audio_level *level) {
	if (!pasic_register_write(reg, value))
		return false;
	bool measured = tone_measure(name, true, level);
	return route_restore() && measured;
}

static bool level_measure_check(const char *name, bool measured, const struct audio_level *level,
	float reference_dbfs, float *change_db) {
	char check[112];

	snprintf(check, sizeof(check), "%s: recorder delivers blocks", name);
	if (!test_check(check, measured))
		return false;
	*change_db = level->tone_dbfs - reference_dbfs;
	audio_level_print_db("# change against the recording route: ", *change_db);
	printf("\n");
	return true;
}

static void gain_check(const char *name, uint8_t reg, uint8_t value, int expected_db, float reference_dbfs) {
	struct audio_level level;
	float change_db;

	bool measured = register_measure(name, reg, value, &level);
	if (!level_measure_check(name, measured, &level, reference_dbfs, &change_db))
		return;
	char check[112];
	snprintf(check, sizeof(check), "%s changes the microphone level by %+d dB", name, expected_db);
	test_check(check, fabsf(change_db - expected_db) <= GAIN_TOLERANCE_DB);
}

static void test_push_pull_gain(float reference_dbfs) {
	int route_code = route_get_value(D1094XX_PP_AMPLIFIER_1) & D1094XX_PP_AMPLIFIER_1_PATH_1_GAIN;

	test_category("PP_AMPLIFIER_1 gain, 6 dB per code");
	for (int code = 0; code <= PP_GAIN_MAX; code++) {
		if (code == route_code)
			continue;
		char name[48];
		uint8_t value = PP_PATHS_EN |
			(code << D1094XX_PP_AMPLIFIER_1_PATH_1_GAIN_SHIFT) |
			(code << D1094XX_PP_AMPLIFIER_1_PATH_2_GAIN_SHIFT);
		snprintf(name, sizeof(name), "PP_AMPLIFIER_1 gain code %d", code);
		gain_check(name, D1094XX_PP_AMPLIFIER_1, value, (code - route_code) * PP_GAIN_STEP_DB, reference_dbfs);
	}
}

static void test_route_gain(float reference_dbfs) {
	int route_code = route_get_value(D1094XX_PP_ROUTE_1) & D1094XX_PP_ROUTE_1_VALUE;

	test_category("PP_ROUTE_1 gain, 3 dB per code");
	for (int code = 0; code <= ROUTE_GAIN_MAX; code++) {
		if (code == route_code)
			continue;
		char name[48];
		snprintf(name, sizeof(name), "PP_ROUTE_1 gain code %d", code);
		gain_check(name, D1094XX_PP_ROUTE_1, code, (code - route_code) * ROUTE_GAIN_STEP_DB, reference_dbfs);
	}
}

static void signal_check(const char *name, bool measured, const struct audio_level *level, bool keeps_signal,
	float reference_dbfs) {
	float change_db;

	if (!level_measure_check(name, measured, level, reference_dbfs, &change_db))
		return;
	if (keeps_signal)
		test_check(name, fabsf(change_db) <= KEEP_TOLERANCE_DB);
	else
		test_check(name, change_db <= -MIN_CUT_DB);
}

static void test_routing(float reference_dbfs) {
	test_category("Microphone input, ADC and bias");
	for (size_t i = 0; i < ARRAY_SIZE(ROUTE_CHANGES); i++) {
		const struct route_change *change = &ROUTE_CHANGES[i];
		uint8_t value = (route_get_value(change->reg) & ~change->mask) | change->value;
		struct audio_level level;
		bool measured = register_measure(change->name, change->reg, value, &level);
		signal_check(change->name, measured, &level, change->keeps_signal, reference_dbfs);
	}

	static const char MICBIAS_NAME[] = "the microphone needs MICBIAS";
	struct audio_level level;
	bool measured = pasic_micbias_set(false) && tone_measure(MICBIAS_NAME, true, &level);
	measured = route_restore() && measured;
	signal_check(MICBIAS_NAME, measured, &level, false, reference_dbfs);
}

#endif

int main(void) {
	test_start("DSP PMIC microphone ADC");
#if !defined(BOARD_AUDIO_SCRIPT) || !defined(BOARD_PMIC_TYPE_D1094XX) || defined(BOARD_MICROPHONE_PORT_OUT_DSP)
	test_skip("PMIC microphone ADC", "the board microphone is not on the PMIC ADC");
#else
	DSP_CLC = 1 << MOD_CLC_RMC_SHIFT;

	const struct dsp_user_rom *user_rom;
	bool runtime_started = dsp_runtime_start(&user_rom);
	bool clocks_ready = runtime_started && audio_board_configure_clocks();
	if (!test_check("platform User ROM and board clocks start for recording", clocks_ready))
		return test_finish();
	recorder = user_rom->recorder;
	if (!test_check("the DSP User ROM has a recorder", recorder != NULL))
		return test_finish();
	bool started = audio_input_start(AUDIO_INPUT_MICROPHONE, recorder);
	if (!test_check("original firmware starts the recorder on the microphone route", started))
		return test_finish();
	if (!test_check("recorder delivers the first blocks", recording_read(recording_get_block_count(SETTLE_MS))))
		return test_finish();
	if (!test_check("PMIC returns the recording route registers", route_save()))
		return test_finish();

	test_category("Microphone through the PMIC ADC");
	struct audio_level quiet;
	struct audio_level reference;
	if (!test_check("recorder delivers blocks without the host tone", tone_measure("quiet room", false, &quiet)))
		return test_finish();
	if (!test_check("recorder delivers blocks with the host tone", tone_measure("recording route", true, &reference)))
		return test_finish();
	test_check("microphone picks up the host tone", reference.tone_dbfs - quiet.tone_dbfs >= MIN_TONE_RISE_DB);

	test_push_pull_gain(reference.tone_dbfs);
	test_route_gain(reference.tone_dbfs);
	test_routing(reference.tone_dbfs);

	test_check("recorder stops", audio_input_stop());
#endif
	return test_finish();
}
