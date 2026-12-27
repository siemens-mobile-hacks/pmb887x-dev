#include <pmb887x.h>
#include <string.h>

#include "ati/2d/2d.h"
#include "test.h"

#define BRUSH_PATTERN 0x113000U
#define ROP3_TABLE_PATTERN 0xF0F0U
#define ROP3_TABLE_SOURCE 0xCCCCU
#define ROP3_TABLE_DESTINATION 0xAAAAU
#define PEN_PATTERN 0xF0F0C381U
#define PEN_LENGTH 32U
#define PEN_FILL_X 3U
#define HILITE_FRGD 0x5555U
#define HILITE_BKGD 0x7777U
#define DP_MIX_PATTERN_AND_DESTINATION \
	((DP_MIX_PATCOPY & ~W218X_DP_MIX_DP_ROP3) | (ROP3_PATTERN_AND_DESTINATION << W218X_DP_MIX_DP_ROP3_SHIFT))

struct color_compare_case {
	const char *name;
	uint32_t clr_cmp_cntl;
	uint16_t key;
	uint16_t expected[4];
};

struct combined_compare_case {
	const char *name;
	uint32_t clr_cmp_cntl;
	uint16_t expected[4];
};

struct write_mask_case {
	const char *name;
	uint32_t gmc_clear;
	uint32_t mask;
	uint16_t expected;
};

struct hilite_case {
	const char *name;
	uint32_t clr_cmp_cntl;
	uint16_t expected[4];
};

struct line_case {
	const char *name;
	enum pm4_opcode opcode;
	const uint32_t *points;
	uint32_t count;
	const char *pixels[ROWS];
};

struct pen_line_case {
	const char *name;
	enum pm4_opcode opcode;
	uint32_t brush_y_x;
	const uint32_t *points;
	uint32_t count;
};

struct masked_compare_case {
	const char *name;
	uint16_t key;
	uint16_t mask;
	uint16_t expected[4];
};

struct grey_compare_case {
	const char *name;
	uint32_t clr_cmp_cntl;
	uint16_t expected[4];
};

static const uint8_t BRUSH_ROWS[8] = { 0xF0, 0x0F, 0xC3, 0x3C, 0x81, 0x7E, 0x01, 0x80 };

static const uint32_t POLYLINE_POINTS[] = {
	(1 << 16) | 1, (1 << 16) | 6, (4 << 16) | 6, (7 << 16) | 2, (2 << 16) | 13,
};

static const uint32_t SEGMENT_POINTS[] = {
	(0 << 16) | 0, (0 << 16) | 5, (2 << 16) | 8, (6 << 16) | 10, (7 << 16) | 15, (3 << 16) | 15,
};

static const uint32_t STEEP_POINTS[] = { (0 << 16) | 2, (7 << 16) | 5 };

static const uint32_t STEEP_REVERSED_POINTS[] = { (7 << 16) | 5, (0 << 16) | 2 };

static const uint32_t SHALLOW_POINTS[] = { (1 << 16) | 0, (4 << 16) | 15 };

static const uint32_t SHALLOW_REVERSED_POINTS[] = { (4 << 16) | 15, (1 << 16) | 0 };

static const uint32_t PEN_HORIZONTAL_POINTS[] = { 0, 31 };

static const uint32_t PEN_VERTICAL_POINTS[] = { 0, 7 << 16 };

static const uint32_t PEN_CORNER_POINTS[] = { 0, 10, (6 << 16) | 10 };

static const struct pen_line_case PEN_LINE_CASES[] = {
	{ "horizontal segment: pixel n takes pen bit BRUSH_X + n", PM4_POLYLINE_SEGMENT, 5, PEN_HORIZONTAL_POINTS, 2 },
	{ "vertical segment: pixel n takes pen bit BRUSH_X + n, BRUSH_Y is unused", PM4_POLYLINE_SEGMENT,
		(3 << W218X_BRUSH_Y_X_BRUSH_Y_SHIFT) | (3 << W218X_BRUSH_Y_X_BRUSH_X_SHIFT), PEN_VERTICAL_POINTS, 2 },
	{ "polyline: the second line continues the pen", PM4_POLYLINE, 17, PEN_CORNER_POINTS, 3 },
};

static const struct line_case LINE_CASES[] = {
	{ "POLYLINE: vertices once, the last point is not drawn", PM4_POLYLINE,
		POLYLINE_POINTS, ARRAY_SIZE(POLYLINE_POINTS), {
			"................",
			".######.........",
			"......#.....#...",
			"......#...##....",
			"......#.##......",
			"....####........",
			"...###..........",
			"..##............",
		} },
	{ "POLYLINE_SEGMENT: point pairs, each end point not drawn", PM4_POLYLINE_SEGMENT,
		SEGMENT_POINTS, ARRAY_SIZE(SEGMENT_POINTS), {
			"#####...........",
			"................",
			"........#.......",
			"........#.......",
			".........#.....#",
			".........#.....#",
			"...............#",
			"...............#",
		} },
	{ "steep line down", PM4_POLYLINE,
		STEEP_POINTS, ARRAY_SIZE(STEEP_POINTS), {
			"..#.............",
			"..#.............",
			"...#............",
			"...#............",
			"....#...........",
			"....#...........",
			".....#..........",
			"................",
		} },
	{ "steep line up: ties fall the other way", PM4_POLYLINE,
		STEEP_REVERSED_POINTS, ARRAY_SIZE(STEEP_REVERSED_POINTS), {
			"................",
			"..#.............",
			"...#............",
			"...#............",
			"....#...........",
			"....#...........",
			".....#..........",
			".....#..........",
		} },
	{ "shallow line right", PM4_POLYLINE,
		SHALLOW_POINTS, ARRAY_SIZE(SHALLOW_POINTS), {
			"................",
			"###.............",
			"...#####........",
			"........#####...",
			".............##.",
			"................",
			"................",
			"................",
		} },
	{ "shallow line left: ties fall the other way", PM4_POLYLINE,
		SHALLOW_REVERSED_POINTS, ARRAY_SIZE(SHALLOW_REVERSED_POINTS), {
			"................",
			".##.............",
			"...#####........",
			"........#####...",
			".............###",
			"................",
			"................",
			"................",
		} },
};

static const struct masked_compare_case MASKED_COMPARE_CASES[] = {
	{ "CLR_CMP_MSK 0x000F: source DRAWONEQ compares only bits 3:0", 0x0005, 0x000F,
		{ 0x5555, 0x0005, 0x3333, 0x5555 } },
	{ "CLR_CMP_MSK 0x00F0: source DRAWONEQ compares only bits 7:4", 0x0050, 0x00F0,
		{ 0x5555, 0x2222, 0x3333, 0x5555 } },
};

static const uint16_t GREY_COMPARE_SOURCE[4] = { 0x2211, 0x4433, 0x1122, 0x3311 };

static const uint16_t GREY_COMPARE_DESTINATION[4] = { 0xAAAA, 0xBBBB, 0xCCCC, 0xDDDD };

