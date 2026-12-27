#include <pmb887x.h>

#include "ati/common/2d-engine.h"
#include "ati/common/ati.h"
#include "test.h"

#define SURFACE 0x110000U
#define SOURCE 0x112000U
#define PITCH 32U
#define ROWS 16U
#define COLOR 0xF00FU
#define UNTOUCHED 0x1111U
#define TIMEOUT_US 20000U
#define WRITES_MAX 7U
#define PITCH_OFFSET_ADDRESS_SHIFT 4U
#define PITCH_OFFSET_PITCH_SHIFT 4U
#define SURFACE_PITCH_OFFSET(address) \
	((((address) >> PITCH_OFFSET_ADDRESS_SHIFT) << W218X_DEFAULT_PITCH_OFFSET_OFFSET_SHIFT) | \
		((PITCH >> PITCH_OFFSET_PITCH_SHIFT) << W218X_DEFAULT_PITCH_OFFSET_PITCH_SHIFT))
#define WIDE_PITCH 512U
#define WIDE_WIDTH 300U
#define WIDE_ROWS 2U
#define LOW_LINE_Y 250U
#define LINE_X 4U
#define LINE_LENGTH 12U
#define STREAM_WIDTH 5U
#define STREAM_HEIGHT 2U
#define HIGH_LOW(high, low) (((uint32_t) (high) << 16) | (low))

struct rect {
	uint32_t x;
	uint32_t y;
	uint32_t width;
	uint32_t height;
};

struct register_write {
	uint32_t offset;
	uint32_t value;
};

struct operation {
	const char *name;
	struct register_write writes[WRITES_MAX];
	uint32_t count;
	struct rect rect;
};

struct copy {
	const char *name;
	struct register_write writes[WRITES_MAX];
	uint32_t count;
	uint32_t source_x;
	uint32_t source_y;
};

static uint16_t pixels[ROWS][PITCH];

static void surface_clear(void) {
	for (uint32_t i = 0; i < ROWS * PITCH; i += 2)
		ati_write32(SURFACE + i * 2, HIGH_LOW(UNTOUCHED, UNTOUCHED));
}

static void surface_read(void) {
	for (uint32_t i = 0; i < ROWS * PITCH; i += 2) {
		uint32_t pair = ati_read(SURFACE + i * 2);
		pixels[i / PITCH][i % PITCH] = pair;
		pixels[i / PITCH][i % PITCH + 1] = pair >> 16;
	}
}

static void print_changed_area(void) {
	uint32_t left = PITCH;
	uint32_t right = 0;
	uint32_t top = ROWS;
	uint32_t bottom = 0;
	uint32_t count = 0;
	for (uint32_t y = 0; y < ROWS; y++) {
		for (uint32_t x = 0; x < PITCH; x++) {
			if (pixels[y][x] == UNTOUCHED)
				continue;
			left = MIN(left, x);
			right = MAX(right, x);
			top = MIN(top, y);
			bottom = MAX(bottom, y);
			count++;
		}
	}
	if (count == 0) {
		printf("# nothing is drawn\n");
	} else {
		printf("# %lu pixels in x %lu..%lu, y %lu..%lu\n", count, left, right, top, bottom);
	}
}

static bool is_only_rect_drawn(const struct rect *rect) {
	for (uint32_t y = 0; y < ROWS; y++) {
		for (uint32_t x = 0; x < PITCH; x++) {
			bool is_inside = x >= rect->x && x < rect->x + rect->width && y >= rect->y && y < rect->y + rect->height;
			if (pixels[y][x] != (is_inside ? COLOR : UNTOUCHED))
				return false;
		}
	}
	return true;
}

