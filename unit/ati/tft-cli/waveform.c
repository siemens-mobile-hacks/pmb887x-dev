#include <pmb887x.h>

#include "ati/cli/timing.h"
#include "ati/common/ati.h"
#include "ati/common/panel-stream.h"
#include "ati/dsp/waveform.h"
#include "dif-v2/lcd-transport-ati.h"
#include "lcd/lcd-transport.h"
#include "test.h"

#define FRAME_WIDTH 8U
#define FRAME_HEIGHT 2U
#define PIXEL_PAIRS (FRAME_WIDTH * FRAME_HEIGHT / 2U)
#define PIXEL_CLOCKS 16U
#define LINE_PIXELS 32U
#define FRAME_LINES 8U
/* The first strobe comes about 700 clocks after the start of the frame. */
#define FIRST_CLOCK 600U
#define CLOCKS 1024U
#define EVENT_CLOCKS 5000U
#define STROBES_MAX 64U
#define PAIR_BYTES_MAX 6U
#define PIXEL_PAIR (0x1357U | (0xA5E9U << 16))
#define PORT(option) W218X_TFT_CLI_PORT_CNTL_##option
#define RGB_FORMAT(format) ((format) << W218X_TFT_CLI_PORT_CNTL_RGB_FORMAT_SHIFT)
#define FORMAT_RGB666 RGB_FORMAT(4U)
#define LCD_TYPE(type) ((type) << W218X_TFT_CLI_PORT_CNTL_LCD_TYPE_SHIFT)
#define PORT_8_LINES W218X_TFT_CLI_PORT_CNTL_LCD_BUS_WIDTH_8BIT
#define PAD_WRITE BIT(ATI_LCD_PAD_GS)
#define PAD_IMAGE BIT(ATI_LCD_PAD_LS)
#define PAD_CS BIT(ATI_LCD_PAD_DCLK)
#define PAD_LCDD16 BIT(ATI_LCD_PAD_LCDD16)
#define LATE_CS_SETUP 2U
#define CS_HOLD_MIN 3U
#define IDLE_AFTER_CS 4U

struct frame {
	uint32_t strobes;
	uint32_t first_strobe;
	uint32_t strobe_end;
	uint32_t low_clocks;
	uint32_t period;
	uint32_t cs_end;
	uint32_t image_end;
	uint8_t bytes[STROBES_MAX];
};

struct packing {
	const char *name;
	uint32_t port;
	uint32_t byte_count;
	uint8_t bytes[PAIR_BYTES_MAX];
};

const struct lcd_transport *lcd_transport = &lcd_transport_ati;

static const struct cli_timing DEFAULT_TIMING = CLI_TIMING_DEFAULT;
static const struct packing RGB666 = { "RGB666", FORMAT_RGB666, 6, { 0x04, 0x1A, 0x2F, 0x29, 0x2F, 0x12 } };
static uint32_t pads[CLOCKS];
static uint32_t default_first_strobe;

static uint16_t get_black_pixel(uint32_t _index __attribute__((unused))) {
	return 0;
}

static void write_pixels(void) {
	for (uint32_t i = 0; i < PIXEL_PAIRS; i++)
		ati_write32(ATI_SRAM_BASE + i * sizeof(uint32_t), PIXEL_PAIR);
}

static void configure_frame(void) {
	ati_mm_update(W218X_PCLK_SCLK_CNTL, W218X_PCLK_SCLK_CNTL_PCLK_POST_DIV,
		(PIXEL_CLOCKS - 1) << W218X_PCLK_SCLK_CNTL_PCLK_POST_DIV_SHIFT);
	ati_mm_write(W218X_CRTC_TOTAL, ((FRAME_LINES - 1) << W218X_CRTC_TOTAL_CRTC_V_TOTAL_SHIFT) |
		((LINE_PIXELS - 1) << W218X_CRTC_TOTAL_CRTC_H_TOTAL_SHIFT));
	ati_mm_write(W218X_ACTIVE_H_DISP, FRAME_WIDTH << W218X_ACTIVE_H_DISP_ACTIVE_H_END_SHIFT);
	ati_mm_write(W218X_ACTIVE_V_DISP, FRAME_HEIGHT << W218X_ACTIVE_V_DISP_ACTIVE_V_END_SHIFT);
	ati_mm_write(W218X_GRAPHIC_H_DISP, FRAME_WIDTH << W218X_GRAPHIC_H_DISP_GRAPHIC_H_END_SHIFT);
	ati_mm_write(W218X_GRAPHIC_V_DISP, FRAME_HEIGHT << W218X_GRAPHIC_V_DISP_GRAPHIC_V_END_SHIFT);
	ati_mm_write(W218X_GRAPHIC_PITCH, FRAME_WIDTH * sizeof(uint16_t));
	ati_mm_write(W218X_GRAPHIC_DB_BUF_CNTL, ATI_GRAPHIC_LATCH_UPDATE);
}

