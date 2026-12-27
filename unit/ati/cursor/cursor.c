#include <pmb887x.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "ati/common/panel-stream.h"
#include "ati/layers/layers.h"
#include "test.h"

#define CURSORS 2U
#define CURSOR_REGISTERS (W218X_CURSOR2_CNTL - W218X_CURSOR1_CNTL)
#define CURSOR_XY_REGISTERS (W218X_CURSOR2_XY_OFFSET - W218X_CURSOR1_XY_OFFSET)
#define CURSOR_WIDTH 32U
#define CURSOR_PIXELS_PER_BYTE 4U
#define CURSOR_LINE_BYTES (CURSOR_WIDTH / CURSOR_PIXELS_PER_BYTE)
#define AREA_LINES 4U
#define AREA_WIDTH 48U

enum cursor_code {
	CURSOR_CODE_COLOR0,
	CURSOR_CODE_COLOR1,
	CURSOR_CODE_TRANSPARENT,
	CURSOR_CODE_INVERT,
};

struct cursor {
	bool is_enabled;
	bool starts_early;
	uint32_t image_offset;
	uint32_t left;
	uint32_t right;
	uint32_t top;
	uint32_t bottom;
	uint32_t image_x;
	uint32_t image_y;
	uint32_t colors[2];
};

struct scene {
	const struct cursor *cursors;
	const struct ati_overlay *overlay;
};

static const uint8_t *image;

static void write_cursor(uint32_t index, const struct cursor *cursor) {
	uint32_t registers = index * CURSOR_REGISTERS;
	ati_mm_write(registers + W218X_CURSOR1_OFFSET, ATI_LAYER_MEMORY + cursor->image_offset);
	ati_mm_write(registers + W218X_CURSOR1_H_POS, (cursor->left << W218X_CURSOR1_H_POS_START_SHIFT) |
		(cursor->right << W218X_CURSOR1_H_POS_END_SHIFT));
	ati_mm_write(registers + W218X_CURSOR1_V_POS, (cursor->top << W218X_CURSOR1_V_POS_START_SHIFT) |
		(cursor->bottom << W218X_CURSOR1_V_POS_END_SHIFT));
	ati_mm_write(registers + W218X_CURSOR1_COLOR0, cursor->colors[0]);
	ati_mm_write(registers + W218X_CURSOR1_COLOR1, cursor->colors[1]);
	ati_mm_write(index * CURSOR_XY_REGISTERS + W218X_CURSOR1_XY_OFFSET,
		(cursor->image_x << W218X_CURSOR1_XY_OFFSET_X_SHIFT) | (cursor->image_y << W218X_CURSOR1_XY_OFFSET_Y_SHIFT));
	ati_mm_write(registers + W218X_CURSOR1_CNTL, (cursor->is_enabled ? W218X_CURSOR1_CNTL_ENABLE : 0) |
		(cursor->starts_early ? W218X_CURSOR1_CNTL_EARLY_LINE : 0));
}

static void apply_cursor(const struct cursor *cursor, uint32_t x, uint32_t y, struct lcd_color *color) {
	uint32_t top = cursor->top - (cursor->starts_early ? 1 : 0);
	if (!cursor->is_enabled || x < cursor->left || x >= cursor->right || y < top || y >= cursor->bottom)
		return;
	uint32_t column = (x - cursor->left + cursor->image_x) % CURSOR_WIDTH;
	uint32_t line = y - top + cursor->image_y;
	uint32_t offset = cursor->image_offset + line * CURSOR_LINE_BYTES + column / CURSOR_PIXELS_PER_BYTE;
	uint32_t shift = 6 - 2 * (column % CURSOR_PIXELS_PER_BYTE);
	enum cursor_code code = (image[offset] >> shift) & 3U;
	switch (code) {
		case CURSOR_CODE_COLOR0:
		case CURSOR_CODE_COLOR1: {
			uint32_t value = cursor->colors[code];
			*color = (struct lcd_color) {
				.red = (value & W218X_CURSOR1_COLOR0_RED) >> W218X_CURSOR1_COLOR0_RED_SHIFT,
				.green = (value & W218X_CURSOR1_COLOR0_GREEN) >> W218X_CURSOR1_COLOR0_GREEN_SHIFT,
				.blue = (value & W218X_CURSOR1_COLOR0_BLUE) >> W218X_CURSOR1_COLOR0_BLUE_SHIFT,
			};
			break;
		}
		case CURSOR_CODE_TRANSPARENT:
			break;
		case CURSOR_CODE_INVERT:
			*color = (struct lcd_color) {
				.red = ~color->red, .green = ~color->green, .blue = ~color->blue,
			};
			break;
	}
}

