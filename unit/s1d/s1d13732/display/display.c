#include <pmb887x.h>

#include "s1d/common/s1d.h"
#include "s1d/s1d13732/common/s1d13732-board.h"
#include "s1d/s1d13732/common/s1d13732-capture.h"
#include "s1d/s1d13732/common/s1d13732-host.h"
#include "test.h"

#define FRAME_WIDTH 16U
#define FRAME_HEIGHT 8U
#define MAIN_ADDRESS 0x0000U
#define MAIN_STRIDE 20U
#define MAIN_SIZE 16U
#define PIP_ADDRESS 0x2004U
#define PIP_STRIDE 40U
#define PIP_BYTES_PER_PIXEL 4U
#define PIP_X 5U
#define PIP_Y 2U
#define PIP_WIDTH 8U
#define PIP_HEIGHT 4U
#define LUT1_SIZE 256U
#define LUT2_SIZE 64U
#define MODE_MAIN (S1D13732_DISP_MODE_0_MAIN_WIN_BPP_BPP8 | S1D13732_DISP_MODE_0_DISP_MODE_MAIN_WIN)
#define MODE_PIP \
	(S1D13732_DISP_MODE_0_MAIN_WIN_BPP_BPP8 | S1D13732_DISP_MODE_0_PIP_WIN_BPP_BPP32 | \
	S1D13732_DISP_MODE_0_LUT2_BYPASS_EN | S1D13732_DISP_MODE_0_DISP_MODE_PIP_WIN)
#define MODE_OVERLAY (MODE_PIP | S1D13732_DISP_MODE_0_DISP_MODE_PIP_WITH_OVERLAY)

struct scan {
	int8_t column;
	int8_t row;
	int8_t column_per_x;
	int8_t row_per_x;
	int8_t column_per_y;
	int8_t row_per_y;
	uint8_t x_shift;
	uint8_t y_shift;
};

struct point {
	int column;
	int row;
};

static const struct scan SCAN_NORMAL = { .column_per_x = 1, .row_per_y = 1 };

static uint16_t captured_frame[FRAME_HEIGHT][FRAME_WIDTH];
static uint8_t expected_frame[FRAME_HEIGHT][FRAME_WIDTH];

static uint8_t get_main_pixel(uint32_t column, uint32_t row) {
	return (row << 4) | column;
}

static uint8_t get_pip_pixel(uint32_t column, uint32_t row) {
	return 0x87 + row * 0x1B + column * 3;
}

static void lut1_write(uint32_t index, uint8_t red, uint8_t green, uint8_t blue) {
	s1d13732_register_write(S1D13732_LUT1_DATA_0(index), (green << 8) | red);
	s1d13732_register_write(S1D13732_LUT1_DATA_1(index), blue);
}

static void lut2_write(uint32_t index, uint8_t red, uint8_t green, uint8_t blue) {
	s1d13732_register_write(S1D13732_LUT2_DATA_0(index), (green << 8) | red);
	s1d13732_register_write(S1D13732_LUT2_DATA_1(index), blue);
}

static void configure_main(uint16_t mode, uint32_t address, uint32_t line_offset) {
	s1d13732_register_write(S1D13732_DISP_MODE_1, S1D13732_DISP_MODE_1_LCD_OUTPUT_PORT_LCD1 | mode);
	s1d13732_register_write(S1D13732_MAIN_WIN_DISP_START_ADDR_0, address & 0xFFFF);
	s1d13732_register_write(S1D13732_MAIN_WIN_DISP_START_ADDR_1, address >> 16);
	s1d13732_register_write(S1D13732_MAIN_WIN_LINE_ADDR_OFFSET, line_offset);
}