static const struct grey_compare_case GREY_COMPARE_CASES[] = {
	{ "8 bpp source DRAWONEQ, key 0x2211: only CLR_CMP_CLR_SRC bits 7:0 are compared",
		W218X_CLR_CMP_CNTL_CLR_CMP_SRC_SRC | W218X_CLR_CMP_CNTL_CLR_CMP_FCN_SRC_DRAWONEQ,
		{ 0xAA11, 0xBBBB, 0x11CC, 0xDD11 } },
	{ "8 bpp source DRAWONNEQ, key 0x2211: every other byte is written",
		W218X_CLR_CMP_CNTL_CLR_CMP_SRC_SRC | W218X_CLR_CMP_CNTL_CLR_CMP_FCN_SRC_DRAWONNEQ,
		{ 0x22AA, 0x4433, 0xCC22, 0x33DD } },
};

static const uint16_t COMBINED_SOURCE[4] = { 0x5555, 0x5555, 0x0005, 0x0007 };

static const uint16_t COMBINED_DESTINATION[4] = { 0x3333, 0x3333, 0x1111, 0x2222 };

static const struct combined_compare_case COMBINED_COMPARE_CASES[] = {
	{ "SRCANDDST: source equal and destination always",
		W218X_CLR_CMP_CNTL_CLR_CMP_SRC_SRCANDDST | W218X_CLR_CMP_CNTL_CLR_CMP_FCN_SRC_DRAWONEQ |
			W218X_CLR_CMP_CNTL_CLR_CMP_FCN_DST_FALSE, { 0x5555, 0x5555, 0x1111, 0x2222 } },
	{ "SRCANDDST: source differs and destination equal",
		W218X_CLR_CMP_CNTL_CLR_CMP_SRC_SRCANDDST | W218X_CLR_CMP_CNTL_CLR_CMP_FCN_SRC_DRAWONNEQ |
			W218X_CLR_CMP_CNTL_CLR_CMP_FCN_DST_DRAWONEQ, { 0x3333, 0x3333, 0x1111, 0x2222 } },
	{ "SRCANDDST: source differs and destination differs",
		W218X_CLR_CMP_CNTL_CLR_CMP_SRC_SRCANDDST | W218X_CLR_CMP_CNTL_CLR_CMP_FCN_SRC_DRAWONNEQ |
			W218X_CLR_CMP_CNTL_CLR_CMP_FCN_DST_DRAWONNEQ, { 0x3333, 0x3333, 0x0005, 0x0007 } },
};

static const struct combined_compare_case FILL_COMPARE_CASES[] = {
	{ "fill, destination DRAWONEQ writes where the destination equals the key",
		W218X_CLR_CMP_CNTL_CLR_CMP_SRC_DST | W218X_CLR_CMP_CNTL_CLR_CMP_FCN_SRC_FALSE |
			W218X_CLR_CMP_CNTL_CLR_CMP_FCN_DST_DRAWONEQ, { 0xF00F, 0xF00F, 0x1111, 0x2222 } },
	{ "fill, source DRAWONEQ with the fill colour as key writes nothing",
		W218X_CLR_CMP_CNTL_CLR_CMP_SRC_SRC | W218X_CLR_CMP_CNTL_CLR_CMP_FCN_SRC_DRAWONEQ |
			W218X_CLR_CMP_CNTL_CLR_CMP_FCN_DST_FALSE, { 0x3333, 0x3333, 0x1111, 0x2222 } },
	{ "fill, source DRAWONNEQ with the fill colour as key writes every pixel",
		W218X_CLR_CMP_CNTL_CLR_CMP_SRC_SRC | W218X_CLR_CMP_CNTL_CLR_CMP_FCN_SRC_DRAWONNEQ |
			W218X_CLR_CMP_CNTL_CLR_CMP_FCN_DST_FALSE, { 0xF00F, 0xF00F, 0xF00F, 0xF00F } },
};

static const struct hilite_case HILITE_CASES[] = {
	{ "DRAWONEQ/DRAWONEQ swaps the two key colours",
		W218X_CLR_CMP_CNTL_CLR_CMP_FCN_SRC_DRAWONEQ | W218X_CLR_CMP_CNTL_CLR_CMP_FCN_DST_DRAWONEQ,
		{ HILITE_BKGD, HILITE_FRGD, 0x3333, 0x1111 } },
	{ "DRAWONEQ/FALSE: source key to background, every other pixel to foreground",
		W218X_CLR_CMP_CNTL_CLR_CMP_FCN_SRC_DRAWONEQ | W218X_CLR_CMP_CNTL_CLR_CMP_FCN_DST_FALSE,
		{ HILITE_BKGD, HILITE_FRGD, HILITE_FRGD, HILITE_FRGD } },
	{ "FALSE/DRAWONEQ: the source function wins, every pixel to background",
		W218X_CLR_CMP_CNTL_CLR_CMP_FCN_SRC_FALSE | W218X_CLR_CMP_CNTL_CLR_CMP_FCN_DST_DRAWONEQ,
		{ HILITE_BKGD, HILITE_BKGD, HILITE_BKGD, HILITE_BKGD } },
	{ "DRAWONNEQ/DRAWONNEQ: source key to foreground, every other pixel to background",
		W218X_CLR_CMP_CNTL_CLR_CMP_FCN_SRC_DRAWONNEQ | W218X_CLR_CMP_CNTL_CLR_CMP_FCN_DST_DRAWONNEQ,
		{ HILITE_FRGD, HILITE_BKGD, HILITE_BKGD, HILITE_BKGD } },
	{ "TRUE/FALSE: every pixel to foreground",
		W218X_CLR_CMP_CNTL_CLR_CMP_FCN_SRC_TRUE | W218X_CLR_CMP_CNTL_CLR_CMP_FCN_DST_FALSE,
		{ HILITE_FRGD, HILITE_FRGD, HILITE_FRGD, HILITE_FRGD } },
	{ "TRUE/TRUE keeps every pixel",
		W218X_CLR_CMP_CNTL_CLR_CMP_FCN_SRC_TRUE | W218X_CLR_CMP_CNTL_CLR_CMP_FCN_DST_TRUE,
		{ 0xF00F, 0x0AA0, 0x3333, 0x1111 } },
};

static const struct write_mask_case WRITE_MASK_CASES[] = {
	{ "GMC_WR_MSK_DIS set ignores DP_WRITE_MSK", 0, 0x00FF, 0xF00F },
	{ "mask 0x00FF writes the low byte", W218X_DP_GUI_MASTER_CNTL_GMC_WR_MSK_DIS, 0x00FF, 0xAA0F },
	{ "mask 0xFF00 writes the high byte", W218X_DP_GUI_MASTER_CNTL_GMC_WR_MSK_DIS, 0xFF00, 0xF0AA },
	{ "mask 0x0F0F writes single nibbles", W218X_DP_GUI_MASTER_CNTL_GMC_WR_MSK_DIS, 0x0F0F, 0xA0AF },
	{ "mask 0x0F0F00FF: every pixel uses mask bits 15:0", W218X_DP_GUI_MASTER_CNTL_GMC_WR_MSK_DIS, 0x0F0F00FF, 0xAA0F },
	{ "mask 0 keeps the destination", W218X_DP_GUI_MASTER_CNTL_GMC_WR_MSK_DIS, 0, 0xAAAA },
	{ "mask 0xFFFFFFFF writes every bit", W218X_DP_GUI_MASTER_CNTL_GMC_WR_MSK_DIS, 0xFFFFFFFF, 0xF00F },
};

