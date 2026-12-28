#include <pmb887x.h>
#include <lcd/PCF8882.h>
#include <string.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "ati/common/panel-stream.h"
#include "dif-v2/lcd-transport-ati.h"
#include "lcd/lcd-controller.h"
#include "lcd/lcd-transport.h"
#include "test.h"

#define CLI_RESET_SETTLE_US 100U
#define PANEL_STATUS_DUMMY_BYTES 1U
#define DATA_COMMAND_BYTES 4U
#define DATA_WORDS 32U
#define DATA_WINDOW_WIDTH 16U
#define DATA_WINDOW_ROWS 4U
#define PANEL_WINDOW_BYTES (DATA_WINDOW_WIDTH * 2U)
#define DATA_WINDOW_BYTES (DATA_WINDOW_WIDTH * DATA_WINDOW_ROWS * 2U)
#define FRAME_PIXEL_BYTES 3U
#define PANEL_LINE_BYTES (ATI_BOARD_PANEL_WIDTH * 2U)
#define PANEL_GRAM_BYTES (PANEL_LINE_BYTES * ATI_BOARD_PANEL_HEIGHT)
#define CONTINUOUS_FRAMES 4U
#define FRAME_PAIR_BYTES_MAX 6U
#define FRAME_END_TOLERANCE_PERCENT 3U
#define FIRST_CODE_WITHOUT_PIXELS 10U
#define LCD_TYPE_CODES 16U
#define PAD_OWNER_CODES 8U
#define PADS_LCDD0_7 0xFFU
#define PADS_LCDD8_15 (0xFFU << ATI_LCD_PAD_LCDD8)
#define PAD_SETTLE_US 50U
#define FAST_PCLK_DIVIDER 8U
#define OVERLAY_WIDTH 32U
#define OVERLAY_LINES 8U
#define OVERLAY_Y (ATI_SRAM_BASE + 0x10000U)
#define OVERLAY_CHROMA (ATI_SRAM_BASE + 0x11000U)
#define OVERLAY_PLANE_BYTES (OVERLAY_WIDTH * 2U * OVERLAY_LINES)
#define OVERLAY_STEP_ONE_PIXEL 4096U
#define OVERLAY_CONTROL (W218X_OV1_VIDEO_CNTL_ENABLE | W218X_OV1_VIDEO_CNTL_GRAPHIC_KEY_EN | \
	W218X_OV1_VIDEO_CNTL_FORMAT_YUV420 | ((OVERLAY_WIDTH / 4U) << W218X_OV1_VIDEO_CNTL_LINE_WORDS_SHIFT))
#define OVERLAY_COLORS 16U
#define OVERLAY_COLOR_PIXELS 8U
#define OVERLAY_COLORS_WIDTH (OVERLAY_COLORS * OVERLAY_COLOR_PIXELS)
#define OVERLAY_COLORS_V (OVERLAY_CHROMA + 0x400U)
/* Measured: with a step of one pixel and just the words of the line, every line starts 8 pixels further. */
#define OVERLAY_COLORS_LINE_WORDS (OVERLAY_COLORS_WIDTH / 4U + 2U)
#define OVERLAY_LATCH_UPDATE (W218X_OV1_DB_BUF_CNTL_EN_DB_BUF | W218X_OV1_DB_BUF_CNTL_DB_BUF_CNTL_UPDATE)

struct overlay_color_case {
	uint8_t y;
	uint8_t u;
	uint8_t v;
	struct lcd_color expected;
};

static const struct overlay_color_case OVERLAY_COLOR_CASES[OVERLAY_COLORS] = {
	{ 5, 170, 160, { 0x10, 0x00, 0x15 } },
	{ 250, 90, 100, { 0x31, 0x3F, 0x2C } },
	{ 161, 128, 128, { 0x2A, 0x2A, 0x2A } },
	{ 81, 90, 239, { 0x3F, 0x00, 0x00 } },
	{ 145, 54, 34, { 0x00, 0x3F, 0x00 } },
	{ 41, 239, 110, { 0x00, 0x00, 0x3E } },
	{ 210, 17, 146, { 0x3F, 0x3F, 0x00 } },
	{ 169, 165, 18, { 0x00, 0x3F, 0x3E } },
	{ 106, 201, 221, { 0x3F, 0x00, 0x3E } },
	{ 131, 3, 128, { 0x21, 0x2C, 0x00 } },
	{ 131, 252, 128, { 0x21, 0x16, 0x3F } },
	{ 131, 128, 3, { 0x00, 0x38, 0x21 } },
	{ 131, 128, 252, { 0x3F, 0x0A, 0x21 } },
	{ 98, 75, 151, { 0x23, 0x18, 0x00 } },
	{ 183, 143, 101, { 0x22, 0x34, 0x37 } },
	{ 63, 171, 139, { 0x13, 0x07, 0x23 } },
};

const struct lcd_transport *lcd_transport = &lcd_transport_ati;

static bool panel_status_read(uint32_t *status) {
	uint8_t bytes[PANEL_STATUS_DUMMY_BYTES + sizeof(uint32_t)] = { 0 };
	if (!lcd_transport->read_command(PCF8882_RDDST, bytes, sizeof(bytes)))
		return false;
	const uint8_t *value = &bytes[PANEL_STATUS_DUMMY_BYTES];
	*status = ((uint32_t) value[0] << 24) | ((uint32_t) value[1] << 16) | ((uint32_t) value[2] << 8) | value[3];
	return true;
}

static bool panel_display_read(bool *display_on) {
	uint32_t status = 0;
	if (!panel_status_read(&status))
		return false;
	*display_on = (status & PCF8882_RDDST_DISPLAY_ON) != 0;
	return true;
}

static bool cli_dispoff_execute(
	const struct lcd_controller *lcd,
	enum ati_cli_phase phase,
	uint32_t port_flags,
	bool *display_on
) {
	static const uint8_t DISPOFF[] = { PCF8882_DISPOFF, PCF8882_DISPOFF };
	lcd_transport->reset_controller();
	lcd->initialize();
	ati_cli_cpu_mode_enter(port_flags);
	bool sent = ati_cli_send(phase, DISPOFF, sizeof(DISPOFF));
	ati_cli_cpu_mode_leave();
	return sent && panel_display_read(display_on);
}

static void test_cpu_mode_bytes(const struct lcd_controller *lcd) {
	test_category("CLI bytes to the panel in the TFT-CLI CPU mode");
	lcd_transport->reset_controller();
	lcd->initialize();
	bool display_on = false;
	test_check("the panel display is on after initialization", panel_display_read(&display_on) && display_on);
	bool done = cli_dispoff_execute(lcd, ATI_CLI_PHASE_COMMAND, 0, &display_on);
	test_check("DISPOFF sent as command bytes turns the display off", done && !display_on);
	done = cli_dispoff_execute(lcd, ATI_CLI_PHASE_DATA, 0, &display_on);
	test_check("DISPOFF sent as data bytes is not executed", done && display_on);
	done = cli_dispoff_execute(lcd, ATI_CLI_PHASE_COMMAND, W218X_CLI_PORT_CNTL_COMMAND_IMAGE_PHASE_INVERT, &display_on);
	test_check("COMMAND_IMAGE_PHASE_INVERT sends command bytes at the data level: DISPOFF is not executed",
		done && display_on);
}

static bool lcdd16_level(bool reset_released) {
	uint32_t cli_cntl = ati_mm_read(W218X_CLI_CNTL);
	uint32_t reset_cli = reset_released ? W218X_CLI_CNTL_RESET_CLI : 0;
	ati_mm_write(W218X_CLI_CNTL, (cli_cntl & ~W218X_CLI_CNTL_RESET_CLI) | reset_cli);
	stopwatch_usleep(CLI_RESET_SETTLE_US);
	bool level = (ati_mm_read(W218X_LCD_PAD_IN) & BIT(ATI_LCD_PAD_LCDD16)) != 0;
	ati_mm_write(W218X_CLI_CNTL, cli_cntl);
	return level;
}

static void test_cli_reset_pad(const struct lcd_controller *lcd) {
	test_category("CLI reset on the LCDD16 pad");
	ati_cli_cpu_mode_enter(0);
	ati_mm_write(W218X_LCD_PAD_IE, ati_mm_read(W218X_LCD_PAD_IE) | BIT(ATI_LCD_PAD_LCDD16));
	bool held = lcdd16_level(false);
	bool released = lcdd16_level(true);
	ati_cli_cpu_mode_leave();
	test_check("RESET_CLI = 0 drives LCDD16 (panel reset) low in core mode", !held);
	test_check("RESET_CLI = 1 drives LCDD16 high in core mode", released);
	lcd_transport->reset_controller();
	test_check("the panel initializes after the CLI reset", lcd->initialize());
}

