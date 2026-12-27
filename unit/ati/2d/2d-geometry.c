#include <pmb887x.h>
#include <stdlib.h>
#include <string.h>

#include "ati/2d/2d.h"
#include "test.h"

#define COLOR 0xF00FU
#define UNTOUCHED 0x1111U
#define LINE_X 8
#define LINE_DELTA_MAX 7
#define DP_CNTL_COUNT 64U
#define COPY_WIDTH 4U
#define COPY_HEIGHT 3U
#define COPY_X 8U
#define COPY_Y 2U
#define SOURCE_X 12U
#define SOURCE_Y 3U
#define MONO_BITS 0x000000A5U
#define PEN_BITS 0x9B11A5C3U
#define NIBBLE_ROW_WORDS 4U
#define UNTOUCHED_NIBBLE 0xEU
#define FILL_NIBBLE (COLOR & 0xFU)
#define KEY_BIT BIT(0)
#define CLIP_LEFT 7U
#define CLIP_TOP 1U
#define CLIP_RIGHT 10U
#define CLIP_BOTTOM 3U

static const uint8_t BRUSH_ROWS[ROWS] = { 0xF0, 0x0F, 0xC3, 0x3C, 0x81, 0x7E, 0x01, 0x80 };

enum copy_filter {
	COPY_ALL,
	COPY_CLIPPED,
	COPY_KEYED,
};

struct walk {
	bool is_major_x;
	bool is_x_forward;
	bool is_y_forward;
};

static void configure_engine(uint32_t gmc) {
	ati_mm_write(W218X_DST_OFFSET, SURFACE);
	ati_mm_write(W218X_DST_PITCH, PITCH);
	ati_mm_write(W218X_SRC_OFFSET, SOURCE);
	ati_mm_write(W218X_SRC_PITCH, PITCH);
	ati_mm_write(W218X_DP_WRITE_MSK, UINT32_MAX);
	ati_mm_write(W218X_DEFAULT_SC_BOTTOM_RIGHT, DEFAULT_SC_BOTTOM_RIGHT_MAX);
	ati_mm_write(W218X_DP_MIX, DP_MIX_PATCOPY);
	ati_mm_write(W218X_DP_GUI_MASTER_CNTL, gmc);
	ati_mm_write(W218X_DP_CNTL, DP_CNTL_POSITIVE_X_Y);
	ati_mm_write(W218X_DP_BRUSH_FRGD_CLR, COLOR);
}

/* A point halfway between two pixels moves on only in lines that go up. */
static void expect_line(int x, int y, int delta_x, int delta_y) {
	bool is_steep = abs(delta_y) > abs(delta_x);
	int length = MAX(abs(delta_x), abs(delta_y));
	int side = MIN(abs(delta_x), abs(delta_y));
	int step_x = delta_x < 0 ? -1 : 1;
	int step_y = delta_y < 0 ? -1 : 1;
	int rounding = delta_y < 0 ? length : length - 1;
	expected[y][x] = COLOR;
	for (int i = 1; i < length; i++) {
		int offset = (2 * i * side + rounding) / (2 * length);
		expected[y + step_y * (is_steep ? i : offset)][x + step_x * (is_steep ? offset : i)] = COLOR;
	}
}

static bool is_line_drawn(int delta_x, int delta_y) {
	int y = delta_y < 0 ? LINE_DELTA_MAX : 0;
	surface_fill(SURFACE, UNTOUCHED);
	configure_engine(GMC_SOLID_FILL_16BPP);
	ati_mm_write(W218X_DST_LINE_START, (LINE_X << W218X_DST_LINE_START_DST_START_X_SHIFT) |
		(y << W218X_DST_LINE_START_DST_START_Y_SHIFT));
	ati_mm_write(W218X_DST_LINE_END, ((LINE_X + delta_x) << W218X_DST_LINE_END_DST_END_X_SHIFT) |
		((y + delta_y) << W218X_DST_LINE_END_DST_END_Y_B0_SHIFT));
	bool is_idle = engine_wait_idle();
	expect_line(LINE_X, y, delta_x, delta_y);
	bool is_drawn = is_idle && surface_is_expected();
	if (!is_drawn)
		printf("# line by %d, %d differs\n", delta_x, delta_y);
	test_watchdog_reset();
	return is_drawn;
}