static const uint16_t GREY_4BPP[16] = {
	0x0000, 0x1082, 0x2104, 0x3186, 0x4228, 0x52AA, 0x632C, 0x73AE,
	0x8C51, 0x9CD3, 0xAD55, 0xBDD7, 0xCE79, 0xDEFB, 0xEF7D, 0xFFFF,
};

static const uint16_t HILITE_PIXELS[4] = { 0xF00F, 0x0AA0, 0x3333, 0x1111 };

static const uint16_t COMPARE_SOURCE[4] = { 0x5555, 0x0005, 0x0007, 0x5555 };

static const uint16_t COMPARE_DESTINATION[4] = { 0x1111, 0x2222, 0x3333, 0x5555 };

static const struct color_compare_case COLOR_COMPARE_CASES[] = {
	{ "source FALSE always writes",
		W218X_CLR_CMP_CNTL_CLR_CMP_SRC_SRC | W218X_CLR_CMP_CNTL_CLR_CMP_FCN_SRC_FALSE, 0x5555,
		{ 0x5555, 0x0005, 0x0007, 0x5555 } },
	{ "source TRUE never writes",
		W218X_CLR_CMP_CNTL_CLR_CMP_SRC_SRC | W218X_CLR_CMP_CNTL_CLR_CMP_FCN_SRC_TRUE, 0x5555,
		{ 0x1111, 0x2222, 0x3333, 0x5555 } },
	{ "source DRAWONEQ writes source pixels equal to the key",
		W218X_CLR_CMP_CNTL_CLR_CMP_SRC_SRC | W218X_CLR_CMP_CNTL_CLR_CMP_FCN_SRC_DRAWONEQ, 0x5555,
		{ 0x5555, 0x2222, 0x3333, 0x5555 } },
	{ "source DRAWONNEQ writes source pixels that differ from the key",
		W218X_CLR_CMP_CNTL_CLR_CMP_SRC_SRC | W218X_CLR_CMP_CNTL_CLR_CMP_FCN_SRC_DRAWONNEQ, 0x5555,
		{ 0x1111, 0x0005, 0x0007, 0x5555 } },
	{ "destination DRAWONEQ writes where the destination equals the key",
		W218X_CLR_CMP_CNTL_CLR_CMP_SRC_DST | W218X_CLR_CMP_CNTL_CLR_CMP_FCN_DST_DRAWONEQ, 0x3333,
		{ 0x1111, 0x2222, 0x0007, 0x5555 } },
	{ "destination DRAWONNEQ writes where the destination differs from the key",
		W218X_CLR_CMP_CNTL_CLR_CMP_SRC_DST | W218X_CLR_CMP_CNTL_CLR_CMP_FCN_DST_DRAWONNEQ, 0x3333,
		{ 0x5555, 0x0005, 0x3333, 0x5555 } },
	{ "source FLIPONEQ writes every pixel, source pixels equal to the key XOR DP_SRC_FRGD_CLR",
		W218X_CLR_CMP_CNTL_CLR_CMP_SRC_SRC | W218X_CLR_CMP_CNTL_CLR_CMP_FCN_SRC_FLIPONEQ, 0x5555,
		{ 0x5A55, 0x0005, 0x0007, 0x5A55 } },
};

void test_default_scissor(void) {
	test_category("Default scissor");
	surface_fill(SURFACE, 0);
	configure_solid(GMC_SOLID_FILL_16BPP, 0x1234);
	static const uint32_t RECT[] = { (2 << 16) | 1, (4 << 16) | 2 };
	test_check("PAINT_MULTI completes", paint_multi(RECT, 1));
	surface_check("reset DEFAULT_SC_BOTTOM_RIGHT = 0 clips every pixel");
	ati_mm_write(W218X_DEFAULT_SC_BOTTOM_RIGHT, DEFAULT_SC_BOTTOM_RIGHT_MAX);
}

void test_solid_fill(void) {
	test_category("Solid fill");
	surface_fill(SURFACE, 0);
	configure_solid(GMC_SOLID_FILL_16BPP, 0x1234);
	static const uint32_t RECTS[] = { (3 << 16) | 2, (5 << 16) | 4, (20 << 16) | 0, (1 << 16) | 8 };
	test_check("PAINT_MULTI completes", paint_multi(RECTS, 2));
	expect_rect(3, 2, 5, 4, 0x1234);
	expect_rect(20, 0, 1, 8, 0x1234);
	surface_check("16 bpp: two rectangles, X in bits 31:16, pitch in pixels");

	surface_fill(SURFACE, 0);
	configure_solid(GMC_SOLID_FILL_8BPP, 0xAB);
	pm4_reg_write(W218X_DST_PITCH, PITCH * 2);
	static const uint32_t RECT8[] = { (3 << 16) | 1, (5 << 16) | 2 };
	test_check("PAINT_MULTI completes", paint_multi(RECT8, 1));
	for (uint32_t x = 3; x < 8; x++) {
		for (uint32_t y = 1; y < 3; y++)
			((uint8_t *) expected[y])[x] = 0xAB;
	}
	surface_check("8 bpp: byte-exact edges");

	surface_fill(SURFACE, 0);
	ati_mm_write(W218X_DST_OFFSET, SURFACE);
	ati_mm_write(W218X_DST_PITCH, PITCH);
	ati_mm_write(W218X_DP_GUI_MASTER_CNTL, GMC_SOLID_FILL_16BPP);
	ati_mm_write(W218X_DP_CNTL, DP_CNTL_POSITIVE_X_Y);
	ati_mm_write(W218X_DP_BRUSH_FRGD_CLR, 0x5555);
	ati_mm_write(W218X_DP_MIX, DP_MIX_PATCOPY);
	ati_mm_write(W218X_DST_X_Y, ati_2d_dst_position(6, 3));
	ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(2, 3));
	test_check("engine becomes idle", engine_wait_idle());
	expect_rect(6, 3, 2, 3, 0x5555);
	surface_check("host write of DST_WIDTH_HEIGHT starts the fill");
}

