#include <pmb887x.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "ati/layers/layers.h"
#include "test.h"

#define SPAN_LINE 3U
#define CHROMA_FILTER_PIXELS 8U
#define BUFFERS 3U
#define BUFFER_STEP 0x100U
#define ROTATED_SIZE 32U
#define ROTATED_ADDRESS (ATI_LAYER_MEMORY + 0x1040U)
#define ROTATE_ADDRESS (ATI_LAYER_MEMORY + ATI_LAYER_MEMORY_BYTES / 2 + 0x40U)

static const uint8_t *memory;

static bool is_format_yuv(uint32_t format) {
	return format >= W218X_OV1_VIDEO_CNTL_FORMAT_YUV422;
}

static uint8_t mix_chroma(uint8_t near, uint8_t far) {
	return (uint8_t) ((near * 3 + far) / 4);
}

/* The filter mixes the chroma of a pixel with the nearest neighbour pair, except the last of every 8 pixels. */
static struct lcd_color read_filtered_yuv(const struct ati_overlay *overlay, uint32_t x, uint32_t y) {
	struct lcd_color pixel = ati_yuv_read(memory, overlay, x, y);
	if (x == 0 || x % CHROMA_FILTER_PIXELS == CHROMA_FILTER_PIXELS - 1)
		return pixel;
	struct lcd_color neighbour = ati_yuv_read(memory, overlay, (x & 1U) ? x + 1 : x - 1, y);
	pixel.green = mix_chroma(pixel.green, neighbour.green);
	pixel.blue = mix_chroma(pixel.blue, neighbour.blue);
	return pixel;
}

static const uint8_t *get_rotated_unit(
	const struct ati_overlay *overlay,
	uint32_t address,
	struct ati_rotated position,
	uint32_t unit_bytes
) {
	int column = position.column * (int) unit_bytes + (position.is_leftward ? 4 - (int) unit_bytes : 0);
	return &memory[(int) (address - ATI_LAYER_MEMORY) + position.line * (int) overlay->pitch + column];
}

/* Two pixels of an overlay line share the chroma of the first one, also when the line runs along a memory column. */
static struct lcd_color get_rotated_color(const struct ati_overlay *overlay, uint32_t x, uint32_t y) {
	struct ati_rotated pixel = ati_rotate(overlay->rotate, x, y);
	struct ati_rotated pair = ati_rotate(overlay->rotate, x / 2 * 2, y);
	if (overlay->format == W218X_OV1_VIDEO_CNTL_FORMAT_UYVY) {
		uint32_t chroma = (get_rotated_unit(overlay, overlay->address, pair, 2) - memory) / 4 * 4;
		uint8_t luma = get_rotated_unit(overlay, overlay->address, pixel, 2)[1];
		return (struct lcd_color) { .red = luma, .green = memory[chroma], .blue = memory[chroma + 2] };
	}

	uint8_t luma = *get_rotated_unit(overlay, overlay->address, pixel, 1);
	if (overlay->format == W218X_OV1_VIDEO_CNTL_FORMAT_8BPP)
		return (struct lcd_color) { .red = luma, .green = luma, .blue = luma };
	pair.column /= 2;
	if (overlay->format != W218X_OV1_VIDEO_CNTL_FORMAT_YUV422)
		pair.line /= 2;
	if (overlay->format == W218X_OV1_VIDEO_CNTL_FORMAT_NV12) {
		const uint8_t *chroma = get_rotated_unit(overlay, overlay->u_address, pair, 2);
		return (struct lcd_color) { .red = luma, .green = chroma[0], .blue = chroma[1] };
	}
	return (struct lcd_color) {
		.red = luma,
		.green = *get_rotated_unit(overlay, overlay->u_address, pair, 1),
		.blue = *get_rotated_unit(overlay, overlay->v_address, pair, 1),
	};
}

static struct lcd_color get_source_color(const struct ati_overlay *overlay, uint32_t x, uint32_t y) {
	if (overlay->rotate && overlay->format != W218X_OV1_VIDEO_CNTL_FORMAT_RGB565)
		return get_rotated_color(overlay, x, y);
	if (is_format_yuv(overlay->format)) {
		bool is_filtered = (overlay->control & W218X_OV1_VIDEO_CNTL_CHROMA_FILTER) != 0;
		struct lcd_color pixel =
			is_filtered ? read_filtered_yuv(overlay, x, y) : ati_yuv_read(memory, overlay, x, y);
		return ati_yuv_convert(pixel, overlay->yuv_control);
	}
	uint32_t address = overlay->address - ATI_LAYER_MEMORY;
	if (overlay->rotate) {
		int offset = ati_rotate_get_offset(overlay->rotate, x, y, overlay->pitch / sizeof(uint16_t));
		return ati_pixel_decode(overlay->format, memory, address / sizeof(uint16_t) + offset);
	}
	const uint8_t *line = &memory[address + y * overlay->pitch];
	if (overlay->control & W218X_OV1_VIDEO_CNTL_SWAP_BYTES) {
		uint8_t pixel[2] = { line[x * 2 + 1], line[x * 2] };
		return ati_pixel_decode(overlay->format, pixel, 0);
	}
	struct lcd_color color = ati_pixel_decode(overlay->format, line, x);
	if (overlay->control & W218X_OV1_VIDEO_CNTL_SWAP_RED_BLUE)
		return (struct lcd_color) { .red = color.blue, .green = color.green, .blue = color.red };
	return color;
}