/* Turns the pads into the signals of the default port: active low strobe and chip select, high for the image. */
static uint32_t normalize_pads(uint32_t value, uint32_t port) {
	uint32_t inverted = 0;
	if (port & PORT(COMMAND_IMAGE_PHASE_INVERT))
		inverted |= PAD_IMAGE;
	if (port & PORT(CHIP_SELECT_INVERT))
		inverted |= PAD_CS;
	if (port & PORT(WRITE_ENABLE_INVERT))
		inverted |= PAD_WRITE;
	if (!(port & PORT(SWAP_WE_WITH_CSB)))
		return value ^ inverted;
	uint32_t others = value & ~(PAD_WRITE | PAD_CS);
	return (others | ((value & PAD_WRITE) ? PAD_CS : 0) | ((value & PAD_CS) ? PAD_WRITE : 0)) ^ inverted;
}

static struct frame decode_frame(uint32_t port) {
	struct frame frame = { .period = UINT32_MAX };
	uint32_t previous = normalize_pads(pads[0], port);
	uint32_t strobe_start = 0;
	for (uint32_t clock = 1; clock < CLOCKS; clock++) {
		uint32_t current = normalize_pads(pads[clock], port);
		uint32_t rising = current & ~previous;
		uint32_t falling = previous & ~current;
		frame.low_clocks += (current & PAD_WRITE) == 0;
		if (falling & PAD_WRITE) {
			if (frame.strobes == 0) {
				frame.first_strobe = clock;
			} else {
				frame.period = MIN(frame.period, clock - strobe_start);
			}
			strobe_start = clock;
		}
		if ((rising & PAD_WRITE) && frame.strobes < STROBES_MAX) {
			frame.bytes[frame.strobes++] = (uint8_t) (previous >> ATI_LCD_PAD_LCDD8);
			frame.strobe_end = clock;
		}
		if ((rising & PAD_CS) && frame.strobes > 0)
			frame.cs_end = clock;
		if ((falling & PAD_IMAGE) && frame.strobes > 0)
			frame.image_end = clock;
		previous = current;
	}
	return frame;
}

static bool capture_frame(uint32_t port, const struct cli_timing *timing, struct frame *frame) {
	ati_mm_write(W218X_TFT_CLI_PORT_CNTL, PORT_8_LINES | port);
	ati_mm_write(W218X_TFT_CLI_SIGNAL_ADJUST, cli_timing_encode(timing));
	const struct waveform_request request = {
		.watched = W218X_LCD_PAD_IN,
		.trigger = W218X_TFT_CLI_FRAME_START,
		.trigger_value = W218X_TFT_CLI_FRAME_START_START,
		.event_clocks = EVENT_CLOCKS,
		.first_clock = FIRST_CLOCK,
	};
	test_watchdog_serve();
	*frame = (struct frame) { 0 };
	if (!waveform_capture(&DSP_CORES[0], &request, pads, CLOCKS))
		return false;
	*frame = decode_frame(port);
	return true;
}

static uint32_t count_wrong_bytes(const struct frame *frame, const struct packing *packing) {
	uint32_t wrong = 0;
	for (uint32_t i = 0; i < MIN(frame->strobes, STROBES_MAX); i++)
		wrong += frame->bytes[i] != packing->bytes[i % packing->byte_count];
	return wrong;
}

static void check_frame(
	const char *name,
	uint32_t options,
	const struct packing *packing,
	const struct cli_timing *timing
) {
	struct frame frame;
	bool is_captured = capture_frame(packing->port | options, timing, &frame);
	uint32_t first_strobe = default_first_strobe + timing->cs_setup - DEFAULT_TIMING.cs_setup;
	if (options & PORT(LATE_CHIP_SELECT))
		first_strobe += LATE_CS_SETUP;
	uint32_t cs_end = frame.strobe_end + CS_HOLD_MIN + timing->cs_hold;
	bool has_strobes = frame.strobes == PIXEL_PAIRS * packing->byte_count &&
		frame.low_clocks == frame.strobes * (timing->write_low + 1) &&
		frame.period == timing->write_low + timing->write_high + 2 && frame.first_strobe == first_strobe;
	bool has_end = frame.cs_end == cs_end && frame.image_end == cs_end + IDLE_AFTER_CS + timing->cs_high;
	uint32_t wrong_bytes = count_wrong_bytes(&frame, packing);
	if (test_check(name, is_captured && has_strobes && has_end && wrong_bytes == 0))
		return;
	printf("# %lu strobes from clock %lu to %lu, %lu low clocks, period %lu, chip select until %lu, image until %lu, "
		"%lu wrong bytes: %02X %02X %02X %02X %02X %02X\n", frame.strobes, frame.first_strobe, frame.strobe_end,
		frame.low_clocks, frame.period, frame.cs_end, frame.image_end, wrong_bytes, frame.bytes[0], frame.bytes[1],
		frame.bytes[2], frame.bytes[3], frame.bytes[4], frame.bytes[5]);
}