void test_rop_and_scissor(void) {
	test_category("ROP3 and scissor");
	static const uint32_t RECT[] = { (1 << 16) | 1, (6 << 16) | 3 };
	surface_fill(SURFACE, 0x0F0F);
	configure_solid(GMC_SOLID_FILL_16BPP_XOR, 0xFFFF);
	test_check("PAINT_MULTI completes", paint_multi(RECT, 1));
	expect_rect(1, 1, 6, 3, 0xFFFF);
	surface_check("a later DP_MIX write replaces the GMC ROP3");

	surface_fill(SURFACE, 0x0F0F);
	configure_solid(GMC_SOLID_FILL_16BPP, 0xFFFF);
	pm4_reg_write(W218X_DP_GUI_MASTER_CNTL, GMC_SOLID_FILL_16BPP_XOR);
	test_check("PAINT_MULTI completes", paint_multi(RECT, 1));
	expect_rect(1, 1, 6, 3, 0xF0F0);
	surface_check("GMC ROP3 0x5A: pattern XOR destination");

	surface_fill(SURFACE, 0x0F0F);
	configure_solid(GMC_SOLID_FILL_16BPP, 0x00FF);
	pm4_reg_write(W218X_DP_MIX, DP_MIX_PATTERN_AND_DESTINATION);
	test_check("PAINT_MULTI completes", paint_multi(RECT, 1));
	expect_rect(1, 1, 6, 3, 0x000F);
	surface_check("DP_MIX ROP3 0xA0: pattern AND destination");

	surface_fill(SURFACE, 0);
	configure_solid(GMC_SOLID_FILL_16BPP | W218X_DP_GUI_MASTER_CNTL_GMC_DST_CLIPPING, 0x7777);
	pm4_reg_write(W218X_SC_TOP_LEFT, (2 << W218X_SC_TOP_LEFT_SC_TOP_SHIFT) | (4 << W218X_SC_TOP_LEFT_SC_LEFT_SHIFT));
	pm4_reg_write(W218X_SC_BOTTOM_RIGHT,
		(5 << W218X_SC_BOTTOM_RIGHT_SC_BOTTOM_SHIFT) | (9 << W218X_SC_BOTTOM_RIGHT_SC_RIGHT_SHIFT));
	static const uint32_t BIG[] = { (0 << 16) | 0, (16 << 16) | 8 };
	test_check("PAINT_MULTI completes", paint_multi(BIG, 1));
	expect_rect(4, 2, 5, 3, 0x7777);
	surface_check("GMC_DST_CLIPPING keeps left/top inclusive, right/bottom exclusive");
}

void test_lines(void) {
	test_category("Lines (AhiDrawLine)");
	for (uint32_t i = 0; i < ARRAY_SIZE(LINE_CASES); i++) {
		const struct line_case *c = &LINE_CASES[i];
		surface_fill(SURFACE, 0);
		configure_solid(GMC_SOLID_FILL_16BPP, 0x1234);
		pm4_packet_put(c->opcode, c->points, c->count);
		test_check("packet completes", cp_ring_commit(TIMEOUT_US));
		for (uint32_t y = 0; y < ROWS; y++) {
			for (uint32_t x = 0; c->pixels[y][x] != 0; x++)
				expected[y][x] = c->pixels[y][x] == '#' ? 0x1234 : 0;
		}
		surface_check(c->name);
	}
}

void test_rop3_table(void) {
	test_category("ROP3 truth table");
	ati_write32(SOURCE, ROP3_TABLE_SOURCE);
	ati_mm_write(W218X_SRC_OFFSET, SOURCE);
	ati_mm_write(W218X_SRC_PITCH, PITCH);
	ati_mm_write(W218X_DST_OFFSET, SURFACE);
	ati_mm_write(W218X_DST_PITCH, PITCH);
	ati_mm_write(W218X_DP_CNTL, DP_CNTL_POSITIVE_X_Y);
	ati_mm_write(W218X_DP_BRUSH_FRGD_CLR, ROP3_TABLE_PATTERN);
	uint32_t failures = 0;
	for (uint32_t rop = 0; rop < 256; rop++) {
		ati_write32(SURFACE, ROP3_TABLE_DESTINATION);
		uint32_t gmc = (GMC_SRCCOPY_16BPP &
			~(W218X_DP_GUI_MASTER_CNTL_GMC_ROP3 | W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE)) |
			(rop << W218X_DP_GUI_MASTER_CNTL_GMC_ROP3_SHIFT) |
			W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE_SOLIDCOLOR;
		ati_mm_write(W218X_DP_GUI_MASTER_CNTL, gmc);
		ati_mm_write(W218X_DP_MIX, (rop << W218X_DP_MIX_DP_ROP3_SHIFT) | W218X_DP_MIX_DP_SRC_SOURCE_MEM_RECTANGULAR);
		ati_mm_write(W218X_SRC_X_Y, 0);
		ati_mm_write(W218X_DST_X_Y, 0);
		ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(1, 1));
		bool idle = engine_wait_idle();
		uint16_t pixel = ati_read(SURFACE);
		uint16_t expected_pixel = rop | (rop << 8);
		if (!idle || pixel != expected_pixel) {
			printf("# ROP3 %02lX: idle %d, expected %04X, actual %04X\n", rop, idle, expected_pixel, pixel);
			failures++;
		}
		test_watchdog_serve();
	}
	test_eq_u32("all 256 codes: result bit = ROP3 bit (P << 2 | S << 1 | D)", 0, failures);
}

void test_write_mask(void) {
	test_category("DP_WRITE_MSK");
	test_eq_u32("reset value", 0, ati_mm_read(W218X_DP_WRITE_MSK));
	for (uint32_t i = 0; i < ARRAY_SIZE(WRITE_MASK_CASES); i++) {
		const struct write_mask_case *c = &WRITE_MASK_CASES[i];
		surface_fill(SURFACE, 0xAAAA);
		ati_mm_write(W218X_DST_OFFSET, SURFACE);
		ati_mm_write(W218X_DST_PITCH, PITCH);
		ati_mm_write(W218X_DP_GUI_MASTER_CNTL, GMC_SOLID_FILL_16BPP & ~c->gmc_clear);
		ati_mm_write(W218X_DP_CNTL, DP_CNTL_POSITIVE_X_Y);
		ati_mm_write(W218X_DP_BRUSH_FRGD_CLR, BRUSH_FRGD);
		ati_mm_write(W218X_DP_MIX, DP_MIX_PATCOPY);
		ati_mm_write(W218X_DP_WRITE_MSK, c->mask);
		ati_mm_write(W218X_DST_X_Y, 0);
		ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(2, 1));
		test_check("engine becomes idle", engine_wait_idle());
		expected[0][0] = c->expected;
		expected[0][1] = c->expected;
		surface_check(c->name);
	}
	ati_mm_write(W218X_DP_WRITE_MSK, UINT32_MAX);
}

static uint16_t color_brush_pixel(uint32_t x, uint32_t y) {
	return (y << 8) | x;
}

static uint8_t reverse_bits(uint8_t value) {
	uint8_t reversed = 0;
	for (uint32_t bit = 0; bit < 8; bit++)
		reversed |= ((value >> bit) & 1) << (7 - bit);
	return reversed;
}

