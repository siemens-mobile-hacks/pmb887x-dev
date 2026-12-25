#include <pmb887x.h>

#include "ati/common/ati.h"
#include "dsp/audio/board.h"
#include "dsp/runtime.h"
#include "test.h"

#define SAMPLE_RATE_HZ 44100U
#define HOST_TONE_HZ 1000U
#define HOST_TONE_FRAMES 441U
#define HOST_TONE_AMPLITUDE 16384
#define DSP_FADE_IN_SECONDS 4U
#define TONE_MS 500U
#define PAUSE_MS 300U
#define TX_BUFFER ATI_SRAM_BASE
#define TX_BUFFER_COUNT 2U
/* 29 frames of the 10387 kHz reset clock / 7 / 32 last 30 samples of a 48 kHz recording. */
#define TX_TONE_FRAMES 29U
#define TX_BUFFER_WORDS (TX_TONE_FRAMES * 400U)
#define TX_TONE_HZ 1600U
#define TX_TONE_AMPLITUDE 12000
#define RECORDING_RATE_HZ 48000U
#define TX_BIT_CLOCK_DIV 7U
#define CLK_CNTL_FIRMWARE_MODE0 0x023387C8U
#define DAC_CNTL_DIVIDERS ((1U << W218X_I2S_DAC_CNTL_CLK1_DIV_SHIFT) | (1U << W218X_I2S_DAC_CNTL_CLK2_DIV_SHIFT))
#define TX_FORMAT (W218X_I2S_FORMAT_UNK16 | (1U << W218X_I2S_FORMAT_MODE_SHIFT))
#define TX_CLOCK (W218X_I2S_CLOCK_DIV_EN | (1U << W218X_I2S_CLOCK_DIV_SHIFT))
#define GATE_HOST_0 (1U << W218X_AUDIO_ROUTE_CNTL_ROUTE0_SHIFT)
#define GATE_HOST_4 (1U << W218X_AUDIO_ROUTE_CNTL_ROUTE4_SHIFT)
#define GATE_OUTPUT (2U << W218X_AUDIO_ROUTE_CNTL_ROUTE6_SHIFT)
#define GATES_ALL (W218X_AUDIO_ROUTE_CNTL_ROUTE0 | W218X_AUDIO_ROUTE_CNTL_ROUTE4 | W218X_AUDIO_ROUTE_CNTL_ROUTE6)

enum port_source {
	SOURCE_HOST = 0,
	SOURCE_AUDIO_CHIP = 1,
	SOURCE_TRANSMITTER = 2,
};

struct audio_route {
	enum port_source port0;
	enum port_source port1;
	enum port_source port2;
	bool port1_ext_clock;
	uint32_t gates;
};

static const struct audio_route HOST_ROUTE = {
	SOURCE_AUDIO_CHIP, SOURCE_HOST, SOURCE_TRANSMITTER, true, GATE_HOST_0 | GATE_HOST_4 | GATE_OUTPUT,
};
static const struct audio_route TRANSMITTER_ROUTE = {
	SOURCE_HOST, SOURCE_TRANSMITTER, SOURCE_AUDIO_CHIP, true, GATE_OUTPUT,
};

static int16_t host_tone[HOST_TONE_FRAMES];

static void route_configure(const struct audio_route *route) {
	/* Once the transmitter has run, only the chip reset brings the host tone back to its level. */
	ati_soft_reset();
	ati_mm_write(W218X_AUDIO_PORT0_ROUTE, route->port0 << W218X_AUDIO_PORT0_ROUTE_SRC_SEL_SHIFT);
	ati_mm_write(
		W218X_AUDIO_PORT1_ROUTE,
		(route->port1 << W218X_AUDIO_PORT1_ROUTE_SRC_SEL_SHIFT) |
			(route->port1_ext_clock ? W218X_AUDIO_PORT1_ROUTE_EXT_CLOCK : 0)
	);
	ati_mm_write(W218X_AUDIO_PORT2_ROUTE, route->port2 << W218X_AUDIO_PORT2_ROUTE_SRC_SEL_SHIFT);
	ati_mm_write(W218X_AUDIO_ROUTE_CNTL, W218X_AUDIO_ROUTE_CNTL_ROUTE_EN | route->gates);
}

static void host_tone_play(uint32_t frame_count) {
	const struct dsp_audio_pcm PCM = {
		.samples = host_tone,
		.sample_count = HOST_TONE_FRAMES,
		.sample_rate_hz = SAMPLE_RATE_HZ,
	};
	size_t frames_played;
	test_check(
		"the audio processor plays the tone",
		audio_output_play(AUDIO_OUTPUT_I2S, &PCM, frame_count, &frames_played)
	);
}