static void configure_pip(uint32_t address, uint32_t line_offset) {
	s1d13732_register_write(S1D13732_PIP_DISP_START_ADDR_0, address & 0xFFFF);
	s1d13732_register_write(S1D13732_PIP_DISP_START_ADDR_1, address >> 16);
	s1d13732_register_write(S1D13732_PIP_WIN_LINE_ADDR_OFFSET, line_offset);
	s1d13732_register_write(S1D13732_PIP_X_START_POSITIONS, PIP_X);
	s1d13732_register_write(S1D13732_PIP_Y_START_POSITIONS, PIP_Y);
	s1d13732_register_write(S1D13732_PIP_X_END_POSITIONS, PIP_X + PIP_WIDTH - 1);
	s1d13732_register_write(S1D13732_PIP_Y_END_POSITIONS, PIP_Y + PIP_HEIGHT - 1);
}

static void prepare_memory(void) {
	for (uint32_t row = 0; row < MAIN_SIZE; row++) {
		uint16_t line[MAIN_SIZE / 2];
		for (uint32_t i = 0; i < ARRAY_SIZE(line); i++)
			line[i] = (get_main_pixel(i * 2 + 1, row) << 8) | get_main_pixel(i * 2, row);
		s1d_memory_write(MAIN_ADDRESS + row * MAIN_STRIDE, line, sizeof(line));
	}
	for (uint32_t row = 0; row < PIP_HEIGHT; row++) {
		uint16_t line[PIP_WIDTH * 2];
		for (uint32_t column = 0; column < PIP_WIDTH; column++) {
			uint8_t level = get_pip_pixel(column, row);
			line[column * 2] = (level << 8) | level;
			line[column * 2 + 1] = level;
		}
		s1d_memory_write(PIP_ADDRESS + row * PIP_STRIDE, line, sizeof(line));
	}
	for (uint32_t i = 0; i < LUT1_SIZE; i++)
		lut1_write(i, i, i, i);
}

static struct point get_scan_point(const struct scan *scan, uint32_t x, uint32_t y) {
	int step_x = x >> scan->x_shift, step_y = y >> scan->y_shift;
	return (struct point) {
		.column = scan->column + scan->column_per_x * step_x + scan->column_per_y * step_y,
		.row = scan->row + scan->row_per_x * step_x + scan->row_per_y * step_y,
	};
}

static void prepare_expected_main(const struct scan *scan) {
	for (uint32_t y = 0; y < FRAME_HEIGHT; y++) {
		for (uint32_t x = 0; x < FRAME_WIDTH; x++) {
			struct point point = get_scan_point(scan, x, y);
			expected_frame[y][x] = get_main_pixel(point.column, point.row);
		}
	}
}

static void prepare_expected_pip(const struct scan *scan) {
	for (uint32_t y = 0; y < PIP_HEIGHT; y++) {
		for (uint32_t x = 0; x < PIP_WIDTH; x++) {
			struct point point = get_scan_point(scan, x, y);
			expected_frame[PIP_Y + y][PIP_X + x] = get_pip_pixel(point.column, point.row);
		}
	}
}

static uint8_t get_luma(uint32_t x, uint32_t y) {
	return captured_frame[y][x] >> 8;
}

static bool capture_frame(void) {
	return s1d13732_capture_run(&captured_frame[0][0], FRAME_WIDTH * FRAME_HEIGHT);
}

static void check_frame(const char *name) {
	bool complete = capture_frame();
	uint32_t mismatches = 0;

	for (uint32_t y = 0; y < FRAME_HEIGHT && complete; y++) {
		for (uint32_t x = 0; x < FRAME_WIDTH; x++) {
			if (get_luma(x, y) == expected_frame[y][x])
				continue;
			if (mismatches++ < 4)
				printf("# (%lu, %lu): expected %02X, actual %02X\n", x, y, expected_frame[y][x], get_luma(x, y));
		}
	}
	test_check(name, complete && mismatches == 0);
}

