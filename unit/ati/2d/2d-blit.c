#include <pmb887x.h>
#include <string.h>

#include "ati/2d/2d.h"
#include "test.h"

#define ROTATION_KEY 0xA011U

struct orientation {
	const char *name;
	uint32_t dp_cntl;
};

static const struct orientation ORIENTATIONS[] = {
	{ "0x3F: copy", 0x3F },
	{ "0x3E: destination X reversed (mirror)", 0x3E },
	{ "0x3D: destination Y reversed (flip)", 0x3D },
	{ "0x3C: both destination directions reversed (180 degrees)", 0x3C },
	{ "0x2F: destination major Y (transpose)", 0x2F },
	{ "0x2E: destination major Y, X reversed (90 degrees clockwise)", 0x2E },
	{ "0x2D: destination major Y, Y reversed (90 degrees counter-clockwise)", 0x2D },
	{ "0x2C: destination major Y, both reversed (transverse)", 0x2C },
};

void test_bitblt(void) {
	test_category("BITBLT");
	uint16_t source[ROWS][PITCH];
	gradient_source_write(source);
	surface_fill(SURFACE, 0);
	ati_mm_write(W218X_SRC_OFFSET, SOURCE);
	ati_mm_write(W218X_SRC_PITCH, PITCH);
	ati_mm_write(W218X_DST_OFFSET, SURFACE);
	ati_mm_write(W218X_DST_PITCH, PITCH);
	ati_mm_write(W218X_DP_GUI_MASTER_CNTL, GMC_SRCCOPY_16BPP);
	ati_mm_write(W218X_DP_CNTL, DP_CNTL_POSITIVE_X_Y);
	ati_mm_write(W218X_SRC_X_Y, ati_2d_src_position(2, 1));
	ati_mm_write(W218X_DST_X_Y, ati_2d_dst_position(10, 3));
	ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(4, 3));
	test_check("engine becomes idle", engine_wait_idle());
	for (uint32_t y = 0; y < 3; y++) {
		for (uint32_t x = 0; x < 4; x++)
			expected[3 + y][10 + x] = source[1 + y][2 + x];
	}
	surface_check("SRCCOPY copies the source rectangle");

	surface_write(SURFACE, source);
	memcpy(expected, source, sizeof(expected));
	ati_mm_write(W218X_SRC_OFFSET, SURFACE);
	ati_mm_write(W218X_DP_CNTL, W218X_DP_CNTL_DST_MAJOR_X | W218X_DP_CNTL_SRC_MAJOR_X);
	ati_mm_write(W218X_SRC_X_Y, ati_2d_src_position(2 + 5, 1 + 3));
	ati_mm_write(W218X_DST_X_Y, ati_2d_dst_position(4 + 5, 2 + 3));
	ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(6, 4));
	test_check("engine becomes idle", engine_wait_idle());
	for (int y = 3; y >= 0; y--) {
		for (int x = 5; x >= 0; x--)
			expected[2 + y][4 + x] = expected[1 + y][2 + x];
	}
	surface_check("negative X/Y direction copies an overlapping rectangle from its far corner");
}

void test_source_clipping(void) {
	test_category("Source clipping (AhiDrawClipSrcSet)");
	static const uint32_t SOURCE_ORIGINS[][2] = { { 0, 0 }, { 2, 1 } };
	uint32_t right = 5;
	uint32_t bottom = 2;
	uint16_t source[ROWS][PITCH];
	gradient_source_write(source);
	for (uint32_t i = 0; i < ARRAY_SIZE(SOURCE_ORIGINS); i++) {
		uint32_t src_x = SOURCE_ORIGINS[i][0];
		uint32_t src_y = SOURCE_ORIGINS[i][1];
		surface_fill(SURFACE, BRUSH_UNTOUCHED);
		ati_mm_write(W218X_SRC_OFFSET, SOURCE);
		ati_mm_write(W218X_SRC_PITCH, PITCH);
		ati_mm_write(W218X_DST_OFFSET, SURFACE);
		ati_mm_write(W218X_DST_PITCH, PITCH);
		ati_mm_write(W218X_DP_GUI_MASTER_CNTL, GMC_SRCCOPY_16BPP | W218X_DP_GUI_MASTER_CNTL_GMC_SRC_CLIPPING);
		ati_mm_write(W218X_DP_CNTL, DP_CNTL_POSITIVE_X_Y);
		ati_mm_write(W218X_SRC_SC_BOTTOM_RIGHT,
			(bottom << W218X_SRC_SC_BOTTOM_RIGHT_SC_BOTTOM_SHIFT) | (right << W218X_SRC_SC_BOTTOM_RIGHT_SC_RIGHT_SHIFT));
		ati_mm_write(W218X_SRC_X_Y, ati_2d_src_position(src_x, src_y));
		ati_mm_write(W218X_DST_X_Y, ati_2d_dst_position(1, 1));
		ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(8, 4));
		test_check("engine becomes idle", engine_wait_idle());
		for (uint32_t y = 0; src_y + y < bottom; y++) {
			for (uint32_t x = 0; src_x + x < right; x++)
				expected[1 + y][1 + x] = source[src_y + y][src_x + x];
		}
		surface_check(i == 0 ? "GMC_SRC_CLIPPING skips pixels whose source X or Y reaches SRC_SC_BOTTOM_RIGHT" :
			"the source clip is in source coordinates, not relative to SRC_X_Y");
	}
}

