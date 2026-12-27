#include <pmb887x.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "ati/common/panel-stream.h"
#include "ati/layers/layers.h"
#include "lcd/lcd-controller.h"
#include "test.h"

#define FORMAT(type) ((type) << W218X_LCD_FORMAT_LCD_TYPE_SHIFT)
#define STN_FM(mode) ((mode) << W218X_LCD_FORMAT_STN_FM_SHIFT)
#define TFT_FM(mode) ((mode) << W218X_LCD_FORMAT_TFT_FM_SHIFT)
#define TFT_TYPES 4U
#define TFT_WIDEST_TYPE 3U
#define TFT_NARROWEST_BITS 3U
#define TFT_FM_DARKER 3U
#define TFT_LINES 0x3FFFFU
#define STN_LEVEL_BITS 4U
#define STN_LEVELS (1U << STN_LEVEL_BITS)
#define SCATTERED_ROWS 5U
#define GROUP_COLORS_MAX 16U
#define CHECKED_ROWS 5U
#define CHECKED_PIXELS (ATI_BOARD_PANEL_WIDTH * CHECKED_ROWS)
#define SPLIT_FIRST_TRANSFER 6U
#define SPLIT_CLOCK_LINE 8U
#define SPLIT_CLOCK_PERIOD 16U
/* Measured: the level of SPLIT_CLOCK_LINE from the first group of a line, bit 0 first. */
#define SPLIT_CLOCK_PATTERN 0xC633U
#define SPLIT_HALF_TRANSFERS 3U

enum dither {
	DITHER_OFF,
	DITHER_2_OF_17,
	DITHER_1_OF_5,
	DITHER_1_OF_4,
	DITHER_1_OF_3,
	DITHER_2_OF_5,
	DITHER_3_OF_7,
	DITHER_1_OF_2,
	DITHER_4_OF_7,
	DITHER_3_OF_5,
	DITHER_2_OF_3,
	DITHER_12_OF_17,
	DITHER_3_OF_4,
	DITHER_4_OF_5,
	DITHER_15_OF_17,
	DITHER_ON,
};

/* Bit n of @ones is pixel n of row 0 in the first frame. Every row and frame shifts the pattern. */
struct dither_pattern {
	uint32_t period;
	uint32_t ones;
	uint32_t row_step;
	uint32_t frame_step;
	bool is_scattered;
	uint8_t row_shifts[SCATTERED_ROWS];
	uint8_t frame_shifts[SCATTERED_ROWS];
};

struct channel {
	uint32_t value;
	uint32_t bits;
};

/* An STN panel takes one bit per colour, and one shift clock takes a group of them.
 * @lines has the port line of every colour of a group. */
struct stn_type {
	uint32_t pixel_colors;
	uint32_t group_colors;
	bool is_split;
	uint8_t lines[GROUP_COLORS_MAX];
};

struct format_case {
	const char *name;
	uint32_t format;
	uint32_t frames;
};

#define SCATTERED_4 .period = 4, .is_scattered = true, \
	.row_shifts = { 0, 3, 1, 2 }, .frame_shifts = { 0, 2, 1, 3 }
#define SCATTERED_5 .period = 5, .is_scattered = true, \
	.row_shifts = { 0, 4, 1, 3, 2 }, .frame_shifts = { 0, 3, 1, 2, 4 }

static const struct dither_pattern DITHERS[] = {
	[DITHER_OFF] = { .period = 1, .ones = 0 },
	[DITHER_2_OF_17] = { .period = 17, .ones = 0x00024, .row_step = 13, .frame_step = 6 },
	[DITHER_1_OF_5] = { SCATTERED_5, .ones = 0x10 },
	[DITHER_1_OF_4] = { SCATTERED_4, .ones = 0x8 },
	[DITHER_1_OF_3] = { .period = 3, .ones = 0x4, .row_step = 1, .frame_step = 1 },
	[DITHER_2_OF_5] = { .period = 5, .ones = 0x14, .row_step = 2, .frame_step = 1 },
	[DITHER_3_OF_7] = { .period = 7, .ones = 0x15, .row_step = 4, .frame_step = 1 },
	[DITHER_1_OF_2] = { .period = 2, .ones = 0x1, .row_step = 1, .frame_step = 1 },
	[DITHER_4_OF_7] = { .period = 7, .ones = 0x6A, .row_step = 4, .frame_step = 1 },
	[DITHER_3_OF_5] = { .period = 5, .ones = 0x0B, .row_step = 2, .frame_step = 1 },
	[DITHER_2_OF_3] = { .period = 3, .ones = 0x3, .row_step = 1, .frame_step = 1 },
	[DITHER_12_OF_17] = { .period = 17, .ones = 0x157FA, .row_step = 13, .frame_step = 7 },
	[DITHER_3_OF_4] = { SCATTERED_4, .ones = 0x7 },
	[DITHER_4_OF_5] = { SCATTERED_5, .ones = 0x0F },
	[DITHER_15_OF_17] = { .period = 17, .ones = 0x1FFDB, .row_step = 13, .frame_step = 6 },
	[DITHER_ON] = { .period = 1, .ones = 1 },
};

