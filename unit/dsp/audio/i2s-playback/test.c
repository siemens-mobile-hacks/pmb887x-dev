#include <pmb887x.h>

#include "dsp/audio/board.h"
#include "dsp/audio/tone.h"
#include "dsp/runtime.h"
#include "test.h"

#ifdef BOARD_GPU_TYPE_W218X
#include "ati/common/ati.h"
#endif

static const struct audio_tone TONES[] = {
	{ PCM_WAVEFORM_TRIANGLE, 440, 3000 },
	{ PCM_WAVEFORM_SAWTOOTH, 220, 3000 },
	{ PCM_WAVEFORM_SQUARE, 1000, 3000 },
	{ PCM_WAVEFORM_TRIANGLE, 3000, 3000 },
};

#ifdef BOARD_GPU_TYPE_W218X
/* The graphics chip sits between the audio processor and the PMIC and passes nothing after power-up. */
static bool audio_path_open(void) {
	if (!ati_power_on())
		return false;
	ati_mm_write(W218X_AUDIO_PORT0_ROUTE, 1U << W218X_AUDIO_PORT0_ROUTE_SRC_SEL_SHIFT);
	ati_mm_write(W218X_AUDIO_PORT1_ROUTE, W218X_AUDIO_PORT1_ROUTE_EXT_CLOCK);
	ati_mm_write(W218X_AUDIO_PORT2_ROUTE, 2U << W218X_AUDIO_PORT2_ROUTE_SRC_SEL_SHIFT);
	ati_mm_write(
		W218X_AUDIO_ROUTE_CNTL,
		W218X_AUDIO_ROUTE_CNTL_ROUTE_EN | (1U << W218X_AUDIO_ROUTE_CNTL_ROUTE0_SHIFT) |
			(1U << W218X_AUDIO_ROUTE_CNTL_ROUTE4_SHIFT) | (2U << W218X_AUDIO_ROUTE_CNTL_ROUTE6_SHIFT)
	);
	return true;
}
#endif

int main(void) {
	test_start("DSP runtime I2S playback test");
	printf("# CGU before DSP start: OSC=%08lX CON0=%08lX CON1=%08lX CON2=%08lX STAT=%08lX\n",
		CGU_OSC, CGU_CON0, CGU_CON1, CGU_CON2, CGU_STAT);
	DSP_CLC = 1 << MOD_CLC_RMC_SHIFT;

	test_category("Original User ROM PCM playback through the board I2S route");
	const struct dsp_user_rom *user_rom;
	bool runtime_started = dsp_runtime_start(&user_rom);
	bool clocks_ready = runtime_started && audio_board_configure_clocks();
	if (!test_check("platform User ROM and board clocks start for PCM playback", clocks_ready))
		return test_finish();
	if (!test_check("board audio driver supports the DSP Mask ROM",
		audio_board_has_mask_rom(user_rom->mask_id))) {
		return test_finish();
	}

	printf("# Board: %s\n", audio_board_get_name());
#ifdef BOARD_GPU_TYPE_W218X
	if (!test_check("the graphics chip passes the audio to the PMIC", audio_path_open()))
		return test_finish();
#endif
	if (!test_check("board I2S output configures through the original firmware route",
		audio_output_configure(AUDIO_OUTPUT_I2S))) {
		return test_finish();
	}
	for (size_t i = 0; i < ARRAY_SIZE(TONES); i++) {
		test_check("PCM tone traverses the original firmware I2S route",
			audio_tone_play(AUDIO_OUTPUT_I2S, &TONES[i]));
	}
	test_check("board audio driver completes PCM playback",
		audio_output_stop(AUDIO_OUTPUT_I2S));

	return test_finish();
}
