#include <pmb887x.h>
#include <lcd/PCF8882.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "ati/common/panel-stream.h"
#include "ati/layers/layers.h"
#include "dif-v2/lcd-transport-ati.h"
#include "lcd/lcd-controller.h"
#include "test.h"

#define FRAMES 2U
#define ITEMS(a, b, c, d) ((a) | ((b) << 8) | ((c) << 16) | ((uint32_t) (d) << 24))
#define DATA_ITEM(index) (1U << (W218X_CLI_CMD_PREFIX_TYPE_DATA_ITEM_SHIFT + (index)))
/* Smaller than a frame, so the place of its last pixels tells where the frame began. */
#define WINDOW_LINES 100U
#define PANEL_WINDOW { 0, ATI_BOARD_PANEL_WIDTH - 1, 0, WINDOW_LINES - 1 }
#define NARROW_LEFT 5U
#define NARROW_RIGHT 9U
#define SMALL_LEFT 2U
#define SMALL_RIGHT 11U
#define SMALL_TOP 20U
#define SMALL_BOTTOM 29U

struct window {
	uint32_t left;
	uint32_t right;
	uint32_t top;
	uint32_t bottom;
};

struct prefix {
	const char *name;
	uint32_t control;
	uint32_t items[2];
	uint32_t types;
	struct window window;
	bool is_restarted;
};

static struct lcd_color get_streamed_color(const void *context, uint32_t x, uint32_t y) {
	const struct prefix *prefix = context;
	const struct window *window = &prefix->window;
	uint32_t width = window->right - window->left + 1;
	uint32_t area = width * (window->bottom - window->top + 1);
	uint32_t streamed = prefix->is_restarted ? ATI_STREAM_PIXELS : FRAMES * ATI_STREAM_PIXELS;
	uint32_t first = (y - window->top) * width + x - window->left;
	uint32_t last = first + (streamed - 1 - first) / area * area;
	return ati_get_noise_color(last % ATI_STREAM_PIXELS);
}

static bool stream_frames(const struct lcd_controller *lcd, const struct prefix *prefix) {
	lcd_transport_ati_release_bus();
	bool is_ready = lcd->set_window(0, ATI_BOARD_PANEL_WIDTH - 1, 0, WINDOW_LINES - 1) &&
		ati_stream_enter(ati_get_noise_pixel);
	ati_mm_write(W218X_CLI_CMD_PREFIX_DATA0, prefix->items[0]);
	ati_mm_write(W218X_CLI_CMD_PREFIX_DATA1, prefix->items[1]);
	ati_mm_write(W218X_CLI_CMD_PREFIX_TYPE, prefix->types);
	ati_mm_write(W218X_CLI_CMD_PREFIX, prefix->control);
	ati_stream_enable_display();
	for (uint32_t frame = 1; frame < FRAMES; frame++)
		ati_stream_request_frame();
	ati_stream_send_frame();
	ati_mm_write(W218X_CLI_CMD_PREFIX, 0);
	return is_ready;
}

int main(void) {
	test_start("ATI W218x commands before a frame");
	const struct lcd_controller *lcd = ati_panel_open();
	if (lcd == NULL)
		return test_finish();
	static const struct prefix PREFIXES[] = {
		{ .name = "without a prefix the second frame continues the first one", .window = PANEL_WINDOW },
		{ .name = "two items: every frame starts with RAMWR", .control = 2, .items = { ITEMS(0, PCF8882_RAMWR, 0, 0) },
			.window = PANEL_WINDOW, .is_restarted = true },
		{ .name = "ENABLE changes nothing", .control = W218X_CLI_CMD_PREFIX_ENABLE | 2,
			.items = { ITEMS(0, PCF8882_RAMWR, 0, 0) }, .window = PANEL_WINDOW, .is_restarted = true },
		{ .name = "ENABLE without items sends nothing", .control = W218X_CLI_CMD_PREFIX_ENABLE,
			.items = { ITEMS(PCF8882_RAMWR, PCF8882_RAMWR, PCF8882_RAMWR, PCF8882_RAMWR) }, .window = PANEL_WINDOW },
		{ .name = "three items: the fourth one is not sent", .control = 3,
			.items = { ITEMS(0, 0, PCF8882_RAMWR, 0) }, .window = PANEL_WINDOW, .is_restarted = true },
		{ .name = "four items: DATA_ITEM sends the CASET parameters as data",
			.control = W218X_CLI_CMD_PREFIX_ENABLE | 4,
			.items = { ITEMS(PCF8882_CASET, NARROW_LEFT, NARROW_RIGHT, PCF8882_RAMWR) },
			.types = DATA_ITEM(1) | DATA_ITEM(2),
			.window = { NARROW_LEFT, NARROW_RIGHT, 0, WINDOW_LINES - 1 }, .is_restarted = true },
		{ .name = "without DATA_ITEM the panel takes no parameters", .control = W218X_CLI_CMD_PREFIX_ENABLE | 4,
			.items = { ITEMS(PCF8882_CASET, NARROW_LEFT, NARROW_RIGHT, PCF8882_RAMWR) }, .window = PANEL_WINDOW,
			.is_restarted = true },
		{ .name = "eight items come from both data registers", .control = W218X_CLI_CMD_PREFIX_ENABLE | 8,
			.items = { ITEMS(PCF8882_CASET, SMALL_LEFT, SMALL_RIGHT, PCF8882_PASET),
				ITEMS(SMALL_TOP, SMALL_BOTTOM, PCF8882_NOP, PCF8882_RAMWR) },
			.types = DATA_ITEM(1) | DATA_ITEM(2) | DATA_ITEM(4) | DATA_ITEM(5),
			.window = { SMALL_LEFT, SMALL_RIGHT, SMALL_TOP, SMALL_BOTTOM }, .is_restarted = true },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(PREFIXES); i++) {
		const struct prefix *prefix = &PREFIXES[i];
		const struct window *window = &prefix->window;
		uint32_t count = MIN(window->right - window->left + 1, ATI_LAYER_READ_PIXELS);
		const struct ati_panel_span spans[] = {
			{ .x = window->left, .y = window->top, .count = count },
			{ .x = window->left, .y = window->bottom, .count = count },
		};
		bool is_ready = stream_frames(lcd, prefix);
		test_check(prefix->name, is_ready &&
			ati_panel_count_mismatches(lcd, spans, ARRAY_SIZE(spans), get_streamed_color, prefix) == 0);
	}
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