/* Bus encodings of a 16-bit memory word with LCD_BUS_WIDTH 2, measured on the panel in COLMOD 16-bit. */
enum cli_word_encoding {
	CLI_WORD_HIGH_BYTE_FIRST,
	CLI_WORD_LOW_BYTE_FIRST,
	CLI_WORD_X1RGB555_TO_RGB666,
	CLI_WORD_PAIR_RGB444_PACKED,
};

struct rgb_format_case {
	uint32_t rgb_format;
	enum cli_word_encoding encoding;
	const char *name;
};

static const struct rgb_format_case RGB_FORMAT_CASES[] = {
	{ 0, CLI_WORD_PAIR_RGB444_PACKED, "RGB_FORMAT 0 packs bits 11:0 of two words into three bytes" },
	{ 1, CLI_WORD_HIGH_BYTE_FIRST, "RGB_FORMAT 1 sends a word high byte first" },
	{ 2, CLI_WORD_HIGH_BYTE_FIRST, "RGB_FORMAT 2 sends a word high byte first" },
	{ 3, CLI_WORD_LOW_BYTE_FIRST, "RGB_FORMAT 3 sends a word low byte first" },
	{ 4, CLI_WORD_X1RGB555_TO_RGB666, "RGB_FORMAT 4 sends x1R5G5B5 as three 6-bit channels" },
	{ 5, CLI_WORD_HIGH_BYTE_FIRST, "RGB_FORMAT 5 sends a word high byte first" },
	{ 6, CLI_WORD_HIGH_BYTE_FIRST, "RGB_FORMAT 6 sends a word high byte first" },
	{ 7, CLI_WORD_HIGH_BYTE_FIRST, "RGB_FORMAT 7 sends a word high byte first" },
};

static uint8_t rgb555_channel_to_666(uint32_t word, uint32_t shift) {
	uint32_t channel = (word >> shift) & 0x1FU;
	return (uint8_t) ((channel << 1) | (channel >> 4));
}

static uint32_t encode_bus_bytes(enum cli_word_encoding encoding, const uint16_t *words, uint32_t count, uint8_t *out) {
	uint32_t size = 0;
	switch (encoding) {
		case CLI_WORD_HIGH_BYTE_FIRST:
			for (uint32_t i = 0; i < count; i++) {
				out[size++] = words[i] >> 8;
				out[size++] = words[i] & 0xFFU;
			}
			break;
		case CLI_WORD_LOW_BYTE_FIRST:
			for (uint32_t i = 0; i < count; i++) {
				out[size++] = words[i] & 0xFFU;
				out[size++] = words[i] >> 8;
			}
			break;
		case CLI_WORD_X1RGB555_TO_RGB666:
			for (uint32_t i = 0; i < count; i++) {
				out[size++] = rgb555_channel_to_666(words[i], 10);
				out[size++] = rgb555_channel_to_666(words[i], 5);
				out[size++] = rgb555_channel_to_666(words[i], 0);
			}
			break;
		case CLI_WORD_PAIR_RGB444_PACKED:
			for (uint32_t i = 0; i + 1 < count; i += 2) {
				uint32_t first = words[i] & 0xFFFU;
				uint32_t second = words[i + 1] & 0xFFFU;
				out[size++] = first >> 4;
				out[size++] = ((first & 0xFU) << 4) | (second >> 8);
				out[size++] = second & 0xFFU;
			}
			break;
	}
	return size;
}

/* In COLMOD 16-bit the panel stores two bus bytes per pixel, high byte first, and reads back 6-bit channels with
 * red and blue expanded from 5 bits, so every read pixel gives back its two bus bytes. */
static uint16_t panel_pixel_bus_bytes(const struct lcd_color *color) {
	return (uint16_t) (((color->red >> 1) << 11) | (color->green << 5) | (color->blue >> 1));
}

static bool panel_read_window_bytes(const struct lcd_controller *lcd, uint8_t *bytes) {
	for (uint32_t y = 0; y < DATA_WINDOW_ROWS; y++) {
		struct lcd_color pixels[DATA_WINDOW_WIDTH];
		if (!lcd->set_window(0, DATA_WINDOW_WIDTH - 1, y, y) || !lcd->read_pixels(pixels, DATA_WINDOW_WIDTH))
			return false;
		for (uint32_t x = 0; x < DATA_WINDOW_WIDTH; x++) {
			uint16_t pixel = panel_pixel_bus_bytes(&pixels[x]);
			bytes[(y * DATA_WINDOW_WIDTH + x) * 2] = pixel >> 8;
			bytes[(y * DATA_WINDOW_WIDTH + x) * 2 + 1] = pixel & 0xFFU;
		}
	}
	return true;
}

static bool panel_fill_window(const struct lcd_controller *lcd, const struct lcd_color *color) {
	struct lcd_color pixels[DATA_WINDOW_WIDTH * DATA_WINDOW_ROWS];
	for (uint32_t i = 0; i < ARRAY_SIZE(pixels); i++)
		pixels[i] = *color;
	return lcd->set_window(0, DATA_WINDOW_WIDTH - 1, 0, DATA_WINDOW_ROWS - 1) &&
		lcd->write_pixels(pixels, ARRAY_SIZE(pixels));
}

static bool cli_write_words(uint32_t rgb_format, const uint16_t *words) {
	ati_cli_cpu_mode_enter(0);
	ati_mm_write(W218X_CLI_PORT_CNTL, (2U << W218X_CLI_PORT_CNTL_LCD_BUS_WIDTH_SHIFT) |
		(rgb_format << W218X_CLI_PORT_CNTL_RGB_FORMAT_SHIFT));
	ati_cli_hold_pads(BIT(ATI_LCD_PAD_GCLK) | BIT(ATI_LCD_PAD_LCDD16));
	ati_write32(ATI_CLI_BUFFER, PCF8882_RAMWR * 0x01010101U);
	for (uint32_t i = 0; i < DATA_WORDS; i += 2)
		ati_write32(ATI_CLI_BUFFER + DATA_COMMAND_BYTES + i * 2, words[i] | ((uint32_t) words[i + 1] << 16));
	bool sent = ati_cli_transfer(DATA_COMMAND_BYTES, DATA_WORDS * 2);
	ati_cli_cpu_mode_leave();
	return sent;
}

static bool panel_keeps_rgb565_and_display_on(void) {
	uint32_t status = 0;
	if (!panel_status_read(&status))
		return false;
	uint32_t format = (status & PCF8882_RDDST_PIXEL_FORMAT) >> PCF8882_RDDST_PIXEL_FORMAT_SHIFT;
	return format == PCF8882_COLMOD_P_PIXEL_16_BIT && (status & PCF8882_RDDST_DISPLAY_ON) != 0;
}

/* Words with distinct bytes, every second one inverted, so that each bus byte shows its source and every bit is
 * seen set and clear. */
static void test_data_words(const struct lcd_controller *lcd) {
	static const struct lcd_color MARKER = { .red = 0x3F, .green = 0x3F, .blue = 0x00 };
	test_category("CLI data words on the panel bus (LCD_BUS_WIDTH 2)");
	uint16_t words[DATA_WORDS];
	for (uint32_t i = 0; i < DATA_WORDS; i++) {
		uint16_t value = (uint16_t) (((2 * i + 1) << 8) | (2 * i + 2));
		words[i] = (i & 1) != 0 ? (uint16_t) ~value : value;
	}
	uint16_t marker = panel_pixel_bus_bytes(&MARKER);
	for (uint32_t i = 0; i < ARRAY_SIZE(RGB_FORMAT_CASES); i++) {
		const struct rgb_format_case *format = &RGB_FORMAT_CASES[i];
		uint8_t expected[DATA_WINDOW_BYTES];
		uint8_t actual[DATA_WINDOW_BYTES] = { 0 };
		uint32_t size = encode_bus_bytes(format->encoding, words, DATA_WORDS, expected);
		for (uint32_t offset = size; offset < DATA_WINDOW_BYTES; offset += 2) {
			expected[offset] = marker >> 8;
			expected[offset + 1] = marker & 0xFFU;
		}
		bool transferred = panel_fill_window(lcd, &MARKER) && cli_write_words(format->rgb_format, words) &&
			panel_read_window_bytes(lcd, actual);
		test_check(format->name, transferred && memcmp(expected, actual, DATA_WINDOW_BYTES) == 0);
	}
	test_check("the panel keeps COLMOD 16-bit and the display on after the data phases",
		panel_keeps_rgb565_and_display_on());
}

/* The multiplier spreads the pixel index over all bits, so a lost or repeated pixel changes the bytes after it. */
static uint16_t gradient_pixel(uint32_t index) {
	return (uint16_t) (index * 0x9E37U);
}

/* All three 6-bit channels are 0x2B, so the check does not depend on where the last frame stopped. */
static uint16_t equal_channels_pixel(uint32_t _index __attribute__((unused))) {
	return 0xAD75;
}