static void test_all_lines(void) {
	test_category("Lines in all directions");
	static const char *const NAMES[2][2][2] = {
		{ { "flat, right and down", "flat, right and up" }, { "flat, left and down", "flat, left and up" } },
		{ { "steep, right and down", "steep, right and up" }, { "steep, left and down", "steep, left and up" } },
	};
	bool is_drawn[2][2][2];
	memset(is_drawn, true, sizeof(is_drawn));
	for (int delta_y = -LINE_DELTA_MAX; delta_y <= LINE_DELTA_MAX; delta_y++) {
		for (int delta_x = -LINE_DELTA_MAX; delta_x <= LINE_DELTA_MAX; delta_x++) {
			if (delta_x != 0 || delta_y != 0)
				is_drawn[abs(delta_y) > abs(delta_x)][delta_x < 0][delta_y < 0] &= is_line_drawn(delta_x, delta_y);
		}
	}
	for (uint32_t i = 0; i < 8; i++)
		test_check(NAMES[i >> 2][(i >> 1) & 1][i & 1], is_drawn[i >> 2][(i >> 1) & 1][i & 1]);
	test_check("a line of zero length draws its start point", is_line_drawn(0, 0));
}

static uint32_t get_walk_x(const struct walk *walk, uint32_t start, uint32_t along, uint32_t across) {
	uint32_t offset = walk->is_major_x ? along : across;
	return walk->is_x_forward ? start + offset : start - offset;
}

static uint32_t get_walk_y(const struct walk *walk, uint32_t start, uint32_t along, uint32_t across) {
	uint32_t offset = walk->is_major_x ? across : along;
	return walk->is_y_forward ? start + offset : start - offset;
}

static bool is_inside_clip(uint32_t x, uint32_t y) {
	return x >= CLIP_LEFT && x < CLIP_RIGHT && y >= CLIP_TOP && y < CLIP_BOTTOM;
}

static void configure_color_key(void) {
	ati_mm_write(W218X_CLR_CMP_CNTL, W218X_CLR_CMP_CNTL_CLR_CMP_SRC_SRC | W218X_CLR_CMP_CNTL_CLR_CMP_FCN_SRC_DRAWONNEQ);
	ati_mm_write(W218X_CLR_CMP_CLR_SRC, KEY_BIT);
	ati_mm_write(W218X_CLR_CMP_MSK, KEY_BIT);
}

static void start_walked_copy(uint32_t control, bool is_source_independent, enum copy_filter filter) {
	bool is_clipped = filter == COPY_CLIPPED;
	bool is_keyed = filter == COPY_KEYED;
	uint32_t gmc = GMC_SRCCOPY_16BPP | (is_clipped ? W218X_DP_GUI_MASTER_CNTL_GMC_DST_CLIPPING : 0);
	configure_engine(is_keyed ? gmc & ~W218X_DP_GUI_MASTER_CNTL_GMC_CLR_CMP_FCN_DIS : gmc);
	if (is_keyed)
		configure_color_key();
	if (is_clipped) {
		ati_mm_write(W218X_SC_TOP_LEFT, (CLIP_TOP << W218X_SC_TOP_LEFT_SC_TOP_SHIFT) |
			(CLIP_LEFT << W218X_SC_TOP_LEFT_SC_LEFT_SHIFT));
		ati_mm_write(W218X_SC_BOTTOM_RIGHT, (CLIP_BOTTOM << W218X_SC_BOTTOM_RIGHT_SC_BOTTOM_SHIFT) |
			(CLIP_RIGHT << W218X_SC_BOTTOM_RIGHT_SC_RIGHT_SHIFT));
	}
	ati_mm_write(W218X_DP_MIX, (ROP3_SRCCOPY << W218X_DP_MIX_DP_ROP3_SHIFT) |
		W218X_DP_MIX_DP_SRC_SOURCE_MEM_RECTANGULAR |
		(is_source_independent ? W218X_DP_MIX_DIS_SRC_USES_DST_DIRMAJ : 0));
	ati_mm_write(W218X_DP_CNTL, control);
	ati_mm_write(W218X_SRC_X_Y, ati_2d_src_position(SOURCE_X, SOURCE_Y));
	ati_mm_write(W218X_DST_X_Y, ati_2d_dst_position(COPY_X, COPY_Y));
	ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(COPY_WIDTH, COPY_HEIGHT));
}

