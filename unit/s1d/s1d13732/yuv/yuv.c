#include <pmb887x.h>

#include "s1d/common/s1d.h"
#include "s1d/s1d13732/common/s1d13732-board.h"
#include "s1d/s1d13732/common/s1d13732-capture.h"
#include "s1d/s1d13732/common/s1d13732-host.h"
#include "s1d/s1d13732/common/s1d13732-yuv.h"
#include "test.h"

#define COLORS 8U
#define FRAME_WIDTH 16U
#define FRAME_HEIGHT 16U
#define FRAME_PIXELS (FRAME_WIDTH * FRAME_HEIGHT)
#define SOURCE_WIDTH (COLORS * 2)
#define SOURCE_HEIGHT 2U
#define SOURCE_ADDRESS 0U
#define OUTPUT_ADDRESS 0x20000U
#define SECOND_OUTPUT_ADDRESS 0x30000U
#define RECT_STRIDE 40U
#define UNTOUCHED 0x5A5AU
#define U_FIX 0x12U
#define V_FIX 0x34U
#define CHROMA_OFFSET 0x80U

struct yuv {
	uint8_t y;
	uint8_t u;
	uint8_t v;
};

static uint16_t input_pixels[FRAME_PIXELS];
static uint16_t output_pixels[RECT_STRIDE * FRAME_HEIGHT];

static void prepare_input(const struct yuv *colors) {
	for (uint32_t i = 0; i < FRAME_PIXELS; i += 2) {
		const struct yuv *color = &colors[(i / 2) % COLORS];
		input_pixels[i] = (color->y << 8) | color->u;
		input_pixels[i + 1] = (color->y << 8) | color->v;
	}
}

static void clear_output(uint32_t address, uint32_t count) {
	for (uint32_t i = 0; i < count; i++)
		output_pixels[i] = UNTOUCHED;
	s1d_memory_write(address, output_pixels, count * sizeof(output_pixels[0]));
}

static const struct yuv YUV_COLORS[COLORS] = {
	{ 16, 0, 0 }, { 235, 0, 0 }, { 128, 100, 0 }, { 128, 0, 100 },
	{ 128, 156, 0 }, { 128, 0, 156 }, { 90, 40, 200 }, { 200, 220, 60 },
};