static uint8_t frame_bus_byte(uint16_t (*get_pixel)(uint32_t index), uint32_t offset) {
	uint16_t pixel = get_pixel(offset / FRAME_PIXEL_BYTES);
	switch (offset % FRAME_PIXEL_BYTES) {
		case 0:
			return rgb555_channel_to_666(pixel, 11);
		case 1:
			return (pixel >> 5) & 0x3FU;
		default:
			return rgb555_channel_to_666(pixel, 0);
	}
}

static bool wait_vblank(void) {
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_CRTC_VBLANK_STAT);
	stopwatch_t started = stopwatch_get();
	while ((ati_mm_read(W218X_GEN_INT_STATUS) & W218X_GEN_INT_STATUS_CRTC_VBLANK_STAT) == 0) {
		if (stopwatch_elapsed_us(started) > ATI_STREAM_FRAME_US * 2)
			return false;
		test_watchdog_serve();
	}
	return true;
}

/* A frame has three bus bytes per pixel and the panel in COLMOD 16-bit takes two, so the last third of the frame
 * wraps to the first half of the GRAM. */
static bool panel_line_has_frame_bytes(
	const struct lcd_controller *lcd,
	uint16_t (*get_pixel)(uint32_t index),
	uint32_t line
) {
	struct lcd_color pixels[DATA_WINDOW_WIDTH];
	if (!lcd->set_window(0, DATA_WINDOW_WIDTH - 1, line, line) || !lcd->read_pixels(pixels, DATA_WINDOW_WIDTH))
		return false;
	uint32_t offset = line * PANEL_LINE_BYTES;
	if (offset + PANEL_GRAM_BYTES < ATI_STREAM_PIXELS * FRAME_PIXEL_BYTES)
		offset += PANEL_GRAM_BYTES;
	for (uint32_t x = 0; x < DATA_WINDOW_WIDTH; x++) {
		uint16_t expected = (uint16_t) ((frame_bus_byte(get_pixel, offset + x * 2) << 8) |
			frame_bus_byte(get_pixel, offset + x * 2 + 1));
		uint16_t actual = panel_pixel_bus_bytes(&pixels[x]);
		if (actual != expected) {
			printf("# line %lu, pixel %lu: bus bytes %04X, expected %04X\n", line, x, actual, expected);
			return false;
		}
	}
	return true;
}

static void check_panel_frame(const char *name, const struct lcd_controller *lcd, uint16_t (*get_pixel)(uint32_t)) {
	test_check(name, panel_line_has_frame_bytes(lcd, get_pixel, 0) && panel_line_has_frame_bytes(lcd, get_pixel, 87) &&
		panel_line_has_frame_bytes(lcd, get_pixel, 88) && panel_line_has_frame_bytes(lcd, get_pixel, 175));
}

static bool panel_set_pixel_format(uint8_t format) {
	return lcd_transport->write_command(PCF8882_COLMOD) && lcd_transport->write_data(&format, 1);
}

static bool panel_line_has_frame_pixels(
	const struct lcd_controller *lcd,
	uint16_t (*get_pixel)(uint32_t index),
	uint32_t line
) {
	struct lcd_color pixels[DATA_WINDOW_WIDTH];
	if (!lcd->set_window(0, DATA_WINDOW_WIDTH - 1, line, line) || !lcd->read_pixels(pixels, DATA_WINDOW_WIDTH))
		return false;
	for (uint32_t x = 0; x < DATA_WINDOW_WIDTH; x++) {
		uint32_t offset = (line * ATI_BOARD_PANEL_WIDTH + x) * FRAME_PIXEL_BYTES;
		uint8_t red = frame_bus_byte(get_pixel, offset);
		uint8_t green = frame_bus_byte(get_pixel, offset + 1);
		uint8_t blue = frame_bus_byte(get_pixel, offset + 2);
		if (pixels[x].red != red || pixels[x].green != green || pixels[x].blue != blue) {
			printf("# line %lu, pixel %lu: %02X %02X %02X, expected %02X %02X %02X\n", line, x,
				pixels[x].red, pixels[x].green, pixels[x].blue, red, green, blue);
			return false;
		}
	}
	return true;
}

static void panel_clear(const struct lcd_controller *lcd) {
	static const struct lcd_color BLACK = { 0 };
	lcd->set_window(0, ATI_BOARD_PANEL_WIDTH - 1, 0, ATI_BOARD_PANEL_HEIGHT - 1);
	struct lcd_color line[ATI_BOARD_PANEL_WIDTH * 4];
	for (uint32_t i = 0; i < ARRAY_SIZE(line); i++)
		line[i] = BLACK;
	lcd->write_pixels(line, ARRAY_SIZE(line));
	lcd->set_window(0, ATI_BOARD_PANEL_WIDTH - 1, 0, ATI_BOARD_PANEL_HEIGHT - 1);
}

static bool stream_send_gradient_frame(void) {
	bool sent = ati_stream_enter(gradient_pixel);
	ati_stream_enable_display();
	ati_stream_send_frame();
	return sent;
}

static void test_frames(const struct lcd_controller *lcd) {
	test_category("Display frames from chip memory to the panel");
	panel_clear(lcd);
	test_check("RAMWR goes out through CLI1", stream_send_gradient_frame());
	check_panel_frame("one frame puts every surface pixel into the panel GRAM as three 6-bit channels", lcd,
		gradient_pixel);

	panel_clear(lcd);
	bool sent = panel_set_pixel_format(PCF8882_COLMOD_P_PIXEL_18_BIT) && stream_send_gradient_frame();
	test_check("the panel in COLMOD 18-bit takes the frame bytes as the 6-bit channels of its pixels", sent &&
		panel_line_has_frame_pixels(lcd, gradient_pixel, 0) &&
		panel_line_has_frame_pixels(lcd, gradient_pixel, ATI_BOARD_PANEL_HEIGHT - 1));
	panel_set_pixel_format(PCF8882_COLMOD_P_PIXEL_16_BIT);

	panel_clear(lcd);
	bool running = ati_stream_enter(equal_channels_pixel);
	ati_stream_set_clock_mode(1);
	ati_stream_enable_display();
	running &= wait_vblank();
	stopwatch_t started = stopwatch_get();
	for (uint32_t i = 0; i < CONTINUOUS_FRAMES; i++)
		running &= wait_vblank();
	uint32_t period_us = stopwatch_elapsed_us(started) / CONTINUOUS_FRAMES;
	ati_stream_leave();
	printf("# continuous mode: frame period %lu us, expected %u us\n", period_us, ATI_STREAM_FRAME_US);
	test_check("CLOCK_MODE 1 repeats frames at the pixel clock without a trigger (+- 3%)", running &&
		test_u32_in_interval(period_us, ATI_STREAM_FRAME_US * 97 / 100, ATI_STREAM_FRAME_US * 103 / 100));
	check_panel_frame("repeated frames fill the panel GRAM", lcd, equal_channels_pixel);
}

enum frame_encoding {
	FRAME_NOT_SENT,
	FRAME_RGB332,
	FRAME_RGB444_WORDS,
	FRAME_RGB444_PACKED,
	FRAME_RGB565,
	FRAME_RGB666,
	FRAME_RGB666_PACKED,
};

struct frame_format {
	uint32_t bus_width;
	uint32_t rgb_format;
	uint32_t lcd_type;
	enum frame_encoding encoding;
	const char *name;
};

