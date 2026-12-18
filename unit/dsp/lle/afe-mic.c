#include <math.h>
#include <pmb887x.h>
#include <stopwatch.h>
#include <gen/dsp.h>

#include "dsp/audio/level.h"
#include "dsp/dsp-hw.h"
#include "test.h"

#ifdef PMB8875
#include "afe-mic-8875.inc"
#define DSP_AFE_MIC_IMAGE DSP_AFE_MIC_8875
#else
#include "afe-mic-8876.inc"
#define DSP_AFE_MIC_IMAGE DSP_AFE_MIC_8876
#endif

#define RUNNING_MARKER		0x1111
#define REQUEST_OFFSET		0x0020
#define FINISHED_OFFSET		0x0021
#define VTXCTRL_OFFSET		0x0022
#define SKIP_OFFSET			0x0023
#define COUNT_OFFSET		0x0024
#define BCON_OFFSET			0x0025
#define SAMPLES_OFFSET		0x0100
#define SAMPLE_COUNT		1024
#define SETTLE_MS			300
#define TONE_GAP_MS			400
#define TONE_HZ				1000
#define TONE_LEVEL_DB		-16
#define GAIN_TOLERANCE_DB	1.5f
#define MIN_TONE_RISE_DB	20.0f
#define MIN_INPUT_DROP_DB	30.0f

#define BCON_TX_8_KHZ	(TEAK_AFE_BCON_MODE | TEAK_AFE_BCON_RXSTART | TEAK_AFE_BCON_TXSTART)
#define BCON_TX_16_KHZ	(BCON_TX_8_KHZ | TEAK_AFE_BCON_TXRATE_KHZ_16)
#ifdef TEAK_AFE_VTXCTRL_VMIC
#define VTX_INPUT_ON	TEAK_AFE_VTXCTRL_VMIC_VOLT_2_2
#define VTX_GAIN_24_DB	TEAK_AFE_VTXCTRL_TXGAIN3
#define INPUT_OFF_NAME	"MIC1 without supply"
#else
#define VTX_INPUT_ON	TEAK_AFE_VTXCTRL_TXINEN
#define VTX_GAIN_24_DB	(4 << TEAK_AFE_VTXCTRL_TXGAIN_SHIFT)
#define INPUT_OFF_NAME	"MIC1 without TXINEN"
#endif
#define VTX_MIC1		(TEAK_AFE_VTXCTRL_TXMODE_TALK | TEAK_AFE_VTXCTRL_TXINSEL_MIC1 | VTX_INPUT_ON)
#define VTX_MIC2		(TEAK_AFE_VTXCTRL_TXMODE_TALK | TEAK_AFE_VTXCTRL_TXINSEL_MIC2 | VTX_INPUT_ON)

struct capture {
	const char *name;
	uint16_t bcon;
	uint16_t vtxctrl;
	bool tone;
};

struct gain_stage {
	const char *name;
	uint16_t value;
	float gain_db;
};

#ifdef TEAK_AFE_VTXCTRL_TXGAIN0
/* PMB7870 AFE_VTXCTRL: the TXGAIN bits switch on 3, 6, 12 and 24 dB stages. */
static const struct gain_stage GAIN_STAGES[] = {
	{ "TXGAIN0", TEAK_AFE_VTXCTRL_TXGAIN0, 3 },
	{ "TXGAIN1", TEAK_AFE_VTXCTRL_TXGAIN1, 6 },
	{ "TXGAIN2", TEAK_AFE_VTXCTRL_TXGAIN2, 12 },
	{ "TXGAIN3", TEAK_AFE_VTXCTRL_TXGAIN3, 24 },
};
#else
/* Measured on VS7, and the VS7 firmware VB_ON driver writes TXGAIN as a code: 6 dB per step. */
static const struct gain_stage GAIN_STAGES[] = {
	{ "TXGAIN 1", 1 << TEAK_AFE_VTXCTRL_TXGAIN_SHIFT, 6 },
	{ "TXGAIN 2", 2 << TEAK_AFE_VTXCTRL_TXGAIN_SHIFT, 12 },
	{ "TXGAIN 4", 4 << TEAK_AFE_VTXCTRL_TXGAIN_SHIFT, 24 },
};
#endif