static void test_yuv_to_rgb(void) {
	static const struct {
		const char *name;
		uint16_t mode;
		uint32_t colors[COLORS];
	} CASES[] = {
		{ "BT.709, YUV", S1D13732_YRC_MODE_TRANSFER_MODE_ITU_R_BT_709,
			{ 0x101010, 0xEBEBEB, 0x806EFF, 0xFF5280, 0x809200, 0x00AE80, 0x026DA4, 0xFFB285 } },
		{ "BT.470-6 M, YUV", S1D13732_YRC_MODE_TRANSFER_MODE_ITU_R_BT_470_6_SYSTEM_M,
			{ 0x101010, 0xEBEBEB, 0x805FFF, 0xFF3980, 0x80A100, 0x00C780, 0x0C75A1, 0xFFA988 } },
		{ "BT.470-6 B/G, YUV", S1D13732_YRC_MODE_TRANSFER_MODE_ITU_R_BT_470_6_SYSTEM_B_G,
			{ 0x101010, 0xEBEBEB, 0x805EFF, 0xFF3980, 0x80A200, 0x00C780, 0x0C74A1, 0xFFA988 } },
		{ "SMPTE 170M, YUV", S1D13732_YRC_MODE_TRANSFER_MODE_SMPTE_170M,
			{ 0x101010, 0xEBEBEB, 0x805EFF, 0xFF3980, 0x80A200, 0x00C780, 0x0C74A1, 0xFFA988 } },
		{ "SMPTE 240M, YUV", S1D13732_YRC_MODE_TRANSFER_MODE_SMPTE_240M,
			{ 0x101010, 0xEBEBEB, 0x806AFF, 0xFF5080, 0x809600, 0x00B080, 0x026CA3, 0xFFB386 } },
		{ "BT.709, YCbCr", S1D13732_YRC_MODE_INPUT_DATA_TYPE | S1D13732_YRC_MODE_TRANSFER_MODE_ITU_R_BT_709,
			{ 0x000000, 0xFFFFFF, 0x826DFF, 0xFF4D82, 0x829700, 0x00B782, 0x006CAA, 0xFFBE8A } },
		{ "BT.470-6 M, YCbCr",
			S1D13732_YRC_MODE_INPUT_DATA_TYPE | S1D13732_YRC_MODE_TRANSFER_MODE_ITU_R_BT_470_6_SYSTEM_M,
			{ 0x000000, 0xFFFFFF, 0x825CFF, 0xFF3282, 0x82A800, 0x00D282, 0x0074A7, 0xFFB48D } },
		{ "BT.470-6 B/G, YCbCr",
			S1D13732_YRC_MODE_INPUT_DATA_TYPE | S1D13732_YRC_MODE_TRANSFER_MODE_ITU_R_BT_470_6_SYSTEM_B_G,
			{ 0x000000, 0xFFFFFF, 0x825BFF, 0xFF3182, 0x82A900, 0x00D382, 0x0074A7, 0xFFB38D } },
		{ "SMPTE 170M, YCbCr", S1D13732_YRC_MODE_INPUT_DATA_TYPE | S1D13732_YRC_MODE_TRANSFER_MODE_SMPTE_170M,
			{ 0x000000, 0xFFFFFF, 0x825BFF, 0xFF3182, 0x82A900, 0x00D382, 0x0074A7, 0xFFB38D } },
		{ "SMPTE 240M, YCbCr", S1D13732_YRC_MODE_INPUT_DATA_TYPE | S1D13732_YRC_MODE_TRANSFER_MODE_SMPTE_240M,
			{ 0x000000, 0xFFFFFF, 0x8269FF, 0xFF4C82, 0x829B00, 0x00B882, 0x006AA9, 0xFFBF8B } },
	};

	test_category("YUV to RGB, 32 bpp");
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		uint32_t mismatches = 0;
		clear_output(OUTPUT_ADDRESS, COLORS * 4);
		s1d13732_yuv_start(CASES[i].mode | S1D13732_YRC_MODE_OUTPUT_BPP_BPP32);
		bool complete = s1d13732_yuv_send(input_pixels, FRAME_PIXELS);

		s1d_memory_read(OUTPUT_ADDRESS, output_pixels, COLORS * 4 * sizeof(output_pixels[0]));
		for (uint32_t color = 0; color < COLORS; color++) {
			uint32_t actual = ((uint32_t) output_pixels[color * 4 + 1] << 16) | output_pixels[color * 4];
			if (actual == CASES[i].colors[color])
				continue;
			mismatches++;
			printf("# color %lu: expected %06lX, actual %06lX\n", color, CASES[i].colors[color], actual);
		}
		test_check(CASES[i].name, complete && mismatches == 0);
	}
}

static uint32_t read_output_pair(uint32_t address) {
	s1d_memory_read(address, output_pixels, 2 * sizeof(output_pixels[0]));
	return ((uint32_t) output_pixels[0] << 16) | output_pixels[1];
}

static void test_output_formats(void) {
	static const struct {
		const char *name;
		uint16_t mode;
		uint32_t pair;
	} CASES[] = {
		{ "RGB565", S1D13732_YRC_MODE_TRANSFER_MODE_ITU_R_BT_470_6_SYSTEM_B_G, 0x0BB40BB4 },
		{ "YUYV", S1D13732_YRC_MODE_BYPASS_EN | S1D13732_YRC_MODE_OUTPUT_DATA_FORMAT, 0x5AA85A48 },
		{ "VYUY", S1D13732_YRC_MODE_BYPASS_EN, 0x485AA85A },
		{ "YUYV with fixed U",
			S1D13732_YRC_MODE_BYPASS_EN | S1D13732_YRC_MODE_OUTPUT_DATA_FORMAT | S1D13732_YRC_MODE_UV_FIX_U,
			0x5A125A48 },
		{ "YUYV with fixed V",
			S1D13732_YRC_MODE_BYPASS_EN | S1D13732_YRC_MODE_OUTPUT_DATA_FORMAT | S1D13732_YRC_MODE_UV_FIX_V,
			0x5AA85A34 },
		{ "YUYV with fixed U and V",
			S1D13732_YRC_MODE_BYPASS_EN | S1D13732_YRC_MODE_OUTPUT_DATA_FORMAT | S1D13732_YRC_MODE_UV_FIX_UV,
			0x5A125A34 },
	};
	uint32_t color_address = OUTPUT_ADDRESS + 6 * 4;

	test_category("YUV/RGB converter output formats");
	s1d13732_register_write(
		S1D13732_YRC_UV_DATA_FIX,
		(U_FIX << S1D13732_YRC_UV_DATA_FIX_U_DATA_FIX_SHIFT) | (V_FIX << S1D13732_YRC_UV_DATA_FIX_V_DATA_FIX_SHIFT)
	);
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		s1d13732_yuv_start(CASES[i].mode);
		bool complete = s1d13732_yuv_send(input_pixels, FRAME_PIXELS);
		test_eq_u32(CASES[i].name, CASES[i].pair, complete ? read_output_pair(color_address) : 0);
	}
}