static const struct frame_format FRAME_FORMATS[] = {
	{ W218X_TFT_CLI_PORT_CNTL_LCD_BUS_WIDTH_8BIT, 0, 1, FRAME_RGB444_PACKED,
		"8 lines, RGB_FORMAT 0, 4-bit channels: two pixels in three bytes" },
	{ W218X_TFT_CLI_PORT_CNTL_LCD_BUS_WIDTH_8BIT, 0, 3, FRAME_RGB444_PACKED,
		"8 lines, RGB_FORMAT 0, 6-bit channels: the low 4 bits of each" },
	{ W218X_TFT_CLI_PORT_CNTL_LCD_BUS_WIDTH_8BIT, 1, 3, FRAME_RGB565,
		"8 lines, RGB_FORMAT 1: RGB565, high byte first" },
	{ W218X_TFT_CLI_PORT_CNTL_LCD_BUS_WIDTH_8BIT, 1, 2, FRAME_RGB565,
		"8 lines, RGB_FORMAT 1, 5-bit channels stay in the low bits" },
	{ W218X_TFT_CLI_PORT_CNTL_LCD_BUS_WIDTH_8BIT, 2, 3, FRAME_RGB444_WORDS,
		"8 lines, RGB_FORMAT 2: 0RGB444, high byte first" },
	{ W218X_TFT_CLI_PORT_CNTL_LCD_BUS_WIDTH_8BIT, 3, 0, FRAME_RGB332,
		"8 lines, RGB_FORMAT 3, 3-bit channels: RGB332" },
	{ W218X_TFT_CLI_PORT_CNTL_LCD_BUS_WIDTH_8BIT, 3, 3, FRAME_RGB332,
		"8 lines, RGB_FORMAT 3, 6-bit channels: the low 3 bits of each" },
	{ W218X_TFT_CLI_PORT_CNTL_LCD_BUS_WIDTH_8BIT, 5, 3, FRAME_RGB444_WORDS,
		"8 lines, RGB_FORMAT 5: as 2" },
	{ W218X_TFT_CLI_PORT_CNTL_LCD_BUS_WIDTH_8BIT, 6, 3, FRAME_RGB444_WORDS,
		"8 lines, RGB_FORMAT 6: as 2" },
	{ W218X_TFT_CLI_PORT_CNTL_LCD_BUS_WIDTH_8BIT, 7, 3, FRAME_RGB444_WORDS,
		"8 lines, RGB_FORMAT 7: as 2" },
	{ W218X_TFT_CLI_PORT_CNTL_LCD_BUS_WIDTH_16BIT, 0, 3, FRAME_RGB444_WORDS,
		"16 lines, RGB_FORMAT 0: one 0RGB444 word per pixel" },
	{ W218X_TFT_CLI_PORT_CNTL_LCD_BUS_WIDTH_16BIT, 1, 3, FRAME_RGB565,
		"16 lines, RGB_FORMAT 1: one RGB565 word per pixel" },
	{ W218X_TFT_CLI_PORT_CNTL_LCD_BUS_WIDTH_16BIT, 2, 3, FRAME_RGB444_WORDS,
		"16 lines, RGB_FORMAT 2: as 0" },
	{ W218X_TFT_CLI_PORT_CNTL_LCD_BUS_WIDTH_16BIT, 3, 3, FRAME_RGB332,
		"16 lines, RGB_FORMAT 3: two RGB332 pixels per word, the first in the low byte" },
	{ W218X_TFT_CLI_PORT_CNTL_LCD_BUS_WIDTH_16BIT, 4, 3, FRAME_RGB666,
		"16 lines, RGB_FORMAT 4: two channels per word, 6 bits each" },
	{ W218X_TFT_CLI_PORT_CNTL_LCD_BUS_WIDTH_8BIT, 4, 3, FRAME_RGB666_PACKED,
		"8 lines, RGB_FORMAT 4 without NATIVE_666: the low 32 of 36 bits as x1R5G5B5 words" },
	{ 0, 1, 3, FRAME_NOT_SENT,
		"LCD_BUS_WIDTH 0: no byte for an 8-bit panel, the frame does not end" },
	{ 1U << W218X_TFT_CLI_PORT_CNTL_LCD_BUS_WIDTH_SHIFT, 1, 3, FRAME_NOT_SENT,
		"LCD_BUS_WIDTH 1: no byte for an 8-bit panel, the frame does not end" },
};

static const struct lcd_color FRAME_MARKER = { .red = 0x3F, .green = 0x3F, .blue = 0x00 };

static struct lcd_color frame_get_channels(uint32_t index, uint32_t lcd_type) {
	uint16_t pixel = gradient_pixel(index);
	uint32_t unused_bits = 3 - lcd_type;
	return (struct lcd_color) {
		.red = rgb555_channel_to_666(pixel, 11) >> unused_bits,
		.green = ((pixel >> 5) & 0x3FU) >> unused_bits,
		.blue = rgb555_channel_to_666(pixel, 0) >> unused_bits,
	};
}

static uint8_t encode_rgb332(const struct lcd_color *color) {
	return (uint8_t) ((color->red << 5) | ((color->green & 0x07U) << 2) | ((color->blue >> 1) & 0x03U));
}

static uint16_t encode_rgb444(const struct lcd_color *color) {
	return (uint16_t) (((color->red & 0x0FU) << 8) | ((color->green & 0x0FU) << 4) | (color->blue & 0x0FU));
}

static uint16_t encode_rgb565(const struct lcd_color *color) {
	return (uint16_t) (((color->red >> 1) << 11) | (color->green << 5) | (color->blue >> 1));
}

static uint32_t pack_rgb666(const struct lcd_color *color) {
	return ((uint32_t) color->red << 12) | ((uint32_t) color->green << 6) | color->blue;
}

/* The panel is on the low 8 lines, so it takes the low byte of every word of the 16-bit bus. */
static uint32_t encode_words(bool is_wide, uint16_t first, uint16_t second, uint8_t *bytes) {
	uint32_t size = 0;
	if (!is_wide)
		bytes[size++] = first >> 8;
	bytes[size++] = first & 0xFFU;
	if (!is_wide)
		bytes[size++] = second >> 8;
	bytes[size++] = second & 0xFFU;
	return size;
}

static uint32_t frame_encode_pair(const struct frame_format *format, uint32_t pair, uint8_t *bytes) {
	struct lcd_color first = frame_get_channels(pair * 2, format->lcd_type);
	struct lcd_color second = frame_get_channels(pair * 2 + 1, format->lcd_type);
	bool is_wide = format->bus_width == W218X_TFT_CLI_PORT_CNTL_LCD_BUS_WIDTH_16BIT;
	switch (format->encoding) {
		case FRAME_NOT_SENT:
			break;
		case FRAME_RGB332:
			bytes[0] = encode_rgb332(&first);
			bytes[1] = encode_rgb332(&second);
			return is_wide ? 1 : 2;
		case FRAME_RGB444_WORDS:
			return encode_words(is_wide, encode_rgb444(&first), encode_rgb444(&second), bytes);
		case FRAME_RGB444_PACKED:
			bytes[0] = encode_rgb444(&first) >> 4;
			bytes[1] = (uint8_t) ((encode_rgb444(&first) << 4) | (encode_rgb444(&second) >> 8));
			bytes[2] = encode_rgb444(&second) & 0xFFU;
			return 3;
		case FRAME_RGB565:
			return encode_words(is_wide, encode_rgb565(&first), encode_rgb565(&second), bytes);
		case FRAME_RGB666:
			bytes[0] = (uint8_t) ((first.red << 6) | first.green);
			bytes[1] = (uint8_t) ((first.blue << 6) | second.red);
			bytes[2] = (uint8_t) ((second.green << 6) | second.blue);
			return 3;
		case FRAME_RGB666_PACKED: {
			uint32_t packed = (pack_rgb666(&first) << 18) | pack_rgb666(&second);
			for (uint32_t i = 0; i < 2; i++) {
				uint16_t word = (uint16_t) (packed >> (i * 16));
				bytes[i * 3] = rgb555_channel_to_666(word, 10);
				bytes[i * 3 + 1] = rgb555_channel_to_666(word, 5);
				bytes[i * 3 + 2] = rgb555_channel_to_666(word, 0);
			}
			return 6;
		}
	}
	return 0;
}

static uint32_t frame_get_size(const struct frame_format *format) {
	uint8_t bytes[FRAME_PAIR_BYTES_MAX];
	return ATI_STREAM_PIXELS / 2 * frame_encode_pair(format, 0, bytes);
}

static uint8_t frame_get_byte(const struct frame_format *format, uint32_t offset) {
	uint8_t bytes[FRAME_PAIR_BYTES_MAX];
	uint32_t pair_bytes = frame_encode_pair(format, 0, bytes);
	frame_encode_pair(format, offset / pair_bytes, bytes);
	return bytes[offset % pair_bytes];
}

/* The panel window of DATA_WINDOW_WIDTH pixels at the byte @offset of a frame; a long frame wraps in the panel GRAM. */
static bool panel_select_offset(const struct lcd_controller *lcd, uint32_t offset) {
	uint32_t line = offset % PANEL_GRAM_BYTES / PANEL_LINE_BYTES;
	uint32_t column = offset % PANEL_LINE_BYTES / 2;
	return lcd->set_window(column, column + DATA_WINDOW_WIDTH - 1, line, line);
}

static bool panel_mark_offset(const struct lcd_controller *lcd, uint32_t offset) {
	struct lcd_color pixels[DATA_WINDOW_WIDTH];
	for (uint32_t x = 0; x < DATA_WINDOW_WIDTH; x++)
		pixels[x] = FRAME_MARKER;
	return panel_select_offset(lcd, offset) && lcd->write_pixels(pixels, DATA_WINDOW_WIDTH);
}

static bool panel_has_bytes(const struct lcd_controller *lcd, uint32_t offset, const uint8_t *expected) {
	struct lcd_color pixels[DATA_WINDOW_WIDTH];
	if (!panel_select_offset(lcd, offset) || !lcd->read_pixels(pixels, DATA_WINDOW_WIDTH))
		return false;
	for (uint32_t x = 0; x < DATA_WINDOW_WIDTH; x++) {
		uint16_t expected_pixel = (uint16_t) ((expected[x * 2] << 8) | expected[x * 2 + 1]);
		uint16_t actual_pixel = panel_pixel_bus_bytes(&pixels[x]);
		if (actual_pixel != expected_pixel) {
			printf("# byte %lu: %04X, expected %04X\n", offset + x * 2, actual_pixel, expected_pixel);
			return false;
		}
	}
	return true;
}