static void configure_fill(void) {
	ati_mm_write(W218X_DST_OFFSET, SURFACE);
	ati_mm_write(W218X_DST_PITCH, PITCH);
	ati_mm_write(W218X_DP_GUI_MASTER_CNTL, GMC_SOLID_FILL_16BPP);
	ati_mm_write(W218X_DP_CNTL, DP_CNTL_POSITIVE_X_Y);
	ati_mm_write(W218X_DP_BRUSH_FRGD_CLR, COLOR);
	ati_mm_write(W218X_DP_MIX, DP_MIX_PATCOPY);
	ati_mm_write(W218X_DP_WRITE_MSK, UINT32_MAX);
	ati_mm_write(W218X_DEFAULT_SC_BOTTOM_RIGHT, DEFAULT_SC_BOTTOM_RIGHT_MAX);
}

static void check_operation(const struct operation *operation) {
	surface_clear();
	configure_fill();
	for (uint32_t i = 0; i < operation->count; i++)
		ati_mm_write(operation->writes[i].offset, operation->writes[i].value);
	bool is_idle = ati_engine_wait_idle(stopwatch_get(), TIMEOUT_US);
	surface_read();
	if (!test_check(operation->name, is_idle && is_only_rect_drawn(&operation->rect)))
		print_changed_area();
	test_watchdog_reset();
}

static void test_position_and_size(void) {
	test_category("Position and size");
	static const struct operation OPERATIONS[] = {
		{ "DST_X_Y, DST_WIDTH_HEIGHT",
			{ { W218X_DST_X_Y, HIGH_LOW(3, 2) }, { W218X_DST_WIDTH_HEIGHT, HIGH_LOW(5, 4) } }, 2, { 3, 2, 5, 4 } },
		{ "DST_Y_X, DST_WIDTH_HEIGHT",
			{ { W218X_DST_Y_X, HIGH_LOW(2, 3) }, { W218X_DST_WIDTH_HEIGHT, HIGH_LOW(5, 4) } }, 2, { 3, 2, 5, 4 } },
		{ "DST_X_Y, DST_HEIGHT_WIDTH",
			{ { W218X_DST_X_Y, HIGH_LOW(3, 2) }, { W218X_DST_HEIGHT_WIDTH, HIGH_LOW(4, 5) } }, 2, { 3, 2, 5, 4 } },
		{ "DST_X_Y, DST_HEIGHT_WIDTH_8",
			{ { W218X_DST_X_Y, HIGH_LOW(3, 2) },
				{ W218X_DST_HEIGHT_WIDTH_8, (4U << W218X_DST_HEIGHT_WIDTH_8_DST_HEIGHT_SHIFT) |
					(5U << W218X_DST_HEIGHT_WIDTH_8_DST_WIDTH_B0_SHIFT) } }, 2, { 3, 2, 5, 4 } },
		{ "DST_HEIGHT_Y, DST_WIDTH_X",
			{ { W218X_DST_HEIGHT_Y, HIGH_LOW(4, 2) }, { W218X_DST_WIDTH_X, HIGH_LOW(5, 3) } }, 2, { 3, 2, 5, 4 } },
		{ "DST_X_Y after DST_HEIGHT_Y does not start", { { W218X_DST_HEIGHT_Y, HIGH_LOW(4, 2) },
			{ W218X_DST_X_Y, HIGH_LOW(3, 2) } }, 2, { 0 } },
		{ "zero width draws nothing",
			{ { W218X_DST_X_Y, HIGH_LOW(3, 2) }, { W218X_DST_WIDTH_HEIGHT, HIGH_LOW(0, 4) } }, 2, { 0 } },
		{ "zero height draws nothing",
			{ { W218X_DST_X_Y, HIGH_LOW(3, 2) }, { W218X_DST_WIDTH_HEIGHT, HIGH_LOW(5, 0) } }, 2, { 0 } },
		{ "DST_X, DST_Y, DST_WIDTH_HEIGHT",
			{ { W218X_DST_X, 3 }, { W218X_DST_Y, 2 }, { W218X_DST_WIDTH_HEIGHT, HIGH_LOW(5, 4) } }, 3, { 3, 2, 5, 4 } },
		{ "DST_X_Y, DST_HEIGHT, DST_WIDTH",
			{ { W218X_DST_X_Y, HIGH_LOW(3, 2) }, { W218X_DST_HEIGHT, 4 }, { W218X_DST_WIDTH, 5 } }, 3, { 3, 2, 5, 4 } },
		{ "DST_HEIGHT does not start", { { W218X_DST_X_Y, HIGH_LOW(3, 2) }, { W218X_DST_HEIGHT, 4 } }, 2, { 0 } },
		{ "SC_LEFT, SC_TOP, SC_RIGHT, SC_BOTTOM clip",
			{ { W218X_DP_GUI_MASTER_CNTL, GMC_SOLID_FILL_16BPP | W218X_DP_GUI_MASTER_CNTL_GMC_DST_CLIPPING },
				{ W218X_SC_LEFT, 4 }, { W218X_SC_TOP, 3 }, { W218X_SC_RIGHT, 9 }, { W218X_SC_BOTTOM, 7 },
				{ W218X_DST_X_Y, 0 }, { W218X_DST_WIDTH_HEIGHT, HIGH_LOW(16, 16) } }, 7, { 4, 3, 5, 4 } },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(OPERATIONS); i++)
		check_operation(&OPERATIONS[i]);
}

