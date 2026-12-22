#include <pmb887x.h>

#include "s1d/common/s1d.h"
#include "s1d/s1d13732/common/s1d13732-board.h"
#include "s1d/s1d13732/common/s1d13732-host.h"
#include "test.h"

#define SYSTEM_CLOCK_HZ 59965440U
#define PIXEL_CLOCK_DIVIDER 16U
#define CLOCKS_PER_TRANSFER 2U
#define SERIAL_CLOCK_SETTING 1U
#define CLOCKS_PER_SERIAL_BIT ((SERIAL_CLOCK_SETTING + 1) * 2)
#define FRAME_WIDTH 128U
#define FRAME_HEIGHT 128U
#define FRAME_TIMEOUT_MS 200U
#define TOLERANCE_US 300U
#define LEVEL_SAMPLES 100U

static bool is_busy(void) {
	return (s1d13732_register_read(S1D13732_LCD_IF_STATUS) & S1D13732_LCD_IF_STATUS_BUSY) != 0;
}

static bool wait_ready(void) {
	stopwatch_t start = stopwatch_get();
	while (is_busy()) {
		if (stopwatch_elapsed_ms(start) >= FRAME_TIMEOUT_MS)
			return false;
	}
	return true;
}

static void configure_frame(uint32_t width, uint32_t height, uint16_t data_format) {
	s1d13732_register_write(S1D13732_LCD1_HDP, width / 2 - 1);
	s1d13732_register_write(S1D13732_LCD1_VDP, height - 1);
	s1d13732_register_write(S1D13732_LCD1_PARALLEL_IF, data_format);
}

static void configure_interface(void) {
	s1d13732_register_write(S1D13732_LCD_IF_CFG, S1D13732_LCD_IF_CFG_PANEL_TYPE_MODE_2);
	s1d13732_register_write(S1D13732_LCD_IF_CLK, PIXEL_CLOCK_DIVIDER / 2 - 1);
	s1d13732_register_write(S1D13732_MAIN_WIN_LINE_ADDR_OFFSET, FRAME_WIDTH * 2);
	s1d13732_register_write(
		S1D13732_DISP_MODE_0,
		S1D13732_DISP_MODE_0_LUT1_BYPASS_EN | S1D13732_DISP_MODE_0_MAIN_WIN_BPP_BPP16
	);
	s1d13732_register_write(S1D13732_DISP_MODE_1, S1D13732_DISP_MODE_1_LCD_OUTPUT_PORT_LCD1);
}

static void check_frame_time(const char *name, uint32_t system_clocks) {
	uint32_t expected = (uint64_t) system_clocks * 1000000 / SYSTEM_CLOCK_HZ;

	stopwatch_t start = stopwatch_get();
	s1d13732_register_write(S1D13732_LCD_IF_FRAME_TRANSFER, S1D13732_LCD_IF_FRAME_TRANSFER_TRIGGER);
	bool complete = wait_ready();
	uint32_t actual = stopwatch_elapsed_us(start);

	printf("# frame: expected %lu us, measured %lu us\n", expected, actual);
	test_check(name, complete && actual + TOLERANCE_US >= expected && actual <= expected + TOLERANCE_US);
}

static void check_parallel_frame_time(const char *name, uint32_t transfers) {
	check_frame_time(name, transfers * CLOCKS_PER_TRANSFER * PIXEL_CLOCK_DIVIDER);
}