static bool panel_has_mark(const struct lcd_controller *lcd, uint32_t offset) {
	uint16_t marker = panel_pixel_bus_bytes(&FRAME_MARKER);
	uint8_t expected[PANEL_WINDOW_BYTES];
	for (uint32_t i = 0; i < PANEL_WINDOW_BYTES; i += 2) {
		expected[i] = marker >> 8;
		expected[i + 1] = marker & 0xFFU;
	}
	return panel_has_bytes(lcd, offset, expected);
}

static bool panel_has_frame_format(
	const struct lcd_controller *lcd,
	const struct frame_format *format,
	uint32_t offset
) {
	uint8_t expected[PANEL_WINDOW_BYTES];
	for (uint32_t i = 0; i < PANEL_WINDOW_BYTES; i++)
		expected[i] = frame_get_byte(format, offset + i);
	return panel_has_bytes(lcd, offset, expected);
}

static bool frame_send_format(
	const struct lcd_controller *lcd,
	const struct frame_format *format,
	uint32_t pclk_divider,
	bool *ended
) {
	bool sent = lcd->set_window(0, ATI_BOARD_PANEL_WIDTH - 1, 0, ATI_BOARD_PANEL_HEIGHT - 1) &&
		ati_stream_enter(gradient_pixel);
	ati_mm_write(W218X_LCD_FORMAT, format->lcd_type << W218X_LCD_FORMAT_LCD_TYPE_SHIFT);
	ati_mm_update(W218X_PCLK_SCLK_CNTL, W218X_PCLK_SCLK_CNTL_PCLK_POST_DIV,
		(pclk_divider - 1) << W218X_PCLK_SCLK_CNTL_PCLK_POST_DIV_SHIFT);
	ati_mm_write(W218X_TFT_CLI_PORT_CNTL,
		format->bus_width | (format->rgb_format << W218X_TFT_CLI_PORT_CNTL_RGB_FORMAT_SHIFT));
	if (format->encoding == FRAME_RGB666_PACKED)
		ati_mm_update(W218X_TFT_CLI_CNTL, W218X_TFT_CLI_CNTL_NATIVE_666, 0);
	ati_cli_hold_pads(BIT(ATI_LCD_PAD_GCLK) | BIT(ATI_LCD_PAD_LCDD16));
	ati_stream_enable_display();
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_TFT_CLI_FRAME_STAT);
	ati_stream_send_frame();
	*ended = (ati_mm_read(W218X_GEN_INT_STATUS) & W218X_GEN_INT_STATUS_TFT_CLI_FRAME_STAT) != 0;
	return sent;
}

static bool check_frame_format(const struct lcd_controller *lcd, const struct frame_format *format) {
	uint32_t size = frame_get_size(format);
	uint32_t last = size - PANEL_WINDOW_BYTES;
	uint32_t first = size > PANEL_GRAM_BYTES ? PANEL_GRAM_BYTES : 0;
	bool has_mark_after = size < PANEL_GRAM_BYTES;
	bool ready = panel_mark_offset(lcd, 0) && panel_mark_offset(lcd, last) &&
		(!has_mark_after || panel_mark_offset(lcd, size));
	bool ended = false;
	return ready && frame_send_format(lcd, format, ATI_BOARD_PANEL_PCLK_DIVIDER, &ended) && ended &&
		panel_has_frame_format(lcd, format, first) && panel_has_frame_format(lcd, format, last) &&
		(!has_mark_after || panel_has_mark(lcd, size));
}

static bool check_frame_not_sent(const struct lcd_controller *lcd, const struct frame_format *format) {
	bool ended = false;
	return panel_mark_offset(lcd, 0) && frame_send_format(lcd, format, ATI_BOARD_PANEL_PCLK_DIVIDER, &ended) &&
		!ended && panel_has_mark(lcd, 0);
}

static void test_frame_formats(const struct lcd_controller *lcd) {
	test_category("Display frames by RGB_FORMAT and LCD_BUS_WIDTH");
	for (uint32_t i = 0; i < ARRAY_SIZE(FRAME_FORMATS); i++) {
		const struct frame_format *format = &FRAME_FORMATS[i];
		bool is_sent = format->encoding != FRAME_NOT_SENT;
		test_check(format->name, is_sent ? check_frame_format(lcd, format) : check_frame_not_sent(lcd, format));
	}
}

static void test_fast_pixel_clock(const struct lcd_controller *lcd) {
	static const struct frame_format FORMAT = {
		W218X_TFT_CLI_PORT_CNTL_LCD_BUS_WIDTH_8BIT, 1, 3, FRAME_RGB565, "RGB565",
	};
	const uint32_t LAST_LINE = PANEL_GRAM_BYTES - PANEL_LINE_BYTES;
	test_category("Pixel clock faster than the panel bus");
	bool ended = false;
	bool sent = panel_mark_offset(lcd, 0) && panel_mark_offset(lcd, LAST_LINE) &&
		frame_send_format(lcd, &FORMAT, FAST_PCLK_DIVIDER, &ended);
	test_check("the frame starts with its first pixels", sent && panel_has_frame_format(lcd, &FORMAT, 0));
	test_check("pixels are lost: the last line of the panel gets no byte", panel_has_mark(lcd, LAST_LINE));
	test_check("TFT_CLI_FRAME_STAT stays clear", sent && !ended);
}

static uint32_t wait_frame_end(stopwatch_t started) {
	uint32_t end = W218X_GEN_INT_STATUS_TFT_CLI_FRAME_STAT;
	while ((ati_mm_read(W218X_GEN_INT_STATUS) & end) == 0) {
		if (stopwatch_elapsed_us(started) > ATI_STREAM_FRAME_US * 3)
			return 0;
		test_watchdog_serve();
	}
	ati_mm_write(W218X_GEN_INT_STATUS, end);
	return stopwatch_elapsed_us(started);
}

static uint16_t halves_pixel(uint32_t index) {
	return index < ATI_STREAM_PIXELS / 2 ? 0xFFFF : 0;
}

static bool panel_line_is(const struct lcd_controller *lcd, uint32_t line, uint16_t pixel) {
	uint8_t level = rgb555_channel_to_666(pixel, 0);
	struct lcd_color color = { 0 };
	if (!lcd->set_window(0, 0, line, line) || !lcd->read_pixels(&color, 1))
		return false;
	if (color.red == level && color.green == level && color.blue == level)
		return true;
	printf("# line %lu: %02X %02X %02X, expected %02X\n", line, color.red, color.green, color.blue, level);
	return false;
}

/* The scan does not restart: the port counts the lines of a whole frame again, from the line of the second start. */
static void test_restarted_frame(const struct lcd_controller *lcd) {
	test_category("TFT_CLI_FRAME_START while a frame runs");
	uint32_t restart_us = ATI_STREAM_FRAME_US / 2;
	bool is_entered = panel_set_pixel_format(PCF8882_COLMOD_P_PIXEL_18_BIT) &&
		lcd->set_window(0, ATI_BOARD_PANEL_WIDTH - 1, 0, ATI_BOARD_PANEL_HEIGHT - 1) && ati_stream_enter(halves_pixel);
	ati_stream_enable_display();
	stopwatch_usleep_wd(ATI_STREAM_FRAME_US * 2);
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_TFT_CLI_FRAME_STAT);
	ati_mm_write(W218X_TFT_CLI_FRAME_START, W218X_TFT_CLI_FRAME_START_START);
	stopwatch_usleep_wd(restart_us);
	stopwatch_t started = stopwatch_get();
	uint32_t before = ati_mm_read(W218X_GEN_STATUS);
	ati_mm_write(W218X_TFT_CLI_FRAME_START, W218X_TFT_CLI_FRAME_START_START);
	uint32_t after = ati_mm_read(W218X_GEN_STATUS);
	uint32_t end_us = wait_frame_end(started);
	printf("# the frame ends %lu us after the second start\n", end_us);
	test_check("the scan goes on from its line", (before & W218X_GEN_STATUS_LINE) != 0 &&
		test_u32_in_interval(after & W218X_GEN_STATUS_LINE, before & W218X_GEN_STATUS_LINE,
			(before & W218X_GEN_STATUS_LINE) + 1));
	test_eq_u32("CLI_CLK_SEL is clear while a frame runs", 0, after & W218X_GEN_STATUS_CLI_CLK_SEL);
	test_check("the frame ends one frame period after the second start", is_entered && test_u32_in_interval(end_us,
		ATI_STREAM_FRAME_US * (100 - FRAME_END_TOLERANCE_PERCENT) / 100,
		ATI_STREAM_FRAME_US * (100 + FRAME_END_TOLERANCE_PERCENT) / 100));
	test_eq_u32("no second frame follows", 0, wait_frame_end(stopwatch_get()));
	test_eq_u32("the stopped scan stays on its last line with CLI_CLK_SEL set",
		W218X_GEN_STATUS_CLI_CLK_SEL | (ATI_BOARD_PANEL_V_TOTAL - 1),
		ati_mm_read(W218X_GEN_STATUS) & (W218X_GEN_STATUS_CLI_CLK_SEL | W218X_GEN_STATUS_LINE));
	ati_stream_leave();
	bool is_top_first = panel_line_is(lcd, ATI_BOARD_PANEL_HEIGHT / 4, halves_pixel(0));
	bool is_bottom_last = panel_line_is(lcd, ATI_BOARD_PANEL_HEIGHT * 3 / 4, halves_pixel(ATI_STREAM_PIXELS - 1));
	test_check("the panel still gets the lines in their order", is_top_first && is_bottom_last);
	panel_set_pixel_format(PCF8882_COLMOD_P_PIXEL_16_BIT);
}

