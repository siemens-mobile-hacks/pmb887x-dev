#include <pmb887x.h>
#include <stopwatch.h>
#include <pmic/D1094XX.h>
#include <siemens/pasic.h>

#include "dsp/audio/board.h"
#include "dsp/runtime.h"
#include "test.h"

/* Neither tone repeats in the period of the other at 44100 Hz, so the recording check rejects a mix of both words. */
#define FIRST_WORD_HZ		1000
#define SECOND_WORD_HZ		1650
#define COMMON_PERIOD_FRAMES	882
#define DSP_FADE_IN_SECONDS	4

struct dac_route {
	uint8_t dac;
	uint8_t stereo_mux;
	uint8_t mono_mux;
	uint8_t mux_input;
	uint16_t expected_hz;
	bool inverted;
	bool has_gain;
	int gain_db;
};

/* The gain is relative to the previous tone of the same frequency. */
static const struct dac_route ROUTES[] = {
	{ .dac = 0x72, .mono_mux = 0x02, .expected_hz = FIRST_WORD_HZ },
	{ .dac = 0x72, .mono_mux = 0x01, .expected_hz = SECOND_WORD_HZ },
	{ .dac = 0x00, .mono_mux = 0x03 },
	{ .dac = 0x70, .mono_mux = 0x02, .expected_hz = FIRST_WORD_HZ },
	{ .dac = 0x72, .mono_mux = 0x03, .inverted = true },
	{ .dac = 0x72, .mono_mux = 0x01, .expected_hz = SECOND_WORD_HZ },
	{
		.dac = 0x72,
		.mono_mux = D1094XX_SWITCH_MUX_4_SECOND_WORD_MUX,
		.mux_input = D1094XX_MUX_INPUT_VALUE_SECOND_WORD,
		.expected_hz = SECOND_WORD_HZ,
		.has_gain = true,
	},
	{
		.dac = 0x72,
		.mono_mux = D1094XX_SWITCH_MUX_4_SECOND_WORD | D1094XX_SWITCH_MUX_4_SECOND_WORD_MUX,
		.mux_input = D1094XX_MUX_INPUT_VALUE_SECOND_WORD,
		.expected_hz = SECOND_WORD_HZ,
		.has_gain = true,
		.gain_db = 6,
	},
	{
		.dac = D1094XX_DAC_CONTROL_SECOND_EN,
		.stereo_mux = D1094XX_SWITCH_MUX_5_SECOND_EN,
		.mono_mux = D1094XX_SWITCH_MUX_4_SECOND_WORD | D1094XX_SWITCH_MUX_4_SECOND_WORD_MUX,
		.mux_input = D1094XX_MUX_INPUT_VALUE_SECOND_WORD,
		.expected_hz = SECOND_WORD_HZ,
		.has_gain = true,
	},
	{
		.dac = D1094XX_DAC_CONTROL_SECOND_EN,
		.stereo_mux = D1094XX_SWITCH_MUX_5_SECOND_EN,
		.mono_mux = D1094XX_SWITCH_MUX_4_FIRST_WORD | D1094XX_SWITCH_MUX_4_SECOND_WORD,
		.expected_hz = SECOND_WORD_HZ,
		.has_gain = true,
		.gain_db = -6,
	},
	{ .dac = 0x20, .mono_mux = D1094XX_SWITCH_MUX_4_FIRST_WORD | D1094XX_SWITCH_MUX_4_SECOND_WORD },
	{
		.dac = D1094XX_DAC_CONTROL_EN,
		.mono_mux = D1094XX_SWITCH_MUX_4_FIRST_WORD,
		.expected_hz = FIRST_WORD_HZ,
		.has_gain = true,
	},
};

int main(void) {
	test_start("Dialog DAC to MONO");
	DSP_CLC = 1 << MOD_CLC_RMC_SHIFT;
	const struct dsp_user_rom *rom;
	if (!test_check("DSP starts", dsp_runtime_start(&rom) && audio_board_configure_clocks()))
		return test_finish();
	if (!test_check("I2S route configured", audio_output_configure(AUDIO_OUTPUT_I2S)))
		return test_finish();

	uint32_t rate = audio_output_get_rate_hz(AUDIO_OUTPUT_I2S);
	static int16_t samples[COMMON_PERIOD_FRAMES];
	pcm_waveform_generate(samples, ARRAY_SIZE(samples), rate, FIRST_WORD_HZ, 16384, PCM_WAVEFORM_TRIANGLE);
	static int16_t right[ARRAY_SIZE(samples)];
	pcm_waveform_generate(right, ARRAY_SIZE(right), rate, SECOND_WORD_HZ, 16384, PCM_WAVEFORM_TRIANGLE);
	static int16_t inverted[ARRAY_SIZE(samples)];
	for (size_t i = 0; i < ARRAY_SIZE(inverted); i++)
		inverted[i] = -samples[i];
	struct dsp_audio_pcm pcm = {
		.samples = samples,
		.sample_count = ARRAY_SIZE(samples),
		.sample_rate_hz = rate,
	};
	if (!test_check("MONO gain set", pasic_amplifier_gain_set(PASIC_AMPLIFIER_PATH_4, 0x0F)))
		return test_finish();
	size_t frames;
	test_check("DSP fade-in passed", pasic_register_write(D1094XX_SWITCH_MUX_4, 0) &&
		audio_output_play(AUDIO_OUTPUT_I2S, &pcm, rate * DSP_FADE_IN_SECONDS, &frames));

	for (size_t i = 0; i < ARRAY_SIZE(ROUTES); i++) {
		const struct dac_route *route = &ROUTES[i];
		printf("# DAC=%02X mux5=%02X mux4=%02X input=%02X\n", route->dac, route->stereo_mux, route->mono_mux,
			route->mux_input);
		test_check("DAC route written", pasic_register_write(D1094XX_DAC_CONTROL, route->dac) &&
			pasic_register_write(D1094XX_SWITCH_MUX_5, route->stereo_mux) &&
			pasic_register_write(D1094XX_MUX_INPUT, route->mux_input) &&
			pasic_register_write(D1094XX_SWITCH_MUX_4, route->mono_mux));
		pcm.right_samples = route->inverted ? inverted : right;
		if (route->expected_hz != 0)
			test_audio_expect_tone(route->expected_hz, rate, 500);
		if (route->has_gain)
			printf("# HOST-CMD: AUDIO_GAIN min_db=%d max_db=%d\n", route->gain_db - 1, route->gain_db + 1);
		stopwatch_msleep_wd(300);
		test_check("DSP consumed the PCM block", audio_output_play(AUDIO_OUTPUT_I2S, &pcm, rate / 2, &frames));
	}
	test_check("I2S stopped", audio_output_stop(AUDIO_OUTPUT_I2S));
	return test_finish();
}