static struct lcd_color get_overlay_color(const void *context, uint32_t x, uint32_t y) {
	const struct ati_overlay *overlay = context;
	bool is_inside = x >= overlay->left && x < overlay->left + overlay->width && y >= overlay->top &&
		y < overlay->top + overlay->height;
	if (is_inside)
		return get_source_color(overlay, x - overlay->left, y - overlay->top);
	return ati_get_noise_color(y * ATI_BOARD_PANEL_WIDTH + x);
}

static void check_overlay(
	const struct lcd_controller *lcd,
	const char *name,
	const struct ati_overlay *overlay,
	const struct ati_panel_span *spans,
	uint32_t count
) {
	bool is_sent = ati_panel_enter_stream(lcd, ati_get_noise_pixel);
	ati_overlay_write(overlay);
	ati_panel_show();
	test_check(name, is_sent && ati_panel_count_mismatches(lcd, spans, count, get_overlay_color, overlay) == 0);
}

static void test_formats(const struct lcd_controller *lcd) {
	test_category("Pixel formats");
	static const struct {
		const char *name;
		uint32_t format;
		uint32_t pixel_bits;
	} CASES[] = {
		{ "4 bits of grey, low nibble first", W218X_OV1_VIDEO_CNTL_FORMAT_4BPP, 4 },
		{ "8 bits of grey", W218X_OV1_VIDEO_CNTL_FORMAT_8BPP, 8 },
		{ "RGB332", W218X_OV1_VIDEO_CNTL_FORMAT_RGB332, 8 },
		{ "ARGB4444", W218X_OV1_VIDEO_CNTL_FORMAT_ARGB4444, 16 },
		{ "ARGB1555", W218X_OV1_VIDEO_CNTL_FORMAT_ARGB1555, 16 },
		{ "RGB565", W218X_OV1_VIDEO_CNTL_FORMAT_RGB565, 16 },
		{ "planar YUV 4:2:2", W218X_OV1_VIDEO_CNTL_FORMAT_YUV422, 8 },
		{ "planar YUV 4:2:0", W218X_OV1_VIDEO_CNTL_FORMAT_YUV420, 8 },
		{ "VYUY", W218X_OV1_VIDEO_CNTL_FORMAT_VYUY, 16 },
		{ "UYVY", W218X_OV1_VIDEO_CNTL_FORMAT_UYVY, 16 },
		{ "YVYU", W218X_OV1_VIDEO_CNTL_FORMAT_YVYU, 16 },
		{ "YUYV", W218X_OV1_VIDEO_CNTL_FORMAT_YUYV, 16 },
		{ "NV16", W218X_OV1_VIDEO_CNTL_FORMAT_NV16, 8 },
		{ "NV12", W218X_OV1_VIDEO_CNTL_FORMAT_NV12, 8 },
		{ "NV61", W218X_OV1_VIDEO_CNTL_FORMAT_NV61, 8 },
		{ "NV21", W218X_OV1_VIDEO_CNTL_FORMAT_NV21, 8 },
	};
	static const struct ati_panel_span SPAN = { .y = SPAN_LINE, .count = 48 };
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		struct ati_overlay overlay = ati_overlay_get_default();
		overlay.format = CASES[i].format;
		overlay.line_words = overlay.width * CASES[i].pixel_bits / 32;
		check_overlay(lcd, CASES[i].name, &overlay, &SPAN, 1);
	}
}