/* The patterns of the 16 levels of an STN channel by STN_FM; a colour is on where either pattern is on. */
static const enum dither STN_DITHERS[][STN_LEVELS][2] = {
	[1] = {
		{ DITHER_OFF }, { DITHER_OFF }, { DITHER_1_OF_4 }, { DITHER_1_OF_4 },
		{ DITHER_1_OF_3 }, { DITHER_1_OF_3 }, { DITHER_1_OF_2 }, { DITHER_1_OF_2 },
		{ DITHER_2_OF_3 }, { DITHER_2_OF_3 }, { DITHER_3_OF_4 }, { DITHER_3_OF_4 },
		{ DITHER_15_OF_17 }, { DITHER_15_OF_17 }, { DITHER_ON }, { DITHER_ON },
	},
	[2] = {
		{ DITHER_OFF }, { DITHER_2_OF_17 }, { DITHER_1_OF_5 }, { DITHER_1_OF_4 },
		{ DITHER_1_OF_3 }, { DITHER_2_OF_5 }, { DITHER_3_OF_7 }, { DITHER_1_OF_2 },
		{ DITHER_4_OF_7 }, { DITHER_3_OF_5 }, { DITHER_2_OF_3 }, { DITHER_12_OF_17 },
		{ DITHER_3_OF_4 }, { DITHER_4_OF_5 }, { DITHER_15_OF_17 }, { DITHER_ON },
	},
	[3] = {
		{ DITHER_OFF }, { DITHER_2_OF_17 }, { DITHER_1_OF_4, DITHER_1_OF_5 }, { DITHER_1_OF_4 },
		{ DITHER_1_OF_3 }, { DITHER_1_OF_3, DITHER_2_OF_5 }, { DITHER_1_OF_2, DITHER_3_OF_7 }, { DITHER_1_OF_2 },
		{ DITHER_2_OF_3, DITHER_4_OF_7 }, { DITHER_2_OF_3, DITHER_3_OF_5 }, { DITHER_2_OF_3 }, { DITHER_12_OF_17 },
		{ DITHER_15_OF_17 }, { DITHER_15_OF_17, DITHER_4_OF_5 }, { DITHER_ON }, { DITHER_ON },
	},
};

static const struct stn_type STN_TYPES[] = {
	[4] = { .pixel_colors = 3, .group_colors = 4, .lines = { 7, 6, 17, 16 } },
	[5] = { .pixel_colors = 3, .group_colors = 16, .is_split = true,
		.lines = { 7, 7, 6, 6, 17, 17, 16, 16, 15, 15, 14, 14, 13, 13, 12, 12 } },
	[6] = { .pixel_colors = 3, .group_colors = 8, .lines = { 7, 6, 17, 16, 15, 14, 13, 12 } },
	[7] = { .pixel_colors = 3, .group_colors = 16,
		.lines = { 3, 11, 2, 10, 1, 9, 0, 8, 7, 15, 6, 14, 17, 13, 16, 12 } },
	[8] = { .pixel_colors = 1, .group_colors = 4, .lines = { 7, 6, 17, 16 } },
	[9] = { .pixel_colors = 1, .group_colors = 8, .lines = { 7, 6, 17, 16, 15, 14, 13, 12 } },
};

static uint32_t port_lines[CHECKED_PIXELS];

static bool is_dither_on(enum dither dither, uint32_t x, uint32_t y, uint32_t frame) {
	const struct dither_pattern *pattern = &DITHERS[dither];
	uint32_t shift = pattern->is_scattered ?
		pattern->row_shifts[y % pattern->period] + pattern->frame_shifts[frame % pattern->period] :
		(y * pattern->row_step) + (frame * pattern->frame_step);
	return (pattern->ones & BIT((x + shift) % pattern->period)) != 0;
}

