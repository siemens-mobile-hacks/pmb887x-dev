#include <pmb887x.h>
#include <string.h>

#include "ati/2d/2d.h"
#include "test.h"

struct mono_blit_case {
	const char *name;
	uint32_t pitch;
	uint32_t src_x;
	uint32_t src_y;
	uint32_t src_datatype;
	uint32_t gmc_extra;
};

struct blit_rect {
	uint32_t src_x;
	uint32_t src_y;
	uint32_t dst_x;
	uint32_t dst_y;
	uint32_t width;
	uint32_t height;
};

struct overlap_blit_case {
	const char *name;
	struct blit_rect rect;
};

struct smalltext_glyph {
	uint8_t dx;
	uint8_t dy;
	uint8_t width;
	uint8_t height;
	uint32_t data[2];
};

static const struct overlap_blit_case OVERLAP_BLIT_CASES[] = {
	{ "destination below and right of the source: the packet reverses both directions", { 2, 1, 5, 3, 10, 4 } },
	{ "destination above and left of the source: the packet copies forward", { 6, 4, 1, 1, 12, 3 } },
};

static const struct smalltext_glyph SMALLTEXT_GLYPHS[] = {
	{ 2, 1, 8, 3, { 0x003C81F0 } },
	{ 9, 2, 5, 4, { 0x00505DDC } },
	{ 5, 4, 12, 4, { 0x8001C003, 0x0000F00F } },
};

void test_pm4_hostdata_blt(void) {
	test_category("PM4 HOSTDATA_BLT");
	surface_fill(SURFACE, BRUSH_UNTOUCHED);
	pm4_reg_write(W218X_DST_OFFSET, SURFACE);
	pm4_reg_write(W218X_DST_PITCH, PITCH);
	pm4_reg_write(W218X_DP_GUI_MASTER_CNTL, GMC_MONO_SRCCOPY);
	pm4_reg_write(W218X_DP_CNTL, DP_CNTL_POSITIVE_X_Y);
	static const uint32_t BODY[] = {
		BRUSH_FRGD,
		BRUSH_BKGD,
		(2 << 16) | 3,
		(4 << 16) | 16,
		2,
		0x8001C003,
		0xF00F0FF0,
	};
	pm4_packet_put(PM4_HOSTDATA_BLT, BODY, ARRAY_SIZE(BODY));
	test_check("packet completes", cp_ring_commit(TIMEOUT_US));
	static const uint16_t ROWS_MSB_FIRST[] = { 0x03C0, 0x0180, 0xF00F, 0x0FF0 };
	for (uint32_t y = 0; y < 4; y++) {
		for (uint32_t x = 0; x < 16; x++)
			expected[2 + y][3 + x] = ((ROWS_MSB_FIRST[y] << x) & 0x8000) ? BRUSH_FRGD : BRUSH_BKGD;
	}
	surface_check("colours, DST_Y_X (Y in bits 31:16), DST_HEIGHT_WIDTH and two host dwords");
}

void test_pm4_set_scissors(void) {
	test_category("PM4 SET_SCISSORS");
	surface_fill(SURFACE, 0);
	configure_solid(GMC_SOLID_FILL_16BPP | W218X_DP_GUI_MASTER_CNTL_GMC_DST_CLIPPING, 0x7777);
	static const uint32_t SCISSORS[] = { (1 << 16) | 3, (4 << 16) | 12 };
	pm4_packet_put(PM4_SET_SCISSORS, SCISSORS, ARRAY_SIZE(SCISSORS));
	static const uint32_t BIG[] = { (0 << 16) | 0, (16 << 16) | 8 };
	test_check("PAINT_MULTI completes", paint_multi(BIG, 1));
	expect_rect(3, 1, 9, 3, 0x7777);
	surface_check("SC_TOP_LEFT and SC_BOTTOM_RIGHT from the packet clip the fill");
}

