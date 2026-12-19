#include <math.h>
#include <pmb887x.h>
#include <gen/dsp.h>

#include "dsp/audio/board.h"
#include "dsp/dsp-hw.h"
#include "hfp.h"
#include "link.h"
#include "test.h"

#include "dsp/lle/i2s-pcm-stream-8876.inc"

#define READY_MARKER		0xA55A
#define COMMAND_RUN			1
#define COMMAND_DONE		2
#define RING_WORDS			64
#define PCM_RATE_HZ			8000
#define TONE_HZ				1000
#define TONE_AMPLITUDE		0x1000
#define HOST_RECORD_MS		500
#define PHONE_TONE_RINGS	375
#define STREAM_TIMEOUT_MS	8000
#define PI					3.14159265f

/* The Bluetooth PCM setup of the firmware: 144 kHz bit clock, 18-clock words with the long word-address pulse. */
#define BT_CTRL (TEAK_I2S1_CTRL_I2SON | TEAK_I2S1_CTRL_I2STXSTART | TEAK_I2S1_CTRL_I2SRXSTART | \
	TEAK_I2S1_CTRL_TXPCM | TEAK_I2S1_CTRL_RXPCM)
#define BT_CSEL (3 << TEAK_I2S1_CSEL_RXCLKSEL_SHIFT)
#define BT_NUM (TEAK_I2S1_NUM0_FREF_CLOCK_104MHZ | 9)
#define BT_DEN 0x0659

static bool stream_start_runner(void) {
	DSP_CLC = 1 << MOD_CLC_RMC_SHIFT;
	if (!audio_board_configure_clocks() || !dsp_hw_reset())
		return false;
	DSP_COM_CLEAR = UINT16_MAX;
	if (!dsp_hw_load_image(DSP_I2S_PCM_STREAM_8876, sizeof(DSP_I2S_PCM_STREAM_8876)))
		return false;

	static const uint16_t ADDRESSES[] = {
		TEAK_I2S1_CTRL, TEAK_I2S1_CSEL, TEAK_I2S1_NUM0, TEAK_I2S1_DEN0, TEAK_I2S1_NUM1, TEAK_I2S1_DEN1,
		TEAK_I2S1_TXCONF, TEAK_I2S1_RXCONF, TEAK_I2S1_RAM_BASE,
	};
	static const uint16_t VALUES[] = {
		BT_CTRL, BT_CSEL, BT_NUM, BT_DEN, BT_NUM, BT_DEN, TEAK_I2S1_TXCONF_WA0_LEN, TEAK_I2S1_RXCONF_WA1_LEN,
	};
	dsp_hw_shared_memory[0x0000] = 0;
	dsp_hw_shared_memory[0x0001] = 0;
	for (size_t i = 0; i < ARRAY_SIZE(ADDRESSES); i++)
		dsp_hw_shared_memory[0x0010 + i] = ADDRESSES[i];
	for (size_t i = 0; i < ARRAY_SIZE(VALUES); i++)
		dsp_hw_shared_memory[0x0020 + i] = VALUES[i];
	for (size_t i = 0; i < RING_WORDS; i++)
		dsp_hw_shared_memory[0x0100 + i] = (int16_t) lroundf(TONE_AMPLITUDE * sinf(2 * PI * TONE_HZ * i / PCM_RATE_HZ));
	return dsp_hw_branch(DSP_HW_STARTUP_ADDRESS) && dsp_hw_wait_shared(0, READY_MARKER, 100);
}

static void stream_run(uint16_t rings) {
	dsp_hw_shared_memory[0x002A] = rings;
	dsp_hw_shared_memory[0x0001] = COMMAND_RUN;
}

static void bt_sco_audio(struct acl_link *link) {
	struct rfcomm_session session;
	if (!hfp_hf_open(link, &session))
		return;
	uint16_t sco_handle;
	if (!test_check("Add SCO connection completes", acl_add_sco(link, &sco_handle)))
		return;

	bt_board_configure_pcm_pins();
	if (!test_check("DSP runner streams the Bluetooth PCM interface", stream_start_runner()))
		return;

	USART_RXFCON(USART0) |= USART_RXFCON_RXFFLU;
	printf("# HOST-CMD: BEGIN\n# HOST-CMD: BT_HFP_RECORD %u %u\n# HOST-CMD: END\n", TONE_HZ, HOST_RECORD_MS);
	stream_run(PHONE_TONE_RINGS);
	test_check("DSP streams the tone into the Bluetooth PCM interface",
		dsp_hw_wait_shared(0x0001, COMMAND_DONE, STREAM_TIMEOUT_MS));
	test_check("Host records the 1 kHz tone from the Bluetooth headset", bt_wait_host('K'));

	test_check("Release the SCO handle", acl_disconnect(link, sco_handle));
	test_check("Close the RFCOMM channel", rfcomm_close_channel(&session));
}

void bt_test(const struct bt_controller *controller) {
	bt_test_link(controller, "HFP", 0, bt_sco_audio);
}