static uint16_t request_id;

static int16_t samples[SAMPLE_COUNT];

static uint32_t capture_rate_hz(const struct capture *capture) {
	return (capture->bcon & TEAK_AFE_BCON_TXRATE) == TEAK_AFE_BCON_TXRATE_KHZ_16 ? 16000 : 8000;
}

static bool capture_execute(const struct capture *capture, struct audio_level *level) {
	uint32_t rate_hz = capture_rate_hz(capture);

	if (capture->tone)
		test_audio_play_tone(TONE_HZ, SETTLE_MS + SAMPLE_COUNT * 1000 / rate_hz + 200, TONE_LEVEL_DB);
	dsp_hw_shared_memory[VTXCTRL_OFFSET] = capture->vtxctrl;
	dsp_hw_shared_memory[BCON_OFFSET] = capture->bcon;
	dsp_hw_shared_memory[SKIP_OFFSET] = rate_hz * SETTLE_MS / 1000;
	dsp_hw_shared_memory[COUNT_OFFSET] = SAMPLE_COUNT;
	dsp_hw_shared_memory[REQUEST_OFFSET] = ++request_id;
	bool finished = dsp_hw_wait_shared(FINISHED_OFFSET, request_id, 1000);
	if (capture->tone)
		stopwatch_msleep_wd(TONE_GAP_MS);
	if (!finished)
		return false;

	for (size_t i = 0; i < SAMPLE_COUNT; i++)
		samples[i] = (int16_t) dsp_hw_shared_memory[SAMPLES_OFFSET + i];
	*level = audio_level_measure(samples, SAMPLE_COUNT, rate_hz, TONE_HZ);
	printf("# %s: VTXCTRL=%04X BCON=%04X,", capture->name, capture->vtxctrl, capture->bcon);
	audio_level_print_db(" 1 kHz tone ", level->tone_dbfs);
	audio_level_print_db("FS, RMS without DC ", level->rms_dbfs);
	printf("FS, DC offset %ld, first samples %04X %04X %04X %04X\n", (long) level->dc_offset,
		(uint16_t) samples[0], (uint16_t) samples[1], (uint16_t) samples[2], (uint16_t) samples[3]);
	return true;
}

static bool capture_check(const struct capture *capture, struct audio_level *level) {
	char name[96];

	snprintf(name, sizeof(name), "%s: DSP captures the transmit ring", capture->name);
	return test_check(name, capture_execute(capture, level));
}

static void test_gain_stages(const struct audio_level *reference) {
	test_category("Microphone amplifier gain stages");
	for (size_t i = 0; i < ARRAY_SIZE(GAIN_STAGES); i++) {
		const struct gain_stage *stage = &GAIN_STAGES[i];
		struct capture capture = { stage->name, BCON_TX_8_KHZ, VTX_MIC1 | stage->value, true };
		struct audio_level level;
		if (!capture_check(&capture, &level))
			continue;

		char name[96];
		float gain_db = level.tone_dbfs - reference->tone_dbfs;
		audio_level_print_db("# measured gain ", gain_db);
		printf("\n");
		snprintf(name, sizeof(name), "%s raises the microphone level by %d dB", stage->name, (int) stage->gain_db);
		test_check(name, fabsf(gain_db - stage->gain_db) <= GAIN_TOLERANCE_DB);
	}
}

/*
 * Measured at 24 dB gain: MIC2 without a headset is 38 dB (E71) and 63 dB (VS7) below MIC1,
 * MIC1 without supply 63 dB (E71), MIC1 without TXINEN 53 dB (VS7).
 */