static uint32_t get_type(uint32_t format) {
	return (format & W218X_LCD_FORMAT_LCD_TYPE) >> W218X_LCD_FORMAT_LCD_TYPE_SHIFT;
}

/* The weights are 5, 9 and 2 of 16. The constants are measured: the types differ in how they fill the low bits. */
static struct channel get_luma(uint32_t type, uint32_t red, uint32_t green, uint32_t blue) {
	if (type >= TFT_TYPES) {
		uint32_t sum = ((red >> 1) * 5) + ((green >> 2) * 9) + ((blue >> 1) * 2);
		return (struct channel) { .value = (sum + 12) >> 4, .bits = 4 };
	}
	uint32_t red_fill = type == TFT_WIDEST_TYPE ? red >> 4 : 1;
	uint32_t blue_fill = type == TFT_WIDEST_TYPE ? blue >> 4 : 1;
	uint32_t sum = (((red << 1) | red_fill) * 5) + (green * 9) + (((blue << 1) | blue_fill) * 2);
	return (struct channel) { .value = sum >> 4, .bits = 6 };
}

static struct channel get_channel(uint32_t format, uint32_t x, uint32_t y, uint32_t channel) {
	uint32_t pixel = ati_get_noise_pixel(y * ATI_BOARD_PANEL_WIDTH + x);
	uint32_t red = pixel >> 11;
	uint32_t green = (pixel >> 5) & 0x3FU;
	uint32_t blue = pixel & 0x1FU;
	if ((format & W218X_LCD_FORMAT_COLOR_TO_MONO) != 0)
		return get_luma(get_type(format), red, green, blue);
	const struct channel channels[] = { { red, 5 }, { green, 6 }, { blue, 5 } };
	return channels[channel];
}

/* Types 0 to 2 send 3 to 5 bits of a channel. TFT_FM shows up to two of the dropped bits as a share of brighter
 * pixels, and the whole scale moves one step down. */
static uint32_t get_tft_channel(uint32_t format, uint32_t x, uint32_t y, uint32_t channel_index, uint32_t frame) {
	static const enum dither SHARES[][4] = {
		[1] = { DITHER_1_OF_2, DITHER_ON },
		[2] = { DITHER_1_OF_3, DITHER_1_OF_2, DITHER_2_OF_3, DITHER_ON },
	};
	uint32_t mode = (format & W218X_LCD_FORMAT_TFT_FM) >> W218X_LCD_FORMAT_TFT_FM_SHIFT;
	uint32_t output_bits = TFT_NARROWEST_BITS + get_type(format);
	struct channel channel = get_channel(format, x, y, channel_index);
	if (channel.bits < output_bits)
		channel = (struct channel) { .value = (channel.value << 1) | (channel.value >> 4), .bits = output_bits };

	uint32_t dropped_bits = channel.bits - output_bits;
	uint32_t value = channel.value >> dropped_bits;
	uint32_t share_bits = MIN(mode, dropped_bits);
	if (value == 0 || (mode != TFT_FM_DARKER && share_bits == 0))
		return value;
	if (mode == TFT_FM_DARKER)
		return value - 1;
	uint32_t share = (channel.value >> (dropped_bits - share_bits)) & (BIT(share_bits) - 1);
	return value - 1 + is_dither_on(SHARES[share_bits][share], x, y, frame);
}

static uint32_t get_tft_lines(uint32_t format, uint32_t x, uint32_t y, uint32_t frame) {
	uint32_t lines = 0;
	for (uint32_t i = 0; i < 3; i++)
		lines = (lines << 6) | get_tft_channel(format, x, y, i, frame);
	return lines;
}

static bool is_stn_color_on(uint32_t format, uint32_t x, uint32_t y, uint32_t color, uint32_t frame) {
	struct channel channel = get_channel(format, x, y, color);
	uint32_t level = channel.value >> (channel.bits - STN_LEVEL_BITS);
	uint32_t mode = (format & W218X_LCD_FORMAT_STN_FM) >> W218X_LCD_FORMAT_STN_FM_SHIFT;
	if (mode == 0)
		return level >= STN_LEVELS / 2;
	const enum dither *dithers = STN_DITHERS[mode][level];
	return is_dither_on(dithers[0], x, y, frame) || is_dither_on(dithers[1], x, y, frame);
}

