#include <pmb887x.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "ati/layers/layers.h"
#include "test.h"

#define OVERLAY_HEIGHT 17U
#define PACKED_QUEUE_BYTES 256U
#define LUMA_QUEUE_BYTES 128U
#define CHROMA_QUEUE_BYTES 64U
#define UNUSED_CODES_MAX 5U

struct queue_case {
	const char *name;
	uint32_t filling_format;
	uint32_t pixel_bits;
	struct lcd_color (*get_color)(uint32_t x, uint32_t y);
	uint32_t codes[UNUSED_CODES_MAX];
	uint32_t code_count;
};

static const uint8_t *memory;

/* The queue is a ring that starts from its first byte in every frame and keeps the last bytes of the layer. */
static const uint8_t *get_queued_bytes(
	uint32_t plane_address,
	uint32_t line_bytes,
	uint32_t queue_bytes,
	uint32_t x,
	uint32_t y
) {
	uint32_t slot = (y * line_bytes + x) % queue_bytes;
	uint32_t last = line_bytes * OVERLAY_HEIGHT - 1;
	uint32_t index = last - (last - slot) % queue_bytes;
	uint32_t pitch = ati_overlay_get_default().pitch;
	return &memory[plane_address - ATI_LAYER_MEMORY + index / line_bytes * pitch + index % line_bytes];
}

static struct lcd_color get_packed_color(uint32_t x, uint32_t y, uint32_t luma, uint32_t u, uint32_t v) {
	const struct ati_overlay overlay = ati_overlay_get_default();
	const uint8_t *pair = get_queued_bytes(overlay.address, overlay.width * 2, PACKED_QUEUE_BYTES, x / 2 * 4, y);
	return (struct lcd_color) { .red = pair[luma + x % 2 * 2], .green = pair[u], .blue = pair[v] };
}

static struct lcd_color get_vyuy_color(uint32_t x, uint32_t y) {
	return get_packed_color(x, y, 1, 2, 0);
}

static struct lcd_color get_uyvy_color(uint32_t x, uint32_t y) {
	return get_packed_color(x, y, 1, 0, 2);
}

static struct lcd_color get_yvyu_color(uint32_t x, uint32_t y) {
	return get_packed_color(x, y, 0, 3, 1);
}

static struct lcd_color get_yuyv_color(uint32_t x, uint32_t y) {
	return get_packed_color(x, y, 0, 1, 3);
}

static struct lcd_color get_planar_color(uint32_t x, uint32_t y) {
	const struct ati_overlay overlay = ati_overlay_get_default();
	return (struct lcd_color) {
		.red = *get_queued_bytes(overlay.address, overlay.width, LUMA_QUEUE_BYTES, x, y),
		.green = *get_queued_bytes(overlay.u_address, overlay.width / 2, CHROMA_QUEUE_BYTES, x / 2, y),
		.blue = *get_queued_bytes(overlay.v_address, overlay.width / 2, CHROMA_QUEUE_BYTES, x / 2, y),
	};
}

static struct lcd_color get_nv61_color(uint32_t x, uint32_t y) {
	const struct ati_overlay overlay = ati_overlay_get_default();
	const uint8_t *chroma = get_queued_bytes(overlay.u_address, overlay.width, CHROMA_QUEUE_BYTES * 2, x / 2 * 2, y);
	return (struct lcd_color) {
		.red = *get_queued_bytes(overlay.address, overlay.width, LUMA_QUEUE_BYTES, x, y),
		.green = chroma[1],
		.blue = chroma[0],
	};
}

static struct lcd_color get_expected_color(const void *context, uint32_t x, uint32_t y) {
	const struct queue_case *expected = context;
	return expected->get_color(x, y);
}

static bool show_format(const struct lcd_controller *lcd, uint32_t format, uint32_t pixel_bits) {
	struct ati_overlay overlay = ati_overlay_get_default();
	overlay.height = OVERLAY_HEIGHT;
	overlay.format = format;
	overlay.line_words = overlay.width * pixel_bits / 32;
	bool is_sent = ati_panel_enter_stream(lcd, ati_get_noise_pixel);
	ati_overlay_write(&overlay);
	ati_panel_show();
	return is_sent;
}

static uint32_t count_wrong_codes(const struct lcd_controller *lcd, const struct queue_case *expected) {
	static const struct ati_panel_span SPANS[] = {
		{ .y = 0, .count = 48 }, { .y = 2, .count = 48 }, { .y = OVERLAY_HEIGHT - 1, .count = 48 },
	};
	if (!show_format(lcd, expected->filling_format, expected->pixel_bits))
		return UINT32_MAX;
	uint32_t wrong = 0;
	for (uint32_t i = 0; i < expected->code_count; i++) {
		uint32_t code = expected->codes[i];
		bool is_sent = show_format(lcd, code << W218X_OV1_VIDEO_CNTL_FORMAT_SHIFT, expected->pixel_bits);
		if (is_sent && ati_panel_count_mismatches(lcd, SPANS, ARRAY_SIZE(SPANS), get_expected_color, expected) == 0)
			continue;
		printf("# FORMAT %lu shows other bytes\n", code);
		wrong++;
	}
	return wrong;
}

int main(void) {
	test_start("ATI W218x overlay queue");
	const struct lcd_controller *lcd = ati_panel_open();
	if (lcd == NULL)
		return test_finish();
	memory = ati_layer_write_noise();
	static const struct queue_case CASES[] = {
		{ "FORMAT 0, 7 to 31 and 34 to 39 show queued planar YUV", W218X_OV1_VIDEO_CNTL_FORMAT_YUV422, 8,
			get_planar_color, { 0, 7, 31, 34, 39 }, 5 },
		{ "FORMAT 41 shows queued VYUY", W218X_OV1_VIDEO_CNTL_FORMAT_VYUY, 16, get_vyuy_color, { 41 }, 1 },
		{ "FORMAT 43 shows queued UYVY", W218X_OV1_VIDEO_CNTL_FORMAT_UYVY, 16, get_uyvy_color, { 43 }, 1 },
		{ "FORMAT 45 shows queued YVYU", W218X_OV1_VIDEO_CNTL_FORMAT_YVYU, 16, get_yvyu_color, { 45 }, 1 },
		{ "FORMAT 47 shows queued YUYV", W218X_OV1_VIDEO_CNTL_FORMAT_YUYV, 16, get_yuyv_color, { 47 }, 1 },
		{ "FORMAT 52 to 63 show queued NV61", W218X_OV1_VIDEO_CNTL_FORMAT_NV61, 8, get_nv61_color, { 52, 63 }, 2 },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++)
		test_eq_u32(CASES[i].name, 0, count_wrong_codes(lcd, &CASES[i]));
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