void test_pm4_paint(void) {
	test_category("PM4 PAINT");
	surface_fill(SURFACE, 0);
	configure_solid(GMC_SOLID_FILL_16BPP, 0x7777);
	static const uint32_t CORNERS[] = {
		(1 << 16) | 1, (3 << 16) | 5,
		(2 << 16) | 8, (7 << 16) | 20,
	};
	pm4_packet_put(PM4_PAINT, CORNERS, ARRAY_SIZE(CORNERS));
	test_check("packet completes", cp_ring_commit(TIMEOUT_US));
	expect_rect(1, 1, 4, 2, 0x7777);
	expect_rect(8, 2, 12, 5, 0x7777);
	surface_check("each rectangle: top-left and exclusive bottom-right corner, Y in bits 31:16");
	static const uint32_t NEGATIVE[] = {
		(0 << 16) | 28, (6 << 16) | 24,
		(6 << 16) | 22, (2 << 16) | 26,
	};
	pm4_packet_put(PM4_PAINT, NEGATIVE, ARRAY_SIZE(NEGATIVE));
	test_check("packet completes", cp_ring_commit(TIMEOUT_US));
	surface_check("a negative width or height skips the rectangle");
}

void test_pm4_bitblt(void) {
	test_category("PM4 BITBLT");
	for (uint32_t i = 0; i < ARRAY_SIZE(OVERLAP_BLIT_CASES); i++) {
		const struct overlap_blit_case *c = &OVERLAP_BLIT_CASES[i];
		const struct blit_rect *r = &c->rect;
		uint16_t source[ROWS][PITCH];
		gradient_source_write(source);
		surface_write(SURFACE, source);
		memcpy(expected, source, sizeof(expected));
		pm4_reg_write(W218X_SRC_OFFSET, SURFACE);
		pm4_reg_write(W218X_SRC_PITCH, PITCH);
		pm4_reg_write(W218X_DST_OFFSET, SURFACE);
		pm4_reg_write(W218X_DST_PITCH, PITCH);
		pm4_reg_write(W218X_DP_GUI_MASTER_CNTL, GMC_SRCCOPY_16BPP);
		pm4_reg_write(W218X_DP_CNTL, DP_CNTL_POSITIVE_X_Y);
		const uint32_t body[] = {
			(r->src_x << 16) | r->src_y,
			(r->dst_x << 16) | r->dst_y,
			(r->width << 16) | r->height,
		};
		pm4_packet_put(PM4_BITBLT, body, ARRAY_SIZE(body));
		test_check("packet completes", cp_ring_commit(TIMEOUT_US));
		for (uint32_t y = 0; y < r->height; y++) {
			for (uint32_t x = 0; x < r->width; x++)
				expected[r->dst_y + y][r->dst_x + x] = source[r->src_y + y][r->src_x + x];
		}
		surface_check(c->name);
	}
}

static bool host_data_bit(const uint32_t *data, uint32_t index) {
	uint32_t bit = (index % 32 / 8) * 8 + 7 - (index % 8);
	return (data[index / 32] >> bit) & 1;
}

void test_pm4_smalltext(void) {
	test_category("PM4 SMALLTEXT (AhiDrawChar)");
	surface_fill(SURFACE, BRUSH_UNTOUCHED);
	pm4_reg_write(W218X_DST_OFFSET, SURFACE);
	pm4_reg_write(W218X_DST_PITCH, PITCH);
	pm4_reg_write(W218X_DP_GUI_MASTER_CNTL, GMC_MONO_SRCCOPY);
	pm4_reg_write(W218X_DP_CNTL, DP_CNTL_POSITIVE_X_Y);
	pm4_reg_write(W218X_DP_SRC_FRGD_CLR, 0);
	pm4_reg_write(W218X_DP_SRC_BKGD_CLR, BRUSH_BKGD);
	uint32_t packet_size = 2;
	for (uint32_t i = 0; i < ARRAY_SIZE(SMALLTEXT_GLYPHS); i++) {
		const struct smalltext_glyph *g = &SMALLTEXT_GLYPHS[i];
		packet_size += 1 + (g->width * g->height + 31) / 32;
	}
	uint32_t origin_x = 1;
	uint32_t origin_y = 4;
	cp_ring_put(cp_type3(PM4_SMALLTEXT, packet_size));
	cp_ring_put(BRUSH_FRGD);
	cp_ring_put((origin_y << 16) | origin_x);
	uint32_t x = origin_x;
	for (uint32_t i = 0; i < ARRAY_SIZE(SMALLTEXT_GLYPHS); i++) {
		const struct smalltext_glyph *g = &SMALLTEXT_GLYPHS[i];
		uint32_t pixels = g->width * g->height;
		cp_ring_put(g->dx | (g->dy << 8) | (g->width << 16) | ((uint32_t) g->height << 24));
		for (uint32_t n = 0; n < (pixels + 31) / 32; n++)
			cp_ring_put(g->data[n]);
		x += g->dx;
		uint32_t y = origin_y - g->dy;
		for (uint32_t p = 0; p < pixels; p++)
			expected[y + p / g->width][x + p % g->width] = host_data_bit(g->data, p) ? BRUSH_FRGD : BRUSH_BKGD;
	}
	test_check("packet completes", cp_ring_commit(TIMEOUT_US));
	surface_check("foreground colour, origin, then per glyph X += dx and Y = origin - dy, rows packed MSB first");
}