static void test_destination_surface(void) {
	test_category("Destination surface");
	static const struct operation OPERATIONS[] = {
		{ "DST_PITCH_OFFSET replaces DST_OFFSET and DST_PITCH",
			{ { W218X_DST_OFFSET, SOURCE }, { W218X_DST_PITCH, PITCH * 3 },
				{ W218X_DST_PITCH_OFFSET, SURFACE_PITCH_OFFSET(SURFACE) }, { W218X_DST_X_Y, HIGH_LOW(3, 2) },
				{ W218X_DST_WIDTH_HEIGHT, HIGH_LOW(5, 4) } }, 5, { 3, 2, 5, 4 } },
		{ "DEFAULT_PITCH_OFFSET is the surface without GMC_DST_PITCH_OFFSET_CNTL",
			{ { W218X_DST_OFFSET, SOURCE }, { W218X_DST_PITCH, PITCH * 3 },
				{ W218X_DEFAULT_PITCH_OFFSET, SURFACE_PITCH_OFFSET(SURFACE) },
				{ W218X_DP_GUI_MASTER_CNTL,
					GMC_SOLID_FILL_16BPP & ~W218X_DP_GUI_MASTER_CNTL_GMC_DST_PITCH_OFFSET_CNTL },
				{ W218X_DST_X_Y, HIGH_LOW(3, 2) }, { W218X_DST_WIDTH_HEIGHT, HIGH_LOW(5, 4) } }, 6, { 3, 2, 5, 4 } },
		{ "DEFAULT2_SC_BOTTOM_RIGHT clips with GMC_DEFAULT_SEL",
			{ { W218X_DEFAULT2_SC_BOTTOM_RIGHT, HIGH_LOW(3, 6) },
				{ W218X_DP_GUI_MASTER_CNTL, GMC_SOLID_FILL_16BPP | W218X_DP_GUI_MASTER_CNTL_GMC_DEFAULT_SEL },
				{ W218X_DST_X_Y, 0 }, { W218X_DST_WIDTH_HEIGHT, HIGH_LOW(16, 16) } }, 4, { 0, 0, 6, 3 } },
		{ "GMC_DST_CLIPPING takes the scissor with GMC_DEFAULT_SEL too",
			{ { W218X_DP_GUI_MASTER_CNTL, GMC_SOLID_FILL_16BPP | W218X_DP_GUI_MASTER_CNTL_GMC_DEFAULT_SEL |
					W218X_DP_GUI_MASTER_CNTL_GMC_DST_CLIPPING },
				{ W218X_SC_TOP_LEFT, HIGH_LOW(1, 2) }, { W218X_SC_BOTTOM_RIGHT, HIGH_LOW(7, 9) },
				{ W218X_DST_X_Y, 0 }, { W218X_DST_WIDTH_HEIGHT, HIGH_LOW(16, 16) } }, 5, { 2, 1, 7, 6 } },
		{ "MVC_CNTL_START replaces DST_OFFSET, MC_DST_PITCH_MUL does not change the pitch",
			{ { W218X_DST_OFFSET, SOURCE }, { W218X_DST_X_Y, HIGH_LOW(3, 2) },
				{ W218X_MVC_CNTL_START, SURFACE | W218X_MVC_CNTL_START_MC_DST_PITCH_MUL },
				{ W218X_DST_WIDTH_HEIGHT, HIGH_LOW(5, 4) } }, 4, { 3, 2, 5, 4 } },
		{ "MVC_CNTL_START does not start",
			{ { W218X_DST_OFFSET, SOURCE }, { W218X_DST_X_Y, HIGH_LOW(3, 2) }, { W218X_DST_HEIGHT, 4 },
				{ W218X_MVC_CNTL_START, SURFACE | W218X_MVC_CNTL_START_MC_CNTL_WIDTH_HEIGHT_SEL } }, 4, { 0 } },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(OPERATIONS); i++)
		check_operation(&OPERATIONS[i]);
	test_eq_u32("MVC_CNTL_START writes the readable DST_OFFSET", SURFACE, ati_mm_read(W218X_DST_OFFSET));
}

