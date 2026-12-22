#include <pmb887x.h>

#include "ati/2d/2d.h"
#include "test.h"

#define LONG_FILL_WIDTH 256U
#define LONG_FILL_HEIGHT 64U
#define LONG_FILL_LAST_PIXEL (SURFACE + (LONG_FILL_WIDTH * LONG_FILL_HEIGHT - 2) * sizeof(uint16_t))
#define SCRATCH_OLD 0x11111111U
#define SCRATCH_NEW 0x22222222U
#define FIRST_COLOR 0x1234U
#define SECOND_COLOR 0xABCDU
#define HOST_PIXELS_FIRST 0x22221111U
#define HOST_PIXELS_SECOND 0x44443333U
#define QUARTER_PIXEL_X 2U
#define QUARTER_PIXEL_Y 1U
#define SCALE_STEP 0x1000U

/* A read-modify-write fill of one pixel per clock: 1.6 ms at the reset clocks. */
static void long_fill_start(uint16_t color) {
	ati_mm_write(W218X_DST_OFFSET, SURFACE);
	ati_mm_write(W218X_DST_PITCH, LONG_FILL_WIDTH);
	ati_mm_write(W218X_DP_CNTL, DP_CNTL_POSITIVE_X_Y);
	ati_mm_write(W218X_DP_GUI_MASTER_CNTL, GMC_SOLID_FILL_16BPP & ~W218X_DP_GUI_MASTER_CNTL_GMC_WR_MSK_DIS);
	ati_mm_write(W218X_DP_WRITE_MSK, UINT32_MAX);
	ati_mm_write(W218X_DP_BRUSH_FRGD_CLR, color);
	ati_mm_write(W218X_DST_X_Y, 0);
	ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(LONG_FILL_WIDTH, LONG_FILL_HEIGHT));
}

static bool engine_is_busy(void) {
	return ati_mm_read(W218X_RBBM_STATUS) & W218X_RBBM_STATUS_GUI_ACTIVE;
}

void test_engine_queue(void) {
	test_category("Register writes behind a running operation");
	ati_write32(LONG_FILL_LAST_PIXEL, 0);
	long_fill_start(FIRST_COLOR);
	uint32_t status = ati_mm_read(W218X_RBBM_STATUS);
	ati_mm_write(W218X_DP_BRUSH_FRGD_CLR, SECOND_COLOR);
	ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(2, 1));
	test_check("RBBM_STATUS reads GUI_ACTIVE and E2_BUSY during an operation",
		(status & W218X_RBBM_STATUS_GUI_ACTIVE) && (status & W218X_RBBM_STATUS_E2_BUSY));
	test_check("both operations finish", engine_wait_idle());
	test_eq_u32("the running operation keeps its colour", FIRST_COLOR * 0x10001U, ati_read(LONG_FILL_LAST_PIXEL));
	test_eq_u32("the next operation takes the new colour", SECOND_COLOR * 0x10001U, ati_read(SURFACE));

	static const struct {
		const char *name;
		uint32_t wait;
		bool is_held;
	} WAITS[] = {
		{ "a scratch register write passes a running operation", 0, false },
		{ "WAIT_2D_IDLE holds the write until the operation ends", W218X_WAIT_UNTIL_WAIT_2D_IDLE, true },
		{ "WAIT_2D_IDLECLEAN holds the write until the operation ends", W218X_WAIT_UNTIL_WAIT_2D_IDLECLEAN, true },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(WAITS); i++) {
		ati_mm_write(W218X_SCRATCH_REG0, SCRATCH_OLD);
		long_fill_start(FIRST_COLOR);
		ati_mm_write(W218X_WAIT_UNTIL, WAITS[i].wait);
		ati_mm_write(W218X_SCRATCH_REG0, SCRATCH_NEW);
		uint32_t during = ati_mm_read(W218X_SCRATCH_REG0);
		bool is_running = engine_is_busy();
		bool is_finished = engine_wait_idle();
		uint32_t after = ati_mm_read(W218X_SCRATCH_REG0);
		test_check(WAITS[i].name, is_running && is_finished && after == SCRATCH_NEW &&
			during == (WAITS[i].is_held ? SCRATCH_OLD : SCRATCH_NEW));
	}
}

