#include <pmb887x.h>

#include "dsp/audio/board.h"
#include "dsp/runtime.h"
#include "hfp.h"
#include "link.h"
#include "test.h"

#define TONE_HZ				1000
#define TONE_AMPLITUDE		0x2000
#define TONE_MS				3000
#define HOST_RECORD_MS		500
#define TONE_PERIOD_FRAMES_MAX	8

static int16_t tone_samples[TONE_PERIOD_FRAMES_MAX];

static bool firmware_route_open(void) {
	const struct dsp_user_rom *user_rom;
	if (!dsp_runtime_start(&user_rom) || !audio_board_configure_clocks())
		return false;
	return audio_board_has_mask_rom(user_rom->mask_id) && audio_output_configure(AUDIO_OUTPUT_BT);
}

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

static void bt_sco_route(struct acl_link *link) {
	struct rfcomm_session session;
	if (!hfp_hf_open(link, &session))
		return;
	uint16_t sco_handle;
	if (!test_check("Add SCO connection completes", acl_add_sco(link, &sco_handle)))
		return;

	bt_board_configure_pcm_pins();
	DSP_CLC = 1 << MOD_CLC_RMC_SHIFT;
	if (test_check("firmware opens the Bluetooth headset call route with PCM0 mixed in", firmware_route_open())) {
		USART_RXFCON(USART0) |= USART_RXFCON_RXFFLU;
		printf("# HOST-CMD: BEGIN\n# HOST-CMD: BT_HFP_RECORD %u %u\n# HOST-CMD: END\n", TONE_HZ, HOST_RECORD_MS);
		test_check("DSP consumes the PCM0 tone", tone_play());
		test_check("Host records the 1 kHz PCM0 tone from the Bluetooth headset", bt_wait_host('K'));
		test_check("firmware closes the Bluetooth route", audio_output_stop(AUDIO_OUTPUT_BT));
	}

	test_check("Release the SCO handle", acl_disconnect(link, sco_handle));
	test_check("Close the RFCOMM channel", rfcomm_close_channel(&session));
}

void bt_test(const struct bt_controller *controller) {
	bt_test_link(controller, "HFP", 0, bt_sco_route);
}