static void test_main_window(void) {
	static const struct {
		const char *name;
		uint16_t mode;
		uint16_t address;
		uint16_t line_offset;
		struct scan scan;
	} CASES[] = {
		{ "normal", 0, 0, MAIN_STRIDE, { .column_per_x = 1, .row_per_y = 1 } },
		{ "start address", 0, 3 * MAIN_STRIDE, MAIN_STRIDE, { .row = 3, .column_per_x = 1, .row_per_y = 1 } },
		{ "mirror", S1D13732_DISP_MODE_1_MAIN_WIN_MIRROR_EN, MAIN_SIZE - 1, MAIN_STRIDE,
			{ .column = MAIN_SIZE - 1, .column_per_x = -1, .row_per_y = 1 } },
		{ "90 degrees", S1D13732_DISP_MODE_1_MAIN_WIN_SWIVEL_MODE_ROTATE_90, MAIN_SIZE - 1, MAIN_STRIDE,
			{ .column = MAIN_SIZE - 1, .row_per_x = 1, .column_per_y = -1 } },
		{ "180 degrees", S1D13732_DISP_MODE_1_MAIN_WIN_SWIVEL_MODE_ROTATE_180,
			(FRAME_HEIGHT - 1) * MAIN_STRIDE + MAIN_SIZE - 1, MAIN_STRIDE,
			{ .column = MAIN_SIZE - 1, .row = FRAME_HEIGHT - 1, .column_per_x = -1, .row_per_y = -1 } },
		{ "270 degrees", S1D13732_DISP_MODE_1_MAIN_WIN_SWIVEL_MODE_ROTATE_270,
			(MAIN_SIZE - 1) * MAIN_STRIDE, MAIN_STRIDE,
			{ .row = MAIN_SIZE - 1, .row_per_x = -1, .column_per_y = 1 } },
		{ "horizontal doubling", 0, 0, MAIN_STRIDE | S1D13732_MAIN_WIN_LINE_ADDR_OFFSET_H_PIX_DOUBLING_EN,
			{ .column_per_x = 1, .row_per_y = 1, .x_shift = 1 } },
		{ "vertical doubling", 0, 0, MAIN_STRIDE | S1D13732_MAIN_WIN_LINE_ADDR_OFFSET_V_PIX_DOUBLING_EN,
			{ .column_per_x = 1, .row_per_y = 1, .y_shift = 1 } },
	};

	test_category("Main window scan");
	s1d13732_register_write(S1D13732_DISP_MODE_0, MODE_MAIN);
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		configure_main(CASES[i].mode, MAIN_ADDRESS + CASES[i].address, CASES[i].line_offset);
		prepare_expected_main(&CASES[i].scan);
		check_frame(CASES[i].name);
	}
	configure_main(0, MAIN_ADDRESS, MAIN_STRIDE);
}

static void test_pip_window(void) {
	static const struct {
		const char *name;
		uint16_t mode;
		uint16_t address;
		uint16_t line_offset;
		struct scan scan;
	} CASES[] = {
		{ "normal", 0, 0, PIP_STRIDE, { .column_per_x = 1, .row_per_y = 1 } },
		{ "mirror", S1D13732_DISP_MODE_1_PIP_WIN_MIRROR_EN, (PIP_WIDTH - 1) * PIP_BYTES_PER_PIXEL, PIP_STRIDE,
			{ .column = PIP_WIDTH - 1, .column_per_x = -1, .row_per_y = 1 } },
		{ "180 degrees", S1D13732_DISP_MODE_1_PIP_WIN_SWIVEL_MODE_ROTATE_180,
			(PIP_HEIGHT - 1) * PIP_STRIDE + (PIP_WIDTH - 1) * PIP_BYTES_PER_PIXEL, PIP_STRIDE,
			{ .column = PIP_WIDTH - 1, .row = PIP_HEIGHT - 1, .column_per_x = -1, .row_per_y = -1 } },
		{ "doubling", 0, 0,
			PIP_STRIDE | S1D13732_PIP_WIN_LINE_ADDR_OFFSET_H_PIX_DOUBLING_EN |
				S1D13732_PIP_WIN_LINE_ADDR_OFFSET_V_PIX_DOUBLING_EN,
			{ .column_per_x = 1, .row_per_y = 1, .x_shift = 1, .y_shift = 1 } },
	};

	test_category("PIP+ window scan");
	s1d13732_register_write(S1D13732_DISP_MODE_0, MODE_PIP);
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		configure_main(CASES[i].mode, MAIN_ADDRESS, MAIN_STRIDE);
		configure_pip(PIP_ADDRESS + CASES[i].address, CASES[i].line_offset);
		prepare_expected_main(&SCAN_NORMAL);
		prepare_expected_pip(&CASES[i].scan);
		check_frame(CASES[i].name);
	}
	configure_main(0, MAIN_ADDRESS, MAIN_STRIDE);
	configure_pip(PIP_ADDRESS, PIP_STRIDE);
}

