#include <lcd/PCF8882.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "ati/common/panel-stream.h"
#include "ati/layers/layers.h"
#include "dif-v2/lcd-transport-ati.h"
#include "lcd/lcd-transport.h"
#include "test.h"

#define OVERLAY_SIZE 48U
#define OVERLAY_PITCH 128U
#define SCALE_ONE_PIXEL 4096U
#define YUV_LIMIT_MIN 16
#define YUV_ZERO_CHROMA 128

const struct lcd_transport *lcd_transport = &lcd_transport_ati;

static uint32_t noise_words[ATI_LAYER_MEMORY_BYTES / 4];

const struct lcd_controller *ati_panel_open(void) {
	lcd_transport->init();
	const struct lcd_controller *lcd = lcd_transport_ati_detect_controller();
	if (!test_check("board panel detected", lcd != NULL))
		return NULL;
	static const uint8_t PIXEL_FORMAT = PCF8882_COLMOD_P_PIXEL_18_BIT;
	lcd_transport->reset_controller();
	bool is_ready = lcd->initialize() && lcd_transport->write_command(PCF8882_COLMOD) &&
		lcd_transport->write_data(&PIXEL_FORMAT, 1);
	if (!test_check("panel takes 18-bit pixels", is_ready))
		return NULL;
	lcd_transport_ati_release_bus();
	return lcd;
}

static void reset_layers(void) {
	static const uint32_t REGISTERS[] = {
		W218X_LCD_BACKGROUND_COLOR, W218X_GRAPHIC_ROTATE, W218X_GRAPHIC_BUF_SELECT, W218X_GAMMA_CNTL,
		W218X_DISP_YUV_CNTL, W218X_OV1_VIDEO_CNTL, W218X_OV1_BLEND_CNTL,
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(REGISTERS); i++)
		ati_mm_write(REGISTERS[i], 0);
}

bool ati_panel_enter_stream(const struct lcd_controller *lcd, uint16_t (*get_pixel)(uint32_t index)) {
	test_watchdog_reset();
	bool is_sent = lcd->set_window(0, ATI_BOARD_PANEL_WIDTH - 1, 0, ATI_BOARD_PANEL_HEIGHT - 1) &&
		ati_stream_enter(get_pixel);
	reset_layers();
	test_watchdog_reset();
	return is_sent;
}

void ati_panel_set_background(struct lcd_color color) {
	ati_mm_write(W218X_LCD_BACKGROUND_COLOR, (color.red << W218X_LCD_BACKGROUND_COLOR_LCD_BG_RED_SHIFT) |
		(color.green << W218X_LCD_BACKGROUND_COLOR_LCD_BG_GREEN_SHIFT) |
		(color.blue << W218X_LCD_BACKGROUND_COLOR_LCD_BG_BLUE_SHIFT));
}

void ati_panel_show(void) {
	ati_stream_enable_display();
	ati_stream_request_frame();
	ati_stream_send_frame();
}

struct lcd_color ati_color_to_panel(struct lcd_color color) {
	return (struct lcd_color) { .red = color.red >> 2, .green = color.green >> 2, .blue = color.blue >> 2 };
}

static uint32_t count_chunk_mismatches(
	const struct lcd_color *pixels,
	const struct ati_panel_span *span,
	uint32_t first,
	uint32_t count,
	ati_panel_get_color_t get_color,
	const void *context
) {
	uint32_t mismatches = 0;
	for (uint32_t i = 0; i < count; i++) {
		uint32_t x = span->x + (span->is_column ? 0 : first + i);
		uint32_t y = span->y + (span->is_column ? first + i : 0);
		struct lcd_color expected = ati_color_to_panel(get_color(context, x, y));
		const struct lcd_color *actual = &pixels[i];
		if (actual->red == expected.red && actual->green == expected.green && actual->blue == expected.blue)
			continue;
		if (mismatches++ == 0) {
			printf("# x %lu, y %lu: expected %02X %02X %02X, got %02X %02X %02X\n", x, y, expected.red, expected.green,
				expected.blue, actual->red, actual->green, actual->blue);
		}
	}
	return mismatches;
}

