#pragma once

#include <pmb887x.h>

#include "ati/common/ati.h"
#include "lcd/lcd-controller.h"

#define ATI_LAYER_MEMORY (ATI_SRAM_BASE + 0x10000U)
#define ATI_LAYER_MEMORY_BYTES 0x4000U
#define ATI_LAYER_READ_PIXELS 16U

struct ati_panel_span {
	uint32_t x;
	uint32_t y;
	uint32_t count;
	bool is_column;
};

struct ati_overlay {
	uint32_t format;
	uint32_t control;
	uint32_t line_words;
	uint32_t pitch;
	uint32_t address;
	uint32_t u_address;
	uint32_t v_address;
	uint32_t rotate;
	uint32_t scale_control;
	uint32_t pixel_step;
	uint32_t line_step;
	uint32_t source_size;
	uint32_t left;
	uint32_t top;
	uint32_t width;
	uint32_t height;
	uint32_t blend;
	uint32_t yuv_control;
	uint32_t graphic_key;
	uint32_t video_key;
};

/* A place relative to the address of a rotated layer. */
struct ati_rotated {
	int line;
	int column;
	bool is_leftward;
};

typedef struct lcd_color (*ati_panel_get_color_t)(const void *context, uint32_t x, uint32_t y);

const struct lcd_controller *ati_panel_open(void);
bool ati_panel_enter_stream(const struct lcd_controller *lcd, uint16_t (*get_pixel)(uint32_t index));
void ati_panel_set_background(struct lcd_color color);
void ati_panel_show(void);
struct lcd_color ati_color_to_panel(struct lcd_color color);
uint32_t ati_panel_count_mismatches(
	const struct lcd_controller *lcd,
	const struct ati_panel_span *spans,
	uint32_t count,
	ati_panel_get_color_t get_color,
	const void *context
);
uint16_t ati_get_noise_pixel(uint32_t index);
struct lcd_color ati_get_noise_color(uint32_t index);
const uint8_t *ati_layer_write_noise(void);
struct lcd_color ati_pixel_decode(uint32_t format, const uint8_t *line, uint32_t index);
struct ati_rotated ati_rotate(uint32_t rotate, uint32_t x, uint32_t y);
int ati_rotate_get_offset(uint32_t rotate, uint32_t x, uint32_t y, uint32_t pitch_pixels);
struct lcd_color ati_yuv_read(const uint8_t *memory, const struct ati_overlay *overlay, uint32_t x, uint32_t y);
struct lcd_color ati_yuv_convert(struct lcd_color yuv, uint32_t control);
struct ati_overlay ati_overlay_get_default(void);
void ati_overlay_write(const struct ati_overlay *overlay);