void test_pm4_polyscanlines(void) {
	test_category("PM4 POLYSCANLINES");
	surface_fill(SURFACE, 0);
	configure_solid(GMC_SOLID_FILL_16BPP, 0x7777);
	static const uint32_t BODY[] = {
		0,
		2, (1 << 16) | 1, (6 << 16) | 2, (20 << 16) | 15,
		1, (3 << 16) | 4, (12 << 16) | 8,
	};
	pm4_packet_put(PM4_POLYSCANLINES, BODY, ARRAY_SIZE(BODY));
	test_check("packet completes", cp_ring_commit(TIMEOUT_US));
	expect_rect(2, 1, 4, 1, 0x7777);
	expect_rect(15, 1, 5, 1, 0x7777);
	expect_rect(8, 4, 4, 3, 0x7777);
	surface_check("groups of span count, DST_HEIGHT_Y and spans with the exclusive X2 in bits 31:16");
	static const uint32_t NEXT_SCAN[] = { (2 << 16) | 5, (4 << 16) | 0, (31 << 16) | 22, (19 << 16) | 17 };
	pm4_packet_put(PM4_PLY_NEXTSCAN, NEXT_SCAN, ARRAY_SIZE(NEXT_SCAN));
	test_check("packet completes", cp_ring_commit(TIMEOUT_US));
	expect_rect(0, 5, 4, 2, 0x7777);
	expect_rect(22, 5, 9, 2, 0x7777);
	expect_rect(17, 5, 2, 2, 0x7777);
	surface_check("PLY_NEXTSCAN after POLYSCANLINES: DST_HEIGHT_Y, then every dword is a span");
}

void test_pm4_bitblt_multi(void) {
	test_category("PM4 BITBLT_MULTI");
	static const struct blit_rect RECTS[] = {
		{ 2, 1, 10, 3, 4, 3 },
		{ 20, 5, 0, 0, 3, 2 },
	};
	uint16_t source[ROWS][PITCH];
	gradient_source_write(source);
	surface_fill(SURFACE, BRUSH_UNTOUCHED);
	pm4_reg_write(W218X_SRC_OFFSET, SOURCE);
	pm4_reg_write(W218X_SRC_PITCH, PITCH);
	pm4_reg_write(W218X_DST_OFFSET, SURFACE);
	pm4_reg_write(W218X_DST_PITCH, PITCH);
	pm4_reg_write(W218X_DP_GUI_MASTER_CNTL, GMC_SRCCOPY_16BPP);
	pm4_reg_write(W218X_DP_CNTL, DP_CNTL_POSITIVE_X_Y);
	cp_ring_put(cp_type3(PM4_BITBLT_MULTI, ARRAY_SIZE(RECTS) * 3));
	for (uint32_t i = 0; i < ARRAY_SIZE(RECTS); i++) {
		const struct blit_rect *r = &RECTS[i];
		cp_ring_put((r->src_x << 16) | r->src_y);
		cp_ring_put((r->dst_x << 16) | r->dst_y);
		cp_ring_put((r->width << 16) | r->height);
		for (uint32_t y = 0; y < r->height; y++) {
			for (uint32_t x = 0; x < r->width; x++)
				expected[r->dst_y + y][r->dst_x + x] = source[r->src_y + y][r->src_x + x];
		}
	}
	test_check("packet completes", cp_ring_commit(TIMEOUT_US));
	surface_check("each rectangle: SRC_X_Y, DST_X_Y, DST_WIDTH_HEIGHT with X in bits 31:16");
}