uint32_t ati_panel_count_mismatches(
	const struct lcd_controller *lcd,
	const struct ati_panel_span *spans,
	uint32_t count,
	ati_panel_get_color_t get_color,
	const void *context
) {
	uint32_t mismatches = 0;
	for (uint32_t i = 0; i < count; i++) {
		const struct ati_panel_span *span = &spans[i];
		for (uint32_t first = 0; first < span->count; first += ATI_BOARD_PANEL_WIDTH) {
			struct lcd_color pixels[ATI_BOARD_PANEL_WIDTH] = { 0 };
			uint32_t pixel_count = MIN(ATI_BOARD_PANEL_WIDTH, span->count - first);
			uint32_t x = span->x + (span->is_column ? 0 : first);
			uint32_t y = span->y + (span->is_column ? first : 0);
			uint32_t x_end = span->is_column ? x : x + pixel_count - 1;
			uint32_t y_end = span->is_column ? y + pixel_count - 1 : y;
			test_watchdog_reset();
			if (!lcd->set_window(x, x_end, y, y_end) || !lcd->read_pixels(pixels, pixel_count))
				return UINT32_MAX;
			mismatches += count_chunk_mismatches(pixels, span, first, pixel_count, get_color, context);
		}
	}
	return mismatches;
}

uint16_t ati_get_noise_pixel(uint32_t index) {
	return (uint16_t) (index * 0x9E37U);
}

const uint8_t *ati_layer_write_noise(void) {
	uint32_t noise = 1;
	for (uint32_t i = 0; i < ARRAY_SIZE(noise_words); i++) {
		noise ^= noise << 13;
		noise ^= noise >> 17;
		noise ^= noise << 5;
		noise_words[i] = noise;
	}
	ati_write_words(ATI_LAYER_MEMORY, noise_words, ARRAY_SIZE(noise_words));
	return (const uint8_t *) noise_words;
}

static uint8_t expand_channel(uint32_t value, uint32_t bits) {
	uint32_t result = value << (8 - bits);
	for (uint32_t filled = bits; filled < 8; filled *= 2)
		result |= result >> filled;
	return (uint8_t) result;
}

static struct lcd_color expand_color(uint32_t pixel, uint32_t red_bits, uint32_t green_bits, uint32_t blue_bits) {
	return (struct lcd_color) {
		.red = expand_channel((pixel >> (green_bits + blue_bits)) & (BIT(red_bits) - 1), red_bits),
		.green = expand_channel((pixel >> blue_bits) & (BIT(green_bits) - 1), green_bits),
		.blue = expand_channel(pixel & (BIT(blue_bits) - 1), blue_bits),
	};
}

struct lcd_color ati_pixel_decode(uint32_t format, const uint8_t *line, uint32_t index) {
	switch (format) {
		case W218X_GRAPHIC_CNTL_FORMAT_4BPP: {
			uint8_t grey = expand_channel((line[index / 2] >> (index % 2 * 4)) & 0xFU, 4);
			return (struct lcd_color) { .red = grey, .green = grey, .blue = grey };
		}
		case W218X_GRAPHIC_CNTL_FORMAT_8BPP:
			return (struct lcd_color) { .red = line[index], .green = line[index], .blue = line[index] };
		case W218X_GRAPHIC_CNTL_FORMAT_RGB332:
			return expand_color(line[index], 3, 3, 2);
	}

	uint32_t pixel = line[index * 2] | (line[index * 2 + 1] << 8);
	if (format == W218X_GRAPHIC_CNTL_FORMAT_ARGB4444)
		return expand_color(pixel, 4, 4, 4);
	if (format == W218X_GRAPHIC_CNTL_FORMAT_ARGB1555)
		return expand_color(pixel, 5, 5, 5);
	return expand_color(pixel, 5, 6, 5);
}

struct lcd_color ati_get_noise_color(uint32_t index) {
	uint16_t pixel = ati_get_noise_pixel(index);
	return ati_pixel_decode(W218X_GRAPHIC_CNTL_FORMAT_RGB565, (const uint8_t *) &pixel, 0);
}