static void test_frame_time(void) {
	static const struct {
		const char *name;
		uint16_t format;
		uint8_t transfers_per_two_pixels;
	} FORMATS[] = {
		{ "RGB332, 8 bits", S1D13732_LCD1_PARALLEL_IF_DATA_FORMAT_RGB332_8BIT, 2 },
		{ "RGB444, 8 bits", S1D13732_LCD1_PARALLEL_IF_DATA_FORMAT_RGB444_8BIT, 3 },
		{ "RGB888, 16 bits", S1D13732_LCD1_PARALLEL_IF_DATA_FORMAT_RGB888_16BIT, 3 },
		{ "RGB888, 8 bits", S1D13732_LCD1_PARALLEL_IF_DATA_FORMAT_RGB888_8BIT, 6 },
		{ "RGB888, 24 bits", S1D13732_LCD1_PARALLEL_IF_DATA_FORMAT_RGB888_24BIT, 2 },
		{ "RGB444, 16 bits", S1D13732_LCD1_PARALLEL_IF_DATA_FORMAT_RGB444_16BIT, 2 },
		{ "RGB565, 16 bits", S1D13732_LCD1_PARALLEL_IF_DATA_FORMAT_RGB565_16BIT, 2 },
		{ "RGB666, 18 bits", S1D13732_LCD1_PARALLEL_IF_DATA_FORMAT_RGB666_18BIT, 2 },
		{ "RGB565, 8 bits", S1D13732_LCD1_PARALLEL_IF_DATA_FORMAT_RGB565_8BIT, 4 },
	};

	test_category("Frame time by data format");
	for (uint32_t i = 0; i < ARRAY_SIZE(FORMATS); i++) {
		configure_frame(FRAME_WIDTH, FRAME_HEIGHT, FORMATS[i].format);
		uint32_t transfers = FRAME_WIDTH * FRAME_HEIGHT / 2 * FORMATS[i].transfers_per_two_pixels;
		check_parallel_frame_time(FORMATS[i].name, transfers);
	}

	test_category("Frame time by size");
	configure_frame(FRAME_WIDTH / 2, FRAME_HEIGHT, S1D13732_LCD1_PARALLEL_IF_DATA_FORMAT_RGB565_8BIT);
	check_parallel_frame_time("half width", FRAME_WIDTH / 2 * FRAME_HEIGHT * 2);
	configure_frame(FRAME_WIDTH, FRAME_HEIGHT / 2, S1D13732_LCD1_PARALLEL_IF_DATA_FORMAT_RGB565_8BIT);
	check_parallel_frame_time("half height", FRAME_WIDTH * FRAME_HEIGHT / 2 * 2);
}

static void test_serial_frame_time(void) {
	static const struct {
		const char *name;
		uint16_t format;
		uint8_t bits_per_two_pixels;
	} FORMATS[] = {
		{ "RGB332, 8 bits", S1D13732_LCD2_SERIAL_IF_DATA_FORMAT_RGB332_8BIT_OR_RGB444_16BIT, 18 },
		{ "RGB444, 8 bits", S1D13732_LCD2_SERIAL_IF_DATA_FORMAT_RGB444_8BIT, 27 },
		{
			"RGB332, 9 bits",
			S1D13732_LCD2_SERIAL_IF_DATA_FORMAT_RGB332_8BIT_OR_RGB444_16BIT | S1D13732_LCD2_SERIAL_IF_DATA_TYPE,
			20,
		},
		{
			"RGB444, 9 bits",
			S1D13732_LCD2_SERIAL_IF_DATA_FORMAT_RGB444_8BIT | S1D13732_LCD2_SERIAL_IF_DATA_TYPE,
			30,
		},
		{
			"RGB565, 16 bits",
			S1D13732_LCD2_SERIAL_IF_DATA_FORMAT_RGB565_16BIT | S1D13732_LCD2_SERIAL_IF_BIT_TYPE,
			34,
		},
		{
			"RGB565, 17 bits",
			S1D13732_LCD2_SERIAL_IF_DATA_FORMAT_RGB565_16BIT | S1D13732_LCD2_SERIAL_IF_BIT_TYPE |
			S1D13732_LCD2_SERIAL_IF_DATA_TYPE,
			36,
		},
	};

	test_category("Serial frame time, one idle bit after every word");
	s1d13732_register_write(S1D13732_DISP_MODE_1, S1D13732_DISP_MODE_1_LCD_OUTPUT_PORT_LCD2);
	s1d13732_register_write(S1D13732_LCD_IF_CFG, S1D13732_LCD_IF_CFG_PANEL_TYPE_MODE_1);
	s1d13732_register_write(S1D13732_LCD_IF_CLK, SERIAL_CLOCK_SETTING << S1D13732_LCD_IF_CLK_SERIAL_CLK_DIVIDE_SHIFT);
	s1d13732_register_write(S1D13732_LCD2_HDP, FRAME_WIDTH / 2 - 1);
	s1d13732_register_write(S1D13732_LCD2_VDP, FRAME_HEIGHT - 1);
	for (uint32_t i = 0; i < ARRAY_SIZE(FORMATS); i++) {
		uint32_t bits = FRAME_WIDTH * FRAME_HEIGHT / 2 * FORMATS[i].bits_per_two_pixels;
		s1d13732_register_write(S1D13732_LCD2_SERIAL_IF, FORMATS[i].format);
		check_frame_time(FORMATS[i].name, bits * CLOCKS_PER_SERIAL_BIT);
	}
	configure_interface();
}

