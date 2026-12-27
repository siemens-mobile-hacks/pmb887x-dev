#include <pmb887x.h>

#include "ati/2d/2d.h"
#include "test.h"

#define BRUSH 0x113000U
#define BRUSH_ROW_BYTES 16U
#define WIDTH 8U
#define ROP_COUNT 256U
#define MASK_BITS 0x35U
#define SYMMETRIC_BRUSH_BITS 0xA5U
#define PATTERN 0xF0F0U
#define PATTERN_BACKGROUND 0x3C5AU

struct source_case {
	const char *name;
	uint32_t location;
};

struct brush_case {
	const char *name;
	uint32_t datatype;
};

static const struct source_case SOURCES[] = {
	{ "rectangular memory source", W218X_DP_GUI_MASTER_CNTL_GMC_DP_SRC_SOURCE_MEM_RECTANGULAR },
	{ "linear memory source", W218X_DP_GUI_MASTER_CNTL_GMC_DP_SRC_SOURCE_MEM_LINEAR },
	{ "host data source", W218X_DP_GUI_MASTER_CNTL_GMC_DP_SRC_SOURCE_HOSTDATA_BIT },
};

static const struct brush_case BRUSHES[] = {
	{ "solid brush", W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE_SOLIDCOLOR },
	{ "8x8 mono brush", W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE_8x8MONOOPA },
	{ "8x8 colour brush", W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE_8x8COLOR },
};

static const uint16_t SOURCE_ROW[WIDTH] = { 0xCCCC, 0x1234, 0xFFFF, 0x0000, 0x8001, 0x5A3C, 0xCCCC, 0x7E18 };
static const uint16_t DESTINATION_ROW[WIDTH] = { 0xAAAA, 0xAAAA, 0x6996, 0xAAAA, 0x0FF0, 0xC35A, 0x5555, 0x9009 };
static const uint16_t COLOR_BRUSH_ROW[WIDTH] = { 0xF0F0, 0x0F0F, 0x1111, 0xABCD, 0xF0F0, 0x8421, 0x00FF, 0x7531 };

static uint16_t apply_rop3(uint32_t rop, uint16_t pattern, uint16_t source, uint16_t destination) {
	uint16_t result = 0;
	for (uint32_t bit = 0; bit < 16; bit++) {
		uint32_t index = (((pattern >> bit) & 1) << 2) | (((source >> bit) & 1) << 1) | ((destination >> bit) & 1);
		result |= ((rop >> index) & 1) << bit;
	}
	return result;
}

static uint16_t get_brush_pixel(const struct brush_case *brush, uint32_t x) {
	switch (brush->datatype) {
		case W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE_8x8MONOOPA:
			return SYMMETRIC_BRUSH_BITS & BIT(x) ? PATTERN : PATTERN_BACKGROUND;
		case W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE_8x8COLOR:
			return COLOR_BRUSH_ROW[x];
	}
	return PATTERN;
}

static void write_brush(const struct brush_case *brush) {
	if (brush->datatype == W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE_8x8COLOR) {
		for (uint32_t row = 0; row < 8; row++)
			pixels_write(BRUSH + row * BRUSH_ROW_BYTES, COLOR_BRUSH_ROW, WIDTH);
	} else {
		ati_write32(BRUSH, SYMMETRIC_BRUSH_BITS);
	}
}

static void configure_surfaces(void) {
	ati_mm_write(W218X_DEFAULT_SC_BOTTOM_RIGHT, DEFAULT_SC_BOTTOM_RIGHT_MAX);
	ati_mm_write(W218X_DP_WRITE_MSK, UINT32_MAX);
	ati_mm_write(W218X_SRC_OFFSET, SOURCE);
	ati_mm_write(W218X_SRC_PITCH, PITCH);
	ati_mm_write(W218X_DST_OFFSET, SURFACE);
	ati_mm_write(W218X_DST_PITCH, PITCH);
	ati_mm_write(W218X_DP_CNTL, DP_CNTL_POSITIVE_X_Y);
	ati_mm_write(W218X_BRUSH_OFFSET, BRUSH);
	ati_mm_write(W218X_BRUSH_Y_X, 0);
	pixels_write(SOURCE, SOURCE_ROW, WIDTH);
}

static void configure_operation(uint32_t rop, const struct source_case *source, const struct brush_case *brush) {
	uint32_t replaced = W218X_DP_GUI_MASTER_CNTL_GMC_ROP3 | W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE |
		W218X_DP_GUI_MASTER_CNTL_GMC_DP_SRC_SOURCE;
	pixels_write(SURFACE, DESTINATION_ROW, WIDTH);
	ati_mm_write(W218X_DP_GUI_MASTER_CNTL, (GMC_SRCCOPY_16BPP & ~replaced) | brush->datatype | source->location |
		(rop << W218X_DP_GUI_MASTER_CNTL_GMC_ROP3_SHIFT) | W218X_DP_GUI_MASTER_CNTL_GMC_BYTE_PIX_ORDER);
	ati_mm_update(W218X_DP_MIX, W218X_DP_MIX_DP_SRC2_SOURCE, W218X_DP_MIX_DP_SRC2_SOURCE_MEM_LINEAR);
	ati_mm_write(W218X_DP_BRUSH_FRGD_CLR, PATTERN);
	ati_mm_write(W218X_DP_BRUSH_BKGD_CLR, PATTERN_BACKGROUND);
}