static void test_chroma_filter(const struct lcd_controller *lcd) {
	test_category("CHROMA_FILTER");
	static const struct {
		const char *name;
		uint32_t format;
		uint32_t pixel_bits;
		uint32_t yuv_control;
	} CASES[] = {
		{ "planar YUV 4:2:0", W218X_OV1_VIDEO_CNTL_FORMAT_YUV420, 8, 0 },
		{ "NV12", W218X_OV1_VIDEO_CNTL_FORMAT_NV12, 8, 0 },
		{ "UYVY", W218X_OV1_VIDEO_CNTL_FORMAT_UYVY, 16, 0 },
		{ "UYVY converted to RGB", W218X_OV1_VIDEO_CNTL_FORMAT_UYVY, 16, W218X_DISP_YUV_CNTL_YUV2RGB_EN },
	};
	static const struct ati_panel_span SPAN = { .y = SPAN_LINE, .count = 48 };
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		struct ati_overlay overlay = ati_overlay_get_default();
		overlay.format = CASES[i].format;
		overlay.control = W218X_OV1_VIDEO_CNTL_CHROMA_FILTER;
		overlay.line_words = overlay.width * CASES[i].pixel_bits / 32;
		overlay.yuv_control = CASES[i].yuv_control;
		check_overlay(lcd, CASES[i].name, &overlay, &SPAN, 1);
	}
}

static void test_swaps(const struct lcd_controller *lcd) {
	test_category("Channel and byte order");
	static const struct ati_panel_span SPAN = { .y = SPAN_LINE, .count = 32 };
	struct ati_overlay overlay = ati_overlay_get_default();
	overlay.control = W218X_OV1_VIDEO_CNTL_SWAP_RED_BLUE;
	check_overlay(lcd, "red and blue exchanged", &overlay, &SPAN, 1);
	overlay.control = W218X_OV1_VIDEO_CNTL_SWAP_BYTES;
	check_overlay(lcd, "bytes exchanged", &overlay, &SPAN, 1);
}

static void test_yuv_conversion(const struct lcd_controller *lcd) {
	test_category("YUV conversion");
	static const struct {
		const char *name;
		uint32_t control;
	} CASES[] = {
		{ "option 0", W218X_DISP_YUV_CNTL_YUV2RGB_EN },
		{ "option 1", W218X_DISP_YUV_CNTL_YUV2RGB_EN | W218X_DISP_YUV_CNTL_YUV2RGB_OPTION },
		{ "option 0 without the upper limits", W218X_DISP_YUV_CNTL_YUV2RGB_EN | W218X_DISP_YUV_CNTL_DIS_LIMIT },
		{ "option 1 without the upper limits", W218X_DISP_YUV_CNTL_YUV2RGB_EN | W218X_DISP_YUV_CNTL_YUV2RGB_OPTION |
			W218X_DISP_YUV_CNTL_DIS_LIMIT },
	};
	static const struct ati_panel_span SPANS[] = {
		{ .y = 0, .count = 48 }, { .y = 1, .count = 48 }, { .y = 2, .count = 48 }, { .y = 3, .count = 48 },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		struct ati_overlay overlay = ati_overlay_get_default();
		overlay.format = W218X_OV1_VIDEO_CNTL_FORMAT_VYUY;
		overlay.yuv_control = CASES[i].control;
		check_overlay(lcd, CASES[i].name, &overlay, SPANS, ARRAY_SIZE(SPANS));
	}
}

static void test_windows(const struct lcd_controller *lcd) {
	test_category("Window");
	struct ati_overlay overlay = ati_overlay_get_default();
	overlay.left = 5;
	overlay.top = 3;
	overlay.width = 38;
	overlay.height = 17;
	overlay.line_words = overlay.width / 2;
	static const struct ati_panel_span SPANS[] = {
		{ .y = 2, .count = 48 }, { .y = 3, .count = 48 }, { .y = 19, .count = 48 }, { .y = 20, .count = 48 },
	};
	check_overlay(lcd, "a window inside the graphics", &overlay, SPANS, ARRAY_SIZE(SPANS));
}

static void test_rotation(const struct lcd_controller *lcd) {
	test_category("Rotation and mirroring");
	static const struct ati_panel_span SPAN = { .y = SPAN_LINE, .count = 48 };
	for (uint32_t rotate = 1; rotate < 16; rotate++) {
		struct ati_overlay overlay = ati_overlay_get_default();
		overlay.address = ROTATE_ADDRESS;
		overlay.rotate = rotate;
		char name[64];
		snprintf(name, sizeof(name), "rotation %lu, flip %lu", rotate & W218X_OV1_ROTATE_ROTATION,
			(rotate & W218X_OV1_ROTATE_FLIP) >> W218X_OV1_ROTATE_FLIP_SHIFT);
		check_overlay(lcd, name, &overlay, &SPAN, 1);
	}
}