static void expect_walked_copy(
	uint32_t control,
	bool is_source_independent,
	enum copy_filter filter,
	uint16_t (*source)[PITCH]
) {
	struct walk destination = {
		.is_major_x = control & W218X_DP_CNTL_DST_MAJOR_X,
		.is_x_forward = control & W218X_DP_CNTL_DST_X_DIR,
		.is_y_forward = control & W218X_DP_CNTL_DST_Y_DIR,
	};
	struct walk independent = {
		.is_major_x = control & W218X_DP_CNTL_SRC_MAJOR_X,
		.is_x_forward = control & W218X_DP_CNTL_SRC_X_DIR,
		.is_y_forward = control & W218X_DP_CNTL_SRC_Y_DIR,
	};
	const struct walk *walk = is_source_independent ? &independent : &destination;
	uint32_t length = destination.is_major_x ? COPY_WIDTH : COPY_HEIGHT;
	uint32_t lines = COPY_WIDTH * COPY_HEIGHT / length;
	for (uint32_t across = 0; across < lines; across++) {
		for (uint32_t along = 0; along < length; along++) {
			uint32_t source_x = get_walk_x(walk, SOURCE_X, along, across);
			uint32_t source_y = get_walk_y(walk, SOURCE_Y, along, across);
			uint32_t x = get_walk_x(&destination, COPY_X, along, across);
			uint32_t y = get_walk_y(&destination, COPY_Y, along, across);
			uint16_t pixel = source[source_y][source_x];
			if (filter == COPY_CLIPPED && !is_inside_clip(x, y))
				continue;
			if (filter == COPY_KEYED && (pixel & KEY_BIT) != 0)
				continue;
			expected[y][x] = pixel;
		}
	}
}

static void test_copy_directions(void) {
	test_category("Copy directions");
	static const char *const NAMES[2] = {
		"the source walks in the direction of the destination",
		"DIS_SRC_USES_DST_DIRMAJ: the source walks in its own direction",
	};
	static const char *const FILTER_NAMES[] = {
		[COPY_ALL] = "every pixel is copied",
		[COPY_CLIPPED] = "the scissor only drops pixels",
		[COPY_KEYED] = "the colour compare tests every source pixel at its new place",
	};
	uint16_t source[ROWS][PITCH];
	gradient_source_write(source);
	for (uint32_t i = 0; i < 2 * ARRAY_SIZE(FILTER_NAMES); i++) {
		bool is_independent = i >= ARRAY_SIZE(FILTER_NAMES);
		enum copy_filter filter = i % ARRAY_SIZE(FILTER_NAMES);
		uint32_t failures = 0;
		if (filter == COPY_ALL)
			printf("# %s\n", NAMES[is_independent]);
		for (uint32_t control = 0; control < DP_CNTL_COUNT; control++) {
			surface_fill(SURFACE, UNTOUCHED);
			start_walked_copy(control, is_independent, filter);
			bool is_idle = engine_wait_idle();
			expect_walked_copy(control, is_independent, filter, source);
			test_watchdog_reset();
			if (is_idle && surface_is_expected())
				continue;
			printf("# DP_CNTL 0x%02lX differs\n", control);
			failures++;
		}
		test_eq_u32(FILTER_NAMES[filter], 0, failures);
	}
	ati_mm_write(W218X_CLR_CMP_CNTL, 0);
}