static void test_timing(void) {
	test_category("TFT_CLI_SIGNAL_ADJUST");
	static const struct {
		const char *name;
		struct cli_timing timing;
	} CASES[] = {
		{ "the default timing", CLI_TIMING_DEFAULT },
		{ "PHASE_SETUP 3 moves nothing in a frame", { 3, 1, 1, 1, 1, 2, 0 } },
		{ "CS_HIGH 0", { 1, 0, 1, 1, 1, 2, 0 } },
		{ "CS_HIGH 3", { 1, 3, 1, 1, 1, 2, 0 } },
		{ "CS_SETUP 0", { 1, 1, 0, 1, 1, 2, 0 } },
		{ "CS_SETUP 3", { 1, 1, 3, 1, 1, 2, 0 } },
		{ "CS_HOLD 0", { 1, 1, 1, 0, 1, 2, 0 } },
		{ "CS_HOLD 3", { 1, 1, 1, 3, 1, 2, 0 } },
		{ "WRITE_LOW 0", { 1, 1, 1, 1, 0, 2, 0 } },
		{ "WRITE_LOW 3", { 1, 1, 1, 1, 3, 2, 0 } },
		{ "WRITE_HIGH 3", { 1, 1, 1, 1, 1, 3, 0 } },
		{ "DATA_DELAY 1 has the byte at the end of the strobe", { 1, 1, 1, 1, 1, 2, 1 } },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++)
		check_frame(CASES[i].name, 0, &RGB666, &CASES[i].timing);

	static const struct cli_timing DELAYED_DATA = { 1, 1, 1, 1, 1, 2, 2 };
	static const struct packing NO_DATA = { "no data", FORMAT_RGB666, 6, { 0 } };
	check_frame("DATA_DELAY 2 keeps the data low", 0, &NO_DATA, &DELAYED_DATA);
}

static void test_signals(void) {
	test_category("Signals of TFT_CLI_PORT_CNTL");
	static const struct {
		const char *name;
		uint32_t options;
	} CASES[] = {
		{ "SWAP_WE_WITH_CSB", PORT(SWAP_WE_WITH_CSB) },
		{ "COMMAND_IMAGE_PHASE_INVERT", PORT(COMMAND_IMAGE_PHASE_INVERT) },
		{ "CHIP_SELECT_INVERT", PORT(CHIP_SELECT_INVERT) },
		{ "WRITE_ENABLE_INVERT", PORT(WRITE_ENABLE_INVERT) },
		{ "LATE_CHIP_SELECT", PORT(LATE_CHIP_SELECT) },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++)
		check_frame(CASES[i].name, CASES[i].options, &RGB666, &DEFAULT_TIMING);

	struct frame frame;
	bool is_high = capture_frame(FORMAT_RGB666, &DEFAULT_TIMING, &frame) && (pads[0] & PAD_LCDD16);
	bool is_low = capture_frame(FORMAT_RGB666 | PORT(LCDD16_LOW), &DEFAULT_TIMING, &frame) && !(pads[0] & PAD_LCDD16);
	test_check("LCDD16_LOW", is_high && is_low);
}

