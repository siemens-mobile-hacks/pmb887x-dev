#include <pmb887x.h>

#include "ati/common/2d-engine.h"
#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "test.h"

#define SRAM_SOURCE ATI_SRAM_BASE
#define SRAM_DESTINATION (ATI_SRAM_BASE + ATI_SRAM_SIZE / 2)
#define SDRAM_SOURCE (ATI_SDRAM_BASE + 0xC0000U)
#define SDRAM_DESTINATION (ATI_SDRAM_BASE + 0x10000U)
#define NARROW_PITCH_BYTES 16U
#define WIDE_PITCH_BYTES 512U
#define WIDE_WIDTH 256U
#define SHORT_ROWS 16U
#define LONG_ROWS 4000U
#define WIDE_SHORT_ROWS 32U
#define WIDE_LONG_ROWS 1024U
#define ENGINE_TIMEOUT_US 400000U
#define SDRAM_START_US 1000U
#define ROP3_SOURCE_XOR_DESTINATION 0x66U
#define TOLERANCE_PERCENT 1U
#define GMC_WITH_ROP3(gmc, rop3) \
	(((gmc) & ~W218X_DP_GUI_MASTER_CNTL_GMC_ROP3) | ((rop3) << W218X_DP_GUI_MASTER_CNTL_GMC_ROP3_SHIFT))
#define GMC_SRCCOPY_8BPP \
	((GMC_SRCCOPY_16BPP & ~W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE) | W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE_8BPP)
#define NO_E2 UINT32_MAX

struct surfaces {
	uint32_t source;
	uint32_t destination;
	uint32_t pitch_bytes;
};

struct method {
	const char *name;
	uint32_t bytes_per_pixel;
	uint32_t gmc;
	uint32_t arithmetic;
};

struct row_case {
	const struct method *method;
	uint32_t x;
	uint32_t width;
	uint32_t clocks;
};

struct sdram_case {
	const struct method *method;
	uint32_t clocks_per_1000_pixels;
};

static const struct method FILL_8BPP = { "8 bpp fill", 1, GMC_SOLID_FILL_8BPP, NO_E2 };
static const struct method FILL_16BPP = { "16 bpp fill", 2, GMC_SOLID_FILL_16BPP, NO_E2 };
static const struct method XOR_FILL_8BPP = {
	"8 bpp fill that reads the destination", 1, GMC_WITH_ROP3(GMC_SOLID_FILL_8BPP, ROP3_PATTERN_XOR_DESTINATION), NO_E2,
};
static const struct method XOR_FILL_16BPP = {
	"16 bpp fill that reads the destination", 2,
	GMC_WITH_ROP3(GMC_SOLID_FILL_16BPP, ROP3_PATTERN_XOR_DESTINATION), NO_E2,
};
static const struct method COPY_8BPP = { "8 bpp copy", 1, GMC_SRCCOPY_8BPP, NO_E2 };
static const struct method COPY_16BPP = { "16 bpp copy", 2, GMC_SRCCOPY_16BPP, NO_E2 };
static const struct method XOR_COPY_16BPP = {
	"16 bpp copy that reads the destination", 2, GMC_WITH_ROP3(GMC_SRCCOPY_16BPP, ROP3_SOURCE_XOR_DESTINATION), NO_E2,
};
static const struct method ADD_16BPP = {
	"16 bpp SRC1_ADD_SRC2", 2, GMC_SRCCOPY_16BPP, W218X_E2_ARITHMETIC_CNTL_OPCODE_SRC1_ADD_SRC2,
};
static const struct method BLEND_16BPP = {
	"16 bpp DST_SADDBLEND_SRC2", 2, GMC_SRCCOPY_16BPP, W218X_E2_ARITHMETIC_CNTL_OPCODE_DST_SADDBLEND_SRC2,
};

