#include <pmb887x.h>
#include <string.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "ati/common/panel-stream.h"
#include "ati/layers/layers.h"
#include "test.h"

#define LINE 9U
#define GRAPHIC_WIDTH 8U
#define GRAPHIC_LINE_WORDS (GRAPHIC_WIDTH / 2)
#define OVERLAY_LINE_WORDS 12U
#define OVERLAY_CONTROL (W218X_OV1_VIDEO_CNTL_GRAPHIC_KEY_EN | W218X_OV1_VIDEO_CNTL_VIDEO_KEY_EN)
#define SCALE_CONTROL (W218X_OV1_SCALE_CNTL_SCALE_EN | W218X_OV1_SCALE_CNTL_FILTER_HORZ | \
	W218X_OV1_SCALE_CNTL_FILTER_VERT)
#define KEY ((3U << W218X_OV1_GRAPHIC_KEY_MASK_SHIFT) | 1U)
#define CURSORS 2U
#define CURSOR_PIXELS 8U
#define GAMMA_CHANNELS 3U
#define GAMMA_REGISTERS (W218X_GAMMA_VALUE1_GREEN - W218X_GAMMA_VALUE1)
#define SPAN(start, end) (((end) << W218X_GRAPHIC_H_DISP_GRAPHIC_H_END_SHIFT) | (start))

#define GRAPHIC_GROUP(name) W218X_GRAPHIC_DB_BUF_CNTL_DB_BUF_CNTL_##name
#define OVERLAY_GROUP(name) W218X_OV1_DB_BUF_CNTL_DB_BUF_CNTL_##name

struct change {
	const char *name;
	uint32_t group;
	uint32_t offset;
	uint32_t value;
};

struct layer {
	void (*write)(void);
	uint32_t request_register;
	uint32_t all_groups;
	const struct change *waiting;
	uint32_t waiting_count;
	const struct change *immediate;
	uint32_t immediate_count;
};

struct picture {
	struct lcd_color pixels[ATI_LAYER_READ_PIXELS];
};

static const struct change GRAPHIC_WAITING[] = {
	{ "GRAPHIC_CNTL", GRAPHIC_GROUP(CNTL), W218X_GRAPHIC_CNTL, W218X_GRAPHIC_CNTL_EN_CRTC | W218X_GRAPHIC_CNTL_UNK1 |
		W218X_GRAPHIC_CNTL_EN_GRAPHIC | W218X_GRAPHIC_CNTL_FORMAT_ARGB1555 |
		(GRAPHIC_LINE_WORDS << W218X_GRAPHIC_CNTL_LINE_WORDS_SHIFT) },
	{ "GRAPHIC_ROTATE", GRAPHIC_GROUP(ROTATE), W218X_GRAPHIC_ROTATE, W218X_GRAPHIC_ROTATE_MIRROR_HORZ },
	{ "GRAPHIC_OFFSET", GRAPHIC_GROUP(OFFSET), W218X_GRAPHIC_OFFSET, ATI_SRAM_BASE + 0x100 },
	{ "GRAPHIC_PITCH", GRAPHIC_GROUP(PITCH), W218X_GRAPHIC_PITCH, 260 },
	{ "GRAPHIC_H_DISP", GRAPHIC_GROUP(WINDOW), W218X_GRAPHIC_H_DISP, SPAN(4, 12) },
	{ "GRAPHIC_V_DISP", GRAPHIC_GROUP(WINDOW), W218X_GRAPHIC_V_DISP, SPAN(5, 100) },
};

static const struct change GRAPHIC_IMMEDIATE[] = {
	{ "GRAPHIC_BUF_SELECT", 0, W218X_GRAPHIC_BUF_SELECT, 1 },
	{ "LCD_BACKGROUND_COLOR", 0, W218X_LCD_BACKGROUND_COLOR, 0x112233 },
	{ "GAMMA_CNTL", 0, W218X_GAMMA_CNTL, W218X_GAMMA_CNTL_GRAPHIC_EN },
	{ "LCD_FORMAT", 0, W218X_LCD_FORMAT, 1 },
};

