#include <pmb887x.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "ati/layers/layers.h"
#include "test.h"

#define CHANNELS 3U
#define CHANNEL_REGISTERS (W218X_GAMMA_VALUE1_GREEN - W218X_GAMMA_VALUE1)
#define POINTS 8U
#define SEGMENT 32U
#define SLOPE_BITS 3U
#define SLOPES 8U
#define RAMP_LINE 8U
#define RAMP_PIXELS 64U
#define OVERLAY_WIDTH 16U
#define OVERLAY_PITCH 32U
#define RGB_LOW_BITS 3U
#define BACKGROUND_X 48U

struct curve {
	uint8_t points[POINTS];
	uint32_t slopes;
};

struct gamma {
	uint32_t control;
	uint32_t overlay_format;
	struct curve curves[CHANNELS];
};

static const struct lcd_color BACKGROUND = { .red = 0xCC, .green = 0x66, .blue = 0x33 };

static const uint8_t *memory;

/* Points of 0xFF leave the segment before them unlimited, so its slope shows. */
static const struct gamma STEEP = {
	.overlay_format = W218X_OV1_VIDEO_CNTL_FORMAT_RGB565,
	.curves = {
		{ .points = { 0xFF, 0x30, 0xFF, 0x50, 0xFF, 0x10, 0xFF, 0x60 } },
		{ .points = { 0x20, 0xFF, 0x40, 0xFF, 0x08, 0xFF, 0x58, 0xFF } },
		{ .points = { 0x20, 0x40, 0x60, 0x80, 0x9F, 0xBF, 0xDF, 0xFF } },
	},
};

/* Every channel passes all segments between the overlay and the background. */
static uint16_t get_ramp_pixel(uint32_t index) {
	uint32_t x = index % ATI_BOARD_PANEL_WIDTH;
	return (uint16_t) (((x % 32) << 11) | ((x * 3 % 64) << 5) | (x % 32));
}

static uint32_t scale_by_slope(uint32_t value, uint32_t slope) {
	switch (slope) {
		case 1:
			return value * 2;
		case 2:
			return value * 3;
		case 3:
			return value * 4;
		case 4:
			return value / 2;
		case 5:
			return value / 4;
	}
	return value;
}

static uint8_t correct_channel(const struct curve *curve, uint8_t value) {
	uint32_t segment = value / SEGMENT;
	uint32_t slope = (curve->slopes >> (segment * SLOPE_BITS)) % SLOPES;
	uint32_t start = segment ? curve->points[segment - 1] : 0;
	return (uint8_t) MIN(start + scale_by_slope(value % SEGMENT, slope), curve->points[segment]);
}

static struct lcd_color get_corrected_color(const void *context, uint32_t x, uint32_t y) {
	const struct gamma *gamma = context;
	bool is_overlay = x < OVERLAY_WIDTH;
	bool has_rgb_pixels = true;
	struct lcd_color color;
	if (is_overlay) {
		has_rgb_pixels = gamma->overlay_format != W218X_OV1_VIDEO_CNTL_FORMAT_8BPP;
		color = ati_pixel_decode(gamma->overlay_format, &memory[y * OVERLAY_PITCH], x);
	} else if (x >= BACKGROUND_X) {
		has_rgb_pixels = false;
		color = BACKGROUND;
	} else {
		uint16_t pixel = get_ramp_pixel(y * ATI_BOARD_PANEL_WIDTH + x);
		color = ati_pixel_decode(W218X_GRAPHIC_CNTL_FORMAT_RGB565, (const uint8_t *) &pixel, 0);
	}
	if (!(gamma->control & (is_overlay ? W218X_GAMMA_CNTL_OV1_EN : W218X_GAMMA_CNTL_GRAPHIC_EN)))
		return color;
	uint8_t low_bits = has_rgb_pixels ? RGB_LOW_BITS : 0;
	return (struct lcd_color) {
		.red = correct_channel(&gamma->curves[0], color.red | low_bits),
		.green = correct_channel(&gamma->curves[1], color.green | low_bits),
		.blue = correct_channel(&gamma->curves[2], color.blue | low_bits),
	};
}

static uint32_t pack_points(const uint8_t *points) {
	return points[0] | (points[1] << 8) | (points[2] << 16) | ((uint32_t) points[3] << 24);
}