static uint16_t rotation_source_pixel(uint32_t x, uint32_t y) {
	return 0xA000 | (y << 4) | x;
}

static void orientation_blit(
	uint32_t dp_cntl,
	uint32_t gmc,
	uint32_t dst_x,
	uint32_t dst_y,
	uint32_t width,
	uint32_t height
) {
	uint16_t source[ROWS][PITCH];
	for (uint32_t y = 0; y < ROWS; y++) {
		for (uint32_t x = 0; x < PITCH; x++)
			source[y][x] = rotation_source_pixel(x, y);
	}
	surface_write(SOURCE, source);
	surface_fill(SURFACE, BRUSH_UNTOUCHED);
	ati_mm_write(W218X_SRC_OFFSET, SOURCE);
	ati_mm_write(W218X_SRC_PITCH, PITCH);
	ati_mm_write(W218X_DST_OFFSET, SURFACE);
	ati_mm_write(W218X_DST_PITCH, PITCH);
	ati_mm_write(W218X_DP_GUI_MASTER_CNTL, gmc);
	ati_mm_write(W218X_DP_MIX, W218X_DP_MIX_DIS_SRC_USES_DST_DIRMAJ | (ROP3_SRCCOPY << W218X_DP_MIX_DP_ROP3_SHIFT) |
		W218X_DP_MIX_DP_SRC_SOURCE_MEM_RECTANGULAR);
	ati_mm_write(W218X_DP_CNTL, dp_cntl);
	ati_mm_write(W218X_SRC_X_Y, 0);
	ati_mm_write(W218X_DST_X_Y, ati_2d_dst_position(dst_x, dst_y));
	ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(width, height));
	test_check("engine becomes idle", engine_wait_idle());
}

static void orientation_execute(uint32_t dp_cntl, bool source_key) {
	bool major_x = dp_cntl & W218X_DP_CNTL_DST_MAJOR_X;
	bool x_forward = dp_cntl & W218X_DP_CNTL_DST_X_DIR;
	bool y_forward = dp_cntl & W218X_DP_CNTL_DST_Y_DIR;
	uint32_t width = major_x ? 4 : 3;
	uint32_t height = major_x ? 3 : 4;
	uint32_t start_x = x_forward ? 0 : width - 1;
	uint32_t start_y = y_forward ? 0 : height - 1;
	uint32_t gmc = source_key ? (GMC_SRCCOPY_16BPP & ~W218X_DP_GUI_MASTER_CNTL_GMC_CLR_CMP_FCN_DIS) : GMC_SRCCOPY_16BPP;
	orientation_blit(dp_cntl, gmc, start_x, start_y, width, height);
	for (uint32_t n = 0; n < width * height; n++) {
		uint16_t pixel = rotation_source_pixel(n % 4, n / 4);
		if (source_key && pixel == ROTATION_KEY)
			continue;
		uint32_t offset_x = major_x ? n % width : n / height;
		uint32_t offset_y = major_x ? n / width : n % height;
		uint32_t x = x_forward ? start_x + offset_x : start_x - offset_x;
		uint32_t y = y_forward ? start_y + offset_y : start_y - offset_y;
		expected[y][x] = pixel;
	}
}

