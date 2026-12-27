#include <pmb887x.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "ati/image-path/image-path.h"
#include "ati/layers/layers.h"
#include "test.h"

#define BUFFER_BYTES 0x1000U
/* The images go to a memory of their own: only the buffer number of the channel reaches the overlay. */
#define IMAGE_OUTPUT (ATI_SRAM_BASE + 0x18000U)
#define SOFTWARE_SELECT 2U
#define CHANNEL_0 W218X_OV1_BUF_SOURCE_SOURCE_VIP
#define CHANNEL_1 W218X_OV1_BUF_SOURCE_SOURCE_VP_WR
#define IMAGES_MAX 2U

struct picture {
	const char *name;
	uint32_t source;
	bool is_path_reset;
	uint32_t filled[IMAGES_MAX];
	uint32_t count;
	uint32_t expected;
};

static const uint8_t *memory;

static struct lcd_color get_buffer_color(const void *context, uint32_t x, uint32_t y) {
	const uint32_t *buffer = context;
	uint32_t pitch = ati_overlay_get_default().pitch;
	return ati_pixel_decode(W218X_OV1_VIDEO_CNTL_FORMAT_RGB565, &memory[*buffer * BUFFER_BYTES + y * pitch], x);
}

static void check_picture(const struct lcd_controller *lcd, const struct picture *picture) {
	static const struct ati_panel_span SPAN = { .y = 3, .count = ATI_LAYER_READ_PIXELS };
	bool is_done = ati_panel_enter_stream(lcd, ati_get_noise_pixel);
	struct ati_overlay overlay = ati_overlay_get_default();
	ati_overlay_write(&overlay);
	ati_mm_write(W218X_OV1_BUF1_Y_PNTR, ATI_LAYER_MEMORY + BUFFER_BYTES);
	ati_mm_write(W218X_OV1_BUF2_Y_PNTR, ATI_LAYER_MEMORY + 2 * BUFFER_BYTES);
	ati_mm_write(W218X_OV1_BUF_SELECT, SOFTWARE_SELECT);
	ati_mm_write(W218X_OV1_BUF_SOURCE, W218X_OV1_BUF_SOURCE_HARDWARE_SELECT | picture->source);
	if (picture->is_path_reset)
		ati_image_path_reset();
	for (uint32_t i = 0; i < picture->count; i++)
		is_done &= ati_image_finish_buffer(picture->filled[i], IMAGE_OUTPUT);
	ati_panel_show();
	uint32_t mismatches = ati_panel_count_mismatches(lcd, &SPAN, 1, get_buffer_color, &picture->expected);
	test_check(picture->name, is_done && mismatches == 0);
}

int main(void) {
	test_start("ATI W218x overlay buffer selection by RTDMA");
	const struct lcd_controller *lcd = ati_panel_open();
	if (lcd == NULL)
		return test_finish();
	memory = ati_layer_write_noise();

	test_category("The buffer filled last");
	static const struct picture SELECTIONS[] = {
		{ "RTDMA channel 1 fills buffer 0", CHANNEL_1, true, { 0 }, 1, 0 },
		{ "buffer 1", CHANNEL_1, true, { 1 }, 1, 1 },
		{ "buffer 2", CHANNEL_1, true, { 2 }, 1, 2 },
		{ "buffer 3 shows as buffer 0", CHANNEL_1, true, { 3 }, 1, 0 },
		{ "buffer 2 after buffer 1", CHANNEL_1, true, { 1, 2 }, 2, 2 },
		{ "buffer 1 after buffer 2", CHANNEL_1, true, { 2, 1 }, 2, 1 },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(SELECTIONS); i++)
		check_picture(lcd, &SELECTIONS[i]);

	test_category("A new number counts only with another parity of the image count");
	static const struct picture CHANGES[] = {
		{ "one image selects buffer 1", CHANNEL_1, true, { 1 }, 1, 1 },
		{ "channel 0 without images selects buffer 0", CHANNEL_0, false, { 0 }, 0, 0 },
		{ "back at channel 1 buffer 1 shows again", CHANNEL_1, false, { 0 }, 0, 1 },
		{ "a reset channel selects buffer 0", CHANNEL_1, true, { 0 }, 0, 0 },
		{ "two images select buffer 1", CHANNEL_1, true, { 2, 1 }, 2, 1 },
		{ "channel 0 without images keeps buffer 1", CHANNEL_0, false, { 0 }, 0, 1 },
		{ "an image of channel 1 does not count for channel 0", CHANNEL_0, false, { 2 }, 1, 1 },
		{ "a reset channel keeps buffer 1", CHANNEL_0, true, { 0 }, 0, 1 },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(CHANGES); i++)
		check_picture(lcd, &CHANGES[i]);
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