static void write_gamma(const struct gamma *gamma) {
	for (uint32_t i = 0; i < CHANNELS; i++) {
		const struct curve *curve = &gamma->curves[i];
		ati_mm_write(i * CHANNEL_REGISTERS + W218X_GAMMA_VALUE1, pack_points(&curve->points[0]));
		ati_mm_write(i * CHANNEL_REGISTERS + W218X_GAMMA_VALUE2, pack_points(&curve->points[4]));
		ati_mm_write(i * CHANNEL_REGISTERS + W218X_GAMMA_SLOPE, curve->slopes);
	}
	ati_mm_write(W218X_GAMMA_CNTL, gamma->control);
}

static void show_layers(uint32_t overlay_format) {
	ati_panel_set_background(BACKGROUND);
	ati_mm_write(W218X_GRAPHIC_H_DISP, BACKGROUND_X << W218X_GRAPHIC_H_DISP_GRAPHIC_H_END_SHIFT);
	ati_mm_update(W218X_GRAPHIC_CNTL, W218X_GRAPHIC_CNTL_LINE_WORDS,
		(BACKGROUND_X / 2) << W218X_GRAPHIC_CNTL_LINE_WORDS_SHIFT);
	struct ati_overlay overlay = ati_overlay_get_default();
	overlay.format = overlay_format;
	overlay.width = OVERLAY_WIDTH;
	overlay.line_words = OVERLAY_WIDTH / (overlay_format == W218X_OV1_VIDEO_CNTL_FORMAT_8BPP ? 4 : 2);
	overlay.pitch = OVERLAY_PITCH;
	ati_overlay_write(&overlay);
	ati_panel_show();
}

static bool is_corrected(const struct lcd_controller *lcd, const struct gamma *gamma) {
	static const struct ati_panel_span SPAN = { .y = RAMP_LINE, .count = RAMP_PIXELS };
	bool is_sent = ati_panel_enter_stream(lcd, get_ramp_pixel);
	write_gamma(gamma);
	show_layers(gamma->overlay_format);
	return is_sent && ati_panel_count_mismatches(lcd, &SPAN, 1, get_corrected_color, gamma) == 0;
}

static void test_enables(const struct lcd_controller *lcd) {
	test_category("Layers");
	static const struct {
		const char *name;
		uint32_t control;
	} CASES[] = {
		{ "gamma is off", 0 },
		{ "graphics and background", W218X_GAMMA_CNTL_GRAPHIC_EN },
		{ "overlay 1", W218X_GAMMA_CNTL_OV1_EN },
		{ "overlay 2 changes neither", W218X_GAMMA_CNTL_OV2_EN },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		struct gamma gamma = STEEP;
		gamma.control = CASES[i].control;
		test_check(CASES[i].name, is_corrected(lcd, &gamma));
	}
}

static void test_slopes(const struct lcd_controller *lcd) {
	test_category("Slopes");
	static const char *const NAMES[SLOPES] = {
		"slope 0: 1", "slope 1: 2", "slope 2: 3", "slope 3: 4",
		"slope 4: 1/2", "slope 5: 1/4", "slope 6: 1", "slope 7: 1",
	};
	for (uint32_t slope = 0; slope < SLOPES; slope++) {
		struct gamma gamma = STEEP;
		gamma.control = W218X_GAMMA_CNTL_GRAPHIC_EN | W218X_GAMMA_CNTL_OV1_EN;
		for (uint32_t i = 0; i < CHANNELS; i++) {
			for (uint32_t segment = 0; segment < POINTS; segment++)
				gamma.curves[i].slopes |= slope << (segment * SLOPE_BITS);
		}
		test_check(NAMES[slope], is_corrected(lcd, &gamma));
	}

	struct gamma mixed = STEEP;
	mixed.control = W218X_GAMMA_CNTL_GRAPHIC_EN | W218X_GAMMA_CNTL_OV1_EN;
	for (uint32_t i = 0; i < CHANNELS; i++) {
		for (uint32_t segment = 0; segment < POINTS; segment++)
			mixed.curves[i].slopes |= ((segment + i) % SLOPES) << (segment * SLOPE_BITS);
	}
	test_check("every segment and channel has its own slope", is_corrected(lcd, &mixed));
	mixed.overlay_format = W218X_OV1_VIDEO_CNTL_FORMAT_8BPP;
	test_check("8-bit grey keeps its low bits", is_corrected(lcd, &mixed));
}

int main(void) {
	test_start("ATI W218x gamma correction");
	const struct lcd_controller *lcd = ati_panel_open();
	if (lcd == NULL)
		return test_finish();
	memory = ati_layer_write_noise();
	test_enables(lcd);
	test_slopes(lcd);
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