static void color_brush_fill(uint32_t gmc_extra) {
	surface_fill(SURFACE, BRUSH_UNTOUCHED);
	for (uint32_t y = 0; y < 8; y++) {
		for (uint32_t x = 0; x < 8; x += 2) {
			uint32_t pair = color_brush_pixel(x, y) | ((uint32_t) color_brush_pixel(x + 1, y) << 16);
			ati_write32(BRUSH_PATTERN + (y * 8 + x) * 2, pair);
		}
	}
	ati_mm_write(W218X_DST_OFFSET, SURFACE);
	ati_mm_write(W218X_DST_PITCH, PITCH);
	ati_mm_write(W218X_BRUSH_OFFSET, BRUSH_PATTERN);
	ati_mm_write(W218X_BRUSH_Y_X, 0);
	uint32_t gmc = (GMC_SOLID_FILL_16BPP & ~W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE) |
		W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE_8x8COLOR;
	ati_mm_write(W218X_DP_GUI_MASTER_CNTL, gmc | gmc_extra);
	ati_mm_write(W218X_DP_CNTL, DP_CNTL_POSITIVE_X_Y);
	ati_mm_write(W218X_DP_MIX, DP_MIX_PATCOPY);
	ati_mm_write(W218X_DST_X_Y, 0);
	ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(16, 8));
	test_check("engine becomes idle", engine_wait_idle());
}

void test_brush_none(void) {
	test_category("No brush");
	surface_fill(SURFACE, BRUSH_UNTOUCHED);
	uint32_t gmc = (GMC_SOLID_FILL_16BPP & ~W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE) |
		W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE_NONE;
	configure_solid(gmc, BRUSH_FRGD);
	pm4_reg_write(W218X_DP_BRUSH_BKGD_CLR, BRUSH_BKGD);
	pm4_reg_write(W218X_DP_MIX, DP_MIX_PATTERN_AND_DESTINATION);
	static const uint32_t RECT[] = { (2 << 16) | 1, (8 << 16) | 3 };
	test_check("PAINT_MULTI completes", paint_multi(RECT, 1));
	expect_rect(2, 1, 8, 3, BRUSH_FRGD & BRUSH_UNTOUCHED);
	surface_check("DP_BRUSH_NONE: the pattern is DP_BRUSH_FRGD_CLR, as with a solid brush");
}

void test_color_brush(void) {
	test_category("8x8 colour brush");
	color_brush_fill(W218X_DP_GUI_MASTER_CNTL_GMC_BYTE_PIX_ORDER);
	for (uint32_t y = 0; y < 8; y++) {
		for (uint32_t x = 0; x < 16; x++)
			expected[y][x] = color_brush_pixel(x % 8, y);
	}
	surface_check("GMC_BYTE_PIX_ORDER = 1: 8 rows of 8 16-bit pixels, copied as stored, repeating every 8 pixels");
	color_brush_fill(0);
	for (uint32_t y = 0; y < 8; y++) {
		for (uint32_t x = 0; x < 16; x++) {
			uint16_t pixel = color_brush_pixel(x % 8, y);
			expected[y][x] = reverse_bits(pixel) | (reverse_bits(pixel >> 8) << 8);
		}
	}
	surface_check("GMC_BYTE_PIX_ORDER = 0 reverses the bit order inside each byte of a colour brush pixel");
}

static void compare_row_wait_read(uint16_t *pixels) {
	test_check("engine becomes idle", engine_wait_idle());
	uint32_t low = ati_read(SURFACE);
	uint32_t high = ati_read(SURFACE + 4);
	pixels[0] = low;
	pixels[1] = low >> 16;
	pixels[2] = high;
	pixels[3] = high >> 16;
}

static void color_compare_copy(
	uint32_t cntl,
	uint16_t source_key,
	uint16_t destination_key,
	uint16_t mask,
	const uint16_t *source,
	const uint16_t *destination,
	uint16_t *result
) {
	pixels_write(SOURCE, source, 4);
	pixels_write(SURFACE, destination, 4);
	ati_mm_write(W218X_SRC_OFFSET, SOURCE);
	ati_mm_write(W218X_SRC_PITCH, PITCH);
	ati_mm_write(W218X_DST_OFFSET, SURFACE);
	ati_mm_write(W218X_DST_PITCH, PITCH);
	ati_mm_write(W218X_DP_GUI_MASTER_CNTL, GMC_SRCCOPY_16BPP & ~W218X_DP_GUI_MASTER_CNTL_GMC_CLR_CMP_FCN_DIS);
	ati_mm_write(W218X_DP_CNTL, DP_CNTL_POSITIVE_X_Y);
	ati_mm_write(W218X_CLR_CMP_CNTL, cntl);
	ati_mm_write(W218X_CLR_CMP_CLR_SRC, source_key);
	ati_mm_write(W218X_CLR_CMP_CLR_DST, destination_key);
	ati_mm_write(W218X_CLR_CMP_MSK, mask);
	ati_mm_write(W218X_SRC_X_Y, 0);
	ati_mm_write(W218X_DST_X_Y, 0);
	ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(4, 1));
	compare_row_wait_read(result);
}

static void color_compare_fill(uint32_t cntl, uint16_t *result) {
	pixels_write(SURFACE, COMBINED_DESTINATION, 4);
	ati_mm_write(W218X_DST_OFFSET, SURFACE);
	ati_mm_write(W218X_DST_PITCH, PITCH);
	ati_mm_write(W218X_DP_GUI_MASTER_CNTL, GMC_SOLID_FILL_16BPP & ~W218X_DP_GUI_MASTER_CNTL_GMC_CLR_CMP_FCN_DIS);
	ati_mm_write(W218X_DP_CNTL, DP_CNTL_POSITIVE_X_Y);
	ati_mm_write(W218X_DP_BRUSH_FRGD_CLR, BRUSH_FRGD);
	ati_mm_write(W218X_DP_MIX, DP_MIX_PATCOPY);
	ati_mm_write(W218X_CLR_CMP_CNTL, cntl);
	ati_mm_write(W218X_CLR_CMP_CLR_SRC, BRUSH_FRGD);
	ati_mm_write(W218X_CLR_CMP_CLR_DST, 0x3333);
	ati_mm_write(W218X_CLR_CMP_MSK, 0xFFFF);
	ati_mm_write(W218X_DST_X_Y, 0);
	ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(4, 1));
	compare_row_wait_read(result);
}

