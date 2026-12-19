#include <bt/BRF6150.h>
#include <pmb887x.h>

#include "dsp/audio/board.h"
#include "dsp/audio/level.h"
#include "dsp/audio/recorder.h"
#include "dsp/runtime.h"
#include "hfp.h"
#include "link.h"
#include "test.h"

#define TONE_HZ				1000
#define TONE_AMPLITUDE		0x2000
#define TONE_MS				3000
#define HOST_RECORD_MS		500
#define TONE_PERIOD_FRAMES_MAX	8
#define SETTLE_MS			500
#define MEASURE_MS			800
#define HOST_TONE_MS		(SETTLE_MS + MEASURE_MS + 1000)
#define HOST_RECORD_MIN_DBFS	-37
#define HOST_RECORD_MAX_DBFS	-25
#define DSP_RECORD_MIN_DBFS		-26.0f
#define TONE_MAX_EXCESS_DB	6.0f

static int16_t tone_samples[TONE_PERIOD_FRAMES_MAX];
static int16_t recorded[MEASURE_MS * DSP_RECORDER_SAMPLE_RATE_HZ / 1000];

static bool tone_play(void) {
	uint32_t sample_rate_hz = audio_output_get_rate_hz(AUDIO_OUTPUT_BT);
	size_t period_frames = pcm_period_frame_count(sample_rate_hz, TONE_HZ);
	if (period_frames == 0 || period_frames > ARRAY_SIZE(tone_samples))
		return false;

	pcm_waveform_generate(tone_samples, period_frames, sample_rate_hz, TONE_HZ, TONE_AMPLITUDE, PCM_WAVEFORM_TRIANGLE);
	const struct dsp_audio_pcm PCM = {
		.samples = tone_samples,
		.sample_count = period_frames,
		.sample_rate_hz = sample_rate_hz,
	};
	size_t frames_played;
	return audio_output_play(AUDIO_OUTPUT_BT, &PCM, sample_rate_hz * TONE_MS / 1000, &frames_played);
}

static bool pcm_interface_reset(struct acl_link *link) {
	return acl_execute(link, BRF6150_RESET_PCM_INTERFACE, NULL, 0, HCI_EV_CMD_COMPLETE, NULL, 0);
}

/* The headset path of a call: PCM0 mixed into the voice band reaches the host over SCO. */
static void phone_tone_check(struct acl_link *link) {
	if (!test_check("firmware opens the Bluetooth headset call route with PCM0 mixed in",
		audio_output_configure(AUDIO_OUTPUT_BT))) {
		return;
	}
	test_check("controller realigns its PCM interface to the running route", pcm_interface_reset(link));
	USART_RXFCON(USART0) |= USART_RXFCON_RXFFLU;
	printf("# HOST-CMD: BEGIN\n# HOST-CMD: BT_HFP_RECORD %u %u %d %d\n# HOST-CMD: END\n",
		TONE_HZ, HOST_RECORD_MS, HOST_RECORD_MIN_DBFS, HOST_RECORD_MAX_DBFS);
	test_check("DSP consumes the PCM0 tone", tone_play());
	test_check("Host records the 1 kHz PCM0 tone from the Bluetooth headset", bt_wait_host('K'));
	test_check("firmware closes the Bluetooth call route", audio_output_stop(AUDIO_OUTPUT_BT));
}

/* Reads whole recorder blocks covering duration_ms; without a buffer the blocks are discarded. */
static size_t recording_read(const struct dsp_recorder *recorder, uint32_t duration_ms, int16_t *samples) {
	size_t block_frames = dsp_recorder_get_block_frames(recorder);
	size_t blocks = duration_ms * DSP_RECORDER_SAMPLE_RATE_HZ / 1000 / block_frames;
	for (size_t i = 0; i < blocks; i++) {
		if (!dsp_recorder_read(recorder, samples ? &samples[i * block_frames] : recorded))
			return 0;
		test_watchdog_reset();
	}
	return blocks * block_frames;
}

/* The uplink of a headset call: the firmware recorder records what the headset sends over SCO. */
static void host_tone_check(struct acl_link *link, const struct dsp_recorder *recorder) {
	if (!test_check("firmware starts the recorder on the Bluetooth headset call route",
		audio_input_start(AUDIO_INPUT_BT, recorder))) {
		return;
	}
	test_check("controller realigns its PCM interface to the running route", pcm_interface_reset(link));
	USART_RXFCON(USART0) |= USART_RXFCON_RXFFLU;
	printf("# HOST-CMD: BEGIN\n# HOST-CMD: BT_HFP_PLAY %u %u\n# HOST-CMD: END\n", TONE_HZ, HOST_TONE_MS);
	if (test_check("Host plays a 1 kHz tone to the Bluetooth headset", bt_wait_host('K'))) {
		bool settled = recording_read(recorder, SETTLE_MS, NULL);
		size_t frames = settled ? recording_read(recorder, MEASURE_MS, recorded) : 0;
		if (test_check("recorder delivers blocks while the host plays", frames)) {
			struct audio_level level = audio_level_measure(recorded, frames, DSP_RECORDER_SAMPLE_RATE_HZ, TONE_HZ);
			audio_level_print_db("# Recorded host tone ", level.tone_dbfs);
			audio_level_print_db("FS, RMS without DC ", level.rms_dbfs);
			printf("FS\n");
			test_check("DSP records the host's 1 kHz tone from the Bluetooth headset",
				level.tone_dbfs >= DSP_RECORD_MIN_DBFS && level.rms_dbfs - level.tone_dbfs <= TONE_MAX_EXCESS_DB);
		}
	}
	test_check("firmware stops the Bluetooth headset call route", audio_input_stop());
}

static void bt_sco_route(struct acl_link *link) {
	struct rfcomm_session session;
	if (!hfp_hf_open(link, &session))
		return;
	uint16_t sco_handle;
	if (!test_check("Add SCO connection completes", acl_add_sco(link, &sco_handle)))
		return;

	bt_board_configure_pcm_pins();
	DSP_CLC = 1 << MOD_CLC_RMC_SHIFT;
	const struct dsp_user_rom *user_rom;
	bool started = dsp_runtime_start(&user_rom) && audio_board_configure_clocks() &&
		audio_board_has_mask_rom(user_rom->mask_id);
	if (test_check("firmware DSP runtime starts with the board audio script", started)) {
		phone_tone_check(link);
		if (user_rom->recorder) {
			host_tone_check(link, user_rom->recorder);
		} else {
			test_skip("Host tone through the Bluetooth headset call route", "the DSP User ROM has no known recorder");
		}
	}

	test_check("Release the SCO handle", acl_disconnect(link, sco_handle));
	test_check("Close the RFCOMM channel", rfcomm_close_channel(&session));
}

void bt_test(const struct bt_controller *controller) {
	bt_test_link(controller, "HFP", 0, bt_sco_route);
}