static void test_overlap(void) {
	test_category("Overlapping copies away from the source");
	static const struct {
		const char *name;
		uint32_t control;
		int shift_x;
		int shift_y;
	} CASES[] = {
		{ "up", DP_CNTL_POSITIVE_X_Y, 0, -1 },
		{ "left", DP_CNTL_POSITIVE_X_Y, -1, 0 },
		{ "down", DP_CNTL_POSITIVE_X_Y & ~W218X_DP_CNTL_DST_Y_DIR, 0, 1 },
		{ "right", DP_CNTL_POSITIVE_X_Y & ~W218X_DP_CNTL_DST_X_DIR, 1, 0 },
		{ "right and down", DP_CNTL_POSITIVE_X_Y & ~(W218X_DP_CNTL_DST_X_DIR | W218X_DP_CNTL_DST_Y_DIR), 1, 1 },
	};
	uint16_t source[ROWS][PITCH];
	gradient_source_write(source);
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		surface_write(SURFACE, source);
		memcpy(expected, source, sizeof(expected));
		configure_engine(GMC_SRCCOPY_16BPP);
		ati_mm_write(W218X_SRC_OFFSET, SURFACE);
		ati_mm_write(W218X_DP_CNTL, CASES[i].control);
		uint32_t x = CASES[i].control & W218X_DP_CNTL_DST_X_DIR ? COPY_X : COPY_X + COPY_WIDTH * 2 - 1;
		uint32_t y = CASES[i].control & W218X_DP_CNTL_DST_Y_DIR ? COPY_Y : COPY_Y + COPY_HEIGHT - 1;
		ati_mm_write(W218X_SRC_X_Y, ati_2d_src_position(x, y));
		ati_mm_write(W218X_DST_X_Y, ati_2d_dst_position(x + CASES[i].shift_x, y + CASES[i].shift_y));
		ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(COPY_WIDTH * 2, COPY_HEIGHT));
		test_check("engine becomes idle", engine_wait_idle());
		for (uint32_t row = COPY_Y; row < COPY_Y + COPY_HEIGHT; row++) {
			for (uint32_t column = COPY_X; column < COPY_X + COPY_WIDTH * 2; column++)
				expected[row + CASES[i].shift_y][column + CASES[i].shift_x] = source[row][column];
		}
		surface_check(CASES[i].name);
		test_watchdog_reset();
	}
}

static bool is_nibble_row_drawn(uint32_t x, uint32_t width, bool is_copy) {
	for (uint32_t i = 0; i < NIBBLE_ROW_WORDS; i++) {
		ati_write32(SURFACE + i * 4, UNTOUCHED_NIBBLE * 0x11111111U);
		ati_write32(SOURCE + i * 4, 0x76543210);
	}
	uint32_t gmc = is_copy ? GMC_SRCCOPY_16BPP : GMC_SOLID_FILL_16BPP;
	configure_engine((gmc & ~W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE) |
		W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE_4BPP);
	ati_mm_write(W218X_SRC_X_Y, ati_2d_src_position(1, 0));
	ati_mm_write(W218X_DST_X_Y, ati_2d_dst_position(x, 0));
	ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(width, 1));
	bool is_expected = engine_wait_idle();

	for (uint32_t i = 0; i < NIBBLE_ROW_WORDS * 8; i++) {
		uint32_t pixel = (ati_read(SURFACE + (i / 8) * 4) >> (i % 8 * 4)) & 0xF;
		uint32_t even = i & ~1U;
		bool is_byte_written = even >= x && even < x + width;
		if (is_byte_written && i >= x + width)
			continue;
		uint32_t drawn = is_copy ? (i - x + 1) & 7 : FILL_NIBBLE;
		is_expected = pixel == (is_byte_written ? drawn : UNTOUCHED_NIBBLE) && is_expected;
	}
	test_watchdog_reset();
	return is_expected;
}

