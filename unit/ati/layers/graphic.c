#include <pmb887x.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "ati/layers/layers.h"
#include "test.h"

#define SURFACE_PITCH (ATI_BOARD_PANEL_WIDTH * sizeof(uint16_t))
#define SURFACE_WORDS (SURFACE_PITCH / 4)
#define SPAN_PIXELS 32U
#define SPAN_LINE 9U
#define ROTATE_WINDOW 32U
#define ROTATE_LINE 3U
#define ROTATE_X 64U
#define ROTATE_Y (ATI_BOARD_PANEL_HEIGHT / 2)
#define BUFFER_BYTES 0x1000U

struct graphic {
	uint32_t format;
	uint32_t control;
	uint32_t line_words;
	uint32_t pitch;
	uint32_t offset;
	uint32_t rotate;
	uint32_t left;
	uint32_t top;
	uint32_t width;
	uint32_t height;
};

static const struct lcd_color BACKGROUND = { .red = 0xCC, .green = 0x66, .blue = 0x33 };

static struct graphic get_default_graphic(void) {
	return (struct graphic) {
		.format = W218X_GRAPHIC_CNTL_FORMAT_RGB565,
		.line_words = SURFACE_WORDS,
		.pitch = SURFACE_PITCH,
		.width = ATI_BOARD_PANEL_WIDTH,
		.height = ATI_BOARD_PANEL_HEIGHT,
	};
}

static uint32_t get_word_pixels(uint32_t format) {
	switch (format) {
		case W218X_GRAPHIC_CNTL_FORMAT_4BPP:
			return 8;
		case W218X_GRAPHIC_CNTL_FORMAT_8BPP:
		case W218X_GRAPHIC_CNTL_FORMAT_RGB332:
			return 4;
	}
	return 2;
}

static struct lcd_color get_surface_color(const struct graphic *graphic, uint32_t line_address, uint32_t column) {
	uint32_t word_pixels = get_word_pixels(graphic->format);
	uint32_t address = line_address + column / word_pixels * 4;
	uint8_t bytes[4];
	for (uint32_t i = 0; i < sizeof(bytes); i++) {
		uint16_t pixel = ati_get_noise_pixel((address + i) / 2);
		bytes[i] = i % 2 ? pixel >> 8 : pixel & 0xFFU;
	}
	if (graphic->control & W218X_GRAPHIC_CNTL_SWAP_BYTES) {
		uint8_t first = bytes[0];
		uint8_t third = bytes[2];
		bytes[0] = bytes[1];
		bytes[1] = first;
		bytes[2] = bytes[3];
		bytes[3] = third;
	}
	struct lcd_color color = ati_pixel_decode(graphic->format, bytes, column % word_pixels);
	if (graphic->control & W218X_GRAPHIC_CNTL_SWAP_RED_BLUE)
		return (struct lcd_color) { .red = color.blue, .green = color.green, .blue = color.red };
	return color;
}

/* LINE_WORDS words of every memory line make one stream, and every window line takes whole words from it. */
static struct lcd_color get_graphic_color(const void *context, uint32_t x, uint32_t y) {
	const struct graphic *graphic = context;
	bool is_inside = x >= graphic->left && x < graphic->left + graphic->width && y >= graphic->top &&
		y < graphic->top + graphic->height;
	if (!is_inside)
		return BACKGROUND;
	if (graphic->rotate) {
		int offset = ati_rotate_get_offset(graphic->rotate, x, y, graphic->pitch / sizeof(uint16_t));
		return get_surface_color(graphic, 0, graphic->offset / sizeof(uint16_t) + offset);
	}
	uint32_t word_pixels = get_word_pixels(graphic->format);
	uint32_t line_pixels = graphic->line_words * word_pixels;
	uint32_t window_words = (graphic->width + word_pixels - 1) / word_pixels;
	uint32_t index = (y - graphic->top) * window_words * word_pixels + x - graphic->left;
	return get_surface_color(graphic, graphic->offset + index / line_pixels * graphic->pitch, index % line_pixels);
}