void test_color_compare_8bpp(void) {
	test_category("Colour compare on 8 bpp grey");
	for (uint32_t i = 0; i < ARRAY_SIZE(GREY_COMPARE_CASES); i++) {
		const struct grey_compare_case *c = &GREY_COMPARE_CASES[i];
		pixels_write(SOURCE, GREY_COMPARE_SOURCE, ARRAY_SIZE(GREY_COMPARE_SOURCE));
		pixels_write(SURFACE, GREY_COMPARE_DESTINATION, ARRAY_SIZE(GREY_COMPARE_DESTINATION));
		ati_mm_write(W218X_SRC_OFFSET, SOURCE);
		ati_mm_write(W218X_SRC_PITCH, PITCH * sizeof(uint16_t));
		ati_mm_write(W218X_DST_OFFSET, SURFACE);
		ati_mm_write(W218X_DST_PITCH, PITCH * sizeof(uint16_t));
		uint32_t gmc = (GMC_SRCCOPY_16BPP &
			~(W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE | W218X_DP_GUI_MASTER_CNTL_GMC_CLR_CMP_FCN_DIS)) |
			W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE_8BPP;
		ati_mm_write(W218X_DP_GUI_MASTER_CNTL, gmc);
		ati_mm_write(W218X_DP_CNTL, DP_CNTL_POSITIVE_X_Y);
		ati_mm_write(W218X_CLR_CMP_CNTL, c->clr_cmp_cntl);
		ati_mm_write(W218X_CLR_CMP_CLR_SRC, 0x2211);
		ati_mm_write(W218X_CLR_CMP_MSK, 0xFFFF);
		ati_mm_write(W218X_SRC_X_Y, 0);
		ati_mm_write(W218X_DST_X_Y, 0);
		ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(sizeof(GREY_COMPARE_SOURCE), 1));
		uint16_t actual[4];
		compare_row_wait_read(actual);
		test_eq_memory(c->name, c->expected, actual, sizeof(actual));
	}
	ati_mm_write(W218X_CLR_CMP_CNTL, 0);
}

void test_hilite(void) {
	test_category("CLR_CMP_SRC_HILITE (AhiDrawSwapBlt)");
	uint16_t source_key = HILITE_PIXELS[0];
	uint16_t destination_key = HILITE_PIXELS[1];
	for (uint32_t i = 0; i < ARRAY_SIZE(HILITE_CASES); i++) {
		const struct hilite_case *c = &HILITE_CASES[i];
		pixels_write(SURFACE, HILITE_PIXELS, 4);
		ati_mm_write(W218X_SRC_OFFSET, SURFACE);
		ati_mm_write(W218X_SRC_PITCH, PITCH);
		ati_mm_write(W218X_DST_OFFSET, SURFACE);
		ati_mm_write(W218X_DST_PITCH, PITCH);
		uint32_t replaced = W218X_DP_GUI_MASTER_CNTL_GMC_ROP3 | W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE |
			W218X_DP_GUI_MASTER_CNTL_GMC_CLR_CMP_FCN_DIS;
		uint32_t gmc = (GMC_SRCCOPY_16BPP & ~replaced) |
			(ROP3_PATCOPY << W218X_DP_GUI_MASTER_CNTL_GMC_ROP3_SHIFT) |
			W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE_SOLIDCOLOR;
		ati_mm_write(W218X_DP_GUI_MASTER_CNTL, gmc);
		ati_mm_write(W218X_DP_MIX,
			(ROP3_PATCOPY << W218X_DP_MIX_DP_ROP3_SHIFT) | W218X_DP_MIX_DP_SRC_SOURCE_MEM_RECTANGULAR);
		ati_mm_write(W218X_DP_CNTL, DP_CNTL_POSITIVE_X_Y);
		ati_mm_write(W218X_DP_BRUSH_FRGD_CLR, HILITE_FRGD);
		ati_mm_write(W218X_DP_BRUSH_BKGD_CLR, HILITE_BKGD);
		ati_mm_write(W218X_CLR_CMP_CNTL, W218X_CLR_CMP_CNTL_CLR_CMP_SRC_HILITE | c->clr_cmp_cntl);
		ati_mm_write(W218X_CLR_CMP_CLR_SRC, source_key);
		ati_mm_write(W218X_CLR_CMP_CLR_DST, destination_key);
		ati_mm_write(W218X_CLR_CMP_MSK, 0xFFFF);
		ati_mm_write(W218X_SRC_X_Y, 0);
		ati_mm_write(W218X_DST_X_Y, 0);
		ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(4, 1));
		uint16_t actual[4];
		compare_row_wait_read(actual);
		test_eq_memory(c->name, c->expected, actual, sizeof(actual));
	}
	ati_mm_write(W218X_CLR_CMP_CNTL, 0);
}

static bool pen_bit(uint32_t index) {
	uint8_t byte = PEN_PATTERN >> ((index % PEN_LENGTH / 8) * 8);
	return (byte << (index % 8)) & 0x80;
}

static bool pen_row_matches(uint32_t y, uint32_t phase, uint16_t background) {
	for (uint32_t x = PEN_FILL_X; x < PITCH; x++) {
		uint16_t pixel = pen_bit(phase + x - PEN_FILL_X) ? BRUSH_FRGD : background;
		if (image[y][x] != pixel)
			return false;
	}
	return true;
}

void test_pen(void) {
	test_category("32x1 mono pen");
	static const uint32_t TYPES[] = {
		W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE_32x1MONOOPA,
		W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE_32x1MONOTRA,
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(TYPES); i++) {
		bool transparent = TYPES[i] == W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE_32x1MONOTRA;
		uint16_t background = transparent ? BRUSH_UNTOUCHED : BRUSH_BKGD;
		surface_fill(SURFACE, BRUSH_UNTOUCHED);
		ati_write32(BRUSH_PATTERN, PEN_PATTERN);
		ati_mm_write(W218X_DST_OFFSET, SURFACE);
		ati_mm_write(W218X_DST_PITCH, PITCH);
		ati_mm_write(W218X_BRUSH_OFFSET, BRUSH_PATTERN);
		ati_mm_write(W218X_BRUSH_Y_X, 0);
		uint32_t gmc = (GMC_SOLID_FILL_16BPP & ~W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE) | TYPES[i];
		ati_mm_write(W218X_DP_GUI_MASTER_CNTL, gmc);
		ati_mm_write(W218X_DP_CNTL, DP_CNTL_POSITIVE_X_Y);
		ati_mm_write(W218X_DP_BRUSH_FRGD_CLR, BRUSH_FRGD);
		ati_mm_write(W218X_DP_BRUSH_BKGD_CLR, BRUSH_BKGD);
		ati_mm_write(W218X_DP_MIX, DP_MIX_PATCOPY);
		ati_mm_write(W218X_DST_X_Y, ati_2d_dst_position(PEN_FILL_X, 0));
		ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(PITCH - PEN_FILL_X, 2));
		test_check("engine becomes idle", engine_wait_idle());
		surface_read(SURFACE, image);

		uint32_t phase = PEN_LENGTH;
		for (uint32_t p = 0; p < PEN_LENGTH && phase == PEN_LENGTH; p++) {
			if (pen_row_matches(0, p, background))
				phase = p;
		}
		printf("# pen type %lu: first row starts at pen bit %lu\n",
			TYPES[i] >> W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE_SHIFT, phase);
		test_check(transparent ? "transparent pen: background pixels stay untouched" :
			"opaque pen: one bit per pixel, bytes in little-endian order, MSB first", phase < PEN_LENGTH);
		test_check("second row continues the pen where the first row ended",
			pen_row_matches(1, phase + PITCH - PEN_FILL_X, background));
	}
}