static void test_wide_operations(void) {
	test_category("Widths above 255");
	static const struct {
		const char *name;
		struct register_write writes[2];
	} CASES[] = {
		{ "DST_WIDTH_HEIGHT", { { W218X_DST_X_Y, 0 }, { W218X_DST_WIDTH_HEIGHT, HIGH_LOW(WIDE_WIDTH, WIDE_ROWS) } } },
		{ "DST_HEIGHT_WIDTH", { { W218X_DST_X_Y, 0 }, { W218X_DST_HEIGHT_WIDTH, HIGH_LOW(WIDE_ROWS, WIDE_WIDTH) } } },
		{ "DST_WIDTH_X", { { W218X_DST_HEIGHT_Y, HIGH_LOW(WIDE_ROWS, 0) },
			{ W218X_DST_WIDTH_X, HIGH_LOW(WIDE_WIDTH, 0) } } },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		for (uint32_t offset = 0; offset < WIDE_PITCH * (WIDE_ROWS + 1) * sizeof(uint16_t); offset += sizeof(uint32_t))
			ati_write32(SURFACE + offset, HIGH_LOW(UNTOUCHED, UNTOUCHED));
		configure_fill();
		ati_mm_write(W218X_DST_PITCH, WIDE_PITCH);
		for (uint32_t j = 0; j < ARRAY_SIZE(CASES[i].writes); j++)
			ati_mm_write(CASES[i].writes[j].offset, CASES[i].writes[j].value);
		bool is_idle = ati_engine_wait_idle(stopwatch_get(), TIMEOUT_US);
		uint32_t errors = 0;
		for (uint32_t pixel = 0; pixel < WIDE_PITCH * (WIDE_ROWS + 1); pixel += 2) {
			bool is_inside = pixel % WIDE_PITCH < WIDE_WIDTH && pixel / WIDE_PITCH < WIDE_ROWS;
			uint32_t color = is_inside ? COLOR : UNTOUCHED;
			errors += ati_read(SURFACE + pixel * sizeof(uint16_t)) != HIGH_LOW(color, color);
		}
		test_check(CASES[i].name, is_idle && errors == 0);
	}
}