/* The byte of an odd last pixel also gets a stray upper nibble, which has no defined value. */
static void test_destination_4bpp(void) {
	test_category("Destination datatype 1");
	for (uint32_t is_copy = 0; is_copy < 2; is_copy++) {
		uint32_t failures = 0;
		for (uint32_t x = 0; x < 9; x++) {
			for (uint32_t width = 1; width < 10; width++) {
				if (is_nibble_row_drawn(x, width, is_copy))
					continue;
				printf("# x %lu, width %lu differs\n", x, width);
				failures++;
			}
		}
		test_eq_u32(is_copy ? "a copy writes the bytes whose lower pixel is inside the rectangle" :
			"a fill writes the bytes whose lower pixel is inside the rectangle", 0, failures);
	}
}

static void test_destination_datatypes(void) {
	test_category("Reserved destination datatypes");
	static const uint32_t DATATYPES[] = { 0, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 };
	uint32_t failures = 0;
	for (uint32_t i = 0; i < ARRAY_SIZE(DATATYPES); i++) {
		surface_fill(SURFACE, UNTOUCHED);
		configure_engine(GMC_SOLID_FILL | (DATATYPES[i] << W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE_SHIFT));
		ati_mm_write(W218X_DST_X_Y, ati_2d_dst_position(COPY_X, COPY_Y));
		ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(COPY_WIDTH, COPY_HEIGHT));
		bool is_idle = engine_wait_idle();
		if (!is_idle)
			ati_2d_reset();
		test_watchdog_reset();
		if (is_idle && surface_is_expected())
			continue;
		printf("# datatype %lu %s\n", DATATYPES[i], is_idle ? "draws" : "hangs");
		failures++;
	}
	test_eq_u32("datatypes 0 and 6-15 finish and draw nothing", 0, failures);
}

static void copy_with_datatype(uint32_t datatype) {
	surface_fill(SURFACE, UNTOUCHED);
	uint32_t replaced = W218X_DP_GUI_MASTER_CNTL_GMC_SRC_DATATYPE;
	configure_engine((GMC_SRCCOPY_16BPP & ~replaced) | (datatype << W218X_DP_GUI_MASTER_CNTL_GMC_SRC_DATATYPE_SHIFT));
	ati_mm_write(W218X_DP_SRC_FRGD_CLR, COLOR);
	ati_mm_write(W218X_DP_SRC_BKGD_CLR, BRUSH_BKGD);
	ati_mm_write(W218X_SRC_X_Y, 0);
	ati_mm_write(W218X_DST_X_Y, 0);
	ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(8, 1));
	test_check("engine becomes idle", engine_wait_idle());
}

static void test_source_datatypes_reserved(void) {
	test_category("Undocumented source datatypes");
	uint16_t source[ROWS][PITCH];
	gradient_source_write(source);
	for (uint32_t datatype = 6; datatype < 8; datatype++) {
		copy_with_datatype(datatype);
		for (uint32_t x = 0; x < 8; x++)
			expected[0][x] = source[0][x];
		surface_check(datatype == 6 ? "datatype 6 copies pixels of the destination format" :
			"datatype 7 copies pixels of the destination format");
	}

	ati_write32(SOURCE, MONO_BITS);
	copy_with_datatype(2);
	for (uint32_t x = 0; x < 8; x++) {
		if ((MONO_BITS & BIT(7 - x)) == 0)
			expected[0][x] = BRUSH_BKGD;
	}
	surface_check("datatype 2 is monochrome with transparent ones");
}