void test_rotation(void) {
	test_category("Orientation with DIS_SRC_USES_DST_DIRMAJ");
	for (uint32_t i = 0; i < ARRAY_SIZE(ORIENTATIONS); i++) {
		orientation_execute(ORIENTATIONS[i].dp_cntl, false);
		surface_check(ORIENTATIONS[i].name);
	}
	ati_mm_write(W218X_CLR_CMP_CNTL, W218X_CLR_CMP_CNTL_CLR_CMP_SRC_SRC |
		W218X_CLR_CMP_CNTL_CLR_CMP_FCN_SRC_DRAWONNEQ);
	ati_mm_write(W218X_CLR_CMP_CLR_SRC, ROTATION_KEY);
	ati_mm_write(W218X_CLR_CMP_MSK, 0xFFFF);
	orientation_execute(0x2E, true);
	surface_check("0x2E with source DRAWONNEQ (AhiDrawSpriteBlt): the key pixel is skipped, the rest rotate");
	ati_mm_write(W218X_CLR_CMP_CNTL, 0);
}

static void mono_expand(uint32_t gmc, uint32_t data) {
	surface_fill(SURFACE, BRUSH_UNTOUCHED);
	ati_mm_write(W218X_DST_OFFSET, SURFACE);
	ati_mm_write(W218X_DST_PITCH, PITCH);
	ati_mm_write(W218X_DP_GUI_MASTER_CNTL, gmc);
	ati_mm_write(W218X_DP_CNTL, DP_CNTL_POSITIVE_X_Y);
	ati_mm_write(W218X_DP_SRC_FRGD_CLR, BRUSH_FRGD);
	ati_mm_write(W218X_DP_SRC_BKGD_CLR, BRUSH_BKGD);
	ati_mm_write(W218X_DST_X_Y, ati_2d_dst_position(1, 1));
	ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(16, 2));
	ati_mm_write(W218X_HOST_DATA_LAST, data);
	test_check("engine becomes idle", engine_wait_idle());
}

void test_mono_expansion(void) {
	test_category("Monochrome host data");
	mono_expand(GMC_MONO_SRCCOPY, 0x8001C003);
	static const uint16_t MSB_FIRST_ROWS[] = { 0x03C0, 0x0180 };
	for (uint32_t y = 0; y < 2; y++) {
		for (uint32_t x = 0; x < 16; x++)
			expected[1 + y][1 + x] = ((MSB_FIRST_ROWS[y] << x) & 0x8000) ? BRUSH_FRGD : BRUSH_BKGD;
	}
	surface_check("1 bpp: bytes in little-endian order, MSB first, fg/bg colours");

	mono_expand(GMC_MONO_SRCCOPY | W218X_DP_GUI_MASTER_CNTL_GMC_BYTE_PIX_ORDER, 0x8001C003);
	static const uint16_t LSB_FIRST_ROWS[] = { 0xC003, 0x8001 };
	for (uint32_t y = 0; y < 2; y++) {
		for (uint32_t x = 0; x < 16; x++)
			expected[1 + y][1 + x] = ((LSB_FIRST_ROWS[y] >> x) & 1) ? BRUSH_FRGD : BRUSH_BKGD;
	}
	surface_check("GMC_BYTE_PIX_ORDER: LSB first");

	uint32_t transparent = (GMC_MONO_SRCCOPY & ~W218X_DP_GUI_MASTER_CNTL_GMC_SRC_DATATYPE) |
		W218X_DP_GUI_MASTER_CNTL_GMC_SRC_DATATYPE_1BPP_TRA;
	mono_expand(transparent, 0x8001C003);
	for (uint32_t y = 0; y < 2; y++) {
		for (uint32_t x = 0; x < 16; x++)
			expected[1 + y][1 + x] = ((MSB_FIRST_ROWS[y] << x) & 0x8000) ? BRUSH_FRGD : BRUSH_UNTOUCHED;
	}
	surface_check("source datatype 1: background pixels are transparent");
}