static void test_lcd_types_without_pixels(const struct lcd_controller *lcd) {
	test_category("LCD_TYPE without pixels");
	uint8_t ones[PANEL_WINDOW_BYTES];
	memset(ones, 0xFF, sizeof(ones));
	uint32_t wrong = 0;
	for (uint32_t type = FIRST_CODE_WITHOUT_PIXELS; type < LCD_TYPE_CODES; type++) {
		const struct frame_format format = {
			W218X_TFT_CLI_PORT_CNTL_LCD_BUS_WIDTH_8BIT, 1, type, FRAME_RGB565, "RGB565",
		};
		bool ended = false;
		uint32_t last = PANEL_GRAM_BYTES - PANEL_WINDOW_BYTES;
		bool is_right = panel_mark_offset(lcd, 0) && panel_mark_offset(lcd, last) &&
			frame_send_format(lcd, &format, ATI_BOARD_PANEL_PCLK_DIVIDER, &ended) && ended &&
			panel_has_bytes(lcd, 0, ones) && panel_has_bytes(lcd, last, ones);
		wrong |= is_right ? 0 : BIT(type);
		test_watchdog_reset();
	}
	test_eq_u32("codes 10 to 15 send a whole frame of ones", 0, wrong);
}

static bool stream_wait_cli_clock(void) {
	stopwatch_t started = stopwatch_get();
	while ((ati_mm_read(W218X_GEN_STATUS) & W218X_GEN_STATUS_CLI_CLK_SEL) == 0) {
		if (stopwatch_elapsed_us(started) > ATI_STREAM_FRAME_US * 3)
			return false;
		test_watchdog_serve();
	}
	return true;
}

/* Returns the time from a vertical blank to CLI_CLK_SEL, with CLOCK_MODE cleared @delay_us after the blank. */
static uint32_t stream_measure_stop(uint32_t delay_us, bool *stopped) {
	*stopped = ati_stream_enter(equal_channels_pixel);
	ati_stream_set_clock_mode(1);
	ati_stream_enable_display();
	*stopped &= wait_vblank() && wait_vblank();
	stopwatch_t started = stopwatch_get();
	stopwatch_usleep_wd(delay_us);
	*stopped &= (ati_mm_read(W218X_GEN_STATUS) & W218X_GEN_STATUS_CLI_CLK_SEL) == 0;
	ati_stream_set_clock_mode(0);
	*stopped &= stream_wait_cli_clock();
	uint32_t stop_us = stopwatch_elapsed_us(started);
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_CRTC_VBLANK_STAT);
	stopwatch_usleep_wd(ATI_STREAM_FRAME_US * 3 / 2);
	*stopped &= (ati_mm_read(W218X_GEN_INT_STATUS) & W218X_GEN_INT_STATUS_CRTC_VBLANK_STAT) == 0;
	ati_stream_leave();
	return stop_us;
}

/* The panel gets no RAMWR for the second frame, so it lands where the stream stopped. */
static void test_restart_after_stop(const struct lcd_controller *lcd) {
	bool sent = panel_set_pixel_format(PCF8882_COLMOD_P_PIXEL_18_BIT) &&
		lcd->set_window(0, ATI_BOARD_PANEL_WIDTH - 1, 0, ATI_BOARD_PANEL_HEIGHT - 1) && ati_stream_enter(halves_pixel);
	ati_stream_set_clock_mode(1);
	ati_stream_enable_display();
	sent &= wait_vblank() && wait_vblank();
	stopwatch_usleep_wd(ATI_STREAM_FRAME_US / 2);
	ati_stream_set_clock_mode(0);
	sent &= stream_wait_cli_clock();
	ati_stream_disable_display();
	ati_stream_port_disable();
	for (uint32_t i = 0; i < ATI_STREAM_PIXELS; i += 2)
		ati_write32(ATI_SRAM_BASE + i * sizeof(uint16_t), ~(halves_pixel(i) * 0x10001U));
	ati_stream_port_enable();
	ati_stream_enable_display();
	ati_stream_send_frame();
	bool is_top_first = panel_line_is(lcd, ATI_BOARD_PANEL_HEIGHT / 4, halves_pixel(ATI_STREAM_PIXELS - 1));
	bool is_bottom_last = panel_line_is(lcd, ATI_BOARD_PANEL_HEIGHT * 3 / 4, halves_pixel(0));
	test_check("a frame after CLI_CLK_SEL starts at the top of the panel without RAMWR", sent && is_top_first &&
		is_bottom_last);
	panel_set_pixel_format(PCF8882_COLMOD_P_PIXEL_16_BIT);
}

static void test_continuous_stop(const struct lcd_controller *lcd) {
	test_category("End of the continuous mode");
	static const struct {
		const char *name;
		uint32_t delay_us;
		uint32_t frames;
	} CASES[] = {
		{ "clearing CLOCK_MODE in the active lines ends the frame before CLI_CLK_SEL", ATI_STREAM_FRAME_US / 4, 1 },
		{ "clearing CLOCK_MODE in the vertical blank sends one more frame before CLI_CLK_SEL",
			ATI_STREAM_FRAME_US * 15 / 16, 2 },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		uint32_t expected_us = CASES[i].frames * ATI_STREAM_FRAME_US;
		bool stopped = false;
		uint32_t stop_us = stream_measure_stop(CASES[i].delay_us, &stopped);
		printf("# CLOCK_MODE cleared after %lu us, CLI_CLK_SEL after %lu us, expected %lu us\n", CASES[i].delay_us,
			stop_us, expected_us);
		test_check(CASES[i].name, stopped &&
			test_u32_in_interval(stop_us, expected_us * 97 / 100, expected_us * 101 / 100));
	}
	test_restart_after_stop(lcd);
}

/* Every OVERLAY_WIDTH bytes of the Y plane have their own level, so the panel shows which pitch is in use. */
static void overlay_write_source(void) {
	for (uint32_t offset = 0; offset < OVERLAY_PLANE_BYTES; offset += 4) {
		ati_write32(OVERLAY_Y + offset, (0x20U + offset / OVERLAY_WIDTH * 8U) * 0x01010101U);
		ati_write32(OVERLAY_CHROMA + offset, 0x80808080U);
	}
}

static void overlay_configure(void) {
	ati_mm_write(W218X_OV1_DB_BUF_CNTL, W218X_OV1_DB_BUF_CNTL_EN_DB_BUF);
	ati_mm_write(W218X_DISP_YUV_CNTL, W218X_DISP_YUV_CNTL_YUV2RGB_EN);
	ati_mm_write(W218X_OV1_BUF_SELECT, 0);
	ati_mm_write(W218X_OV1_BUF_SOURCE, 0);
	ati_mm_write(W218X_OV1_ROTATE, 0);
	ati_mm_write(W218X_OV1_GRAPHIC_KEY, W218X_OV1_GRAPHIC_KEY_MASK | equal_channels_pixel(0));
	ati_mm_write(W218X_OV1_U_PITCH, OVERLAY_WIDTH / 2);
	ati_mm_write(W218X_OV1_V_PITCH, OVERLAY_WIDTH / 2);
	ati_mm_write(W218X_OV1_BUF0_Y_PNTR, OVERLAY_Y);
	ati_mm_write(W218X_OV1_BUF0_U_PNTR, OVERLAY_CHROMA);
	ati_mm_write(W218X_OV1_BUF0_V_PNTR, OVERLAY_CHROMA);
	ati_mm_write(W218X_OV1_H_WINDOW, OVERLAY_WIDTH << W218X_OV1_H_WINDOW_END_SHIFT);
	ati_mm_write(W218X_OV1_V_WINDOW, OVERLAY_LINES << W218X_OV1_V_WINDOW_END_SHIFT);
	ati_mm_write(W218X_OV1_SCALE_CNTL, W218X_OV1_SCALE_CNTL_SCALE_EN);
	ati_mm_write(W218X_OV1_H_STEP, OVERLAY_STEP_ONE_PIXEL);
	ati_mm_write(W218X_OV1_V_STEP, OVERLAY_STEP_ONE_PIXEL);
	ati_mm_write(W218X_OV1_SRC_WIDTH, OVERLAY_WIDTH);
	ati_mm_write(W218X_OV1_SRC_HEIGHT, OVERLAY_LINES);
	ati_mm_write(W218X_OV1_VIDEO_CNTL, OVERLAY_CONTROL);
}