void test_surplus_host_data(void) {
	test_category("Host data without HOST_DATA_LAST");
	uint32_t gmc = (GMC_SRCCOPY_16BPP & ~W218X_DP_GUI_MASTER_CNTL_GMC_DP_SRC_SOURCE) |
		W218X_DP_GUI_MASTER_CNTL_GMC_DP_SRC_SOURCE_HOSTDATA_BIT | W218X_DP_GUI_MASTER_CNTL_GMC_BYTE_PIX_ORDER;
	ati_mm_write(W218X_DST_OFFSET, SURFACE);
	ati_mm_write(W218X_DST_PITCH, PITCH);
	ati_mm_write(W218X_DP_GUI_MASTER_CNTL, gmc);
	ati_mm_write(W218X_DST_X_Y, 0);
	ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(2, 1));
	ati_mm_write(W218X_HOST_DATA(0), HOST_PIXELS_FIRST);
	test_check("an operation ends with its last pixel", engine_wait_idle());
	test_eq_u32("the pixels of the first dword", HOST_PIXELS_FIRST, ati_read(SURFACE));

	ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(2, 1));
	ati_mm_write(W218X_HOST_DATA(0), HOST_PIXELS_FIRST);
	ati_mm_write(W218X_HOST_DATA(1), HOST_PIXELS_SECOND);
	stopwatch_usleep_wd(1000);
	test_check("an unused dword keeps the engine active", engine_is_busy());
	ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(2, 1));
	test_check("the next operation takes the unused dword", engine_wait_idle());
	test_eq_u32("the pixels of the second dword", HOST_PIXELS_SECOND, ati_read(SURFACE));
	ati_mm_write(W218X_DP_DATATYPE, ati_mm_read(W218X_DP_DATATYPE) & ~W218X_DP_DATATYPE_DP_BYTE_PIX_ORDER);
}

void test_direction_registers(void) {
	test_category("Copy direction registers");
	uint32_t dst_dirs = W218X_DP_CNTL_DST_X_DIR | W218X_DP_CNTL_DST_Y_DIR;
	uint32_t src_dirs = W218X_DP_CNTL_SRC_X_DIR | W218X_DP_CNTL_SRC_Y_DIR;
	ati_mm_write(W218X_DP_CNTL, 0);
	ati_mm_write(W218X_DP_CNTL_DST_DIR, W218X_DP_CNTL_DST_DIR_DST_X_DIR | W218X_DP_CNTL_DST_DIR_DST_Y_DIR);
	test_eq_u32("DP_CNTL_DST_DIR sets the destination directions only", dst_dirs,
		ati_mm_read(W218X_DP_CNTL) & (dst_dirs | src_dirs));
	ati_mm_write(W218X_DP_CNTL, 0);
	ati_mm_write(W218X_DP_GUI_MASTER_CNTL, GMC_SOLID_FILL_16BPP);
	test_eq_u32("a DP_GUI_MASTER_CNTL write sets the destination directions only", dst_dirs,
		ati_mm_read(W218X_DP_CNTL) & (dst_dirs | src_dirs));
	ati_mm_write(W218X_DP_CNTL, DP_CNTL_POSITIVE_X_Y);
}

static uint32_t draw_two_pixels(uint32_t src_offset, uint32_t src_pitch, uint32_t src_x_y) {
	ati_write32(SURFACE, 0);
	ati_mm_write(W218X_SRC_OFFSET, src_offset);
	ati_mm_write(W218X_SRC_PITCH, src_pitch);
	ati_mm_write(W218X_SRC_X_Y, src_x_y);
	ati_mm_write(W218X_DST_X_Y, 0);
	ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(2, 1));
	if (!engine_wait_idle())
		return UINT32_MAX;
	return ati_read(SURFACE);
}