void test_pm4_mono_bitblt_multi(void) {
	test_category("PM4 monochrome BITBLT_MULTI");
	static const struct mono_blit_case CASES[] = {
		{ "opaque, pitch 32: 4 bytes per row, bit 0 of each byte leftmost",
			32, 0, 0, W218X_DP_GUI_MASTER_CNTL_GMC_SRC_DATATYPE_1BPP_OPA, 0 },
		{ "opaque, pitch 64 from (8, 1): 8 bytes per row, X in pixels",
			64, 8, 1, W218X_DP_GUI_MASTER_CNTL_GMC_SRC_DATATYPE_1BPP_OPA, 0 },
		{ "transparent: background pixels stay untouched",
			32, 0, 0, W218X_DP_GUI_MASTER_CNTL_GMC_SRC_DATATYPE_1BPP_TRA, 0 },
		{ "GMC_BYTE_PIX_ORDER does not change the bit order of a memory source",
			32, 0, 0, W218X_DP_GUI_MASTER_CNTL_GMC_SRC_DATATYPE_1BPP_OPA, W218X_DP_GUI_MASTER_CNTL_GMC_BYTE_PIX_ORDER },
	};
	for (uint32_t i = 0; i < 256; i += 4) {
		uint32_t bytes = i | ((i + 1) << 8) | ((i + 2) << 16) | ((i + 3) << 24);
		ati_write32(SOURCE + i, bytes);
	}
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		const struct mono_blit_case *c = &CASES[i];
		surface_fill(SURFACE, BRUSH_UNTOUCHED);
		uint32_t gmc = (GMC_SRCCOPY_16BPP & ~W218X_DP_GUI_MASTER_CNTL_GMC_SRC_DATATYPE) | c->src_datatype |
			c->gmc_extra;
		pm4_reg_write(W218X_SRC_OFFSET, SOURCE);
		pm4_reg_write(W218X_SRC_PITCH, c->pitch);
		pm4_reg_write(W218X_DST_OFFSET, SURFACE);
		pm4_reg_write(W218X_DST_PITCH, PITCH);
		pm4_reg_write(W218X_DP_GUI_MASTER_CNTL, gmc);
		pm4_reg_write(W218X_DP_CNTL, DP_CNTL_POSITIVE_X_Y);
		pm4_reg_write(W218X_DP_SRC_FRGD_CLR, BRUSH_FRGD);
		pm4_reg_write(W218X_DP_SRC_BKGD_CLR, BRUSH_BKGD);
		const uint32_t body[] = { (c->src_x << 16) | c->src_y, 0, (PITCH << 16) | 3 };
		pm4_packet_put(PM4_MONO_BITBLT_MULTI, body, ARRAY_SIZE(body));
		test_check("packet completes", cp_ring_commit(TIMEOUT_US));
		if (c->gmc_extra & W218X_DP_GUI_MASTER_CNTL_GMC_BYTE_PIX_ORDER) {
			test_check("GMC_BYTE_PIX_ORDER is DP_DATATYPE.DP_BYTE_PIX_ORDER",
				ati_mm_read(W218X_DP_DATATYPE) & W218X_DP_DATATYPE_DP_BYTE_PIX_ORDER);
		}
		for (uint32_t y = 0; y < 3; y++) {
			for (uint32_t x = 0; x < PITCH; x++) {
				uint32_t bit_index = (c->src_y + y) * c->pitch + c->src_x + x;
				uint8_t source_byte = bit_index / 8;
				bool foreground = (source_byte >> (bit_index % 8)) & 1;
				if (foreground) {
					expected[y][x] = BRUSH_FRGD;
				} else if (c->src_datatype == W218X_DP_GUI_MASTER_CNTL_GMC_SRC_DATATYPE_1BPP_OPA) {
					expected[y][x] = BRUSH_BKGD;
				}
			}
		}
		surface_check(c->name);
	}
}