static void test_frame_status(void) {
	uint16_t flag = S1D13732_DEBUG_STATUS_LCD_IF_COMPLETE_FLAG;

	test_category("Frame status");
	configure_frame(FRAME_WIDTH, FRAME_HEIGHT, S1D13732_LCD1_PARALLEL_IF_DATA_FORMAT_RGB565_8BIT);
	s1d13732_register_write(S1D13732_INT_CTRL_DEBUG, S1D13732_INT_CTRL_DEBUG_LCD_IF_INT_EN);
	s1d13732_register_write(S1D13732_DEBUG_STATUS, flag);
	test_check("interface is ready before the frame", !is_busy());

	s1d13732_register_write(S1D13732_LCD_IF_FRAME_TRANSFER, S1D13732_LCD_IF_FRAME_TRANSFER_TRIGGER);
	test_check("interface is busy during the frame", is_busy());
	test_eq_u32("completion flag is clear during the frame", 0, s1d13732_register_read(S1D13732_DEBUG_STATUS) & flag);
	test_check("frame ends", wait_ready());
	test_eq_u32("trigger clears itself", 0, s1d13732_register_read(S1D13732_LCD_IF_FRAME_TRANSFER));
	test_eq_u32("completion flag is set", flag, s1d13732_register_read(S1D13732_DEBUG_STATUS) & flag);
	s1d13732_register_write(S1D13732_DEBUG_STATUS, flag);
	test_eq_u32("completion flag is cleared", 0, s1d13732_register_read(S1D13732_DEBUG_STATUS) & flag);
	s1d13732_register_write(S1D13732_INT_CTRL_DEBUG, 0);
}

#ifdef BOARD_GIMMICK_PINS_FPDAT0_DISP_CS1
static void fill_frame(uint16_t pixel) {
	s1d13732_memory_write_start(0);
	for (uint32_t i = 0; i < FRAME_WIDTH * FRAME_HEIGHT; i++)
		s1d13732_host_send_word(pixel);
	s1d13732_burst_write_stop();
}

static uint32_t count_high_levels(void) {
	uint32_t high = 0;

	s1d13732_register_write(S1D13732_LCD_IF_FRAME_TRANSFER, S1D13732_LCD_IF_FRAME_TRANSFER_TRIGGER);
	stopwatch_usleep_wd(1000);
	for (uint32_t i = 0; i < LEVEL_SAMPLES; i++) {
		high += gpio_get(GPIO_DISP_CS1) ? 1 : 0;
		stopwatch_usleep_wd(10);
	}
	return high;
}

static void test_frame_data(void) {
	test_category("Frame data on FPDAT0");
	configure_frame(FRAME_WIDTH, FRAME_HEIGHT, S1D13732_LCD1_PARALLEL_IF_DATA_FORMAT_RGB565_16BIT);
	fill_frame(0x0001);
	test_eq_u32("lowest pixel bit is high", LEVEL_SAMPLES, count_high_levels());
	test_check("frame of ones ends", wait_ready());
	fill_frame(0xFFFE);
	test_eq_u32("lowest pixel bit is low", 0, count_high_levels());
	test_check("frame of zeros ends", wait_ready());
}
#endif

static void test_vsync_input(void) {
	test_category("Panel synchronization input");
	configure_frame(
		FRAME_WIDTH,
		FRAME_HEIGHT,
		S1D13732_LCD1_PARALLEL_IF_DATA_FORMAT_RGB565_16BIT | S1D13732_LCD1_PARALLEL_IF_VSYNC_INPUT
	);
	s1d13732_register_write(S1D13732_LCD_IF_FRAME_TRANSFER, S1D13732_LCD_IF_FRAME_TRANSFER_TRIGGER);
	test_check("frame waits for the panel", !wait_ready());
	test_eq_u32(
		"trigger stays set",
		S1D13732_LCD_IF_FRAME_TRANSFER_TRIGGER,
		s1d13732_register_read(S1D13732_LCD_IF_FRAME_TRANSFER)
	);
	s1d13732_register_write(S1D13732_SW_RESET, 0);
	test_check("software reset drops the frame", !is_busy());
}

int main(void) {
	test_start("S1D13732 LCD interface");
	s1d_init();
	s1d13732_board_release_fpdat();
	s1d_start();
	configure_interface();
	test_frame_time();
	test_serial_frame_time();
	test_frame_status();
#ifdef BOARD_GIMMICK_PINS_FPDAT0_DISP_CS1
	test_frame_data();
#endif
	test_vsync_input();
	return test_finish();
}