static struct lcd_color get_scene_color(const void *context, uint32_t x, uint32_t y) {
	const struct scene *scene = context;
	const struct ati_overlay *overlay = scene->overlay;
	struct lcd_color color = ati_get_noise_color(y * ATI_BOARD_PANEL_WIDTH + x);
	if (overlay != NULL && x < overlay->width && y < overlay->height)
		color = ati_pixel_decode(overlay->format, &image[y * overlay->pitch], x);
	for (uint32_t i = 0; i < CURSORS; i++)
		apply_cursor(&scene->cursors[i], x, y, &color);
	return color;
}

static bool start_display(const struct lcd_controller *lcd, const struct scene *scene) {
	bool is_sent = ati_panel_enter_stream(lcd, ati_get_noise_pixel);
	for (uint32_t i = 0; i < CURSORS; i++)
		write_cursor(i, &scene->cursors[i]);
	if (scene->overlay != NULL)
		ati_overlay_write(scene->overlay);
	ati_stream_enable_display();
	/* Measured: the first frame takes the first cursor line from the address of the frame before it. */
	ati_stream_request_frame();
	return is_sent;
}

static bool is_scene_shown(const struct lcd_controller *lcd, const struct scene *scene, const struct cursor *edges) {
	const struct ati_panel_span spans[AREA_LINES] = {
		{ .y = edges->top - 1, .count = AREA_WIDTH },
		{ .y = edges->top, .count = AREA_WIDTH },
		{ .y = edges->bottom - 1, .count = AREA_WIDTH },
		{ .y = edges->bottom, .count = AREA_WIDTH },
	};
	return ati_panel_count_mismatches(lcd, spans, ARRAY_SIZE(spans), get_scene_color, scene) == 0;
}

static void check_scene(
	const struct lcd_controller *lcd,
	const char *name,
	const struct scene *scene,
	const struct cursor *edges
) {
	bool is_sent = start_display(lcd, scene);
	ati_stream_send_frame();
	test_check(name, is_sent && is_scene_shown(lcd, scene, edges));
}

static struct cursor get_cursor(uint32_t left, uint32_t top, uint32_t width, uint32_t lines) {
	return (struct cursor) {
		.is_enabled = true,
		.left = left,
		.right = left + width,
		.top = top,
		.bottom = top + lines,
		.colors = { 0x1357FB, 0xE68A05 },
	};
}