static void test_rotated_formats(const struct lcd_controller *lcd) {
	test_category("Rotation of the other formats");
	static const struct {
		const char *name;
		uint32_t format;
		uint32_t rotate;
	} CASES[] = {
		{ "8 bits of grey, rotation 1", W218X_OV1_VIDEO_CNTL_FORMAT_8BPP, 1 },
		{ "8 bits of grey, rotation 2", W218X_OV1_VIDEO_CNTL_FORMAT_8BPP, 2 },
		{ "planar YUV 4:2:2, rotation 1", W218X_OV1_VIDEO_CNTL_FORMAT_YUV422, 1 },
		{ "planar YUV 4:2:2, flip 1", W218X_OV1_VIDEO_CNTL_FORMAT_YUV422, 4 },
		{ "planar YUV 4:2:0, rotation 1", W218X_OV1_VIDEO_CNTL_FORMAT_YUV420, 1 },
		{ "planar YUV 4:2:0, rotation 2", W218X_OV1_VIDEO_CNTL_FORMAT_YUV420, 2 },
		{ "planar YUV 4:2:0, rotation 3", W218X_OV1_VIDEO_CNTL_FORMAT_YUV420, 3 },
		{ "NV12, rotation 1", W218X_OV1_VIDEO_CNTL_FORMAT_NV12, 1 },
		{ "NV12, rotation 3", W218X_OV1_VIDEO_CNTL_FORMAT_NV12, 3 },
		{ "UYVY, rotation 1", W218X_OV1_VIDEO_CNTL_FORMAT_UYVY, 1 },
		{ "UYVY, rotation 3", W218X_OV1_VIDEO_CNTL_FORMAT_UYVY, 3 },
	};
	static const struct ati_panel_span SPANS[] = {
		{ .y = 4, .count = ROTATED_SIZE }, { .y = 5, .count = ROTATED_SIZE },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		struct ati_overlay overlay = ati_overlay_get_default();
		overlay.address = ROTATED_ADDRESS;
		overlay.u_address = ROTATED_ADDRESS + 0x1800;
		overlay.v_address = ROTATED_ADDRESS + 0x2800;
		overlay.format = CASES[i].format;
		overlay.rotate = CASES[i].rotate;
		overlay.width = ROTATED_SIZE;
		overlay.height = ROTATED_SIZE;
		overlay.line_words = ROTATED_SIZE / (CASES[i].format == W218X_OV1_VIDEO_CNTL_FORMAT_UYVY ? 2 : 4);
		check_overlay(lcd, CASES[i].name, &overlay, SPANS, ARRAY_SIZE(SPANS));
	}
}

static void test_buffers(const struct lcd_controller *lcd) {
	test_category("Buffers");
	static const char *const NAMES[] = { "buffer 1", "buffer 2", "selection 3 shows buffer 0" };
	static const struct ati_panel_span SPAN = { .y = SPAN_LINE, .count = 32 };
	for (uint32_t selection = 1; selection <= ARRAY_SIZE(NAMES); selection++) {
		struct ati_overlay overlay = ati_overlay_get_default();
		overlay.format = W218X_OV1_VIDEO_CNTL_FORMAT_YUV420;
		overlay.line_words = overlay.width / 4;
		bool is_sent = ati_panel_enter_stream(lcd, ati_get_noise_pixel);
		ati_overlay_write(&overlay);
		for (uint32_t buffer = 1; buffer < BUFFERS; buffer++) {
			uint32_t registers = buffer * (W218X_OV1_BUF1_Y_PNTR - W218X_OV1_BUF0_Y_PNTR);
			ati_mm_write(W218X_OV1_BUF0_Y_PNTR + registers, overlay.address + buffer * BUFFER_STEP);
			ati_mm_write(W218X_OV1_BUF0_U_PNTR + registers, overlay.u_address + buffer * BUFFER_STEP * 2);
			ati_mm_write(W218X_OV1_BUF0_V_PNTR + registers, overlay.v_address + buffer * BUFFER_STEP * 3);
		}
		ati_mm_write(W218X_OV1_BUF_SELECT, selection);
		ati_panel_show();
		uint32_t shown = selection % BUFFERS;
		overlay.address += shown * BUFFER_STEP;
		overlay.u_address += shown * BUFFER_STEP * 2;
		overlay.v_address += shown * BUFFER_STEP * 3;
		test_check(NAMES[selection - 1], is_sent &&
			ati_panel_count_mismatches(lcd, &SPAN, 1, get_overlay_color, &overlay) == 0);
	}
}

int main(void) {
	test_start("ATI W218x overlay");
	const struct lcd_controller *lcd = ati_panel_open();
	if (lcd == NULL)
		return test_finish();
	memory = ati_layer_write_noise();
	test_formats(lcd);
	test_chroma_filter(lcd);
	test_swaps(lcd);
	test_yuv_conversion(lcd);
	test_windows(lcd);
	test_rotation(lcd);
	test_rotated_formats(lcd);
	test_buffers(lcd);
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