static bool overlay_frame_begin(const struct lcd_controller *lcd) {
	return lcd->set_window(0, ATI_BOARD_PANEL_WIDTH - 1, 0, ATI_BOARD_PANEL_HEIGHT - 1) &&
		ati_stream_enter(equal_channels_pixel);
}

static bool overlay_frame_show(const struct lcd_controller *lcd, uint8_t *levels) {
	ati_stream_send_frame();
	for (uint32_t line = 0; line < OVERLAY_LINES; line++) {
		struct lcd_color pixels[DATA_WINDOW_WIDTH];
		if (!lcd->set_window(0, DATA_WINDOW_WIDTH - 1, line, line) || !lcd->read_pixels(pixels, DATA_WINDOW_WIDTH))
			return false;
		levels[line] = pixels[DATA_WINDOW_WIDTH / 2].green;
	}
	return true;
}

/* The source levels grow with the address, so every line after the first is brighter with the wide pitch. The last line
 * depends on the scaler. */
static bool overlay_has_wide_pitch(const uint8_t *levels, const uint8_t *narrow_levels) {
	for (uint32_t line = 1; line < OVERLAY_LINES - 1; line++) {
		if (levels[line] <= narrow_levels[line])
			return false;
	}
	return true;
}

static bool overlay_levels_grow(const uint8_t *levels) {
	for (uint32_t line = 1; line < OVERLAY_LINES - 1; line++) {
		if (levels[line] <= levels[line - 1])
			return false;
	}
	return true;
}

static void test_overlay_latch(const struct lcd_controller *lcd) {
	test_category("Overlay register double buffering");
	uint8_t narrow[OVERLAY_LINES] = { 0 };
	uint8_t wide[OVERLAY_LINES] = { 0 };
	uint8_t levels[OVERLAY_LINES] = { 0 };
	bool sent = panel_set_pixel_format(PCF8882_COLMOD_P_PIXEL_18_BIT) && overlay_frame_begin(lcd);
	overlay_write_source();
	overlay_configure();
	ati_mm_write(W218X_OV1_Y_PITCH, OVERLAY_WIDTH);
	ati_stream_enable_display();
	sent &= overlay_frame_show(lcd, narrow);
	test_check("without a register group the registers apply without a request", sent && overlay_levels_grow(narrow));

	sent = overlay_frame_begin(lcd);
	ati_mm_write(W218X_OV1_DB_BUF_CNTL, OVERLAY_LATCH_UPDATE);
	ati_mm_write(W218X_OV1_Y_PITCH, OVERLAY_WIDTH * 2);
	ati_stream_enable_display();
	ati_mm_write(W218X_OV1_DB_BUF_CNTL, OVERLAY_LATCH_UPDATE | W218X_OV1_DB_BUF_CNTL_UPDATE_DB_BUF_DONE);
	sent &= overlay_frame_show(lcd, wide);
	test_check("a request with EN_CRTC applies the new pitch", sent && overlay_has_wide_pitch(wide, narrow));

	sent = overlay_frame_begin(lcd);
	ati_mm_write(W218X_OV1_Y_PITCH, OVERLAY_WIDTH);
	ati_mm_write(W218X_OV1_BUF0_Y_PNTR, OVERLAY_CHROMA);
	ati_mm_write(W218X_OV1_DB_BUF_CNTL, OVERLAY_LATCH_UPDATE | W218X_OV1_DB_BUF_CNTL_UPDATE_DB_BUF_DONE);
	ati_stream_enable_display();
	sent &= overlay_frame_show(lcd, levels);
	test_check("a request without EN_CRTC is lost: pitch and pointer stay", sent &&
		memcmp(levels, wide, sizeof(levels)) == 0);

	sent = overlay_frame_begin(lcd);
	ati_mm_write(W218X_OV1_BUF0_Y_PNTR, OVERLAY_Y);
	ati_mm_write(W218X_OV1_DB_BUF_CNTL, W218X_OV1_DB_BUF_CNTL_EN_DB_BUF);
	ati_stream_enable_display();
	sent &= overlay_frame_show(lcd, levels);
	test_check("a frame without register groups shows the current registers", sent &&
		memcmp(levels, narrow, sizeof(levels)) == 0);

	sent = overlay_frame_begin(lcd);
	ati_mm_write(W218X_OV1_BUF0_Y_PNTR, OVERLAY_CHROMA);
	ati_mm_write(W218X_OV1_DB_BUF_CNTL, OVERLAY_LATCH_UPDATE | W218X_OV1_DB_BUF_CNTL_UPDATE_DB_BUF_DONE);
	ati_stream_enable_display();
	sent &= overlay_frame_show(lcd, levels);
	test_check("frames without register groups keep the registers of the last request", sent &&
		memcmp(levels, wide, sizeof(levels)) == 0);

	sent = overlay_frame_begin(lcd);
	ati_mm_write(W218X_OV1_BUF0_Y_PNTR, OVERLAY_Y);
	ati_stream_enable_display();
	ati_mm_write(W218X_OV1_DB_BUF_CNTL, W218X_OV1_DB_BUF_CNTL_EN_DB_BUF);
	sent &= overlay_frame_show(lcd, levels) && overlay_frame_begin(lcd);
	ati_mm_write(W218X_OV1_BUF0_Y_PNTR, OVERLAY_CHROMA);
	ati_mm_write(W218X_OV1_DB_BUF_CNTL, OVERLAY_LATCH_UPDATE | W218X_OV1_DB_BUF_CNTL_UPDATE_DB_BUF_DONE);
	ati_stream_enable_display();
	sent &= overlay_frame_show(lcd, levels);
	test_check("clearing the register groups with EN_CRTC is a request", sent &&
		memcmp(levels, narrow, sizeof(levels)) == 0);

	ati_mm_write(W218X_OV1_VIDEO_CNTL, 0);
	ati_mm_write(W218X_OV1_DB_BUF_CNTL, 0);
	panel_set_pixel_format(PCF8882_COLMOD_P_PIXEL_16_BIT);
}

static void overlay_write_colors(uint32_t format) {
	for (uint32_t line = 0; line < OVERLAY_LINES; line++) {
		for (uint32_t i = 0; i < OVERLAY_COLORS; i++) {
			const struct overlay_color_case *color = &OVERLAY_COLOR_CASES[i];
			uint32_t luma = line * OVERLAY_COLORS_WIDTH + i * OVERLAY_COLOR_PIXELS;
			ati_write32(OVERLAY_Y + luma, color->y * 0x01010101U);
			ati_write32(OVERLAY_Y + luma + 4, color->y * 0x01010101U);
			if (format == W218X_OV1_VIDEO_CNTL_FORMAT_NV12) {
				uint32_t chroma = line / 2 * OVERLAY_COLORS_WIDTH + i * OVERLAY_COLOR_PIXELS;
				ati_write32(OVERLAY_CHROMA + chroma, color->u * 0x00010001U + color->v * 0x01000100U);
				ati_write32(OVERLAY_CHROMA + chroma + 4, color->u * 0x00010001U + color->v * 0x01000100U);
			} else {
				uint32_t chroma = line / 2 * OVERLAY_COLORS_WIDTH / 2 + i * OVERLAY_COLOR_PIXELS / 2;
				ati_write32(OVERLAY_CHROMA + chroma, color->u * 0x01010101U);
				ati_write32(OVERLAY_COLORS_V + chroma, color->v * 0x01010101U);
			}
		}
	}
}

static uint32_t overlay_count_wrong_colors(const struct lcd_controller *lcd) {
	uint32_t wrong = 0;
	for (uint32_t i = 0; i < OVERLAY_COLORS; i++) {
		const struct overlay_color_case *color = &OVERLAY_COLOR_CASES[i];
		uint32_t start = i * OVERLAY_COLOR_PIXELS;
		struct lcd_color pixels[OVERLAY_COLOR_PIXELS] = { 0 };
		bool read = lcd->set_window(start, start + OVERLAY_COLOR_PIXELS - 1, OVERLAY_LINES / 2, OVERLAY_LINES / 2) &&
			lcd->read_pixels(pixels, OVERLAY_COLOR_PIXELS);
		const struct lcd_color *actual = &pixels[OVERLAY_COLOR_PIXELS / 2];
		if (!read || memcmp(actual, &color->expected, sizeof(*actual)) != 0) {
			printf("# YUV %d %d %d: RGB666 %02X %02X %02X, expected %02X %02X %02X\n", color->y, color->u, color->v,
				actual->red, actual->green, actual->blue,
				color->expected.red, color->expected.green, color->expected.blue);
			wrong++;
		}
	}
	return wrong;
}