enum overlay_function {
	OVERLAY_TRANSPARENT,
	OVERLAY_AVERAGE,
	OVERLAY_AND,
	OVERLAY_OR,
	OVERLAY_INVERT,
};

static uint8_t mix_overlay(enum overlay_function function, uint8_t pip, uint8_t key) {
	switch (function) {
		case OVERLAY_TRANSPARENT:
			return pip;
		case OVERLAY_AVERAGE:
			return (pip + key) / 2;
		case OVERLAY_AND:
			return pip & key;
		case OVERLAY_OR:
			return pip | key;
		case OVERLAY_INVERT:
			return ~pip;
	}
	return 0;
}

static void configure_overlay_key(uint16_t red_register, uint8_t level) {
	for (uint32_t i = 0; i < 3; i++)
		s1d13732_register_write(red_register + i * 2, level);
}

static void test_overlay(void) {
	static const struct {
		const char *name;
		enum overlay_function function;
		uint16_t red_register;
		uint16_t enable;
	} FUNCTIONS[] = {
		{ "transparent", OVERLAY_TRANSPARENT, S1D13732_TRANSP_OVERLAY_KEY_COLOR_RED_DATA,
			S1D13732_OVERLAY_MISC_TRANSP_OVERLAY_KEY_COLOR_EN },
		{ "average", OVERLAY_AVERAGE, S1D13732_AVG_OVERLAY_KEY_COLOR_RED_DATA,
			S1D13732_OVERLAY_MISC_AVG_OVERLAY_KEY_COLOR_EN },
		{ "AND", OVERLAY_AND, S1D13732_AND_OVERLAY_KEY_COLOR_RED_DATA, S1D13732_OVERLAY_MISC_AND_OVERLAY_KEY_COLOR_EN },
		{ "OR", OVERLAY_OR, S1D13732_OR_OVERLAY_KEY_COLOR_RED_DATA, S1D13732_OVERLAY_MISC_OR_OVERLAY_KEY_COLOR_EN },
		{ "INV", OVERLAY_INVERT, S1D13732_INV_OVERLAY_KEY_COLOR_RED_DATA,
			S1D13732_OVERLAY_MISC_INV_OVERLAY_KEY_COLOR_EN },
	};
	static const struct {
		const char *name;
		uint16_t bits;
		uint8_t pip_shift;
		uint8_t main_shift;
	} SHIFTS[] = {
		{ "no shift", 0, 0, 0 },
		{ "PIP+ shift", S1D13732_OVERLAY_MISC_PIP_WIN_BIT_SHIFT, 1, 0 },
		{ "main shift", S1D13732_OVERLAY_MISC_MAIN_WIN_BIT_SHIFT, 0, 1 },
	};
	uint32_t key_x = PIP_X + 3, key_y = PIP_Y + 1;
	uint8_t key = get_main_pixel(key_x, key_y);
	uint8_t pip = get_pip_pixel(key_x - PIP_X, key_y - PIP_Y);

	test_category("PIP+ overlay");
	s1d13732_register_write(S1D13732_DISP_MODE_0, MODE_OVERLAY);
	for (uint32_t i = 0; i < ARRAY_SIZE(FUNCTIONS); i++) {
		configure_overlay_key(FUNCTIONS[i].red_register, key);
		for (uint32_t j = 0; j < ARRAY_SIZE(SHIFTS); j++) {
			char name[48];
			s1d13732_register_write(S1D13732_OVERLAY_MISC, FUNCTIONS[i].enable | SHIFTS[j].bits);
			prepare_expected_main(&SCAN_NORMAL);
			expected_frame[key_y][key_x] = mix_overlay(
				FUNCTIONS[i].function,
				pip >> SHIFTS[j].pip_shift,
				key >> SHIFTS[j].main_shift
			);
			snprintf(name, sizeof(name), "%s, %s", FUNCTIONS[i].name, SHIFTS[j].name);
			check_frame(name);
		}
	}

	uint16_t enabled = 0;
	for (uint32_t i = ARRAY_SIZE(FUNCTIONS); i > 0; i--) {
		char name[48];
		enabled |= FUNCTIONS[i - 1].enable;
		s1d13732_register_write(S1D13732_OVERLAY_MISC, enabled);
		prepare_expected_main(&SCAN_NORMAL);
		expected_frame[key_y][key_x] = mix_overlay(FUNCTIONS[i - 1].function, pip, key);
		snprintf(name, sizeof(name), "%s has priority", FUNCTIONS[i - 1].name);
		check_frame(name);
	}
	s1d13732_register_write(S1D13732_OVERLAY_MISC, 0);
}