static uint32_t get_stn_group(uint32_t format, uint32_t y, uint32_t group, bool is_second_half, uint32_t frame) {
	const struct stn_type *type = &STN_TYPES[get_type(format)];
	uint32_t lines = 0;
	for (uint32_t i = 0; i < type->group_colors; i++) {
		uint32_t line_color = group * type->group_colors + i;
		if (type->is_split && (i % 2 != 0) != is_second_half)
			continue;
		if (is_stn_color_on(format, line_color / type->pixel_colors, y, line_color % type->pixel_colors, frame))
			lines |= BIT(type->lines[i]);
	}
	return lines;
}

/* The port repeats the last complete group until the pixels of the next one are ready, also between frames. */
static uint32_t get_stn_lines(uint32_t format, uint32_t x, uint32_t y, uint32_t frame) {
	const struct stn_type *type = &STN_TYPES[get_type(format)];
	uint32_t complete_groups = x * type->pixel_colors / type->group_colors;
	if (complete_groups == 0) {
		uint32_t line_groups = ATI_BOARD_PANEL_WIDTH * type->pixel_colors / type->group_colors;
		if (y != 0)
			return get_stn_group(format, y - 1, line_groups - 1, true, frame);
		if (frame == 0)
			return TFT_LINES;
		return get_stn_group(format, ATI_BOARD_PANEL_HEIGHT - 1, line_groups - 1, true, frame - 1);
	}
	uint32_t group_end = complete_groups * type->group_colors;
	uint32_t first_transfer = (group_end + type->pixel_colors - 1) / type->pixel_colors;
	bool is_second_half = x - first_transfer >= SPLIT_HALF_TRANSFERS;
	return get_stn_group(format, y, complete_groups - 1, is_second_half, frame);
}

static uint32_t get_data_lines(uint32_t type) {
	uint32_t lines = 0;
	if (type < TFT_TYPES) {
		for (uint32_t i = 0; i < 3; i++)
			lines = (lines << 6) | (BIT(TFT_NARROWEST_BITS + type) - 1);
		return lines;
	}
	for (uint32_t i = 0; i < STN_TYPES[type].group_colors; i++)
		lines |= BIT(STN_TYPES[type].lines[i]);
	return lines;
}

static bool is_split_clock_high(uint32_t x) {
	return x < SPLIT_FIRST_TRANSFER ||
		(SPLIT_CLOCK_PATTERN & BIT((x - SPLIT_FIRST_TRANSFER) % SPLIT_CLOCK_PERIOD)) != 0;
}

/* DATA_INV sends a word inverted when that switches fewer lines of the port. The lines of a TFT type are high
 * before every row. */
static void build_port_lines(uint32_t format, uint32_t frame) {
	uint32_t type = get_type(format);
	uint32_t data_lines = get_data_lines(type);
	uint32_t sent = data_lines;
	for (uint32_t i = 0; i < CHECKED_PIXELS; i++) {
		uint32_t x = i % ATI_BOARD_PANEL_WIDTH;
		uint32_t y = i / ATI_BOARD_PANEL_WIDTH;
		uint32_t lines = type < TFT_TYPES ? get_tft_lines(format, x, y, frame) : get_stn_lines(format, x, y, frame);
		if (x == 0 && type < TFT_TYPES)
			sent = data_lines;
		uint32_t switched = (uint32_t) __builtin_popcount((lines ^ sent) & data_lines);
		if ((format & W218X_LCD_FORMAT_DATA_INV) != 0 && switched * 2 > (uint32_t) __builtin_popcount(data_lines))
			lines ^= data_lines;
		sent = lines & data_lines;
		bool has_clock = type >= TFT_TYPES && STN_TYPES[type].is_split && is_split_clock_high(x);
		port_lines[i] = lines | (has_clock ? BIT(SPLIT_CLOCK_LINE) : 0);
	}
}

static struct lcd_color get_panel_color(const void *_context __attribute__((unused)), uint32_t x, uint32_t y) {
	uint32_t lines = port_lines[y * ATI_BOARD_PANEL_WIDTH + x];
	return (struct lcd_color) {
		.red = (uint8_t) ((lines >> 12) << 2),
		.green = (uint8_t) (((lines >> 6) & 0x3FU) << 2),
		.blue = (uint8_t) ((lines & 0x3FU) << 2),
	};
}

static bool show_frames(const struct lcd_controller *lcd, const struct format_case *format) {
	bool is_ready = ati_panel_enter_stream(lcd, ati_get_noise_pixel);
	ati_mm_write(W218X_LCD_FORMAT, format->format);
	ati_stream_enable_display();
	for (uint32_t i = 0; i < format->frames; i++)
		ati_stream_request_frame();
	stopwatch_usleep_wd(ATI_STREAM_FRAME_US);
	ati_mm_write(W218X_LCD_FORMAT, 0);
	ati_stream_leave();
	return is_ready;
}