static const struct change OVERLAY_WAITING[] = {
	{ "OV1_VIDEO_CNTL", OVERLAY_GROUP(CNTL), W218X_OV1_VIDEO_CNTL, W218X_OV1_VIDEO_CNTL_ENABLE | OVERLAY_CONTROL |
		W218X_OV1_VIDEO_CNTL_FORMAT_RGB565 | (OVERLAY_LINE_WORDS << W218X_OV1_VIDEO_CNTL_LINE_WORDS_SHIFT) },
	{ "OV1_H_WINDOW", OVERLAY_GROUP(WINDOW), W218X_OV1_H_WINDOW, SPAN(4, 48) },
	{ "OV1_V_WINDOW", OVERLAY_GROUP(WINDOW), W218X_OV1_V_WINDOW, SPAN(2, 48) },
	{ "OV1_Y_PITCH", OVERLAY_GROUP(PITCH), W218X_OV1_Y_PITCH, 124 },
	{ "OV1_U_PITCH", OVERLAY_GROUP(PITCH), W218X_OV1_U_PITCH, 124 },
	{ "OV1_V_PITCH", OVERLAY_GROUP(PITCH), W218X_OV1_V_PITCH, 124 },
	{ "OV1_BUF0_Y_PNTR", OVERLAY_GROUP(PNTR), W218X_OV1_BUF0_Y_PNTR, ATI_LAYER_MEMORY + 0x100 },
	{ "OV1_BUF0_U_PNTR", OVERLAY_GROUP(PNTR), W218X_OV1_BUF0_U_PNTR, ATI_LAYER_MEMORY + 0x2100 },
	{ "OV1_BUF0_V_PNTR", OVERLAY_GROUP(PNTR), W218X_OV1_BUF0_V_PNTR, ATI_LAYER_MEMORY + 0x3100 },
	{ "OV1_ROTATE", OVERLAY_GROUP(ROTATE), W218X_OV1_ROTATE, 1U << W218X_OV1_ROTATE_FLIP_SHIFT },
	{ "OV1_SCALE_CNTL", OVERLAY_GROUP(SCALE), W218X_OV1_SCALE_CNTL, 0 },
	{ "OV1_H_STEP", OVERLAY_GROUP(SCALE), W218X_OV1_H_STEP, 2000 },
	{ "OV1_V_STEP", OVERLAY_GROUP(SCALE), W218X_OV1_V_STEP, 2000 },
	{ "OV1_SRC_HEIGHT", OVERLAY_GROUP(SCALE), W218X_OV1_SRC_HEIGHT, 3 },
	{ "OV1_GRAPHIC_KEY", OVERLAY_GROUP(KEY), W218X_OV1_GRAPHIC_KEY, KEY },
	{ "OV1_VIDEO_KEY", OVERLAY_GROUP(KEY), W218X_OV1_VIDEO_KEY, KEY },
	{ "OV1_BLEND_CNTL", OVERLAY_GROUP(BLEND), W218X_OV1_BLEND_CNTL,
		W218X_OV1_BLEND_CNTL_BLEND_EN | W218X_OV1_BLEND_CNTL_MODE_AND },
};

static const struct change OVERLAY_IMMEDIATE[] = {
	{ "OV1_BUF_SELECT", 0, W218X_OV1_BUF_SELECT, 1 },
	{ "GAMMA_CNTL", 0, W218X_GAMMA_CNTL, W218X_GAMMA_CNTL_OV1_EN },
	{ "DISP_YUV_CNTL", 0, W218X_DISP_YUV_CNTL, W218X_DISP_YUV_CNTL_YUV2RGB_EN },
};

static const struct change GRAPHIC_BUFFER_WAITING[] = {
	{ "GRAPHIC_BUF1_OFFSET", GRAPHIC_GROUP(OFFSET), W218X_GRAPHIC_BUF1_OFFSET, ATI_SRAM_BASE + 0x1100 },
};

static const struct change CURSOR_WAITING[] = {
	{ "CURSOR1_CNTL", GRAPHIC_GROUP(CURSOR1), W218X_CURSOR1_CNTL, 0 },
	{ "CURSOR1_H_POS", GRAPHIC_GROUP(CURSOR1), W218X_CURSOR1_H_POS, SPAN(1, 8) },
	{ "CURSOR1_V_POS", GRAPHIC_GROUP(CURSOR1), W218X_CURSOR1_V_POS, SPAN(5, 30) },
	{ "CURSOR1_XY_OFFSET", GRAPHIC_GROUP(CURSOR1), W218X_CURSOR1_XY_OFFSET, 3 },
	{ "CURSOR2_CNTL", GRAPHIC_GROUP(CURSOR2), W218X_CURSOR2_CNTL, 0 },
	{ "CURSOR2_H_POS", GRAPHIC_GROUP(CURSOR2), W218X_CURSOR2_H_POS, SPAN(9, 16) },
	{ "CURSOR2_V_POS", GRAPHIC_GROUP(CURSOR2), W218X_CURSOR2_V_POS, SPAN(5, 30) },
	{ "CURSOR2_XY_OFFSET", GRAPHIC_GROUP(CURSOR2), W218X_CURSOR2_XY_OFFSET, 3 },
};