static void color_host_data_copy(uint32_t gmc_extra) {
	surface_fill(SURFACE, BRUSH_UNTOUCHED);
	ati_mm_write(W218X_DST_OFFSET, SURFACE);
	ati_mm_write(W218X_DST_PITCH, PITCH);
	uint32_t gmc = (GMC_MONO_SRCCOPY & ~W218X_DP_GUI_MASTER_CNTL_GMC_SRC_DATATYPE) |
		W218X_DP_GUI_MASTER_CNTL_GMC_SRC_DATATYPE_COLOR_SAME_AS_DST;
	ati_mm_write(W218X_DP_GUI_MASTER_CNTL, gmc | gmc_extra);
	ati_mm_write(W218X_DP_CNTL, DP_CNTL_POSITIVE_X_Y);
	ati_mm_write(W218X_DST_X_Y, ati_2d_dst_position(1, 1));
	ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(4, 1));
	ati_mm_write(W218X_HOST_DATA(0), 0x03020100);
	ati_mm_write(W218X_HOST_DATA_LAST, 0x07060504);
	test_check("engine becomes idle", engine_wait_idle());
}

void test_color_host_data(void) {
	test_category("Colour host data");
	color_host_data_copy(W218X_DP_GUI_MASTER_CNTL_GMC_BYTE_PIX_ORDER);
	static const uint16_t AS_STORED[4] = { 0x0100, 0x0302, 0x0504, 0x0706 };
	memcpy(&expected[1][1], AS_STORED, sizeof(AS_STORED));
	surface_check("GMC_BYTE_PIX_ORDER = 1: one 16-bit pixel per halfword, low halfword first");
	color_host_data_copy(0);
	static const uint16_t BITS_REVERSED[4] = { 0x8000, 0xC040, 0xA020, 0xE060 };
	memcpy(&expected[1][1], BITS_REVERSED, sizeof(BITS_REVERSED));
	surface_check("GMC_BYTE_PIX_ORDER = 0 reverses the bit order inside each byte");
}

static void mask_blit(uint8_t rop4_bkgd, uint16_t (*source)[PITCH]) {
	gradient_source_write(source);
	surface_fill(SURFACE, BRUSH_UNTOUCHED);
	ati_mm_write(W218X_SRC_OFFSET, SOURCE);
	ati_mm_write(W218X_SRC_PITCH, PITCH);
	ati_mm_write(W218X_DST_OFFSET, SURFACE);
	ati_mm_write(W218X_DST_PITCH, PITCH);
	ati_mm_write(W218X_DP_GUI_MASTER_CNTL, GMC_SRCCOPY_16BPP);
	ati_mm_write(W218X_DP_MIX, W218X_DP_MIX_DP_ROP4_MASK_SOURCE_HOSTDATA_BIT | W218X_DP_MIX_DP_ROP_TYPE |
		(ROP3_SRCCOPY << W218X_DP_MIX_DP_ROP3_SHIFT) | W218X_DP_MIX_DP_SRC_SOURCE_MEM_RECTANGULAR | rop4_bkgd);
	ati_mm_write(W218X_DP_CNTL, DP_CNTL_POSITIVE_X_Y);
	ati_mm_write(W218X_SRC_X_Y, ati_2d_src_position(2, 1));
	ati_mm_write(W218X_DST_X_Y, ati_2d_dst_position(1, 1));
	ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(16, 2));
	ati_mm_write(W218X_HOST_DATA_LAST, 0x8001C003);
	test_check("engine becomes idle", engine_wait_idle());
}

void test_mask_blit(void) {
	test_category("ROP4 with a host data mask (AhiDrawMaskBltEx)");
	static const uint16_t MASK_ROWS[] = { 0x03C0, 0x0180 };
	static const uint8_t ROP4_BKGDS[] = { ROP3_DSTCOPY, ROP3_BLACKNESS };
	for (uint32_t i = 0; i < ARRAY_SIZE(ROP4_BKGDS); i++) {
		uint16_t source[ROWS][PITCH];
		mask_blit(ROP4_BKGDS[i], source);
		for (uint32_t y = 0; y < 2; y++) {
			for (uint32_t x = 0; x < 16; x++) {
				bool foreground = (MASK_ROWS[y] << x) & 0x8000;
				if (foreground) {
					expected[1 + y][1 + x] = source[1 + y][2 + x];
				} else if (ROP4_BKGDS[i] == ROP3_BLACKNESS) {
					expected[1 + y][1 + x] = 0;
				}
			}
		}
		surface_check(i == 0 ? "mask 1 applies DP_ROP3 (SRCCOPY), mask 0 DP_ROP4_BKGD (destination kept)" :
			"DP_ROP4_BKGD 0x00 blackens the pixels where the mask is 0");
	}
	ati_mm_write(W218X_DP_MIX, DP_MIX_PATCOPY);
}
