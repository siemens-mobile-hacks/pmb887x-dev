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

/* Offset in pixels from the word that the layer address names. A step to the left starts at the last pixel of it. */
int ati_rotate_get_offset(uint32_t rotate, uint32_t x, uint32_t y, uint32_t pitch_pixels) {
	bool is_column_reversed = (rotate & W218X_GRAPHIC_ROTATE_MIRROR_HORZ) != 0;
	bool is_line_reversed = (rotate & W218X_GRAPHIC_ROTATE_MIRROR_VERT) != 0;
	int column = is_column_reversed ? -(int) x : (int) x;
	int line = is_line_reversed ? -(int) y : (int) y;
	int pitch = (int) pitch_pixels;
	switch (rotate & W218X_GRAPHIC_ROTATE_ROTATE) {
		case 0:
			return line * pitch + column + is_column_reversed;
		case 1:
			return -column * pitch + line + is_line_reversed;
		case 2:
			return column * pitch - line + !is_line_reversed;
		default:
			return -line * pitch - column + !is_column_reversed;
	}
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