struct ati_rotated ati_rotate(uint32_t rotate, uint32_t x, uint32_t y) {
	bool is_column_reversed = (rotate & W218X_GRAPHIC_ROTATE_MIRROR_HORZ) != 0;
	bool is_line_reversed = (rotate & W218X_GRAPHIC_ROTATE_MIRROR_VERT) != 0;
	int column = is_column_reversed ? -(int) x : (int) x;
	int line = is_line_reversed ? -(int) y : (int) y;
	switch (rotate & W218X_GRAPHIC_ROTATE_ROTATE) {
		case 0:
			return (struct ati_rotated) { .line = line, .column = column, .is_leftward = is_column_reversed };
		case 1:
			return (struct ati_rotated) { .line = -column, .column = line, .is_leftward = is_line_reversed };
		case 2:
			return (struct ati_rotated) { .line = column, .column = -line, .is_leftward = !is_line_reversed };
		default:
			return (struct ati_rotated) { .line = -line, .column = -column, .is_leftward = !is_column_reversed };
	}
}

/* Offset in 16-bit pixels from the word that the layer address names. A step to the left starts at the last of them. */
int ati_rotate_get_offset(uint32_t rotate, uint32_t x, uint32_t y, uint32_t pitch_pixels) {
	struct ati_rotated position = ati_rotate(rotate, x, y);
	return position.line * (int) pitch_pixels + position.column + position.is_leftward;
}

static struct lcd_color read_packed_yuv(const uint8_t *line, uint32_t x, uint32_t luma, uint32_t u, uint32_t v) {
	const uint8_t *pair = &line[x / 2 * 4];
	return (struct lcd_color) { .red = pair[luma + x % 2 * 2], .green = pair[u], .blue = pair[v] };
}

static uint32_t get_chroma_line(uint32_t format, uint32_t line) {
	switch (format) {
		case W218X_OV1_VIDEO_CNTL_FORMAT_YUV420:
		case W218X_OV1_VIDEO_CNTL_FORMAT_NV12:
		case W218X_OV1_VIDEO_CNTL_FORMAT_NV21:
			return line / 2;
	}
	return line;
}

/* Without YUV2RGB_EN red shows Y, green U and blue V. */
struct lcd_color ati_yuv_read(const uint8_t *memory, const struct ati_overlay *overlay, uint32_t x, uint32_t y) {
	const uint8_t *line = &memory[overlay->address - ATI_LAYER_MEMORY + y * overlay->pitch];
	uint32_t chroma_offset = get_chroma_line(overlay->format, y) * overlay->pitch;
	const uint8_t *u = &memory[overlay->u_address - ATI_LAYER_MEMORY + chroma_offset];
	const uint8_t *v = &memory[overlay->v_address - ATI_LAYER_MEMORY + chroma_offset];
	switch (overlay->format) {
		case W218X_OV1_VIDEO_CNTL_FORMAT_VYUY:
			return read_packed_yuv(line, x, 1, 2, 0);
		case W218X_OV1_VIDEO_CNTL_FORMAT_UYVY:
			return read_packed_yuv(line, x, 1, 0, 2);
		case W218X_OV1_VIDEO_CNTL_FORMAT_YVYU:
			return read_packed_yuv(line, x, 0, 3, 1);
		case W218X_OV1_VIDEO_CNTL_FORMAT_YUYV:
			return read_packed_yuv(line, x, 0, 1, 3);
		case W218X_OV1_VIDEO_CNTL_FORMAT_NV16:
		case W218X_OV1_VIDEO_CNTL_FORMAT_NV12:
			return (struct lcd_color) { .red = line[x], .green = u[x / 2 * 2], .blue = u[x / 2 * 2 + 1] };
		case W218X_OV1_VIDEO_CNTL_FORMAT_NV61:
		case W218X_OV1_VIDEO_CNTL_FORMAT_NV21:
			return (struct lcd_color) { .red = line[x], .green = u[x / 2 * 2 + 1], .blue = u[x / 2 * 2] };
	}
	return (struct lcd_color) { .red = line[x], .green = u[x / 2], .blue = v[x / 2] };
}

static int limit(int value, int min, int max) {
	return MAX(min, MIN(max, value));
}