static const struct change OVERLAY_BUFFER_WAITING[] = {
	{ "OV1_BUF1_Y_PNTR", OVERLAY_GROUP(PNTR), W218X_OV1_BUF1_Y_PNTR, ATI_LAYER_MEMORY + 0x100 },
	{ "OV1_BUF_SOURCE", OVERLAY_GROUP(SOURCE), W218X_OV1_BUF_SOURCE, W218X_OV1_BUF_SOURCE_HARDWARE_SELECT },
};

static void write_graphic(void) {
	ati_mm_write(W218X_LCD_BACKGROUND_COLOR, 0x3366CC);
	ati_mm_write(W218X_GRAPHIC_BUF1_OFFSET, ATI_SRAM_BASE + 0x1000);
	ati_mm_write(W218X_GRAPHIC_H_DISP, SPAN(0, GRAPHIC_WIDTH));
	ati_mm_update(W218X_GRAPHIC_CNTL, W218X_GRAPHIC_CNTL_LINE_WORDS,
		GRAPHIC_LINE_WORDS << W218X_GRAPHIC_CNTL_LINE_WORDS_SHIFT);
}

static void write_overlay(void) {
	struct ati_overlay overlay = ati_overlay_get_default();
	overlay.format = W218X_OV1_VIDEO_CNTL_FORMAT_YUV422;
	overlay.line_words = OVERLAY_LINE_WORDS;
	overlay.control = OVERLAY_CONTROL;
	overlay.scale_control = SCALE_CONTROL;
	overlay.pixel_step = 3000;
	overlay.line_step = 3000;
	overlay.blend = W218X_OV1_BLEND_CNTL_BLEND_EN;
	ati_overlay_write(&overlay);
	ati_mm_write(W218X_OV1_BUF1_Y_PNTR, ATI_LAYER_MEMORY + 0x400);
}

static void write_graphic_buffer(void) {
	write_graphic();
	ati_mm_write(W218X_GRAPHIC_BUF_SELECT, 1);
}

static void write_overlay_buffer(void) {
	write_overlay();
	ati_mm_write(W218X_OV1_BUF_SELECT, 1);
}

static void write_cursors(void) {
	write_graphic();
	for (uint32_t i = 0; i < CURSORS; i++) {
		uint32_t registers = i * (W218X_CURSOR2_CNTL - W218X_CURSOR1_CNTL);
		uint32_t xy_registers = i * (W218X_CURSOR2_XY_OFFSET - W218X_CURSOR1_XY_OFFSET);
		ati_mm_write(registers + W218X_CURSOR1_OFFSET, ATI_LAYER_MEMORY + i * 0x100);
		ati_mm_write(registers + W218X_CURSOR1_H_POS, SPAN(i * CURSOR_PIXELS, (i + 1) * CURSOR_PIXELS));
		ati_mm_write(registers + W218X_CURSOR1_V_POS, SPAN(4, 30));
		ati_mm_write(registers + W218X_CURSOR1_COLOR0, 0x1357FB);
		ati_mm_write(registers + W218X_CURSOR1_COLOR1, 0xE68A05);
		ati_mm_write(xy_registers + W218X_CURSOR1_XY_OFFSET, 0);
		ati_mm_write(registers + W218X_CURSOR1_CNTL, W218X_CURSOR1_CNTL_ENABLE);
	}
}

static void disable_cursors(void) {
	ati_mm_write(W218X_CURSOR1_CNTL, 0);
	ati_mm_write(W218X_CURSOR2_CNTL, 0);
}

/* Zero points make every corrected channel 0. */
static void write_black_gamma(void) {
	for (uint32_t channel = 0; channel < GAMMA_CHANNELS; channel++) {
		ati_mm_write(channel * GAMMA_REGISTERS + W218X_GAMMA_VALUE1, 0);
		ati_mm_write(channel * GAMMA_REGISTERS + W218X_GAMMA_VALUE2, 0);
	}
}

/* The frame before the changes takes the request, so the groups of it hold their registers and the others do not. */
static bool show_changes(
	const struct lcd_controller *lcd,
	const struct layer *layer,
	const struct change *change,
	uint32_t held_groups,
	struct picture *picture
) {
	bool is_sent = ati_panel_enter_stream(lcd, ati_get_noise_pixel);
	write_black_gamma();
	layer->write();
	ati_stream_enable_display();
	ati_mm_write(layer->request_register, W218X_GRAPHIC_DB_BUF_CNTL_EN_DB_BUF | held_groups);
	ati_stream_request_frame();
	if (change != NULL)
		ati_mm_write(change->offset, change->value);
	ati_stream_request_frame();
	ati_stream_send_frame();
	test_watchdog_reset();
	return is_sent && lcd->set_window(0, ATI_LAYER_READ_PIXELS - 1, LINE, LINE) &&
		lcd->read_pixels(picture->pixels, ATI_LAYER_READ_PIXELS);
}