static void start_row(void) {
	ati_mm_write(W218X_SRC_X_Y, 0);
	ati_mm_write(W218X_DST_X_Y, 0);
	ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(WIDTH, 1));
}

static bool is_row_drawn(uint32_t foreground_rop, uint32_t background_rop, const struct brush_case *brush) {
	bool is_drawn = engine_wait_idle();
	for (uint32_t x = 0; x < WIDTH; x += 2) {
		uint32_t pair = ati_read(SURFACE + x * sizeof(uint16_t));
		for (uint32_t i = x; i < x + 2; i++) {
			uint32_t rop = MASK_BITS & BIT(i) ? foreground_rop : background_rop;
			uint16_t value = apply_rop3(rop, get_brush_pixel(brush, i), SOURCE_ROW[i], DESTINATION_ROW[i]);
			uint16_t pixel = pair >> ((i - x) * 16);
			is_drawn = pixel == value && is_drawn;
		}
	}
	return is_drawn;
}

static bool is_rop3_applied(uint32_t rop, const struct source_case *source, const struct brush_case *brush) {
	configure_operation(rop, source, brush);
	start_row();
	if (source->location == W218X_DP_GUI_MASTER_CNTL_GMC_DP_SRC_SOURCE_HOSTDATA_BIT) {
		for (uint32_t x = 0; x < WIDTH; x += 2)
			ati_mm_write(W218X_HOST_DATA(0), SOURCE_ROW[x] | ((uint32_t) SOURCE_ROW[x + 1] << 16));
	}
	return is_row_drawn(rop, rop, brush);
}

static bool is_rop4_applied(uint32_t foreground_rop, uint32_t background_rop, const struct brush_case *brush) {
	configure_operation(foreground_rop, &SOURCES[0], brush);
	ati_mm_update(W218X_DP_MIX, W218X_DP_MIX_DP_ROP4_BKGD | W218X_DP_MIX_DP_ROP4_MASK_SOURCE,
		(background_rop << W218X_DP_MIX_DP_ROP4_BKGD_SHIFT) | W218X_DP_MIX_DP_ROP_TYPE |
			W218X_DP_MIX_DP_ROP4_MASK_SOURCE_HOSTDATA_BIT);
	start_row();
	ati_mm_write(W218X_HOST_DATA_LAST, MASK_BITS);
	return is_row_drawn(foreground_rop, background_rop, brush);
}

static bool is_host_source_used(uint32_t rop) {
	return ((rop >> 2) & 0x33) != (rop & 0x33);
}

static void test_rop3(const struct source_case *source, const struct brush_case *brush) {
	uint32_t failures = 0;
	printf("# %s, %s\n", source->name, brush->name);
	for (uint32_t rop = 0; rop < ROP_COUNT; rop++) {
		test_watchdog_reset();
		if (source->location == W218X_DP_GUI_MASTER_CNTL_GMC_DP_SRC_SOURCE_HOSTDATA_BIT && !is_host_source_used(rop))
			continue;
		if (is_rop3_applied(rop, source, brush))
			continue;
		if (failures++ == 0)
			printf("# first wrong code 0x%02lX\n", rop);
	}
	test_eq_u32("codes that differ from the truth table", 0, failures);
}

static void test_rop4(const struct brush_case *brush) {
	uint32_t failures = 0;
	for (uint32_t rop = 0; rop < ROP_COUNT; rop++) {
		uint32_t background_rop = (rop * 5 + 0x3B) % ROP_COUNT;
		test_watchdog_reset();
		if (is_rop4_applied(rop, background_rop, brush))
			continue;
		if (failures++ == 0)
			printf("# DP_ROP3 0x%02lX, DP_ROP4_BKGD 0x%02lX differ\n", rop, background_rop);
	}
	test_eq_u32(brush->name, 0, failures);
}

int main(void) {
	test_start("ATI W218x raster operations");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	configure_surfaces();
	for (uint32_t i = 0; i < ARRAY_SIZE(BRUSHES); i++) {
		test_category(BRUSHES[i].name);
		write_brush(&BRUSHES[i]);
		for (uint32_t j = 0; j < ARRAY_SIZE(SOURCES); j++)
			test_rop3(&SOURCES[j], &BRUSHES[i]);
	}
	test_category("ROP4: DP_ROP3 where the mask is 1, DP_ROP4_BKGD where it is 0");
	for (uint32_t i = 0; i < ARRAY_SIZE(BRUSHES); i++) {
		write_brush(&BRUSHES[i]);
		test_rop4(&BRUSHES[i]);
	}
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