static void check_first_pixel(const char *name, uint8_t expected) {
	bool complete = capture_frame();
	test_eq_u32(name, expected, complete ? get_luma(0, 0) : 0);
}

static void test_lut(void) {
	uint16_t pixels_332 = 0xB6B6;
	uint16_t pixel_565 = (21 << 11) | (42 << 5) | 11;

	test_category("Look-up tables");
	for (uint32_t i = 0; i < LUT1_SIZE; i++)
		lut1_write(i, 0, 0, 0);
	for (uint32_t i = 0; i < LUT2_SIZE; i++)
		lut2_write(i, 0, 0, 0);

	configure_pip(PIP_ADDRESS, PIP_STRIDE);
	s1d13732_register_write(S1D13732_PIP_X_START_POSITIONS, 0);
	s1d13732_register_write(S1D13732_PIP_Y_START_POSITIONS, 0);

	uint16_t pixels[2] = { pixel_565, pixel_565 };
	s1d_memory_write(MAIN_ADDRESS, pixels, sizeof(pixels));
	s1d13732_register_write(S1D13732_DISP_MODE_0, S1D13732_DISP_MODE_0_MAIN_WIN_BPP_BPP16);
	lut1_write(21, 0xC5, 0, 0);
	lut1_write(42, 0, 0xC5, 0);
	lut1_write(11, 0, 0, 0xC5);
	check_first_pixel("LUT1, RGB565 indexes", 0xC5);

	s1d_memory_write(PIP_ADDRESS, pixels, sizeof(pixels));
	s1d13732_register_write(
		S1D13732_DISP_MODE_0,
		S1D13732_DISP_MODE_0_PIP_WIN_BPP_BPP16 | S1D13732_DISP_MODE_0_DISP_MODE_PIP_WIN
	);
	lut2_write(42, 0xC5, 0xC5, 0);
	lut2_write(22, 0, 0, 0xC5);
	check_first_pixel("LUT2, RGB565 indexes", 0xC5);

	s1d_memory_write(PIP_ADDRESS, &pixels_332, sizeof(pixels_332));
	s1d13732_register_write(
		S1D13732_DISP_MODE_0,
		S1D13732_DISP_MODE_0_PIP_WIN_BPP_BPP8 | S1D13732_DISP_MODE_0_DISP_MODE_PIP_WIN
	);
	lut2_write(42, 0, 0, 0);
	lut2_write(22, 0, 0, 0);
	lut2_write(40, 0xC5, 0xC5, 0);
	lut2_write(32, 0, 0, 0xC5);
	check_first_pixel("LUT2, RGB332 indexes", 0xC5);
}

int main(void) {
	test_start("S1D13732 display");
	s1d_init();
	s1d13732_board_release_fpdat();
	s1d_start();

	s1d13732_capture_init();
	s1d13732_capture_configure(
		FRAME_WIDTH,
		FRAME_HEIGHT,
		(struct s1d13732_capture_window) { 0, 0, FRAME_WIDTH, FRAME_HEIGHT }
	);
	prepare_memory();
	test_main_window();
	test_pip_window();
	test_overlay();
	test_lut();
	return test_finish();
}
