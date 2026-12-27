#include <pmb887x.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "ati/common/panel-stream.h"
#include "ati/layers/layers.h"
#include "test.h"

#define OVERLAY_WIDTH 48U
#define OVERLAY_HEIGHT 17U
#define OVERLAY_TOP 20U
#define OVERLAY_LEFT 8U
#define OVERLAY_PIXELS (OVERLAY_WIDTH * OVERLAY_HEIGHT)
/* A layer that runs past its source repeats the last pixels of its queue. */
#define QUEUE_PIXELS 128U
#define CHECKED_PIXELS 64U
#define LAST_LINE (ATI_BOARD_PANEL_HEIGHT - 1)
#define BITS_WITHOUT_EFFECT (W218X_DISP_DEBUG_EN_VID_START_FIRST_LINE | W218X_DISP_DEBUG_UNK6 | \
	W218X_DISP_DEBUG_EN_OVERLAY_COL_DEPTHS_565 | W218X_DISP_DEBUG_EN_MODE_332 | W218X_DISP_DEBUG_DISP_RESV0)

struct debug_case {
	const char *name;
	uint32_t bits;
	uint32_t graphic_skip;
	bool is_first_line_black;
	uint32_t overlay_left;
	uint32_t overlay_top;
	uint32_t overlay_lines;
	uint32_t overlay_skip;
};

static const uint8_t *memory;

static uint32_t get_queue_index(uint32_t index, uint32_t source_pixels) {
	while (index >= source_pixels)
		index -= QUEUE_PIXELS;
	return index;
}

static struct lcd_color get_expected_color(const void *context, uint32_t x, uint32_t y) {
	const struct debug_case *expected = context;
	bool is_overlay = x >= expected->overlay_left && x < expected->overlay_left + OVERLAY_WIDTH &&
		y >= expected->overlay_top && y < expected->overlay_top + expected->overlay_lines;
	if (is_overlay) {
		uint32_t position = expected->overlay_skip + (y - expected->overlay_top) * OVERLAY_WIDTH + x -
			expected->overlay_left;
		uint32_t index = get_queue_index(position, OVERLAY_PIXELS);
		const uint8_t *line = &memory[index / OVERLAY_WIDTH * ati_overlay_get_default().pitch];
		return ati_pixel_decode(W218X_OV1_VIDEO_CNTL_FORMAT_RGB565, line, index % OVERLAY_WIDTH);
	}
	if (y == 0 && expected->is_first_line_black)
		return (struct lcd_color) { 0 };
	uint32_t position = y * ATI_BOARD_PANEL_WIDTH + x + expected->graphic_skip;
	return ati_get_noise_color(get_queue_index(position, ATI_STREAM_PIXELS));
}

static void check_case(const struct lcd_controller *lcd, const struct debug_case *expected) {
	static const struct ati_panel_span SPANS[] = {
		{ .y = 0, .count = CHECKED_PIXELS },
		{ .y = OVERLAY_TOP - 1, .count = CHECKED_PIXELS },
		{ .y = OVERLAY_TOP, .count = CHECKED_PIXELS },
		{ .y = OVERLAY_TOP + 1, .count = CHECKED_PIXELS },
		{ .y = OVERLAY_TOP + OVERLAY_HEIGHT - 1, .count = CHECKED_PIXELS },
		{ .y = OVERLAY_TOP + OVERLAY_HEIGHT, .count = CHECKED_PIXELS },
		{ .y = OVERLAY_TOP + OVERLAY_HEIGHT + 1, .count = CHECKED_PIXELS },
		{ .y = LAST_LINE, .count = ATI_BOARD_PANEL_WIDTH },
	};
	struct ati_overlay overlay = ati_overlay_get_default();
	overlay.left = expected->overlay_left;
	overlay.top = OVERLAY_TOP;
	overlay.height = OVERLAY_HEIGHT;
	bool is_sent = ati_panel_enter_stream(lcd, ati_get_noise_pixel);
	ati_overlay_write(&overlay);
	ati_mm_write(W218X_DISP_DEBUG, expected->bits);
	ati_panel_show();
	ati_mm_write(W218X_DISP_DEBUG, 0);
	test_check(expected->name, is_sent &&
		ati_panel_count_mismatches(lcd, SPANS, ARRAY_SIZE(SPANS), get_expected_color, expected) == 0);
}

int main(void) {
	test_start("ATI W218x DISP_DEBUG");
	const struct lcd_controller *lcd = ati_panel_open();
	if (lcd == NULL)
		return test_finish();
	memory = ati_layer_write_noise();
	static const struct debug_case CASES[] = {
		{ .name = "bits 3 and 6 to 14 keep the picture", .bits = BITS_WITHOUT_EFFECT, .overlay_left = OVERLAY_LEFT,
			.overlay_top = OVERLAY_TOP, .overlay_lines = OVERLAY_HEIGHT },
		{ .name = "LAYERS_LATE loses the first line and moves both layers on", .bits = W218X_DISP_DEBUG_LAYERS_LATE,
			.graphic_skip = 124, .is_first_line_black = true, .overlay_left = OVERLAY_LEFT,
			.overlay_top = OVERLAY_TOP + 1, .overlay_lines = OVERLAY_HEIGHT, .overlay_skip = QUEUE_PIXELS },
		{ .name = "GRAPHIC_SKIP moves the graphics by 102 pixels", .bits = W218X_DISP_DEBUG_GRAPHIC_SKIP,
			.graphic_skip = 102, .overlay_left = OVERLAY_LEFT, .overlay_top = OVERLAY_TOP,
			.overlay_lines = OVERLAY_HEIGHT },
		{ .name = "OVERLAY_ALL_LINES shows the overlay on every line", .bits = W218X_DISP_DEBUG_OVERLAY_ALL_LINES,
			.overlay_lines = ATI_BOARD_PANEL_HEIGHT, .overlay_skip = OVERLAY_WIDTH },
		{ .name = "OVERLAY_ALL_LINES starts one source line later away from the left edge",
			.bits = W218X_DISP_DEBUG_OVERLAY_ALL_LINES, .overlay_left = OVERLAY_LEFT,
			.overlay_lines = ATI_BOARD_PANEL_HEIGHT, .overlay_skip = 2 * OVERLAY_WIDTH },
		{ .name = "GRAPHIC_SKIP_WORD moves the graphics by two pixels", .bits = W218X_DISP_DEBUG_GRAPHIC_SKIP_WORD,
			.graphic_skip = 2, .overlay_left = OVERLAY_LEFT, .overlay_top = OVERLAY_TOP,
			.overlay_lines = OVERLAY_HEIGHT },
		{ .name = "OVERLAY_EARLY_LINE adds an overlay line above the window",
			.bits = W218X_DISP_DEBUG_OVERLAY_EARLY_LINE, .overlay_left = OVERLAY_LEFT, .overlay_top = OVERLAY_TOP - 1,
			.overlay_lines = OVERLAY_HEIGHT + 1 },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++)
		check_case(lcd, &CASES[i]);
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