static void test_line_end(void) {
	test_category("Line end");
	static const struct {
		const char *name;
		uint32_t debug;
		uint32_t length;
	} CASES[] = {
		{ "a line crosses row 255 and leaves its end point", 0, LINE_LENGTH },
		{ "DEBUG0.LINE_LAST_POINT draws the end point", W218X_DEBUG0_LINE_LAST_POINT, LINE_LENGTH + 1 },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		surface_clear();
		configure_fill();
		ati_mm_write(W218X_DST_OFFSET, SURFACE - LOW_LINE_Y * PITCH * sizeof(uint16_t));
		ati_mm_write(W218X_DEBUG0, CASES[i].debug);
		ati_mm_write(W218X_DST_LINE_START, HIGH_LOW(LOW_LINE_Y, LINE_X));
		ati_mm_write(W218X_DST_LINE_END, HIGH_LOW(LOW_LINE_Y + LINE_LENGTH, LINE_X));
		bool is_idle = ati_engine_wait_idle(stopwatch_get(), TIMEOUT_US);
		ati_mm_write(W218X_DEBUG0, 0);
		surface_read();
		const struct rect line = { LINE_X, 0, 1, CASES[i].length };
		if (!test_check(CASES[i].name, is_idle && is_only_rect_drawn(&line)))
			print_changed_area();
	}
}

static void configure_copy(void) {
	surface_clear();
	configure_fill();
	ati_mm_write(W218X_DP_GUI_MASTER_CNTL, GMC_SRCCOPY_16BPP);
	ati_mm_write(W218X_SRC_OFFSET, SOURCE);
	ati_mm_write(W218X_SRC_PITCH, PITCH);
	ati_mm_write(W218X_DST_X_Y, 0);
	ati_mm_write(W218X_SRC_X_Y, 0);
}

static uint16_t reverse_bits_in_bytes(uint16_t value) {
	uint16_t reversed = 0;
	for (uint32_t bit = 0; bit < 16; bit++)
		reversed |= ((value >> bit) & 1) << (bit ^ 7);
	return reversed;
}

static void test_source_stream(void) {
	test_category("Source stream");
	configure_copy();
	ati_mm_update(W218X_DP_MIX, 0, W218X_DP_MIX_DIS_ROP_SRC_USES_DST_W_H);
	ati_mm_write(W218X_SRC_WIDTH, STREAM_WIDTH);
	ati_mm_write(W218X_SRC_HEIGHT, STREAM_HEIGHT);
	ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(16, 4));
	bool is_idle = ati_engine_wait_idle(stopwatch_get(), TIMEOUT_US);
	surface_read();
	uint32_t errors = 0;
	for (uint32_t i = 0; i < 16 * 4; i++) {
		uint32_t position = i % (STREAM_WIDTH * STREAM_HEIGHT);
		errors += pixels[i / 16][i % 16] != position / STREAM_WIDTH * PITCH + position % STREAM_WIDTH;
	}
	test_check("DIS_ROP_SRC_USES_DST_W_H repeats SRC_WIDTH * SRC_HEIGHT pixels", is_idle && errors == 0);
	ati_mm_write(W218X_DP_GUI_MASTER_CNTL, GMC_SRCCOPY_16BPP);
	test_check("DP_GUI_MASTER_CNTL keeps DIS_ROP_SRC_USES_DST_W_H",
		ati_mm_read(W218X_DP_MIX) & W218X_DP_MIX_DIS_ROP_SRC_USES_DST_W_H);
	ati_mm_update(W218X_DP_MIX, W218X_DP_MIX_DIS_ROP_SRC_USES_DST_W_H, 0);

	configure_copy();
	ati_mm_write(W218X_DEBUG0, W218X_DEBUG0_SRC_BIT_REVERSE);
	ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(PITCH, ROWS));
	is_idle = ati_engine_wait_idle(stopwatch_get(), TIMEOUT_US);
	ati_mm_write(W218X_DEBUG0, 0);
	surface_read();
	errors = 0;
	for (uint32_t i = 0; i < PITCH * ROWS; i++)
		errors += pixels[i / PITCH][i % PITCH] != reverse_bits_in_bytes(i);
	test_check("DEBUG0.SRC_BIT_REVERSE reverses the bits of every source byte", is_idle && errors == 0);
}

static void check_copy(const struct copy *copy) {
	configure_copy();
	for (uint32_t i = 0; i < copy->count; i++)
		ati_mm_write(copy->writes[i].offset, copy->writes[i].value);
	ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(2, 1));
	test_check("the engine becomes idle", ati_engine_wait_idle(stopwatch_get(), TIMEOUT_US));
	uint32_t first = copy->source_y * PITCH + copy->source_x;
	test_eq_u32(copy->name, HIGH_LOW(first + 1, first), ati_read(SURFACE));
}