int main(void) {
	test_start("ATI W218x panel data formats");
	const struct lcd_controller *lcd = ati_panel_open();
	if (lcd == NULL)
		return test_finish();
	static const struct format_case CASES[] = {
		{ "type 4: colour STN, 4 bits", FORMAT(4), 1 },
		{ "type 5: colour STN, 8 bits, a group of 16 in two halves", FORMAT(5), 1 },
		{ "type 6: colour STN, 8 bits", FORMAT(6), 1 },
		{ "type 7: colour STN, 16 bits", FORMAT(7), 1 },
		{ "type 8: STN with red only, 4 bits", FORMAT(8), 1 },
		{ "type 9: STN with red only, 8 bits", FORMAT(9), 1 },
		{ "STN_FM 1: 8 shares of lit pixels", FORMAT(6) | STN_FM(1), 1 },
		{ "STN_FM 2: 16 shares of lit pixels", FORMAT(6) | STN_FM(2), 1 },
		{ "STN_FM 3: both sets of patterns", FORMAT(6) | STN_FM(3), 1 },
		{ "STN_FM 3 on 16 bits, second frame", FORMAT(7) | STN_FM(3), 2 },
		{ "STN_FM 2, fourth frame", FORMAT(9) | STN_FM(2), 4 },
		{ "STN_FM does not change a TFT type", FORMAT(2) | STN_FM(3), 1 },
		{ "type 0 without TFT_FM drops the low bits", FORMAT(0), 1 },
		{ "TFT_FM 1 on type 0: halves", FORMAT(0) | TFT_FM(1), 1 },
		{ "TFT_FM 2 on type 0: thirds and halves", FORMAT(0) | TFT_FM(2), 1 },
		{ "TFT_FM 2 on type 1, third frame", FORMAT(1) | TFT_FM(2), 3 },
		{ "TFT_FM 2 on type 2: one dropped bit gives halves", FORMAT(2) | TFT_FM(2), 1 },
		{ "TFT_FM 3 on type 1: one step darker", FORMAT(1) | TFT_FM(3), 1 },
		{ "TFT_FM 3 on type 3: one step darker", FORMAT(3) | TFT_FM(3), 1 },
		{ "TFT_FM 2 does not change type 3", FORMAT(3) | TFT_FM(2), 1 },
		{ "COLOR_TO_MONO on type 3", FORMAT(3) | W218X_LCD_FORMAT_COLOR_TO_MONO, 1 },
		{ "COLOR_TO_MONO on type 1 with TFT_FM 2", FORMAT(1) | TFT_FM(2) | W218X_LCD_FORMAT_COLOR_TO_MONO, 1 },
		{ "COLOR_TO_MONO on type 9 with STN_FM 2", FORMAT(9) | STN_FM(2) | W218X_LCD_FORMAT_COLOR_TO_MONO, 1 },
		{ "COLOR_TO_MONO on type 6", FORMAT(6) | W218X_LCD_FORMAT_COLOR_TO_MONO, 1 },
		{ "DATA_INV on type 3", FORMAT(3) | W218X_LCD_FORMAT_DATA_INV, 1 },
		{ "DATA_INV on type 1", FORMAT(1) | W218X_LCD_FORMAT_DATA_INV, 1 },
		{ "DATA_INV on type 4", FORMAT(4) | W218X_LCD_FORMAT_DATA_INV, 1 },
		{ "DATA_INV on type 5", FORMAT(5) | W218X_LCD_FORMAT_DATA_INV, 1 },
		{ "DATA_INV on type 6", FORMAT(6) | W218X_LCD_FORMAT_DATA_INV, 1 },
		{ "DATA_INV on type 7", FORMAT(7) | W218X_LCD_FORMAT_DATA_INV, 1 },
	};
	struct ati_panel_span rows[CHECKED_ROWS];
	for (uint32_t y = 0; y < CHECKED_ROWS; y++)
		rows[y] = (struct ati_panel_span) { .y = y, .count = ATI_BOARD_PANEL_WIDTH };
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		build_port_lines(CASES[i].format, CASES[i].frames - 1);
		bool is_ready = show_frames(lcd, &CASES[i]);
		uint32_t mismatches = ati_panel_count_mismatches(lcd, rows, CHECKED_ROWS, get_panel_color, NULL);
		test_check(CASES[i].name, is_ready && mismatches == 0);
	}
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