static void check_buffers(const char *name, bool first_buffer) {
	uint32_t untouched = (UNTOUCHED << 16) | UNTOUCHED;
	uint32_t written = (((uint32_t) input_pixels[0] << 16) | input_pixels[1]) ^ ((CHROMA_OFFSET << 16) | CHROMA_OFFSET);

	clear_output(OUTPUT_ADDRESS, 2);
	clear_output(SECOND_OUTPUT_ADDRESS, 2);
	bool complete = s1d13732_yuv_send(input_pixels, FRAME_PIXELS);
	uint32_t first = read_output_pair(OUTPUT_ADDRESS), second = read_output_pair(SECOND_OUTPUT_ADDRESS);
	bool valid = first_buffer ? first == written && second == untouched : first == untouched && second == written;
	test_check(name, complete && valid);
}

static void test_write_modes(void) {
	uint16_t mode = S1D13732_YRC_MODE_BYPASS_EN | S1D13732_YRC_MODE_OUTPUT_DATA_FORMAT;
	uint32_t mismatches = 0;

	test_category("YUV/RGB converter write modes");
	clear_output(OUTPUT_ADDRESS, RECT_STRIDE * FRAME_HEIGHT);
	s1d13732_register_write(S1D13732_YRC_RECT_PIX_WIDTH, FRAME_WIDTH);
	s1d13732_register_write(S1D13732_YRC_RECT_LINE_ADDR_OFFSET, RECT_STRIDE);
	s1d13732_yuv_start(mode | S1D13732_YRC_MODE_RECT_WRITE_EN);
	bool complete = s1d13732_yuv_send(input_pixels, FRAME_PIXELS);
	s1d_memory_read(OUTPUT_ADDRESS, output_pixels, sizeof(output_pixels));
	for (uint32_t i = 0; i < RECT_STRIDE * FRAME_HEIGHT; i++) {
		uint32_t x = i % RECT_STRIDE, y = i / RECT_STRIDE;
		uint16_t expected = x < FRAME_WIDTH ? input_pixels[y * FRAME_WIDTH + x] ^ CHROMA_OFFSET : UNTOUCHED;
		if (output_pixels[i] != expected)
			mismatches++;
	}
	test_check("rectangular write leaves the rest of the lines", complete && mismatches == 0);

	s1d13732_register_write(S1D13732_YRC_WRITE_START_ADDR_1_0, SECOND_OUTPUT_ADDRESS & 0xFFFF);
	s1d13732_register_write(S1D13732_YRC_WRITE_START_ADDR_1_1, SECOND_OUTPUT_ADDRESS >> 16);
	s1d13732_yuv_start(mode | S1D13732_YRC_MODE_DOUBLE_BUF_WRITE_EN);
	check_buffers("first frame goes to buffer 0", true);
	check_buffers("second frame goes to buffer 1", false);
	check_buffers("third frame goes to buffer 0", true);
	s1d13732_yuv_start(mode | S1D13732_YRC_MODE_DOUBLE_BUF_WRITE_EN);
	check_buffers("converter reset selects buffer 0", true);
}

static const uint32_t RGB_COLORS[COLORS] = {
	0xFF0000, 0x00FF00, 0x0000FF, 0xFFFFFF, 0x000000, 0xFFFF00, 0x3C78C8, 0xC81E5A,
};

