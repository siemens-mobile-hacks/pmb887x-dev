#include <pmb887x.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "ati/layers/layers.h"
#include "test.h"

#define KEY(mask, value) (((mask) << W218X_OV1_GRAPHIC_KEY_MASK_SHIFT) | (value))
#define SPAN_LINE 12U
#define SPAN_PIXELS 48U
#define PANEL_CHANNEL_MAX 0x3FU

static const uint8_t *memory;

static uint8_t blend_channel(uint32_t blend, uint8_t graphic, uint8_t overlay) {
	uint32_t below = graphic >> 2;
	uint32_t above = overlay >> 2;
	switch (blend & W218X_OV1_BLEND_CNTL_MODE) {
		case W218X_OV1_BLEND_CNTL_MODE_AND:
			return (uint8_t) ((below & above) << 2);
		case W218X_OV1_BLEND_CNTL_MODE_OR:
			return (uint8_t) ((below | above) << 2);
		case W218X_OV1_BLEND_CNTL_MODE_INVERT:
			return (uint8_t) ((above ^ PANEL_CHANNEL_MAX) << 2);
	}
	if (blend & W218X_OV1_BLEND_CNTL_OPAQUE)
		return overlay;
	uint32_t graphic_quarters = (blend & W218X_OV1_BLEND_CNTL_GRAPHIC_QUARTER) ? 1 : 2;
	uint32_t overlay_quarters = (blend & W218X_OV1_BLEND_CNTL_OV1_QUARTER) ? 1 : 2;
	uint32_t rounding = graphic_quarters + overlay_quarters > 2 ? 2 : 1;
	return (uint8_t) (((below * graphic_quarters + above * overlay_quarters + rounding) / 4) << 2);
}

static bool is_key_matched(uint32_t key, uint16_t pixel) {
	return !((pixel ^ key) & (key >> W218X_OV1_GRAPHIC_KEY_MASK_SHIFT));
}

/* Both keys compare the graphics. The graphic key chooses the overlay, the video key chooses where it blends. */
static struct lcd_color get_keyed_color(const void *context, uint32_t x, uint32_t y) {
	const struct ati_overlay *overlay = context;
	uint32_t index = y * ATI_BOARD_PANEL_WIDTH + x;
	uint16_t graphic_pixel = ati_get_noise_pixel(index);
	struct lcd_color graphic = ati_get_noise_color(index);
	struct lcd_color video = ati_pixel_decode(overlay->format, &memory[y * overlay->pitch], x);
	bool has_graphic_key = (overlay->control & W218X_OV1_VIDEO_CNTL_GRAPHIC_KEY_EN) != 0;
	bool has_video_key = (overlay->control & W218X_OV1_VIDEO_CNTL_VIDEO_KEY_EN) != 0;
	if (has_graphic_key && !is_key_matched(overlay->graphic_key, graphic_pixel))
		return graphic;
	if (has_video_key && !is_key_matched(overlay->video_key, graphic_pixel))
		return video;
	if (!(overlay->blend & W218X_OV1_BLEND_CNTL_BLEND_EN))
		return video;
	return (struct lcd_color) {
		.red = blend_channel(overlay->blend, graphic.red, video.red),
		.green = blend_channel(overlay->blend, graphic.green, video.green),
		.blue = blend_channel(overlay->blend, graphic.blue, video.blue),
	};
}

static void check_overlay(const struct lcd_controller *lcd, const char *name, const struct ati_overlay *overlay) {
	static const struct ati_panel_span SPAN = { .y = SPAN_LINE, .count = SPAN_PIXELS };
	bool is_sent = ati_panel_enter_stream(lcd, ati_get_noise_pixel);
	ati_overlay_write(overlay);
	ati_panel_show();
	test_check(name, is_sent && ati_panel_count_mismatches(lcd, &SPAN, 1, get_keyed_color, overlay) == 0);
}