static bool is_equal(const struct picture *first, const struct picture *second) {
	return memcmp(first, second, sizeof(*first)) == 0;
}

static void test_layer(const struct lcd_controller *lcd, const char *category, const struct layer *layer) {
	test_category(category);
	struct picture before;
	struct picture picture;
	char name[64];
	if (!test_check("the reference picture is read", show_changes(lcd, layer, NULL, layer->all_groups, &before)))
		return;
	for (uint32_t i = 0; i < layer->waiting_count; i++) {
		const struct change *change = &layer->waiting[i];
		bool is_read = show_changes(lcd, layer, change, change->group, &picture);
		snprintf(name, sizeof(name), "%s waits with its group", change->name);
		test_check(name, is_read && is_equal(&before, &picture));

		is_read = show_changes(lcd, layer, change, layer->all_groups & ~change->group, &picture);
		snprintf(name, sizeof(name), "%s applies with the other groups held", change->name);
		test_check(name, is_read && !is_equal(&before, &picture));
	}

	for (uint32_t i = 0; i < layer->immediate_count; i++) {
		bool is_read = show_changes(lcd, layer, &layer->immediate[i], layer->all_groups, &picture);
		snprintf(name, sizeof(name), "%s has no group", layer->immediate[i].name);
		test_check(name, is_read && !is_equal(&before, &picture));
	}
}

int main(void) {
	test_start("ATI W218x display register latches");
	const struct lcd_controller *lcd = ati_panel_open();
	if (lcd == NULL)
		return test_finish();
	ati_layer_write_noise();
	static const struct layer GRAPHIC = {
		.write = write_graphic,
		.request_register = W218X_GRAPHIC_DB_BUF_CNTL,
		.all_groups = W218X_GRAPHIC_DB_BUF_CNTL_DB_BUF_CNTL,
		.waiting = GRAPHIC_WAITING,
		.waiting_count = ARRAY_SIZE(GRAPHIC_WAITING),
		.immediate = GRAPHIC_IMMEDIATE,
		.immediate_count = ARRAY_SIZE(GRAPHIC_IMMEDIATE),
	};
	static const struct layer OVERLAY = {
		.write = write_overlay,
		.request_register = W218X_OV1_DB_BUF_CNTL,
		.all_groups = W218X_OV1_DB_BUF_CNTL_DB_BUF_CNTL,
		.waiting = OVERLAY_WAITING,
		.waiting_count = ARRAY_SIZE(OVERLAY_WAITING),
		.immediate = OVERLAY_IMMEDIATE,
		.immediate_count = ARRAY_SIZE(OVERLAY_IMMEDIATE),
	};
	static const struct layer GRAPHIC_BUFFER = {
		.write = write_graphic_buffer,
		.request_register = W218X_GRAPHIC_DB_BUF_CNTL,
		.all_groups = W218X_GRAPHIC_DB_BUF_CNTL_DB_BUF_CNTL,
		.waiting = GRAPHIC_BUFFER_WAITING,
		.waiting_count = ARRAY_SIZE(GRAPHIC_BUFFER_WAITING),
	};
	static const struct layer OVERLAY_BUFFER = {
		.write = write_overlay_buffer,
		.request_register = W218X_OV1_DB_BUF_CNTL,
		.all_groups = W218X_OV1_DB_BUF_CNTL_DB_BUF_CNTL,
		.waiting = OVERLAY_BUFFER_WAITING,
		.waiting_count = ARRAY_SIZE(OVERLAY_BUFFER_WAITING),
	};
	static const struct layer CURSORS_1_AND_2 = {
		.write = write_cursors,
		.request_register = W218X_GRAPHIC_DB_BUF_CNTL,
		.all_groups = W218X_GRAPHIC_DB_BUF_CNTL_DB_BUF_CNTL,
		.waiting = CURSOR_WAITING,
		.waiting_count = ARRAY_SIZE(CURSOR_WAITING),
	};
	test_layer(lcd, "Graphics", &GRAPHIC);
	test_layer(lcd, "Graphics from buffer 1", &GRAPHIC_BUFFER);
	test_layer(lcd, "Cursors", &CURSORS_1_AND_2);
	disable_cursors();
	test_layer(lcd, "Overlay 1", &OVERLAY);
	test_layer(lcd, "Overlay 1 from buffer 1", &OVERLAY_BUFFER);
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