void test_pen_lines(void) {
	test_category("32x1 mono pen in lines (AhiDrawLine)");
	ati_write32(BRUSH_PATTERN, PEN_PATTERN);
	uint32_t gmc = (GMC_SOLID_FILL_16BPP & ~W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE) |
		W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE_32x1MONOOPA;
	for (uint32_t i = 0; i < ARRAY_SIZE(PEN_LINE_CASES); i++) {
		const struct pen_line_case *c = &PEN_LINE_CASES[i];
		surface_fill(SURFACE, BRUSH_UNTOUCHED);
		configure_solid(gmc, BRUSH_FRGD);
		pm4_reg_write(W218X_DP_BRUSH_BKGD_CLR, BRUSH_BKGD);
		pm4_reg_write(W218X_BRUSH_OFFSET, BRUSH_PATTERN);
		pm4_reg_write(W218X_BRUSH_Y_X, c->brush_y_x);
		pm4_packet_put(c->opcode, c->points, c->count);
		test_check("packet completes", cp_ring_commit(TIMEOUT_US));
		uint32_t pen_index = c->brush_y_x & W218X_BRUSH_Y_X_BRUSH_X;
		for (uint32_t n = 1; n < c->count; n++) {
			uint32_t x = c->points[n - 1] & 0xFFFF;
			uint32_t y = c->points[n - 1] >> 16;
			uint32_t end_x = c->points[n] & 0xFFFF;
			uint32_t end_y = c->points[n] >> 16;
			while (x != end_x || y != end_y) {
				expected[y][x] = pen_bit(pen_index++) ? BRUSH_FRGD : BRUSH_BKGD;
				x += x < end_x;
				y += y < end_y;
			}
		}
		surface_check(c->name);
	}
}

void test_source_trajectories(void) {
	test_category("Source trajectories");
	uint16_t source[ROWS][PITCH];
	gradient_source_write(source);
	surface_fill(SURFACE, BRUSH_UNTOUCHED);
	ati_mm_write(W218X_SRC_OFFSET, SOURCE);
	ati_mm_write(W218X_SRC_PITCH, PITCH);
	ati_mm_write(W218X_DST_OFFSET, SURFACE);
	ati_mm_write(W218X_DST_PITCH, PITCH);
	uint32_t gmc = (GMC_SRCCOPY_16BPP & ~W218X_DP_GUI_MASTER_CNTL_GMC_DP_SRC_SOURCE) |
		W218X_DP_GUI_MASTER_CNTL_GMC_DP_SRC_SOURCE_MEM_LINEAR;
	ati_mm_write(W218X_DP_GUI_MASTER_CNTL, gmc);
	ati_mm_write(W218X_DP_CNTL, DP_CNTL_POSITIVE_X_Y);
	ati_mm_write(W218X_SRC_X_Y, 0);
	ati_mm_write(W218X_DST_X_Y, ati_2d_dst_position(1, 1));
	ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(4, 3));
	test_check("engine becomes idle", engine_wait_idle());
	for (uint32_t y = 0; y < 3; y++) {
		for (uint32_t x = 0; x < 4; x++)
			expected[1 + y][1 + x] = source[0][y * 4 + x];
	}
	surface_check("DP_SRC_MEM_LINEAR: source rows follow each other without SRC_PITCH");

	surface_fill(SURFACE, BRUSH_UNTOUCHED);
	gmc = (GMC_MONO_SRCCOPY & ~W218X_DP_GUI_MASTER_CNTL_GMC_DP_SRC_SOURCE) |
		W218X_DP_GUI_MASTER_CNTL_GMC_DP_SRC_SOURCE_HOSTDATA_BYTE;
	ati_mm_write(W218X_DP_GUI_MASTER_CNTL, gmc);
	ati_mm_write(W218X_DP_SRC_FRGD_CLR, BRUSH_FRGD);
	ati_mm_write(W218X_DP_SRC_BKGD_CLR, BRUSH_BKGD);
	ati_mm_write(W218X_DST_X_Y, ati_2d_dst_position(1, 1));
	ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(5, 3));
	static const uint8_t ROW_BYTES[3] = { 0xF8, 0xA8, 0x88 };
	ati_mm_write(W218X_HOST_DATA_LAST, ROW_BYTES[0] | (ROW_BYTES[1] << 8) | (ROW_BYTES[2] << 16));
	test_check("engine becomes idle", engine_wait_idle());
	for (uint32_t y = 0; y < 3; y++) {
		for (uint32_t x = 0; x < 5; x++)
			expected[1 + y][1 + x] = ((ROW_BYTES[y] << x) & 0x80) ? BRUSH_FRGD : BRUSH_BKGD;
	}
	surface_check("DP_SRC_HOSTDATA_BYTE: each mono row starts with a new host data byte");
}

void test_source_datatypes(void) {
	test_category("Source datatypes");
	static const uint32_t TYPES[] = {
		W218X_DP_GUI_MASTER_CNTL_GMC_SRC_DATATYPE_SOLID_COLOR_BLT,
		W218X_DP_GUI_MASTER_CNTL_GMC_SRC_DATATYPE_4BPP,
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(TYPES); i++) {
		surface_fill(SURFACE, BRUSH_UNTOUCHED);
		ati_write32(SOURCE, 0x76543210);
		ati_write32(SOURCE + 4, 0xFEDCBA98);
		ati_mm_write(W218X_SRC_OFFSET, SOURCE);
		ati_mm_write(W218X_SRC_PITCH, PITCH);
		ati_mm_write(W218X_DST_OFFSET, SURFACE);
		ati_mm_write(W218X_DST_PITCH, PITCH);
		uint32_t gmc = (GMC_SRCCOPY_16BPP & ~W218X_DP_GUI_MASTER_CNTL_GMC_SRC_DATATYPE) | TYPES[i];
		ati_mm_write(W218X_DP_GUI_MASTER_CNTL, gmc);
		ati_mm_write(W218X_DP_CNTL, DP_CNTL_POSITIVE_X_Y);
		ati_mm_write(W218X_DP_SRC_FRGD_CLR, BRUSH_FRGD);
		ati_mm_write(W218X_SRC_X_Y, 0);
		ati_mm_write(W218X_DST_X_Y, 0);
		ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(16, 1));
		test_check("engine becomes idle", engine_wait_idle());
		bool solid = TYPES[i] == W218X_DP_GUI_MASTER_CNTL_GMC_SRC_DATATYPE_SOLID_COLOR_BLT;
		for (uint32_t x = 0; x < 16; x++)
			expected[0][x] = solid ? BRUSH_FRGD : GREY_4BPP[x];
		surface_check(solid ? "DP_SRC_SOLID_COLOR_BLT copies DP_SRC_FRGD_CLR into every pixel" :
			"DP_SRC_4BPP: low nibble first, each level replicated into a grey RGB565 pixel");
	}
}