static void test_input_selection(void) {
	static const struct capture REFERENCE = { "MIC1", BCON_TX_8_KHZ, VTX_MIC1 | VTX_GAIN_24_DB, true };
	static const struct capture CAPTURES[] = {
		{ "MIC2 without a headset", BCON_TX_8_KHZ, VTX_MIC2 | VTX_GAIN_24_DB, true },
		{ INPUT_OFF_NAME, BCON_TX_8_KHZ,
			TEAK_AFE_VTXCTRL_TXMODE_TALK | TEAK_AFE_VTXCTRL_TXINSEL_MIC1 | VTX_GAIN_24_DB, true },
	};

	test_category("Microphone input and supply selection");
	struct audio_level reference;
	if (!capture_check(&REFERENCE, &reference))
		return;
	for (size_t i = 0; i < ARRAY_SIZE(CAPTURES); i++) {
		const struct capture *capture = &CAPTURES[i];
		struct audio_level level;
		if (!capture_check(capture, &level))
			continue;

		char name[96];
		float drop_db = reference.tone_dbfs - level.tone_dbfs;
		audio_level_print_db("# below MIC1: ", drop_db);
		printf("\n");
		snprintf(name, sizeof(name), "%s does not pick up the host tone", capture->name);
		test_check(name, drop_db >= MIN_INPUT_DROP_DB);
	}
}

int main(void) {
	test_start("DSP AFE microphone input");
	DSP_CLC = 1 << MOD_CLC_RMC_SHIFT;

	if (!test_check("Mask ROM boot dispatcher becomes ready", dsp_hw_reset()))
		return test_finish();
	DSP_COM_CLEAR = UINT16_MAX;
	if (!test_check("boot commands load the AFE capture runner",
		dsp_hw_load_image(DSP_AFE_MIC_IMAGE, sizeof(DSP_AFE_MIC_IMAGE)))) {
		return test_finish();
	}
	if (!test_check("BRANCH starts the AFE capture runner", dsp_hw_branch(DSP_HW_STARTUP_ADDRESS)))
		return test_finish();
	if (!test_check("AFE capture runner waits for requests", dsp_hw_wait_shared(0, RUNNING_MARKER, 500)))
		return test_finish();
	if (!test_check("PLL drives the DSP and mixed-signal clocks at 104 MHz", dsp_hw_clocks_select_pll()))
		return test_finish();

	ADC_CLC = (1 << MOD_CLC_RMC_SHIFT) | MOD_CLC_EDIS;
	ADC_ANA_CTRL |= ADC_ANA_CTRL_BG_PWUP;
	stopwatch_usleep_wd(150);

	test_category("Microphone MIC1 at 0 dB gain");
	static const struct capture QUIET = { "MIC1 quiet room", BCON_TX_8_KHZ, VTX_MIC1, false };
	static const struct capture REFERENCE = { "MIC1 host tone", BCON_TX_8_KHZ, VTX_MIC1, true };
	static const struct capture WIDEBAND = { "MIC1 host tone at 16 kHz", BCON_TX_16_KHZ, VTX_MIC1, true };
	struct audio_level quiet;
	struct audio_level reference;
	struct audio_level wideband;
	if (!capture_check(&QUIET, &quiet) || !capture_check(&REFERENCE, &reference))
		return test_finish();
	audio_level_print_db("# host tone above the quiet room: ", reference.tone_dbfs - quiet.tone_dbfs);
	printf("\n");
	test_check("MIC1 picks up the host tone", reference.tone_dbfs - quiet.tone_dbfs >= MIN_TONE_RISE_DB);
	if (capture_check(&WIDEBAND, &wideband)) {
		test_check("the 16 kHz transmit rate keeps the microphone level",
			fabsf(wideband.tone_dbfs - reference.tone_dbfs) <= GAIN_TOLERANCE_DB);
	}

	test_gain_stages(&reference);
	test_input_selection();
	return test_finish();
}