static void prepare_source(void) {
	uint16_t line[SOURCE_WIDTH * 2];

	for (uint32_t i = 0; i < SOURCE_WIDTH; i++) {
		line[i * 2] = RGB_COLORS[i / 2] & 0xFFFF;
		line[i * 2 + 1] = RGB_COLORS[i / 2] >> 16;
	}
	for (uint32_t y = 0; y < SOURCE_HEIGHT; y++)
		s1d_memory_write(SOURCE_ADDRESS + y * sizeof(line), line, sizeof(line));
	s1d13732_register_write(
		S1D13732_DISP_MODE_0,
		S1D13732_DISP_MODE_0_MAIN_WIN_BPP_BPP32 | S1D13732_DISP_MODE_0_LUT1_BYPASS_EN
	);
	s1d13732_register_write(S1D13732_MAIN_WIN_LINE_ADDR_OFFSET, sizeof(line));
}

static void test_rgb_to_yuv(void) {
	static const struct {
		const char *name;
		uint16_t mode;
		struct yuv colors[COLORS];
	} CASES[] = {
		{ "BT.709, YUV", S1D13732_RYC_CFG_TRANSFER_MODE_ITU_R_BT_709,
			{ { 0x36, 0xE2, 0x7F }, { 0xB6, 0x9D, 0x8C }, { 0x12, 0x7F, 0xF4 }, { 0xFF, 0xFF, 0x00 },
				{ 0x00, 0x00, 0x00 }, { 0xEC, 0x80, 0x0B }, { 0x71, 0x2E, 0xDE }, { 0x46, 0x0A, 0x52 } } },
		{ "BT.470-6 M, YUV", S1D13732_RYC_CFG_TRANSFER_MODE_ITU_R_BT_470_6_SYSTEM_M,
			{ { 0x4C, 0xD4, 0x7F }, { 0x96, 0xAB, 0x94 }, { 0x1C, 0x7F, 0xEB }, { 0xFF, 0x00, 0x00 },
				{ 0x00, 0x00, 0x00 }, { 0xE2, 0x80, 0x14 }, { 0x6E, 0x32, 0xDB }, { 0x57, 0x01, 0x50 } } },
		{ "BT.470-6 B/G, YUV", S1D13732_RYC_CFG_TRANSFER_MODE_ITU_R_BT_470_6_SYSTEM_B_G,
			{ { 0x4C, 0xD4, 0x7F }, { 0x95, 0xAB, 0x95 }, { 0x1D, 0x7F, 0xEB }, { 0xFF, 0x00, 0x00 },
				{ 0x00, 0x00, 0x00 }, { 0xE1, 0x80, 0x14 }, { 0x6F, 0x32, 0xDB }, { 0x57, 0x01, 0x50 } } },
		{ "SMPTE 170M, YUV", S1D13732_RYC_CFG_TRANSFER_MODE_SMPTE_170M,
			{ { 0x4C, 0xD4, 0x7F }, { 0x95, 0xAB, 0x95 }, { 0x1D, 0x7F, 0xEB }, { 0xFF, 0x00, 0x00 },
				{ 0x00, 0x00, 0x00 }, { 0xE1, 0x80, 0x14 }, { 0x6F, 0x32, 0xDB }, { 0x57, 0x01, 0x50 } } },
		{ "SMPTE 240M, YUV", S1D13732_RYC_CFG_TRANSFER_MODE_SMPTE_240M,
			{ { 0x36, 0xE2, 0x7F }, { 0xB2, 0x9E, 0x8E }, { 0x16, 0x7F, 0xF1 }, { 0xFF, 0x00, 0x00 },
				{ 0x00, 0x00, 0x00 }, { 0xE8, 0x80, 0x0E }, { 0x72, 0x2E, 0xDD }, { 0x47, 0x0A, 0x51 } } },
		{ "BT.709, YCbCr", S1D13732_RYC_CFG_YUV_DATA_TYPE | S1D13732_RYC_CFG_TRANSFER_MODE_ITU_R_BT_709,
			{ { 0x3E, 0xE6, 0x6F }, { 0xAC, 0xA9, 0x9A }, { 0x1F, 0x6F, 0xF5 }, { 0xEB, 0xFF, 0x00 },
				{ 0x10, 0x00, 0x00 }, { 0xDB, 0x90, 0x0A }, { 0x71, 0x29, 0xE2 }, { 0x4C, 0x09, 0x48 } } },
		{ "BT.470-6 M, YCbCr",
			S1D13732_RYC_CFG_YUV_DATA_TYPE | S1D13732_RYC_CFG_TRANSFER_MODE_ITU_R_BT_470_6_SYSTEM_M,
			{ { 0x51, 0xDA, 0x6F }, { 0x91, 0xB5, 0xA1 }, { 0x28, 0x6F, 0xEE }, { 0xEA, 0xFF, 0x00 },
				{ 0x10, 0x00, 0x00 }, { 0xD2, 0x90, 0x11 }, { 0x6F, 0x2C, 0xE0 }, { 0x5B, 0x01, 0x46 } } },
		{ "BT.470-6 B/G, YCbCr",
			S1D13732_RYC_CFG_YUV_DATA_TYPE | S1D13732_RYC_CFG_TRANSFER_MODE_ITU_R_BT_470_6_SYSTEM_B_G,
			{ { 0x51, 0xDA, 0x6F }, { 0x90, 0xB5, 0xA2 }, { 0x28, 0x6F, 0xED }, { 0xEB, 0xFF, 0x00 },
				{ 0x10, 0x00, 0x00 }, { 0xD2, 0x90, 0x12 }, { 0x6F, 0x2C, 0xDF }, { 0x5B, 0x01, 0x46 } } },
		{ "SMPTE 170M, YCbCr", S1D13732_RYC_CFG_YUV_DATA_TYPE | S1D13732_RYC_CFG_TRANSFER_MODE_SMPTE_170M,
			{ { 0x51, 0xDA, 0x6F }, { 0x90, 0xB5, 0xA2 }, { 0x28, 0x6F, 0xED }, { 0xEB, 0xFF, 0x00 },
				{ 0x10, 0x00, 0x00 }, { 0xD2, 0x90, 0x12 }, { 0x6F, 0x2C, 0xDF }, { 0x5B, 0x01, 0x46 } } },
		{ "SMPTE 240M, YCbCr", S1D13732_RYC_CFG_YUV_DATA_TYPE | S1D13732_RYC_CFG_TRANSFER_MODE_SMPTE_240M,
			{ { 0x3E, 0xE6, 0x6F }, { 0xA9, 0xA9, 0x9C }, { 0x23, 0x6F, 0xF3 }, { 0xEB, 0x00, 0x00 },
				{ 0x10, 0x00, 0x00 }, { 0xD7, 0x90, 0x0C }, { 0x72, 0x29, 0xE1 }, { 0x4D, 0x09, 0x47 } } },
	};
	static const struct s1d13732_capture_window WINDOW = { 0, 0, SOURCE_WIDTH, SOURCE_HEIGHT };

	test_category("RGB to YUV");
	prepare_source();
	s1d13732_capture_init();
	s1d13732_capture_configure(SOURCE_WIDTH, SOURCE_HEIGHT, WINDOW);
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		uint32_t mismatches = 0;
		s1d13732_register_write(S1D13732_RYC_CFG, CASES[i].mode);
		bool complete = s1d13732_capture_run(output_pixels, SOURCE_WIDTH * SOURCE_HEIGHT);
		for (uint32_t color = 0; color < COLORS; color++) {
			const struct yuv *expected = &CASES[i].colors[color];
			uint32_t luma = expected->y;
			uint32_t expected_pair = (luma << 24) | (expected->u << 16) | (luma << 8) | expected->v;
			uint32_t actual_pair = ((uint32_t) output_pixels[color * 2] << 16) | output_pixels[color * 2 + 1];
			if (actual_pair == expected_pair)
				continue;
			mismatches++;
			printf("# color %lu: expected %08lX, actual %08lX\n", color, expected_pair, actual_pair);
		}
		test_check(CASES[i].name, complete && mismatches == 0);
	}
}

int main(void) {
	test_start("S1D13732 YUV converters");
	s1d_init();
	s1d13732_board_release_fpdat();
	s1d_start();

	prepare_input(YUV_COLORS);
	s1d13732_yuv_configure(FRAME_WIDTH, FRAME_HEIGHT, OUTPUT_ADDRESS);
	test_yuv_to_rgb();
	test_output_formats();
	test_write_modes();
	test_rgb_to_yuv();
	return test_finish();
}