static const struct row_case ROW_CASES[] = {
	{ &FILL_8BPP, 0, 8, 8 },
	{ &FILL_8BPP, 0, 32, 32 },
	{ &FILL_16BPP, 0, 8, 4 },
	{ &FILL_16BPP, 1, 8, 5 },
	{ &FILL_16BPP, 0, 32, 16 },
	{ &XOR_FILL_8BPP, 0, 8, 8 },
	{ &XOR_FILL_16BPP, 0, 8, 8 },
	{ &XOR_FILL_16BPP, 0, 9, 10 },
	{ &XOR_FILL_16BPP, 1, 8, 10 },
	{ &XOR_FILL_16BPP, 1, 16, 18 },
	{ &COPY_8BPP, 0, 32, 32 },
	{ &COPY_16BPP, 0, 8, 8 },
	{ &COPY_16BPP, 0, 32, 32 },
	{ &XOR_COPY_16BPP, 0, 8, 8 },
	{ &XOR_COPY_16BPP, 1, 8, 10 },
	{ &ADD_16BPP, 0, 8, 8 },
	{ &ADD_16BPP, 0, 9, 10 },
	{ &ADD_16BPP, 0, 32, 32 },
	{ &BLEND_16BPP, 0, 8, 8 },
	{ &BLEND_16BPP, 0, 17, 18 },
};

static const struct sdram_case SDRAM_CASES[] = {
	{ &FILL_8BPP, 999 },
	{ &FILL_16BPP, 527 },
	{ &XOR_FILL_8BPP, 2342 },
	{ &XOR_FILL_16BPP, 3471 },
	{ &COPY_8BPP, 2421 },
	{ &COPY_16BPP, 3707 },
	{ &ADD_16BPP, 5803 },
	{ &BLEND_16BPP, 8209 },
};

static void configure(const struct method *method, const struct surfaces *surfaces, uint32_t width, uint32_t rows) {
	uint32_t pitch = surfaces->pitch_bytes / method->bytes_per_pixel;
	ati_mm_write(W218X_DP_WRITE_MSK, UINT32_MAX);
	ati_mm_write(W218X_DST_OFFSET, surfaces->destination);
	ati_mm_write(W218X_DST_PITCH, pitch);
	ati_mm_write(W218X_SRC_OFFSET, surfaces->source);
	ati_mm_write(W218X_SRC_PITCH, pitch);
	ati_mm_write(W218X_SRC2_OFFSET, surfaces->source);
	ati_mm_write(W218X_SRC2_PITCH, pitch);
	ati_mm_write(W218X_SRC_X_Y, 0);
	ati_mm_write(W218X_SRC2_X_Y, 0);
	if (method->arithmetic == NO_E2) {
		ati_mm_write(W218X_DP_GUI_MASTER_CNTL, method->gmc);
	} else {
		ati_mm_write(W218X_DP_GUI_MASTER_CNTL, method->gmc | W218X_DP_GUI_MASTER_CNTL_GMC_DP_OP);
		ati_mm_update(W218X_DP_DATATYPE, W218X_DP_DATATYPE_DP_SRC2_DATATYPE | W218X_DP_DATATYPE_DP_SRC_DATATYPE,
			W218X_DP_DATATYPE_DP_SRC2_TYPE | W218X_DP_DATATYPE_DP_SRC2_DATATYPE_COLOR_SAME_AS_DST |
				W218X_DP_DATATYPE_DP_SRC_DATATYPE_COLOR_SAME_AS_DST);
		ati_mm_write(W218X_DP_MIX, W218X_DP_MIX_DP_OP | (ROP3_SRCCOPY << W218X_DP_MIX_DP_ROP3_SHIFT) |
			W218X_DP_MIX_DP_SRC2_SOURCE_MEM_RECTANGULAR | W218X_DP_MIX_DP_SRC_SOURCE_MEM_RECTANGULAR);
		ati_mm_write(W218X_E2_ARITHMETIC_CNTL, method->arithmetic);
		ati_mm_write(W218X_SRC_WIDTH, width);
		ati_mm_write(W218X_SRC_HEIGHT, rows);
		ati_mm_write(W218X_SRC2_WIDTH, width);
		ati_mm_write(W218X_SRC2_HEIGHT, rows);
	}
	ati_mm_write(W218X_DP_CNTL, DP_CNTL_POSITIVE_X_Y);
}