static void test_blending(const struct lcd_controller *lcd) {
	test_category("Blending");
	static const struct {
		const char *name;
		uint32_t blend;
	} CASES[] = {
		{ "half and half", W218X_OV1_BLEND_CNTL_BLEND_EN },
		{ "a quarter of the graphics", W218X_OV1_BLEND_CNTL_BLEND_EN | W218X_OV1_BLEND_CNTL_GRAPHIC_QUARTER },
		{ "a quarter of the overlay", W218X_OV1_BLEND_CNTL_BLEND_EN | W218X_OV1_BLEND_CNTL_OV1_QUARTER },
		{ "a quarter of both", W218X_OV1_BLEND_CNTL_BLEND_EN | W218X_OV1_BLEND_CNTL_GRAPHIC_QUARTER |
			W218X_OV1_BLEND_CNTL_OV1_QUARTER },
		{ "opaque", W218X_OV1_BLEND_CNTL_BLEND_EN | W218X_OV1_BLEND_CNTL_OPAQUE },
		{ "AND", W218X_OV1_BLEND_CNTL_BLEND_EN | W218X_OV1_BLEND_CNTL_MODE_AND },
		{ "OR", W218X_OV1_BLEND_CNTL_BLEND_EN | W218X_OV1_BLEND_CNTL_MODE_OR },
		{ "inverted overlay", W218X_OV1_BLEND_CNTL_BLEND_EN | W218X_OV1_BLEND_CNTL_MODE_INVERT },
		{ "a mode without BLEND_EN changes nothing", W218X_OV1_BLEND_CNTL_MODE_INVERT },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		struct ati_overlay overlay = ati_overlay_get_default();
		overlay.blend = CASES[i].blend;
		check_overlay(lcd, CASES[i].name, &overlay);
	}
}

static void test_keys(const struct lcd_controller *lcd) {
	test_category("Keys");
	static const struct {
		const char *name;
		uint32_t control;
		uint32_t graphic_key;
		uint32_t video_key;
		uint32_t blend;
	} CASES[] = {
		{ "graphic key", W218X_OV1_VIDEO_CNTL_GRAPHIC_KEY_EN, KEY(3U, 1U), 0, 0 },
		{ "graphic key of the high bits", W218X_OV1_VIDEO_CNTL_GRAPHIC_KEY_EN, KEY(0xC000U, 0x4000U), 0, 0 },
		{ "graphic key with an empty mask", W218X_OV1_VIDEO_CNTL_GRAPHIC_KEY_EN, KEY(0U, 1U), 0, 0 },
		{ "graphic key and blending", W218X_OV1_VIDEO_CNTL_GRAPHIC_KEY_EN, KEY(3U, 1U), 0,
			W218X_OV1_BLEND_CNTL_BLEND_EN },
		{ "video key alone", W218X_OV1_VIDEO_CNTL_VIDEO_KEY_EN, 0, KEY(3U, 1U), 0 },
		{ "video key and blending", W218X_OV1_VIDEO_CNTL_VIDEO_KEY_EN, 0, KEY(3U, 1U),
			W218X_OV1_BLEND_CNTL_BLEND_EN },
		{ "video key of the high bits and blending", W218X_OV1_VIDEO_CNTL_VIDEO_KEY_EN, 0, KEY(0xC000U, 0x4000U),
			W218X_OV1_BLEND_CNTL_BLEND_EN },
		{ "both keys and blending", W218X_OV1_VIDEO_CNTL_GRAPHIC_KEY_EN | W218X_OV1_VIDEO_CNTL_VIDEO_KEY_EN,
			KEY(1U, 1U), KEY(3U, 1U), W218X_OV1_BLEND_CNTL_BLEND_EN },
		{ "both keys match different pixels", W218X_OV1_VIDEO_CNTL_GRAPHIC_KEY_EN | W218X_OV1_VIDEO_CNTL_VIDEO_KEY_EN,
			KEY(3U, 1U), KEY(3U, 2U), W218X_OV1_BLEND_CNTL_BLEND_EN },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		struct ati_overlay overlay = ati_overlay_get_default();
		overlay.control = CASES[i].control;
		overlay.graphic_key = CASES[i].graphic_key;
		overlay.video_key = CASES[i].video_key;
		overlay.blend = CASES[i].blend;
		check_overlay(lcd, CASES[i].name, &overlay);
	}
}

int main(void) {
	test_start("ATI W218x overlay keys and blending");
	const struct lcd_controller *lcd = ati_panel_open();
	if (lcd == NULL)
		return test_finish();
	memory = ati_layer_write_noise();
	test_blending(lcd);
	test_keys(lcd);
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
