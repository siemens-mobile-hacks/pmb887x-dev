#include <pmb887x.h>

#include "s1d/common/s1d.h"
#include "s1d/s1d13732/common/s1d13732-board.h"
#include "s1d/s1d13732/common/s1d13732-capture.h"
#include "s1d/s1d13732/common/s1d13732-host.h"
#include "s1d/s1d13732/common/s1d13732-yuv.h"
#include "test.h"

#define IMAGE_WIDTH 32U
#define IMAGE_HEIGHT 32U
#define IMAGE_SIZE (IMAGE_WIDTH * IMAGE_HEIGHT)
#define IMAGE_ADDRESS 0U
#define OUTPUT_ADDRESS 0x20000U
#define LUT1_SIZE 256U

enum scaling_mode {
	SCALING_NONE = S1D13732_CAPTURE_RESIZE_OP_1_VALUE_NONE,
	SCALING_REDUCTION = S1D13732_CAPTURE_RESIZE_OP_1_VALUE_REDUCTION,
	SCALING_AVERAGE = S1D13732_CAPTURE_RESIZE_OP_1_VALUE_REDUCTION_H_AVG,
};

struct resize_case {
	const char *name;
	uint8_t x;
	uint8_t y;
	uint8_t width;
	uint8_t height;
	uint8_t horizontal;
	uint8_t vertical;
	enum scaling_mode mode;
};

static const struct resize_case CASES[] = {
	{ "full image", 0, 0, 32, 32, 1, 1, SCALING_NONE },
	{ "trimming", 6, 3, 16, 9, 1, 1, SCALING_NONE },
	{ "1/2 reduction", 0, 0, 32, 32, 2, 2, SCALING_REDUCTION },
	{ "1/3 reduction", 0, 0, 30, 30, 3, 3, SCALING_REDUCTION },
	{ "1/4 reduction", 0, 0, 32, 32, 4, 4, SCALING_REDUCTION },
	{ "1/5 reduction", 0, 0, 30, 30, 5, 5, SCALING_REDUCTION },
	{ "1/8 reduction", 0, 0, 32, 32, 8, 8, SCALING_REDUCTION },
	{ "1/2 x 1/3 reduction", 0, 0, 32, 30, 2, 3, SCALING_REDUCTION },
	{ "1/4 x 1/1 reduction", 0, 0, 32, 32, 4, 1, SCALING_REDUCTION },
	{ "trimming and 1/2 reduction", 4, 5, 24, 20, 2, 2, SCALING_REDUCTION },
	{ "1/2 average", 0, 0, 32, 32, 2, 2, SCALING_AVERAGE },
	{ "1/4 average", 0, 0, 32, 32, 4, 4, SCALING_AVERAGE },
	{ "1/8 average", 0, 0, 32, 32, 8, 8, SCALING_AVERAGE },
};

static uint16_t input_pixels[IMAGE_SIZE];
static uint16_t output_pixels[IMAGE_SIZE];

static uint8_t get_level(uint32_t x, uint32_t y) {
	return (x * 0x4D) ^ (y * 0x93) ^ (x * y);
}

static uint8_t get_expected_level(const struct resize_case *test, uint32_t x, uint32_t y) {
	uint32_t block_x = test->x + x * test->horizontal;
	uint32_t source_y = test->y + y * test->vertical + (test->vertical - 1) / 2;

	if (test->mode != SCALING_AVERAGE)
		return get_level(block_x + (test->horizontal - 1) / 2, source_y);

	uint32_t sum = 0;
	for (uint32_t i = 0; i < test->horizontal; i++)
		sum += get_level(block_x + i, source_y);
	return sum / test->horizontal;
}

static void check_output(const struct resize_case *test, bool complete) {
	uint32_t width = test->width / test->horizontal, height = test->height / test->vertical;
	uint32_t mismatches = 0;

	for (uint32_t y = 0; y < height && complete; y++) {
		for (uint32_t x = 0; x < width; x++) {
			uint8_t expected = get_expected_level(test, x, y), actual = output_pixels[y * width + x] >> 8;
			if (expected == actual)
				continue;
			if (mismatches++ < 4)
				printf("# (%lu, %lu): expected %02X, actual %02X\n", x, y, expected, actual);
		}
	}
	test_check(test->name, complete && mismatches == 0);
}

static void test_capture_resizer(void) {
	test_category("Capture resizer");
	for (uint32_t i = 0; i < LUT1_SIZE; i++) {
		s1d13732_register_write(S1D13732_LUT1_DATA_0(i), (i << 8) | i);
		s1d13732_register_write(S1D13732_LUT1_DATA_1(i), i);
	}
	for (uint32_t y = 0; y < IMAGE_HEIGHT; y++) {
		for (uint32_t x = 0; x < IMAGE_WIDTH; x += 2)
			input_pixels[(y * IMAGE_WIDTH + x) / 2] = (get_level(x + 1, y) << 8) | get_level(x, y);
	}
	s1d_memory_write(IMAGE_ADDRESS, input_pixels, IMAGE_SIZE);
	s1d13732_register_write(S1D13732_DISP_MODE_0, S1D13732_DISP_MODE_0_MAIN_WIN_BPP_BPP8);
	s1d13732_register_write(S1D13732_MAIN_WIN_LINE_ADDR_OFFSET, IMAGE_WIDTH);

	s1d13732_capture_init();
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		const struct resize_case *test = &CASES[i];
		uint32_t width = test->width / test->horizontal, height = test->height / test->vertical;
		s1d13732_capture_configure(
			IMAGE_WIDTH,
			IMAGE_HEIGHT,
			(struct s1d13732_capture_window) { test->x, test->y, test->width, test->height }
		);
		s1d13732_capture_set_output_size(width, height);
		s1d13732_capture_set_scaling(test->horizontal, test->vertical, test->mode);
		check_output(test, s1d13732_capture_run(output_pixels, width * height));
	}
}

static void test_view_resizer(void) {
	uint16_t yrc_mode = S1D13732_YRC_MODE_BYPASS_EN | S1D13732_YRC_MODE_OUTPUT_DATA_FORMAT;

	test_category("View resizer");
	for (uint32_t y = 0; y < IMAGE_HEIGHT; y++) {
		for (uint32_t x = 0; x < IMAGE_WIDTH; x++)
			input_pixels[y * IMAGE_WIDTH + x] = get_level(x, y) << 8;
	}

	s1d13732_yuv_configure(IMAGE_WIDTH, IMAGE_HEIGHT, OUTPUT_ADDRESS);
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		const struct resize_case *test = &CASES[i];
		uint32_t width = test->width / test->horizontal, height = test->height / test->vertical;
		s1d13732_yuv_set_window(test->x, test->y, test->width, test->height);
		s1d13732_yuv_set_scaling(test->horizontal, test->vertical, test->mode);
		s1d13732_yuv_start(yrc_mode);
		bool complete = s1d13732_yuv_send(input_pixels, IMAGE_SIZE);
		s1d_memory_read(OUTPUT_ADDRESS, output_pixels, width * height * sizeof(output_pixels[0]));
		check_output(test, complete);
	}
}

int main(void) {
	test_start("S1D13732 resizers");
	s1d_init();
	s1d13732_board_release_fpdat();
	s1d_start();
	test_capture_resizer();
	test_view_resizer();
	return test_finish();
}