static void check_overlay_colors(const struct lcd_controller *lcd, const char *name, uint32_t format) {
	bool is_planar = format == W218X_OV1_VIDEO_CNTL_FORMAT_YUV420;
	uint32_t chroma_pitch = is_planar ? OVERLAY_COLORS_WIDTH / 2 : OVERLAY_COLORS_WIDTH;
	bool sent = panel_set_pixel_format(PCF8882_COLMOD_P_PIXEL_18_BIT) && overlay_frame_begin(lcd);
	overlay_write_colors(format);
	overlay_configure();
	ati_mm_write(W218X_OV1_BUF0_V_PNTR, is_planar ? OVERLAY_COLORS_V : 0);
	ati_mm_write(W218X_OV1_Y_PITCH, OVERLAY_COLORS_WIDTH);
	ati_mm_write(W218X_OV1_U_PITCH, chroma_pitch);
	ati_mm_write(W218X_OV1_V_PITCH, is_planar ? chroma_pitch : 0);
	ati_mm_write(W218X_OV1_H_WINDOW, OVERLAY_COLORS_WIDTH << W218X_OV1_H_WINDOW_END_SHIFT);
	ati_mm_write(W218X_OV1_SRC_WIDTH, OVERLAY_COLORS_WIDTH);
	ati_mm_update(W218X_OV1_VIDEO_CNTL, W218X_OV1_VIDEO_CNTL_LINE_WORDS | W218X_OV1_VIDEO_CNTL_FORMAT,
		(OVERLAY_COLORS_LINE_WORDS << W218X_OV1_VIDEO_CNTL_LINE_WORDS_SHIFT) | format);
	ati_stream_enable_display();
	ati_stream_send_frame();
	uint32_t wrong = overlay_count_wrong_colors(lcd);
	test_check(name, sent && wrong == 0);

	ati_mm_write(W218X_OV1_VIDEO_CNTL, 0);
	ati_mm_write(W218X_OV1_DB_BUF_CNTL, 0);
	panel_set_pixel_format(PCF8882_COLMOD_P_PIXEL_16_BIT);
}

static void test_overlay_colors(const struct lcd_controller *lcd) {
	test_category("Overlay YUV to RGB conversion");
	check_overlay_colors(lcd, "16 colours in YUV420, with inputs outside 16..235 and 16..240 clamped",
		W218X_OV1_VIDEO_CNTL_FORMAT_YUV420);
	check_overlay_colors(lcd, "the same colours in NV12, U before V in one plane", W218X_OV1_VIDEO_CNTL_FORMAT_NV12);
}

enum owned_pads_level {
	PADS_LOW,
	PADS_HIGH,
	PADS_FOLLOW_GPIO,
	PADS_OTHER,
};

static uint32_t read_owned_pads(uint32_t owner, uint32_t outputs) {
	ati_mm_write(W218X_CLI_PAD_OWNER, owner);
	ati_mm_write(W218X_LCD_PAD_OUT, W218X_LCD_PAD_OUT_GPIO_ALL | outputs);
	stopwatch_usleep(PAD_SETTLE_US);
	return ati_mm_read(W218X_LCD_PAD_IN) & W218X_LCD_PAD_IN_PADS;
}

static enum owned_pads_level get_owned_pads_level(uint32_t owner, uint32_t pads) {
	uint32_t at_low = read_owned_pads(owner, 0) & pads;
	uint32_t at_high = read_owned_pads(owner, W218X_LCD_PAD_OUT_PADS) & pads;
	if (at_low == 0 && at_high == 0)
		return PADS_LOW;
	if (at_low == pads && at_high == pads)
		return PADS_HIGH;
	if (at_low == 0 && at_high == pads)
		return PADS_FOLLOW_GPIO;
	return PADS_OTHER;
}

struct pad_owner_case {
	const char *name;
	uint32_t field_shift;
	uint32_t pads;
	enum owned_pads_level levels[PAD_OWNER_CODES];
};

static const struct pad_owner_case PAD_OWNER_CASES[] = {
	{ "LCDD0_7 holds LCDD0-7 low with codes 1-4 and high with 5-7", W218X_CLI_PAD_OWNER_LCDD0_7_SHIFT, PADS_LCDD0_7,
		{ PADS_FOLLOW_GPIO, PADS_LOW, PADS_LOW, PADS_LOW, PADS_LOW, PADS_HIGH, PADS_HIGH, PADS_HIGH } },
	{ "LCDD8_15 holds LCDD8-15 low with codes 1-4 and high with 5-7", W218X_CLI_PAD_OWNER_LCDD8_15_SHIFT, PADS_LCDD8_15,
		{ PADS_FOLLOW_GPIO, PADS_LOW, PADS_LOW, PADS_LOW, PADS_LOW, PADS_HIGH, PADS_HIGH, PADS_HIGH } },
	{ "CTRL_PADS holds LCDD16, LCDD17, DCLK, GS and GCLK low with code 4 and high with the others",
		W218X_CLI_PAD_OWNER_CTRL_PADS_SHIFT,
		BIT(ATI_LCD_PAD_LCDD16) | BIT(ATI_LCD_PAD_LCDD17) | BIT(ATI_LCD_PAD_DCLK) | BIT(ATI_LCD_PAD_GS) |
			BIT(ATI_LCD_PAD_GCLK),
		{ PADS_FOLLOW_GPIO, PADS_HIGH, PADS_HIGH, PADS_HIGH, PADS_LOW, PADS_HIGH, PADS_HIGH, PADS_HIGH } },
	{ "CTRL_PADS holds LS low with codes 1, 2 and 4 and high with the others", W218X_CLI_PAD_OWNER_CTRL_PADS_SHIFT,
		BIT(ATI_LCD_PAD_LS),
		{ PADS_FOLLOW_GPIO, PADS_LOW, PADS_LOW, PADS_HIGH, PADS_LOW, PADS_HIGH, PADS_HIGH, PADS_HIGH } },
};

static void test_pad_owner(void) {
	test_category("CLI_PAD_OWNER over pads in GPIO mode");
	ati_cli_cpu_mode_enter(0);
	ati_mm_write(W218X_LCD_PAD_IE, W218X_LCD_PAD_IE_PADS);
	ati_mm_write(W218X_LCDD_CNTL2, W218X_LCDD_CNTL2_LCDD_OE);
	for (uint32_t i = 0; i < ARRAY_SIZE(PAD_OWNER_CASES); i++) {
		const struct pad_owner_case *test = &PAD_OWNER_CASES[i];
		uint32_t wrong = 0;
		for (uint32_t code = 0; code < PAD_OWNER_CODES; code++) {
			uint32_t owner = W218X_CLI_PAD_OWNER_ACTIVE | (code << test->field_shift);
			wrong |= get_owned_pads_level(owner, test->pads) == test->levels[code] ? 0 : BIT(code);
		}
		test_eq_u32(test->name, 0, wrong);
	}
	uint32_t inactive = W218X_CLI_PAD_OWNER_CTRL_PADS | W218X_CLI_PAD_OWNER_LCDD0_7 | W218X_CLI_PAD_OWNER_LCDD8_15;
	test_eq_u32("without ACTIVE LCDD0-15 follow LCD_PAD_OUT", PADS_FOLLOW_GPIO,
		get_owned_pads_level(inactive, PADS_LCDD0_7 | PADS_LCDD8_15));
	ati_cli_cpu_mode_leave();
}

int main(void) {
	test_start("ATI W218x TFT-CLI port on the board panel");
	lcd_transport->init();
	const struct lcd_controller *lcd = lcd_transport_ati_detect_controller();
	if (!test_check("board panel detected", lcd != NULL))
		return test_finish();
	lcd_transport->reset_controller();
	if (!test_check("panel initializes through bypass", lcd->initialize()))
		return test_finish();
	/* Measured: after a second panel reset and initialization in one boot, pixels written through the
	 * bypass read back changed (0xFFE0 as 0xF7E9), so the GRAM checks run on the first initialization. */
	test_data_words(lcd);
	test_frames(lcd);
	test_frame_formats(lcd);
	test_fast_pixel_clock(lcd);
	test_restarted_frame(lcd);
	test_continuous_stop(lcd);
	test_overlay_latch(lcd);
	test_overlay_colors(lcd);
	test_lcd_types_without_pixels(lcd);
	test_cpu_mode_bytes(lcd);
	test_cli_reset_pad(lcd);
	test_pad_owner();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