static void test_source(void) {
	test_category("Source surface and position");
	static const struct copy COPIES[] = {
		{ "SRC_PITCH_OFFSET replaces SRC_OFFSET and SRC_PITCH",
			{ { W218X_SRC_OFFSET, SURFACE }, { W218X_SRC_PITCH, PITCH * 3 },
				{ W218X_SRC_PITCH_OFFSET, SURFACE_PITCH_OFFSET(SOURCE) },
				{ W218X_SRC_X_Y, HIGH_LOW(0, 1) } }, 4, 0, 1 },
		{ "DEFAULT_PITCH_OFFSET is the surface without GMC_SRC_PITCH_OFFSET_CNTL",
			{ { W218X_SRC_OFFSET, SURFACE }, { W218X_SRC_PITCH, PITCH * 3 },
				{ W218X_DEFAULT_PITCH_OFFSET, SURFACE_PITCH_OFFSET(SOURCE) },
				{ W218X_DP_GUI_MASTER_CNTL, GMC_SRCCOPY_16BPP & ~W218X_DP_GUI_MASTER_CNTL_GMC_SRC_PITCH_OFFSET_CNTL },
				{ W218X_SRC_X_Y, HIGH_LOW(0, 1) } }, 5, 0, 1 },
		{ "SRC_X and SRC_Y", { { W218X_SRC_X, 5 }, { W218X_SRC_Y, 3 } }, 2, 5, 3 },
		{ "SRC_Y_X", { { W218X_SRC_Y_X, HIGH_LOW(3, 5) } }, 1, 5, 3 },
	};
	for (uint32_t i = 0; i < ROWS * PITCH; i += 2)
		ati_write32(SOURCE + i * 2, HIGH_LOW(i + 1, i));
	for (uint32_t i = 0; i < ARRAY_SIZE(COPIES); i++)
		check_copy(&COPIES[i]);
}

static void test_single_coordinates(void) {
	test_category("Registers of single coordinates");
	static const struct {
		const char *name;
		uint32_t pair;
		uint32_t first;
		uint32_t second;
	} PAIRS[] = {
		{ "DST_X_Y writes DST_X and DST_Y", W218X_DST_X_Y, W218X_DST_X, W218X_DST_Y },
		{ "SRC_X_Y writes SRC_X and SRC_Y", W218X_SRC_X_Y, W218X_SRC_X, W218X_SRC_Y },
		{ "SRC2_X_Y writes SRC2_X and SRC2_Y", W218X_SRC2_X_Y, W218X_SRC2_X, W218X_SRC2_Y },
		{ "SC_TOP_LEFT writes SC_TOP and SC_LEFT", W218X_SC_TOP_LEFT, W218X_SC_TOP, W218X_SC_LEFT },
		{ "SC_BOTTOM_RIGHT writes SC_BOTTOM and SC_RIGHT", W218X_SC_BOTTOM_RIGHT, W218X_SC_BOTTOM, W218X_SC_RIGHT },
		{ "SRC_SC_BOTTOM_RIGHT writes SRC_SC_BOTTOM and SRC_SC_RIGHT", W218X_SRC_SC_BOTTOM_RIGHT, W218X_SRC_SC_BOTTOM,
			W218X_SRC_SC_RIGHT },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(PAIRS); i++) {
		ati_mm_write(PAIRS[i].pair, HIGH_LOW(7, 9));
		uint32_t first = ati_mm_read(PAIRS[i].first);
		test_eq_u32(PAIRS[i].name, HIGH_LOW(7, 9), HIGH_LOW(first, ati_mm_read(PAIRS[i].second)));
	}
}

int main(void) {
	test_start("ATI W218x 2D position, size and surface registers");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	test_position_and_size();
	test_destination_surface();
	test_source();
	test_source_stream();
	test_wide_operations();
	test_line_end();
	test_single_coordinates();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