static void write_graphic(const struct graphic *graphic) {
	ati_panel_set_background(BACKGROUND);
	ati_mm_write(W218X_GRAPHIC_OFFSET, ATI_SRAM_BASE + graphic->offset);
	ati_mm_write(W218X_GRAPHIC_PITCH, graphic->pitch);
	ati_mm_write(W218X_GRAPHIC_ROTATE, graphic->rotate);
	ati_mm_write(W218X_GRAPHIC_H_DISP, (graphic->left << W218X_GRAPHIC_H_DISP_GRAPHIC_H_START_SHIFT) |
		((graphic->left + graphic->width) << W218X_GRAPHIC_H_DISP_GRAPHIC_H_END_SHIFT));
	ati_mm_write(W218X_GRAPHIC_V_DISP, (graphic->top << W218X_GRAPHIC_V_DISP_GRAPHIC_V_START_SHIFT) |
		((graphic->top + graphic->height) << W218X_GRAPHIC_V_DISP_GRAPHIC_V_END_SHIFT));
	ati_mm_write(W218X_GRAPHIC_CNTL, graphic->format | graphic->control |
		(graphic->line_words << W218X_GRAPHIC_CNTL_LINE_WORDS_SHIFT));
}

static void check_graphic(
	const struct lcd_controller *lcd,
	const char *name,
	const struct graphic *graphic,
	const struct ati_panel_span *spans,
	uint32_t count
) {
	bool is_sent = ati_panel_enter_stream(lcd, ati_get_noise_pixel);
	write_graphic(graphic);
	ati_panel_show();
	test_check(name, is_sent && ati_panel_count_mismatches(lcd, spans, count, get_graphic_color, graphic) == 0);
}

static void test_formats(const struct lcd_controller *lcd) {
	test_category("Pixel formats");
	static const struct {
		const char *name;
		uint32_t format;
		uint32_t control;
	} CASES[] = {
		{ "4 bits of grey, low nibble first", W218X_GRAPHIC_CNTL_FORMAT_4BPP, 0 },
		{ "8 bits of grey", W218X_GRAPHIC_CNTL_FORMAT_8BPP, 0 },
		{ "RGB332", W218X_GRAPHIC_CNTL_FORMAT_RGB332, 0 },
		{ "ARGB4444", W218X_GRAPHIC_CNTL_FORMAT_ARGB4444, 0 },
		{ "ARGB1555", W218X_GRAPHIC_CNTL_FORMAT_ARGB1555, 0 },
		{ "RGB565", W218X_GRAPHIC_CNTL_FORMAT_RGB565, 0 },
		{ "RGB565 with red and blue exchanged", W218X_GRAPHIC_CNTL_FORMAT_RGB565, W218X_GRAPHIC_CNTL_SWAP_RED_BLUE },
		{ "RGB565 with the bytes exchanged", W218X_GRAPHIC_CNTL_FORMAT_RGB565, W218X_GRAPHIC_CNTL_SWAP_BYTES },
	};
	static const struct ati_panel_span SPAN = { .y = SPAN_LINE, .count = SPAN_PIXELS };
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		struct graphic graphic = get_default_graphic();
		graphic.format = CASES[i].format;
		graphic.control = CASES[i].control;
		check_graphic(lcd, CASES[i].name, &graphic, &SPAN, 1);
	}
}