/* Every source pixel holds its own index. */
void test_surface_addresses(void) {
	test_category("Surface addresses");
	for (uint32_t i = 0; i < 256; i += 2)
		ati_write32(SOURCE + i * sizeof(uint16_t), i | ((i + 1) << 16));
	ati_mm_write(W218X_DST_OFFSET, SURFACE);
	ati_mm_write(W218X_DST_PITCH, PITCH);
	ati_mm_write(W218X_DP_CNTL, DP_CNTL_POSITIVE_X_Y);
	ati_mm_write(W218X_DP_WRITE_MSK, UINT32_MAX);
	ati_mm_write(W218X_DP_GUI_MASTER_CNTL, GMC_SRCCOPY_16BPP);
	uint32_t negative_x = (uint32_t) -2 << W218X_SRC_X_Y_SRC_X_SHIFT;
	uint32_t negative_y = (uint32_t) -1 & W218X_SRC_X_Y_SRC_Y;
	test_eq_u32("SRC_X -2 reads before SRC_OFFSET", 0x001F001EU, draw_two_pixels(SOURCE + 64, PITCH, negative_x));
	test_eq_u32("SRC_Y -1 reads the row before SRC_OFFSET", 0x00210020U,
		draw_two_pixels(SOURCE + 128, PITCH, negative_y));
	test_eq_u32("SRC_OFFSET ignores bits 3:0", 0x00090008U, draw_two_pixels(SOURCE + 30, PITCH, 0));
	test_eq_u32("SRC_PITCH ignores bits 2:0", 0x00090008U, draw_two_pixels(SOURCE, 15, 1));
	ati_mm_write(W218X_DP_GUI_MASTER_CNTL, GMC_SRCCOPY_16BPP & ~W218X_DP_GUI_MASTER_CNTL_GMC_WR_MSK_DIS);
	test_eq_u32("SRC_X -2 with the write mask", 0x001F001EU, draw_two_pixels(SOURCE + 64, PITCH, negative_x));

	uint32_t gmc = GMC_SOLID_FILL_16BPP & ~W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE;
	ati_mm_write(W218X_BRUSH_Y_X, 0);
	ati_mm_write(W218X_DP_GUI_MASTER_CNTL, gmc | W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE_8x8COLOR |
		W218X_DP_GUI_MASTER_CNTL_GMC_BYTE_PIX_ORDER);
	ati_mm_write(W218X_BRUSH_OFFSET, SOURCE + 64);
	test_eq_u32("an 8x8 colour brush ignores BRUSH_OFFSET bits 6:0", 0x00010000U, draw_two_pixels(SOURCE, PITCH, 0));
	ati_mm_write(W218X_BRUSH_OFFSET, SOURCE + 128);
	test_eq_u32("an 8x8 colour brush starts at a multiple of 128 bytes", 0x00410040U,
		draw_two_pixels(SOURCE, PITCH, 0));

	static const uint32_t MONO_ROWS[] = { 0x00, 0x00, 0x00, 0x00, 0x80, 0x00, 0x00, 0x00, 0x40 };
	for (uint32_t i = 0; i < ARRAY_SIZE(MONO_ROWS); i++)
		ati_write32(SOURCE + i * sizeof(uint32_t), MONO_ROWS[i]);
	ati_mm_write(W218X_DP_BRUSH_FRGD_CLR, BRUSH_FRGD);
	ati_mm_write(W218X_DP_BRUSH_BKGD_CLR, BRUSH_BKGD);
	ati_mm_write(W218X_DP_GUI_MASTER_CNTL, gmc | W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE_8x8MONOOPA);
	ati_mm_write(W218X_BRUSH_OFFSET, SOURCE + 16);
	test_eq_u32("an 8x8 mono brush ignores BRUSH_OFFSET bits 4:0", BRUSH_BKGD * 0x10001U,
		draw_two_pixels(SOURCE, PITCH, 0));
	ati_mm_write(W218X_BRUSH_OFFSET, SOURCE + 32);
	test_eq_u32("an 8x8 mono brush starts at a multiple of 32 bytes", (BRUSH_FRGD << 16) | BRUSH_BKGD,
		draw_two_pixels(SOURCE, PITCH, 0));
	ati_mm_write(W218X_DP_GUI_MASTER_CNTL, GMC_SOLID_FILL_16BPP);
}