static bool measure_us(
	const struct method *method,
	const struct surfaces *surfaces,
	uint32_t x,
	uint32_t width,
	uint32_t rows,
	uint32_t *elapsed_us
) {
	configure(method, surfaces, width, rows);
	ati_mm_write(W218X_DST_X_Y, ati_2d_dst_position(x, 0));
	stopwatch_t started = stopwatch_get();
	ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(width, rows));
	if (!test_check("the operation ends", ati_engine_wait_idle(started, ENGINE_TIMEOUT_US)))
		return false;
	*elapsed_us = stopwatch_elapsed_us(started);
	return true;
}

static void test_sram_rows(void) {
	test_category("Clocks per row in SRAM");
	static const struct surfaces SURFACES = { SRAM_SOURCE, SRAM_DESTINATION, NARROW_PITCH_BYTES };
	uint32_t rows = LONG_ROWS - SHORT_ROWS;
	for (uint32_t i = 0; i < ARRAY_SIZE(ROW_CASES); i++) {
		const struct row_case *row = &ROW_CASES[i];
		uint32_t short_us;
		uint32_t long_us;
		if (!measure_us(row->method, &SURFACES, row->x, row->width, SHORT_ROWS, &short_us) ||
				!measure_us(row->method, &SURFACES, row->x, row->width, LONG_ROWS, &long_us)) {
			return;
		}
		uint32_t clocks = ((uint64_t) (long_us - short_us) * ATI_BOARD_REFERENCE_KHZ / 1000 + rows / 2) / rows;
		printf("# X %lu, width %lu: %lu us for %lu rows\n", row->x, row->width, long_us - short_us, rows);
		test_eq_u32(row->method->name, row->clocks, clocks);
	}
}

static void test_sdram(void) {
	test_category("Clocks per 1000 pixels in SDRAM, rows of 256 pixels");
	if (test_is_qemu()) {
		test_skip("2D operations in the SDRAM", "requires the access times of the SDRAM");
		return;
	}
	static const struct surfaces SURFACES = { SDRAM_SOURCE, SDRAM_DESTINATION, WIDE_PITCH_BYTES };
	uint32_t pixels = WIDE_WIDTH * (WIDE_LONG_ROWS - WIDE_SHORT_ROWS);
	ati_sdram_start();
	stopwatch_usleep_wd(SDRAM_START_US);
	for (uint32_t i = 0; i < ARRAY_SIZE(SDRAM_CASES); i++) {
		const struct sdram_case *sdram = &SDRAM_CASES[i];
		uint32_t short_us;
		uint32_t long_us;
		if (!measure_us(sdram->method, &SURFACES, 0, WIDE_WIDTH, WIDE_SHORT_ROWS, &short_us) ||
				!measure_us(sdram->method, &SURFACES, 0, WIDE_WIDTH, WIDE_LONG_ROWS, &long_us)) {
			return;
		}
		uint32_t clocks = (uint64_t) (long_us - short_us) * ATI_BOARD_REFERENCE_KHZ / pixels;
		uint32_t expected = sdram->clocks_per_1000_pixels;
		printf("# %lu clocks, expected %lu\n", clocks, expected);
		test_check(sdram->method->name, test_u32_in_interval(clocks, expected * (100 - TOLERANCE_PERCENT) / 100,
			expected * (100 + TOLERANCE_PERCENT) / 100));
	}
}

int main(void) {
	test_start("ATI 2D operation time");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	ati_mm_write(W218X_DEFAULT_SC_BOTTOM_RIGHT, DEFAULT_SC_BOTTOM_RIGHT_MAX);
	test_sram_rows();
	test_sdram();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