static void transmitter_start(void) {
	ati_mm_write(W218X_I2S_DAC_CNTL, DAC_CNTL_DIVIDERS | (TX_BIT_CLOCK_DIV - 1));
	ati_mm_write(W218X_AUDIO_CLK_CNTL, CLK_CNTL_FIRMWARE_MODE0);
	ati_mm_write(W218X_I2S_FORMAT, TX_FORMAT);
	ati_mm_write(W218X_I2S_CLOCK, TX_CLOCK);
	ati_mm_write(W218X_AUDIO_TX_BUF_SIZE, TX_BUFFER_WORDS - 1);
	for (uint32_t i = 0; i < TX_BUFFER_COUNT; i++)
		ati_mm_write(W218X_AUDIO_TX_BUF_ADDR, TX_BUFFER);
	ati_mm_write(W218X_AUDIO_ENABLE, W218X_AUDIO_ENABLE_I2S_EN);
}

static void transmitter_tone_write(void) {
	int16_t tone[TX_TONE_FRAMES];
	pcm_waveform_generate(tone, TX_TONE_FRAMES, TX_TONE_FRAMES, 1, TX_TONE_AMPLITUDE, PCM_WAVEFORM_TRIANGLE);
	for (uint32_t i = 0; i < TX_BUFFER_WORDS; i++) {
		uint16_t sample = tone[i % TX_TONE_FRAMES];
		ati_write32(TX_BUFFER + i * 4, ((uint32_t) sample << 16) | sample);
	}
}

static void test_host_tone(const char *name) {
	test_category(name);
	stopwatch_usleep_wd(PAUSE_MS * 1000);
	route_configure(&HOST_ROUTE);
	test_audio_expect_tone(HOST_TONE_HZ, SAMPLE_RATE_HZ, TONE_MS);
	host_tone_play(SAMPLE_RATE_HZ * TONE_MS / 1000);
}

static void test_transmitter_tone(void) {
	test_category("The ATI plays its own tone while the audio processor plays another");
	stopwatch_usleep_wd(PAUSE_MS * 1000);
	route_configure(&TRANSMITTER_ROUTE);
	transmitter_tone_write();
	test_audio_expect_tone(TX_TONE_HZ, RECORDING_RATE_HZ, TONE_MS);
	transmitter_start();
	host_tone_play(SAMPLE_RATE_HZ * TONE_MS / 1000);
	test_eq_u32("the transmit queue drains", 0, ati_mm_read(W218X_AUDIO_TX_LEVEL));
}

static void test_silent_routes(void) {
	static const struct {
		const char *name;
		struct audio_route route;
	} ROUTES[] = {
		{ "audio chip as the source", { SOURCE_AUDIO_CHIP, SOURCE_AUDIO_CHIP, SOURCE_TRANSMITTER, true, GATES_ALL } },
		{ "transmitter without data", { SOURCE_HOST, SOURCE_TRANSMITTER, SOURCE_AUDIO_CHIP, true, GATES_ALL } },
		{ "no external clock", { SOURCE_AUDIO_CHIP, SOURCE_HOST, SOURCE_TRANSMITTER, false, GATES_ALL } },
		{ "ROUTE0 off", { SOURCE_AUDIO_CHIP, SOURCE_HOST, SOURCE_TRANSMITTER, true, GATES_ALL & ~GATE_HOST_0 } },
		{ "ROUTE4 off", { SOURCE_AUDIO_CHIP, SOURCE_HOST, SOURCE_TRANSMITTER, true, GATES_ALL & ~GATE_HOST_4 } },
		{ "ROUTE6 off", { SOURCE_AUDIO_CHIP, SOURCE_HOST, SOURCE_TRANSMITTER, true, GATES_ALL & ~GATE_OUTPUT } },
	};
	test_category("Silent routes");
	for (size_t i = 0; i < ARRAY_SIZE(ROUTES); i++) {
		printf("# silent: %s\n", ROUTES[i].name);
		route_configure(&ROUTES[i].route);
		host_tone_play(SAMPLE_RATE_HZ * PAUSE_MS / 1000);
	}
}

int main(void) {
	test_start("ATI audio route");
	DSP_CLC = 1 << MOD_CLC_RMC_SHIFT;
	const struct dsp_user_rom *user_rom;
	if (!test_check("audio processor starts", dsp_runtime_start(&user_rom) && audio_board_configure_clocks()))
		return test_finish();
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	if (!test_check("board I2S output configures", audio_output_configure(AUDIO_OUTPUT_I2S)))
		return test_finish();
	pcm_waveform_generate(
		host_tone, HOST_TONE_FRAMES, SAMPLE_RATE_HZ, HOST_TONE_HZ, HOST_TONE_AMPLITUDE, PCM_WAVEFORM_TRIANGLE);

	test_category("The ATI passes nothing after power-up");
	host_tone_play(SAMPLE_RATE_HZ * DSP_FADE_IN_SECONDS);

	test_host_tone("The ATI passes the audio processor to the audio chip");
	test_transmitter_tone();
	test_silent_routes();
	test_host_tone("The host route works again");

	ati_soft_reset();
	test_check("board audio output stops", audio_output_stop(AUDIO_OUTPUT_I2S));
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