static uint8_t grey(uint32_t x, uint32_t y) {
	return y * 64 + x * 16;
}

/* Rows step by 64 and columns by 16, so every weight of 1/16 changes the result. */
void test_scale_positions(void) {
	test_category("E2 scale source positions");
	uint32_t pitch = PITCH * sizeof(uint16_t);
	for (uint32_t y = 0; y < 4; y++) {
		for (uint32_t x = 0; x < 8; x += 4) {
			ati_write32(SOURCE + y * pitch + x, grey(x, y) | (grey(x + 1, y) << 8) | (grey(x + 2, y) << 16) |
				((uint32_t) grey(x + 3, y) << 24));
		}
	}
	uint32_t gmc = (GMC_SRCCOPY_16BPP & ~W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE) |
		W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE_8BPP | W218X_DP_GUI_MASTER_CNTL_GMC_DP_OP;
	uint32_t increment = (SCALE_STEP << W218X_SRC_INC_SRC_XINC_SHIFT) | (SCALE_STEP << W218X_SRC_INC_SRC_YINC_SHIFT);
	ati_mm_write(W218X_SRC_OFFSET, SOURCE);
	ati_mm_write(W218X_SRC_PITCH, pitch);
	ati_mm_write(W218X_SRC2_OFFSET, SOURCE);
	ati_mm_write(W218X_SRC2_PITCH, pitch);
	ati_mm_write(W218X_DST_OFFSET, SURFACE);
	ati_mm_write(W218X_DST_PITCH, pitch);
	ati_mm_write(W218X_DP_GUI_MASTER_CNTL, gmc);
	uint32_t datatype = ati_mm_read(W218X_DP_DATATYPE);
	ati_mm_write(W218X_DP_DATATYPE, (datatype & ~W218X_DP_DATATYPE_DP_SRC2_DATATYPE) | W218X_DP_DATATYPE_DP_SRC2_TYPE |
		W218X_DP_DATATYPE_DP_SRC2_DATATYPE_COLOR_SAME_AS_DST);
	ati_mm_update(W218X_DP_MIX, W218X_DP_MIX_DP_SRC2_SOURCE, W218X_DP_MIX_DP_SRC2_SOURCE_MEM_RECTANGULAR);
	ati_mm_write(W218X_DP_CNTL, DP_CNTL_POSITIVE_X_Y);
	ati_mm_write(W218X_E2_ARITHMETIC_CNTL, W218X_E2_ARITHMETIC_CNTL_OPCODE_SCALE_SRC2 |
		W218X_E2_ARITHMETIC_CNTL_SRCBLEND_ZERO | W218X_E2_ARITHMETIC_CNTL_DSTBLEND_ZERO);
	ati_mm_write(W218X_SRC_WIDTH, 5);
	ati_mm_write(W218X_SRC2_WIDTH, 5);
	ati_mm_write(W218X_SRC_HEIGHT, 1);
	ati_mm_write(W218X_SRC2_HEIGHT, 1);
	ati_mm_write(W218X_SRC_INC, increment);
	ati_mm_write(W218X_SRC2_INC, increment);
	ati_mm_write(W218X_SRC_X_Y, ati_2d_src_position(QUARTER_PIXEL_X, QUARTER_PIXEL_Y));
	ati_mm_write(W218X_SRC2_X_Y, ati_2d_src_position(QUARTER_PIXEL_X, QUARTER_PIXEL_Y + 4));
	ati_mm_write(W218X_DST_X_Y, 0);
	ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(4, 1));
	test_check("engine becomes idle", engine_wait_idle());
	test_eq_u32("SCALE_SRC2 from X 2/4 and Y 1/4: half a column and a quarter row further", 0x48382818U,
		ati_read(SURFACE));
	ati_mm_write(W218X_DP_GUI_MASTER_CNTL, GMC_SOLID_FILL_16BPP);
	ati_mm_write(W218X_DP_DATATYPE, ati_mm_read(W218X_DP_DATATYPE) &
		~(W218X_DP_DATATYPE_DP_SRC2_TYPE | W218X_DP_DATATYPE_DP_SRC2_DATATYPE));
}