struct lcd_color ati_yuv_convert(struct lcd_color yuv, uint32_t control) {
	if (!(control & W218X_DISP_YUV_CNTL_YUV2RGB_EN))
		return yuv;
	bool has_upper_limit = !(control & W218X_DISP_YUV_CNTL_DIS_LIMIT);
	int luma_max = has_upper_limit ? 235 : 255;
	int chroma_max = has_upper_limit ? 240 : 255;
	int luma = (37 * (limit(yuv.red, YUV_LIMIT_MIN, luma_max) - YUV_LIMIT_MIN) + 16) >> 5;
	int u = limit(yuv.green, YUV_LIMIT_MIN, chroma_max) - YUV_ZERO_CHROMA;
	int v = limit(yuv.blue, YUV_LIMIT_MIN, chroma_max) - YUV_ZERO_CHROMA;
	int red = (control & W218X_DISP_YUV_CNTL_YUV2RGB_OPTION) ? (25 * v) >> 4 : 2 * v;
	return (struct lcd_color) {
		.red = (uint8_t) limit(luma + red, 0, 255),
		.green = (uint8_t) limit(luma - ((25 * u) >> 6) - ((52 * v) >> 6), 0, 255),
		.blue = (uint8_t) limit(luma + 2 * u, 0, 255),
	};
}

struct ati_overlay ati_overlay_get_default(void) {
	return (struct ati_overlay) {
		.format = W218X_OV1_VIDEO_CNTL_FORMAT_RGB565,
		.line_words = OVERLAY_SIZE / 2,
		.pitch = OVERLAY_PITCH,
		.address = ATI_LAYER_MEMORY,
		.u_address = ATI_LAYER_MEMORY + 0x2000,
		.v_address = ATI_LAYER_MEMORY + 0x3000,
		.pixel_step = SCALE_ONE_PIXEL,
		.line_step = SCALE_ONE_PIXEL,
		.source_size = OVERLAY_SIZE,
		.width = OVERLAY_SIZE,
		.height = OVERLAY_SIZE,
	};
}

void ati_overlay_write(const struct ati_overlay *overlay) {
	ati_mm_write(W218X_OV1_DB_BUF_CNTL, W218X_OV1_DB_BUF_CNTL_EN_DB_BUF);
	ati_mm_write(W218X_OV1_BUF_SELECT, 0);
	ati_mm_write(W218X_OV1_BUF_SOURCE, 0);
	ati_mm_write(W218X_OV1_ROTATE, overlay->rotate);
	ati_mm_write(W218X_OV1_SCALE_CNTL, overlay->scale_control);
	ati_mm_write(W218X_OV1_H_STEP, overlay->pixel_step);
	ati_mm_write(W218X_OV1_V_STEP, overlay->line_step);
	ati_mm_write(W218X_OV1_Y_PITCH, overlay->pitch);
	ati_mm_write(W218X_OV1_U_PITCH, overlay->pitch);
	ati_mm_write(W218X_OV1_V_PITCH, overlay->pitch);
	ati_mm_write(W218X_OV1_BUF0_Y_PNTR, overlay->address);
	ati_mm_write(W218X_OV1_BUF0_U_PNTR, overlay->u_address);
	ati_mm_write(W218X_OV1_BUF0_V_PNTR, overlay->v_address);
	ati_mm_write(W218X_OV1_H_WINDOW, (overlay->left << W218X_OV1_H_WINDOW_START_SHIFT) |
		((overlay->left + overlay->width) << W218X_OV1_H_WINDOW_END_SHIFT));
	ati_mm_write(W218X_OV1_V_WINDOW, (overlay->top << W218X_OV1_V_WINDOW_START_SHIFT) |
		((overlay->top + overlay->height) << W218X_OV1_V_WINDOW_END_SHIFT));
	ati_mm_write(W218X_OV1_SRC_WIDTH, overlay->source_size);
	ati_mm_write(W218X_OV1_SRC_HEIGHT, overlay->source_size);
	ati_mm_write(W218X_OV1_GRAPHIC_KEY, overlay->graphic_key);
	ati_mm_write(W218X_OV1_VIDEO_KEY, overlay->video_key);
	ati_mm_write(W218X_OV1_BLEND_CNTL, overlay->blend);
	ati_mm_write(W218X_DISP_YUV_CNTL, overlay->yuv_control);
	ati_mm_write(W218X_OV1_VIDEO_CNTL, W218X_OV1_VIDEO_CNTL_ENABLE | overlay->format | overlay->control |
		(overlay->line_words << W218X_OV1_VIDEO_CNTL_LINE_WORDS_SHIFT));
}