void test_color_compare(void) {
	test_category("Colour compare");
	uint16_t actual[4];
	ati_mm_write(W218X_DP_SRC_FRGD_CLR, 0x0F00);
	for (uint32_t i = 0; i < ARRAY_SIZE(COLOR_COMPARE_CASES); i++) {
		const struct color_compare_case *c = &COLOR_COMPARE_CASES[i];
		color_compare_copy(c->clr_cmp_cntl, c->key, c->key, 0xFFFF, COMPARE_SOURCE, COMPARE_DESTINATION, actual);
		test_eq_memory(c->name, c->expected, actual, sizeof(actual));
	}
	for (uint32_t i = 0; i < ARRAY_SIZE(MASKED_COMPARE_CASES); i++) {
		const struct masked_compare_case *c = &MASKED_COMPARE_CASES[i];
		uint32_t cntl = W218X_CLR_CMP_CNTL_CLR_CMP_SRC_SRC | W218X_CLR_CMP_CNTL_CLR_CMP_FCN_SRC_DRAWONEQ;
		color_compare_copy(cntl, c->key, c->key, c->mask, COMPARE_SOURCE, COMPARE_DESTINATION, actual);
		test_eq_memory(c->name, c->expected, actual, sizeof(actual));
	}
	for (uint32_t i = 0; i < ARRAY_SIZE(COMBINED_COMPARE_CASES); i++) {
		const struct combined_compare_case *c = &COMBINED_COMPARE_CASES[i];
		color_compare_copy(c->clr_cmp_cntl, 0x5555, 0x3333, 0xFFFF, COMBINED_SOURCE, COMBINED_DESTINATION, actual);
		test_eq_memory(c->name, c->expected, actual, sizeof(actual));
	}
	for (uint32_t i = 0; i < ARRAY_SIZE(FILL_COMPARE_CASES); i++) {
		const struct combined_compare_case *c = &FILL_COMPARE_CASES[i];
		color_compare_fill(c->clr_cmp_cntl, actual);
		test_eq_memory(c->name, c->expected, actual, sizeof(actual));
	}
	ati_mm_write(W218X_CLR_CMP_CNTL, 0);
}

static void brush_fill(uint32_t type, uint32_t origin_x, uint32_t origin_y) {
	surface_fill(SURFACE, BRUSH_UNTOUCHED);
	for (uint32_t row = 0; row < 8; row++)
		ati_write32(BRUSH_PATTERN + row * 4, 0xA5A5A500U | BRUSH_ROWS[row]);
	ati_mm_write(W218X_DST_OFFSET, SURFACE);
	ati_mm_write(W218X_DST_PITCH, PITCH);
	ati_mm_write(W218X_BRUSH_OFFSET, BRUSH_PATTERN);
	ati_mm_write(W218X_BRUSH_Y_X,
		(origin_x << W218X_BRUSH_Y_X_BRUSH_X_SHIFT) | (origin_y << W218X_BRUSH_Y_X_BRUSH_Y_SHIFT));
	uint32_t gmc = (GMC_SOLID_FILL_16BPP & ~W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE) | type;
	ati_mm_write(W218X_DP_GUI_MASTER_CNTL, gmc);
	ati_mm_write(W218X_DP_CNTL, DP_CNTL_POSITIVE_X_Y);
	ati_mm_write(W218X_DP_BRUSH_FRGD_CLR, BRUSH_FRGD);
	ati_mm_write(W218X_DP_BRUSH_BKGD_CLR, BRUSH_BKGD);
	ati_mm_write(W218X_DP_MIX, DP_MIX_PATCOPY);
	ati_mm_write(W218X_DST_X_Y, 0);
	ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(16, 8));
	test_check("engine becomes idle", engine_wait_idle());
}

static void expect_brush(bool transparent, bool is_lsb_first, uint32_t origin_x, uint32_t origin_y) {
	for (uint32_t y = 0; y < 8; y++) {
		for (uint32_t x = 0; x < 16; x++) {
			uint8_t row = BRUSH_ROWS[(y + origin_y) % 8];
			uint32_t column = (x + origin_x) % 8;
			bool set = (row >> (is_lsb_first ? column : 7 - column)) & 1;
			if (set) {
				expected[y][x] = BRUSH_FRGD;
			} else {
				expected[y][x] = transparent ? BRUSH_UNTOUCHED : BRUSH_BKGD;
			}
		}
	}
}

void test_brush(void) {
	test_category("8x8 mono brush");
	brush_fill(W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE_8x8MONOOPA, 0, 0);
	expect_brush(false, false, 0, 0);
	surface_check("opaque brush: one dword per row, low byte MSB first, frgd/bkgd colours, repeats every 8 pixels");
	brush_fill(W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE_8x8MONOTRA, 0, 0);
	expect_brush(true, false, 0, 0);
	surface_check("transparent brush leaves background pixels untouched");
	brush_fill(W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE_8x8MONOOPA, 3, 2);
	expect_brush(false, false, 3, 2);
	surface_check("BRUSH_Y_X shifts the pattern origin");
	brush_fill(W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE_8x8MONOOPA |
		W218X_DP_GUI_MASTER_CNTL_GMC_BYTE_PIX_ORDER, 0, 0);
	expect_brush(false, true, 0, 0);
	surface_check("GMC_BYTE_PIX_ORDER = 1: LSB first");
}

void test_pm4_trans_bitblt(void) {
	test_category("PM4 TRANS_BITBLT (AhiDrawTransBlt)");
	pixels_write(SOURCE, COMPARE_SOURCE, 4);
	pixels_write(SURFACE, COMPARE_DESTINATION, 4);
	pm4_reg_write(W218X_SRC_OFFSET, SOURCE);
	pm4_reg_write(W218X_SRC_PITCH, PITCH);
	pm4_reg_write(W218X_DST_OFFSET, SURFACE);
	pm4_reg_write(W218X_DST_PITCH, PITCH);
	pm4_reg_write(W218X_DP_GUI_MASTER_CNTL, GMC_SRCCOPY_16BPP & ~W218X_DP_GUI_MASTER_CNTL_GMC_CLR_CMP_FCN_DIS);
	pm4_reg_write(W218X_DP_CNTL, DP_CNTL_POSITIVE_X_Y);
	pm4_reg_write(W218X_CLR_CMP_MSK, 0xFFFF);
	pm4_reg_write(W218X_CLR_CMP_CLR_SRC, 0);
	static const uint32_t BODY[] = {
		W218X_CLR_CMP_CNTL_CLR_CMP_SRC_SRC |
			W218X_CLR_CMP_CNTL_CLR_CMP_FCN_SRC_DRAWONNEQ,
		0x5555,
		0x3333,
		0,
		0,
		(4 << 16) | 1,
	};
	pm4_packet_put(PM4_TRANS_BITBLT, BODY, ARRAY_SIZE(BODY));
	test_check("packet completes", cp_ring_commit(TIMEOUT_US));
	uint16_t actual[4];
	compare_row_wait_read(actual);
	static const uint16_t DRAWN_ON_NOT_EQUAL[4] = { 0x1111, 0x0005, 0x0007, 0x5555 };
	test_eq_memory("CLR_CMP_CNTL, CLR_CMP_CLR_SRC, CLR_CMP_CLR_DST, SRC_X_Y, DST_X_Y, DST_WIDTH_HEIGHT",
		DRAWN_ON_NOT_EQUAL, actual, sizeof(actual));
	ati_mm_write(W218X_CLR_CMP_CNTL, 0);
}
