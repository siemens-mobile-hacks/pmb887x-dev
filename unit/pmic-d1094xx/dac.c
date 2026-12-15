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

struct dac_route {
	uint8_t dac;
	uint8_t mux;
	uint16_t expected_hz;
	bool inverted;
};

static const struct dac_route ROUTES[] = {
	{ 0x72, 0x02, FIRST_WORD_HZ, false },
	{ 0x72, 0x01, SECOND_WORD_HZ, false },
	{ 0x00, 0x03, 0, false },
	{ 0x70, 0x02, FIRST_WORD_HZ, false },
	{ 0x72, 0x03, 0, true },
	{ 0x72, 0x01, SECOND_WORD_HZ, false },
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

	for (size_t i = 0; i < ARRAY_SIZE(ROUTES); i++) {
		const struct dac_route *route = &ROUTES[i];
		printf("# DAC=%02X mux=%02X\n", route->dac, route->mux);
		test_check("DAC route written", pasic_register_write(D1094XX_DAC_CONTROL, route->dac) &&
			pasic_register_write(D1094XX_SWITCH_MUX_4, route->mux));
		pcm.right_samples = route->inverted ? inverted : right;
		if (route->expected_hz != 0)
			test_audio_expect_tone(route->expected_hz, rate, 500);
		stopwatch_msleep_wd(300);
		test_check("DSP consumed the PCM block", audio_output_play(AUDIO_OUTPUT_I2S, &pcm, rate / 2, &frames));
	}
	test_check("I2S stopped", audio_output_stop(AUDIO_OUTPUT_I2S));
	return test_finish();
}