static void test_undocumented_sources(void) {
	test_category("Undocumented source locations");
	static const uint32_t LOCATIONS[] = { 0, 5, 6, 7 };
	uint16_t source[ROWS][PITCH];
	gradient_source_write(source);
	for (uint32_t i = 0; i < ARRAY_SIZE(LOCATIONS); i++) {
		surface_fill(SURFACE, UNTOUCHED);
		configure_engine((GMC_SRCCOPY_16BPP & ~W218X_DP_GUI_MASTER_CNTL_GMC_DP_SRC_SOURCE) |
			(LOCATIONS[i] << W218X_DP_GUI_MASTER_CNTL_GMC_DP_SRC_SOURCE_SHIFT));
		ati_mm_write(W218X_SRC_X_Y, 0);
		ati_mm_write(W218X_DST_X_Y, 0);
		ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(8, 1));
		test_check("engine becomes idle", engine_wait_idle());
		for (uint32_t x = 0; x < 8; x++)
			expected[0][x] = 0;
		char name[48];
		snprintf(name, sizeof(name), "source location %lu reads zeros", LOCATIONS[i]);
		surface_check(name);
	}
}

static void fill_with_brush(uint32_t datatype, uint32_t brush_source) {
	surface_fill(SURFACE, UNTOUCHED);
	configure_engine((GMC_SOLID_FILL_16BPP & ~W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE) | datatype);
	ati_mm_update(W218X_DP_MIX, W218X_DP_MIX_DP_SRC2_SOURCE, brush_source);
	ati_mm_write(W218X_DP_BRUSH_BKGD_CLR, BRUSH_BKGD);
	ati_mm_write(W218X_BRUSH_OFFSET, SOURCE);
	ati_mm_write(W218X_BRUSH_Y_X, 0);
	ati_mm_write(W218X_DST_X_Y, 0);
	ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(PITCH, ROWS));
	test_check("engine becomes idle", engine_wait_idle());
}

static void test_brush_datatypes_reserved(void) {
	test_category("Undocumented brush datatypes");
	for (uint32_t y = 0; y < ROWS; y++)
		ati_write32(SOURCE + y * 4, BRUSH_ROWS[y]);
	fill_with_brush(W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE_8x8MONOTRA_INV, W218X_DP_MIX_DP_SRC2_SOURCE_MEM_LINEAR);
	for (uint32_t y = 0; y < ROWS; y++) {
		for (uint32_t x = 0; x < PITCH; x++) {
			if ((BRUSH_ROWS[y] & BIT(7 - x % 8)) == 0)
				expected[y][x] = BRUSH_BKGD;
		}
	}
	surface_check("datatype 2 is an 8x8 pattern with transparent ones");

	ati_write32(SOURCE, PEN_BITS);
	fill_with_brush(W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE_32x1MONOTRA_INV,
		W218X_DP_MIX_DP_SRC2_SOURCE_MEM_LINEAR);
	for (uint32_t x = 0; x < PITCH; x++) {
		uint8_t bits = PEN_BITS >> (x / 8 * 8);
		if ((bits & BIT(7 - x % 8)) == 0)
			expect_rect(x, 0, 1, ROWS, BRUSH_BKGD);
	}
	surface_check("datatype 8 is a 32x1 pen with transparent ones");

	fill_with_brush(W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE_32x1MONOTRA_INV, 0);
	expect_rect(0, 0, PITCH, ROWS, BRUSH_BKGD);
	surface_check("with DP_SRC2_SOURCE 0 the brush reads zeros");

	fill_with_brush(14U << W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE_SHIFT, W218X_DP_MIX_DP_SRC2_SOURCE_MEM_LINEAR);
	expect_rect(0, 0, PITCH, ROWS, COLOR);
	surface_check("datatype 14 is a solid colour");
}

int main(void) {
	test_start("ATI W218x 2D geometry and datatypes");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	test_all_lines();
	test_copy_directions();
	test_overlap();
	test_destination_4bpp();
	test_destination_datatypes();
	test_source_datatypes_reserved();
	test_undocumented_sources();
	test_brush_datatypes_reserved();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
