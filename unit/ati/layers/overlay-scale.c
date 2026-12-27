#include <pmb887x.h>

#include "ati/common/ati.h"
#include "ati/layers/layers.h"
#include "test.h"

#define ONE_PIXEL 4096U
#define WEIGHT_ONE 128U
#define WEIGHT_SHIFT 5U
#define PANEL_SPAN 48U
#define INNER_LINE 5U
#define ROTATED_SIZE 24U
#define ROTATED_SOURCE (ROTATED_SIZE * 2)
#define ROTATED_LIMIT 32U
#define ROTATED_ADDRESS (ATI_LAYER_MEMORY + ATI_LAYER_MEMORY_BYTES / 2 + 0x40U)

struct position {
	uint32_t first;
	uint32_t second;
	uint32_t weight;
};

static const uint8_t *memory;

static uint32_t get_step(uint32_t source, uint32_t size) {
	return (source * ONE_PIXEL + size - 1) / size;
}

/* Words that the scaler reads per line, the firmware formula (ati_overlay_set_window_scale). */
static uint32_t get_line_words(uint32_t source, uint32_t size, uint32_t step) {
	uint32_t pixels = step <= ONE_PIXEL ? source + 1 : (((size - 1) * step + ONE_PIXEL - 1) / ONE_PIXEL) + 1;
	uint32_t words = (pixels + 1) / 2;
	return words + words % 2;
}

static struct position get_position(uint32_t offset, uint32_t source, bool is_interpolated) {
	uint32_t pixel = offset / ONE_PIXEL;
	uint32_t last = source - 1;
	return (struct position) {
		.first = MIN(pixel, last),
		.second = MIN(pixel + 1, last),
		.weight = is_interpolated ? (offset % ONE_PIXEL) >> WEIGHT_SHIFT : 0,
	};
}

/* Reduction takes the nearest line. Enlarging interpolates, or takes the next line with FILTER_VERT. */
static struct position get_line_position(const struct ati_overlay *overlay, uint32_t y) {
	uint32_t offset = y * overlay->line_step;
	if (overlay->line_step >= ONE_PIXEL)
		return get_position(offset + ONE_PIXEL / 2, overlay->source_size, false);
	if (overlay->scale_control & W218X_OV1_SCALE_CNTL_FILTER_VERT)
		return get_position(y ? offset + ONE_PIXEL : 0, overlay->source_size, false);
	return get_position(offset, overlay->source_size, true);
}

static uint8_t mix(uint8_t first, uint8_t second, uint32_t weight) {
	return (uint8_t) ((first * (WEIGHT_ONE - weight) + second * weight) / WEIGHT_ONE);
}

static struct lcd_color mix_colors(struct lcd_color first, struct lcd_color second, uint32_t weight) {
	return (struct lcd_color) {
		.red = mix(first.red, second.red, weight),
		.green = mix(first.green, second.green, weight),
		.blue = mix(first.blue, second.blue, weight),
	};
}

static struct lcd_color get_line_color(const struct ati_overlay *overlay, uint32_t line, uint32_t x) {
	bool is_interpolated = !(overlay->scale_control & W218X_OV1_SCALE_CNTL_FILTER_HORZ);
	struct position column = get_position(x * overlay->pixel_step, overlay->source_size, is_interpolated);
	if (overlay->format >= W218X_OV1_VIDEO_CNTL_FORMAT_YUV422) {
		return mix_colors(ati_yuv_read(memory, overlay, column.first, line),
			ati_yuv_read(memory, overlay, column.second, line), column.weight);
	}
	const uint8_t *pixels = &memory[line * overlay->pitch];
	return mix_colors(ati_pixel_decode(overlay->format, pixels, column.first),
		ati_pixel_decode(overlay->format, pixels, column.second), column.weight);
}

static struct lcd_color get_scaled_color(const void *context, uint32_t x, uint32_t y) {
	const struct ati_overlay *overlay = context;
	struct position line = get_line_position(overlay, y);
	struct lcd_color color =
		mix_colors(get_line_color(overlay, line.first, x), get_line_color(overlay, line.second, x), line.weight);
	return ati_yuv_convert(color, overlay->yuv_control);
}