static void test_lines(const struct lcd_controller *lcd) {
	test_category("Line length, pitch and window");
	static const struct {
		const char *name;
		uint32_t line_words;
		uint32_t pitch;
	} CASES[] = {
		{ "a line shorter than the window", 8, SURFACE_PITCH },
		{ "a line one word shorter than the window", SURFACE_WORDS - 1, SURFACE_PITCH },
		{ "a line one word longer than the window", SURFACE_WORDS + 1, SURFACE_PITCH },
		{ "a pitch shorter than the line", SURFACE_WORDS, SURFACE_PITCH - 4 },
	};
	static const struct ati_panel_span SPAN = { .y = SPAN_LINE, .count = SPAN_PIXELS };
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		struct graphic graphic = get_default_graphic();
		graphic.line_words = CASES[i].line_words;
		graphic.pitch = CASES[i].pitch;
		check_graphic(lcd, CASES[i].name, &graphic, &SPAN, 1);
	}

	struct graphic window = get_default_graphic();
	window.left = 13;
	window.top = 4;
	window.width = 30;
	window.height = 40;
	window.line_words = window.width / 2;
	static const struct ati_panel_span WINDOW_SPANS[] = {
		{ .y = 3, .count = 48 }, { .y = 4, .count = 48 }, { .y = 43, .count = 48 }, { .y = 44, .count = 48 },
	};
	check_graphic(lcd, "the background surrounds a smaller window", &window, WINDOW_SPANS, ARRAY_SIZE(WINDOW_SPANS));
	window.width = 29;
	check_graphic(lcd, "a line of an odd window takes whole words", &window, WINDOW_SPANS, ARRAY_SIZE(WINDOW_SPANS));
}

static void test_rotation(const struct lcd_controller *lcd) {
	test_category("Rotation and mirroring");
	static const struct ati_panel_span SPAN = { .y = ROTATE_LINE, .count = ROTATE_WINDOW };
	for (uint32_t rotate = 1; rotate < 16; rotate++) {
		struct graphic graphic = get_default_graphic();
		graphic.offset = ROTATE_Y * SURFACE_PITCH + ROTATE_X * sizeof(uint16_t);
		graphic.rotate = rotate;
		graphic.width = ROTATE_WINDOW;
		graphic.height = ROTATE_WINDOW;
		graphic.line_words = ROTATE_WINDOW / 2;
		char name[64];
		snprintf(name, sizeof(name), "rotation %lu, mirror %s%s", rotate & W218X_GRAPHIC_ROTATE_ROTATE,
			(rotate & W218X_GRAPHIC_ROTATE_MIRROR_HORZ) ? "H" : "-",
			(rotate & W218X_GRAPHIC_ROTATE_MIRROR_VERT) ? "V" : "-");
		check_graphic(lcd, name, &graphic, &SPAN, 1);
	}
}

static void test_buffers(const struct lcd_controller *lcd) {
	test_category("Buffers");
	static const char *const NAMES[] = { "buffer 1", "buffer 2", "selection 3 shows buffer 0" };
	static const struct ati_panel_span SPAN = { .y = SPAN_LINE, .count = SPAN_PIXELS };
	for (uint32_t buffer = 1; buffer <= ARRAY_SIZE(NAMES); buffer++) {
		struct graphic graphic = get_default_graphic();
		bool is_sent = ati_panel_enter_stream(lcd, ati_get_noise_pixel);
		write_graphic(&graphic);
		ati_mm_write(W218X_GRAPHIC_BUF1_OFFSET, ATI_SRAM_BASE + BUFFER_BYTES);
		ati_mm_write(W218X_GRAPHIC_BUF2_OFFSET, ATI_SRAM_BASE + BUFFER_BYTES * 2);
		ati_mm_write(W218X_GRAPHIC_BUF_SELECT, buffer);
		ati_panel_show();
		graphic.offset = buffer % ARRAY_SIZE(NAMES) * BUFFER_BYTES;
		test_check(NAMES[buffer - 1], is_sent &&
			ati_panel_count_mismatches(lcd, &SPAN, 1, get_graphic_color, &graphic) == 0);
	}
}

int main(void) {
	test_start("ATI W218x graphic layer");
	const struct lcd_controller *lcd = ati_panel_open();
	if (lcd == NULL)
		return test_finish();
	test_formats(lcd);
	test_lines(lcd);
	test_rotation(lcd);
	test_buffers(lcd);
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