/* Measured bytes of the pixel pair 0x1357, 0xA5E9. RGB565_TO_RGB444 cuts every 16-bit word of the packed stream. */
static void test_packing(void) {
	test_category("Byte packing");
	static const struct packing CASES[] = {
		{ "RGB666 with LCD_TYPE 1 fills the high bits", FORMAT_RGB666 | LCD_TYPE(1U), 6,
			{ 0x10, 0x68, 0xBC, 0xA4, 0xBC, 0x48 } },
		{ "RGB666 with LCD_TYPE 2 fills the high bits", FORMAT_RGB666 | LCD_TYPE(2U), 6,
			{ 0x10, 0x68, 0xBC, 0xA4, 0xBC, 0x48 } },
		{ "RGB666 with REDBLUE_SWAP", FORMAT_RGB666 | PORT(REDBLUE_SWAP), 6,
			{ 0x2F, 0x1A, 0x04, 0x12, 0x2F, 0x29 } },
		{ "RGB666 with COLOR_MSB_LSB_FLIP", FORMAT_RGB666 | PORT(COLOR_MSB_LSB_FLIP), 6,
			{ 0x08, 0x16, 0x3D, 0x25, 0x3D, 0x12 } },
		{ "RGB666 with RGB565_TO_RGB444", FORMAT_RGB666 | PORT(RGB565_TO_RGB444), 6,
			{ 0x00, 0x01, 0x17, 0x30, 0x25, 0x39 } },
		{ "packed RGB444", RGB_FORMAT(0U), 3, { 0x4A, 0xF9, 0xF2 } },
		{ "packed RGB444 with RGB565_TO_RGB444", RGB_FORMAT(0U) | PORT(RGB565_TO_RGB444), 3, { 0x09, 0x70, 0x39 } },
		{ "RGB565", RGB_FORMAT(1U), 4, { 0x13, 0x57, 0xA5, 0xE9 } },
		{ "RGB565 with RGB565_TO_RGB444", RGB_FORMAT(1U) | PORT(RGB565_TO_RGB444), 4, { 0x01, 0x6B, 0x0A, 0xB4 } },
		{ "RGB444 words", RGB_FORMAT(2U), 4, { 0x04, 0xAF, 0x09, 0xF2 } },
		{ "RGB444 words with RGB565_TO_RGB444", RGB_FORMAT(2U) | PORT(RGB565_TO_RGB444), 4,
			{ 0x00, 0x97, 0x00, 0x39 } },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		struct frame frame;
		bool is_captured = capture_frame(CASES[i].port, &DEFAULT_TIMING, &frame);
		uint32_t wrong_bytes = count_wrong_bytes(&frame, &CASES[i]);
		test_check(CASES[i].name, is_captured && frame.strobes == PIXEL_PAIRS * CASES[i].byte_count &&
			wrong_bytes == 0);
	}
}

/* PLL2 runs at 8 times the reference clock of the DSP. */
static void test_clock(void) {
	test_category("TFT_CLI_CLK_CNTL");
	static const struct {
		const char *name;
		uint32_t source;
		uint32_t divider;
		uint32_t clock_ratio;
	} CASES[] = {
		{ "the reference clock divided by 2", W218X_TFT_CLI_CLK_CNTL_SRC_SEL_XTAL, 2, 2 },
		{ "the reference clock divided by 4", W218X_TFT_CLI_CLK_CNTL_SRC_SEL_XTAL, 4, 4 },
		{ "PLL2 divided by 16", W218X_TFT_CLI_CLK_CNTL_SRC_SEL_PLL2, 16, 2 },
	};
	uint32_t period = DEFAULT_TIMING.write_low + DEFAULT_TIMING.write_high + 2;
	ati_pll2_start();
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		ati_mm_write(W218X_TFT_CLI_CLK_CNTL, CASES[i].source |
			((CASES[i].divider - 1) << W218X_TFT_CLI_CLK_CNTL_POST_DIV_SHIFT));
		struct frame frame;
		bool is_captured = capture_frame(FORMAT_RGB666, &DEFAULT_TIMING, &frame);
		test_eq_u32(CASES[i].name, period * CASES[i].clock_ratio, is_captured ? frame.period : 0);
	}
	ati_mm_write(W218X_TFT_CLI_CLK_CNTL, W218X_TFT_CLI_CLK_CNTL_SRC_SEL_XTAL);
}

int main(void) {
	test_start("ATI W218x TFT-CLI waveform");
	if (test_is_qemu()) {
		test_skip("TFT-CLI waveform", "requires the pad levels of every clock");
		return test_finish();
	}
	lcd_transport->init();
	bool is_entered = ati_stream_enter(get_black_pixel);
	ati_mm_update(W218X_GENLCD_CNTL1, 0, W218X_GENLCD_CNTL1_DCLK_OE | W218X_GENLCD_CNTL1_LS_OE |
		W218X_GENLCD_CNTL1_GS_OE);
	ati_mm_write(W218X_LCD_PAD_IE, W218X_LCD_PAD_IE_PADS);
	ati_mm_update(W218X_LCD_PAD_GPIO, PAD_LCDD16, 0);
	ati_mm_update(W218X_TFT_CLI_CLK_CNTL, W218X_TFT_CLI_CLK_CNTL_POST_DIV, 0);
	ati_stream_enable_display();
	configure_frame();
	struct frame frame;
	bool is_open = waveform_open(&DSP_CORES[0]);
	/* The DSP monitor uses the start of the memory. */
	write_pixels();
	bool is_ready = is_entered && is_open && capture_frame(FORMAT_RGB666, &DEFAULT_TIMING, &frame);
	if (test_check("the DSP samples the pads", is_ready)) {
		default_first_strobe = frame.first_strobe;
		test_timing();
		test_signals();
		test_packing();
		test_clock();
	}
	dsp_reset_assert(&DSP_CORES[0]);
	ati_soft_reset();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