static void check_scale(const struct lcd_controller *lcd, uint32_t source, uint32_t size, uint32_t filters) {
	struct ati_overlay overlay = ati_overlay_get_default();
	overlay.scale_control = W218X_OV1_SCALE_CNTL_SCALE_EN | filters;
	overlay.source_size = source;
	overlay.width = size;
	overlay.height = size;
	overlay.pixel_step = get_step(source, size);
	overlay.line_step = get_step((filters & W218X_OV1_SCALE_CNTL_FILTER_VERT) ? source - 1 : source, size);
	overlay.line_words = get_line_words(source, size, overlay.pixel_step);

	bool is_sent = ati_panel_enter_stream(lcd, ati_get_noise_pixel);
	ati_overlay_write(&overlay);
	ati_panel_show();
	uint32_t span = MIN(size, PANEL_SPAN);
	const struct ati_panel_span spans[] = {
		{ .y = INNER_LINE, .count = span },
		{ .x = 1, .count = span, .is_column = true },
	};
	char name[64];
	snprintf(name, sizeof(name), "%lu to %lu", source, size);
	test_check(name, is_sent &&
		ati_panel_count_mismatches(lcd, spans, ARRAY_SIZE(spans), get_scaled_color, &overlay) == 0);
}

static void test_scales(const struct lcd_controller *lcd, const char *category, uint32_t filters) {
	test_category(category);
	static const struct {
		uint32_t source;
		uint32_t size;
	} CASES[] = {
		{ 12, 48 }, { 16, 48 }, { 32, 48 }, { 47, 48 }, { 48, 48 },
		{ 48, 47 }, { 33, 32 }, { 48, 32 }, { 64, 32 }, { 63, 16 },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++)
		check_scale(lcd, CASES[i].source, CASES[i].size, filters);
}

/* The scaler mixes Y, U and V before the conversion and ignores CHROMA_FILTER. */
static void test_yuv(const struct lcd_controller *lcd) {
	test_category("YUV");
	static const struct {
		const char *name;
		uint32_t format;
		uint32_t control;
		uint32_t source;
		uint32_t size;
		uint32_t yuv_control;
	} CASES[] = {
		{ "planar 4:2:0, 48 to 32", W218X_OV1_VIDEO_CNTL_FORMAT_YUV420, 0, 48, 32, 0 },
		{ "planar 4:2:0, 32 to 48", W218X_OV1_VIDEO_CNTL_FORMAT_YUV420, 0, 32, 48, 0 },
		{ "planar 4:2:0 with CHROMA_FILTER, 48 to 32", W218X_OV1_VIDEO_CNTL_FORMAT_YUV420,
			W218X_OV1_VIDEO_CNTL_CHROMA_FILTER, 48, 32, 0 },
		{ "planar 4:2:0 converted to RGB, 48 to 32", W218X_OV1_VIDEO_CNTL_FORMAT_YUV420, 0, 48, 32,
			W218X_DISP_YUV_CNTL_YUV2RGB_EN },
		{ "planar 4:2:2, 32 to 48", W218X_OV1_VIDEO_CNTL_FORMAT_YUV422, 0, 32, 48, 0 },
		{ "NV12, 48 to 32", W218X_OV1_VIDEO_CNTL_FORMAT_NV12, 0, 48, 32, 0 },
		{ "NV12, 32 to 48", W218X_OV1_VIDEO_CNTL_FORMAT_NV12, 0, 32, 48, 0 },
	};
	static const struct ati_panel_span SPANS[] = { { .y = 4, .count = 32 }, { .y = INNER_LINE, .count = 32 } };
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		struct ati_overlay overlay = ati_overlay_get_default();
		overlay.format = CASES[i].format;
		overlay.control = CASES[i].control;
		overlay.yuv_control = CASES[i].yuv_control;
		overlay.scale_control = W218X_OV1_SCALE_CNTL_SCALE_EN;
		overlay.source_size = CASES[i].source;
		overlay.width = CASES[i].size;
		overlay.height = CASES[i].size;
		overlay.pixel_step = get_step(CASES[i].source, CASES[i].size);
		overlay.line_step = overlay.pixel_step;
		uint32_t last_pixel = (CASES[i].size - 1) * overlay.pixel_step / ONE_PIXEL;
		overlay.line_words = (last_pixel + 2 + 7) / 8 * 2;

		bool is_sent = ati_panel_enter_stream(lcd, ati_get_noise_pixel);
		ati_overlay_write(&overlay);
		ati_panel_show();
		test_check(CASES[i].name, is_sent &&
			ati_panel_count_mismatches(lcd, SPANS, ARRAY_SIZE(SPANS), get_scaled_color, &overlay) == 0);
	}
}

