#pragma once

#include <stdint.h>

#define FONT_FIRST_CHAR	0x20
#define FONT_LAST_CHAR	0x7E

typedef struct font_glyph_t font_glyph_t;
typedef struct font_t font_t;

struct font_glyph_t {
	uint16_t bitmap;
	uint8_t width;
	uint8_t height;
	int8_t x_offset;
	int8_t y_offset;
	uint8_t advance;
};

struct font_t {
	uint8_t ascent;
	uint8_t descent;
	const font_glyph_t *glyphs;
	const uint16_t *bitmap;
};

extern const font_t FONT_REGULAR_LARGE;
extern const font_t FONT_BOLD_LARGE;
extern const font_t FONT_REGULAR_SMALL;
extern const font_t FONT_BOLD_SMALL;
