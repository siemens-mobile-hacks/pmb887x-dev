#include <pmb887x.h>

#include "ati/common/2d-engine.h"
#include "ati/common/ati.h"
#include "test.h"

#define SURFACE 0x110000U
#define PATTERN 0x112000U
#define PATTERN_WORDS 2048U
#define PATTERN_MULTIPLIER 0x9E3779B1U
#define PITCH 80U
#define ROWS 12U
#define FOREGROUND 0xF00FU
#define BACKGROUND 0x0AA0U
#define MONO_ROW_WORD_PIXELS 32U
#define TIMEOUT_US 20000U

struct origin {
	uint32_t x;
	uint32_t y;
};

struct brush_size {
	const char *mono_name;
	const char *color_name;
	const char *mono_alignment_name;
	const char *color_alignment_name;
	uint32_t datatype;
	uint32_t pixels;
};

static const struct brush_size SIZES[] = {
	{ "8x8 mono brush at every origin", "8x8 colour brush at every origin",
		"the address of an 8x8 mono brush is a multiple of its size",
		"the address of an 8x8 colour brush is a multiple of its size", W218X_DP_DATATYPE_BRUSH_SIZE_8X8, 8 },
	{ "16x16 mono brush at every origin", "16x16 colour brush at every origin",
		"the address of a 16x16 mono brush is a multiple of its size",
		"the address of a 16x16 colour brush is a multiple of its size", W218X_DP_DATATYPE_BRUSH_SIZE_16X16, 16 },
	{ "32x32 mono brush at every origin", "32x32 colour brush at every origin",
		"the address of a 32x32 mono brush is a multiple of its size",
		"the address of a 32x32 colour brush is a multiple of its size", W218X_DP_DATATYPE_BRUSH_SIZE_32X32, 32 },
	{ "64x64 mono brush at every origin", "64x64 colour brush at every origin",
		"the address of a 64x64 mono brush is a multiple of its size",
		"the address of a 64x64 colour brush is a multiple of its size", W218X_DP_DATATYPE_BRUSH_SIZE_64X64, 64 },
};

static uint32_t pattern[PATTERN_WORDS];

static void write_pattern(void) {
	for (uint32_t i = 0; i < PATTERN_WORDS; i++)
		pattern[i] = (i + 1) * PATTERN_MULTIPLIER;
	ati_write_words(PATTERN, pattern, PATTERN_WORDS);
}

static uint32_t get_mono_row_words(const struct brush_size *size) {
	return size->pixels > MONO_ROW_WORD_PIXELS ? 2 : 1;
}

static uint32_t get_pattern_bytes(const struct brush_size *size, bool is_color) {
	if (is_color)
		return size->pixels * size->pixels * sizeof(uint16_t);
	return size->pixels * get_mono_row_words(size) * sizeof(uint32_t);
}

static uint16_t get_brush_pixel(const struct brush_size *size, bool is_color, uint32_t x, uint32_t y) {
	uint32_t column = x % size->pixels;
	uint32_t row = y % size->pixels;
	if (is_color) {
		uint32_t index = row * size->pixels + column;
		return pattern[index / 2] >> (index % 2 * 16);
	}
	uint32_t word = pattern[row * get_mono_row_words(size) + column / MONO_ROW_WORD_PIXELS];
	return (word >> (column % MONO_ROW_WORD_PIXELS)) & 1 ? FOREGROUND : BACKGROUND;
}

static bool draw_brush(const struct brush_size *size, bool is_color, uint32_t address, const struct origin *origin) {
	uint32_t gmc = GMC_SOLID_FILL_16BPP & ~W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE;
	gmc |= is_color ? W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE_8x8COLOR :
		W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE_8x8MONOOPA;
	ati_mm_write(W218X_DEFAULT_SC_BOTTOM_RIGHT, DEFAULT_SC_BOTTOM_RIGHT_MAX);
	ati_mm_write(W218X_DP_WRITE_MSK, UINT32_MAX);
	ati_mm_write(W218X_DST_OFFSET, SURFACE);
	ati_mm_write(W218X_DST_PITCH, PITCH);
	ati_mm_write(W218X_DP_GUI_MASTER_CNTL, gmc | W218X_DP_GUI_MASTER_CNTL_GMC_BYTE_PIX_ORDER);
	ati_mm_update(W218X_DP_DATATYPE, W218X_DP_DATATYPE_BRUSH_SIZE, size->datatype);
	ati_mm_write(W218X_DP_MIX, DP_MIX_PATCOPY);
	ati_mm_write(W218X_DP_CNTL, DP_CNTL_POSITIVE_X_Y);
	ati_mm_write(W218X_DP_BRUSH_FRGD_CLR, FOREGROUND);
	ati_mm_write(W218X_DP_BRUSH_BKGD_CLR, BACKGROUND);
	ati_mm_write(W218X_BRUSH_OFFSET, address);
	ati_mm_write(W218X_BRUSH_Y_X,
		(origin->x << W218X_BRUSH_Y_X_BRUSH_X_SHIFT) | (origin->y << W218X_BRUSH_Y_X_BRUSH_Y_SHIFT));
	ati_mm_write(W218X_DST_X_Y, 0);
	ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(PITCH, ROWS));
	return ati_engine_wait_idle(stopwatch_get(), TIMEOUT_US);
}

static bool is_brush_drawn(const struct brush_size *size, bool is_color, const struct origin *origin) {
	for (uint32_t i = 0; i < PITCH * ROWS; i += 2) {
		uint32_t x = i % PITCH + origin->x;
		uint32_t y = i / PITCH + origin->y;
		uint32_t pair = ati_read(SURFACE + i * sizeof(uint16_t));
		uint32_t expected = get_brush_pixel(size, is_color, x, y) |
			((uint32_t) get_brush_pixel(size, is_color, x + 1, y) << 16);
		if (pair != expected) {
			printf("# origin %lu, %lu: pixels at %lu, %lu are %08lX instead of %08lX\n", origin->x, origin->y,
				i % PITCH, i / PITCH, pair, expected);
			return false;
		}
	}
	return true;
}

static void check_origins(const char *name, const struct brush_size *size, bool is_color) {
	static const struct origin ORIGINS[] = { { 0, 0 }, { 5, 3 }, { 9, 12 }, { 20, 17 }, { 37, 50 }, { 63, 63 } };
	bool is_correct = true;
	for (uint32_t i = 0; i < ARRAY_SIZE(ORIGINS); i++) {
		bool is_idle = draw_brush(size, is_color, PATTERN, &ORIGINS[i]);
		is_correct = is_idle && is_brush_drawn(size, is_color, &ORIGINS[i]) && is_correct;
		test_watchdog_reset();
	}
	test_check(name, is_correct);
}

static void check_alignment(const char *name, const struct brush_size *size, bool is_color) {
	static const struct origin NO_ORIGIN = { 0, 0 };
	uint32_t last_unaligned = PATTERN + get_pattern_bytes(size, is_color) - 16;
	bool is_idle = draw_brush(size, is_color, last_unaligned, &NO_ORIGIN);
	test_check(name, is_idle && is_brush_drawn(size, is_color, &NO_ORIGIN));
}

int main(void) {
	test_start("ATI W218x brush sizes");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	write_pattern();
	for (uint32_t i = 0; i < ARRAY_SIZE(SIZES); i++) {
		const struct brush_size *size = &SIZES[i];
		check_origins(size->mono_name, size, false);
		check_origins(size->color_name, size, true);
		check_alignment(size->mono_alignment_name, size, false);
		check_alignment(size->color_alignment_name, size, true);
	}
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