/* With a rotation by 90 or 270 degrees the panel lines step through the columns of the source. */
static struct lcd_color get_rotated_color(const void *context, uint32_t x, uint32_t y) {
	const struct ati_overlay *overlay = context;
	uint32_t column = MIN(y * 2, overlay->source_size - 2);
	int offset = ati_rotate_get_offset(overlay->rotate, x * 2, column, overlay->pitch / sizeof(uint16_t));
	return ati_pixel_decode(overlay->format, memory,
		(overlay->address - ATI_LAYER_MEMORY) / sizeof(uint16_t) + offset);
}

static void test_rotated(const struct lcd_controller *lcd) {
	test_category("Reduction to a half with a rotation");
	static const struct {
		const char *name;
		uint32_t rotate;
		uint32_t options;
		uint32_t source_width;
	} CASES[] = {
		{ "rotation 1", 1, 0, ROTATED_SOURCE },
		{ "rotation 2", 2, 0, ROTATED_SOURCE },
		{ "ROTATE_PERF_MODE reads only the shown pixels of rotation 1", 1, W218X_OV1_SCALE_CNTL_ROTATE_PERF_MODE,
			ROTATED_SOURCE },
		{ "ROTATE_PERF_MODE reads only the shown pixels of rotation 2", 2, W218X_OV1_SCALE_CNTL_ROTATE_PERF_MODE,
			ROTATED_SOURCE },
		{ "rotation 1 repeats the last column of OV1_SRC_WIDTH", 1, 0, ROTATED_LIMIT },
		{ "rotation 2 repeats the last column of OV1_SRC_WIDTH", 2, 0, ROTATED_LIMIT },
	};
	static const struct ati_panel_span SPANS[] = {
		{ .y = INNER_LINE, .count = ROTATED_SIZE },
		{ .y = ROTATED_SIZE - 1, .count = ROTATED_SIZE },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		struct ati_overlay overlay = ati_overlay_get_default();
		overlay.address = ROTATED_ADDRESS;
		overlay.rotate = CASES[i].rotate;
		overlay.scale_control = W218X_OV1_SCALE_CNTL_SCALE_EN | W218X_OV1_SCALE_CNTL_FILTER_HORZ |
			W218X_OV1_SCALE_CNTL_FILTER_VERT | CASES[i].options;
		overlay.width = ROTATED_SIZE;
		overlay.height = ROTATED_SIZE;
		overlay.pixel_step = 2 * ONE_PIXEL;
		overlay.line_step = 2 * ONE_PIXEL;
		overlay.line_words = (CASES[i].options ? ROTATED_SIZE : ROTATED_SOURCE) / 2;
		overlay.source_size = CASES[i].source_width;

		bool is_sent = ati_panel_enter_stream(lcd, ati_get_noise_pixel);
		ati_overlay_write(&overlay);
		ati_mm_write(W218X_OV1_SRC_HEIGHT, ROTATED_SOURCE);
		ati_panel_show();
		test_check(CASES[i].name, is_sent &&
			ati_panel_count_mismatches(lcd, SPANS, ARRAY_SIZE(SPANS), get_rotated_color, &overlay) == 0);
	}
}

int main(void) {
	test_start("ATI W218x overlay scaler");
	const struct lcd_controller *lcd = ati_panel_open();
	if (lcd == NULL)
		return test_finish();
	memory = ati_layer_write_noise();
	test_scales(lcd, "Both filter bits clear", 0);
	test_scales(lcd, "FILTER_HORZ alone", W218X_OV1_SCALE_CNTL_FILTER_HORZ);
	test_scales(lcd, "FILTER_VERT alone", W218X_OV1_SCALE_CNTL_FILTER_VERT);
	test_scales(lcd, "Both filter bits set", W218X_OV1_SCALE_CNTL_FILTER_HORZ | W218X_OV1_SCALE_CNTL_FILTER_VERT);
	test_yuv(lcd);
	test_rotated(lcd);
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