static void test_windows(const struct lcd_controller *lcd) {
	test_category("Window, image position and address");
	static const struct {
		const char *name;
		uint32_t index;
		uint32_t left;
		uint32_t width;
		uint32_t lines;
		uint32_t image_x;
		uint32_t image_y;
		uint32_t image_offset;
		bool starts_early;
	} CASES[] = {
		{ "32 x 32 pixels", 0, 8, 32, 32, 0, 0, 0, false },
		{ "a smaller window at an odd position", 0, 5, 7, 3, 0, 0, 0, false },
		{ "a wider window repeats the line, a taller one reads on", 0, 3, 41, 40, 0, 0, 0, false },
		{ "XY_OFFSET moves the image inside the window", 0, 8, 32, 32, 3, 5, 0, false },
		{ "the largest XY_OFFSET", 0, 8, 32, 32, 31, 31, 0, false },
		{ "the image starts at a word", 0, 8, 32, 32, 0, 0, 12, false },
		{ "cursor 2: 32 x 32 pixels", 1, 8, 32, 32, 0, 0, 0, false },
		{ "cursor 2: XY_OFFSET and the address", 1, 8, 32, 32, 3, 5, 12, false },
		{ "EARLY_LINE starts the window one line earlier", 0, 8, 32, 32, 0, 0, 0, true },
		{ "cursor 2: EARLY_LINE", 1, 8, 32, 32, 3, 5, 12, true },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		struct cursor cursors[CURSORS] = { 0 };
		struct cursor *cursor = &cursors[CASES[i].index];
		*cursor = get_cursor(CASES[i].left, 10, CASES[i].width, CASES[i].lines);
		cursor->image_x = CASES[i].image_x;
		cursor->image_y = CASES[i].image_y;
		cursor->image_offset = CASES[i].image_offset;
		cursor->starts_early = CASES[i].starts_early;
		const struct scene scene = { .cursors = cursors };
		check_scene(lcd, CASES[i].name, &scene, cursor);
	}
}

static void test_order(const struct lcd_controller *lcd) {
	test_category("Order of the layers");
	struct cursor cursors[CURSORS] = { get_cursor(4, 10, 32, 32), get_cursor(13, 12, 32, 32) };
	cursors[1].image_offset = 0x100;
	cursors[1].colors[0] = 0x00FF00;
	cursors[1].colors[1] = 0x204080;
	struct scene scene = { .cursors = cursors };
	check_scene(lcd, "cursor 2 is above cursor 1 and inverts its pixels", &scene, &cursors[1]);

	struct ati_overlay overlay = ati_overlay_get_default();
	scene.overlay = &overlay;
	check_scene(lcd, "both cursors are above the overlay", &scene, &cursors[1]);
}

static void test_latch(const struct lcd_controller *lcd) {
	test_category("Registers written without a latch request");
	const struct cursor before = get_cursor(8, 10, 32, 32);
	struct cursor after = get_cursor(12, 12, 32, 32);
	after.image_offset = 0x80;
	after.image_x = 7;
	after.image_y = 2;
	after.colors[0] = 0xFF0000;
	after.colors[1] = 0x00FF00;
	const struct cursor cursors[CURSORS] = { before };
	const struct scene scene = { .cursors = cursors };
	bool is_sent = start_display(lcd, &scene);
	write_cursor(0, &after);
	ati_stream_request_frame();
	ati_stream_send_frame();
	struct cursor shown[CURSORS] = { before };
	shown[0].image_offset = after.image_offset;
	shown[0].colors[0] = after.colors[0];
	shown[0].colors[1] = after.colors[1];
	const struct scene shown_scene = { .cursors = shown };
	test_check("the image address and the colours apply, the window and XY_OFFSET wait",
		is_sent && is_scene_shown(lcd, &shown_scene, &before));

	is_sent = start_display(lcd, &scene);
	write_cursor(0, &after);
	ati_mm_write(W218X_GRAPHIC_DB_BUF_CNTL, ATI_GRAPHIC_LATCH_UPDATE);
	ati_stream_request_frame();
	ati_stream_send_frame();
	shown[0] = after;
	test_check("a request of GRAPHIC_DB_BUF_CNTL applies all of them",
		is_sent && is_scene_shown(lcd, &shown_scene, &after));
}

int main(void) {
	test_start("ATI W218x hardware cursors");
	const struct lcd_controller *lcd = ati_panel_open();
	if (lcd == NULL)
		return test_finish();
	image = ati_layer_write_noise();
	test_windows(lcd);
	test_order(lcd);
	test_latch(lcd);
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
