#include <gen/peripheral/gpu/W218X_SD.h>
#include <pmb887x.h>

#include "ati/common/ati.h"
#include "ati/common/camera.h"
#include "ati/common/panel-stream.h"
#include "ati/image-path/image-path.h"
#include "test.h"

#define SOURCE 0x108000U
#define OUTPUT 0x110000U
#define IMAGE_WIDTH 32U
#define IMAGE_LINES 16U
#define COUNTER_PERIOD 4U
#define COUNTED_IMAGES 6U
#define CAPTURE_OUTPUT 0x111000U
#define CAPTURE_WIDTH 64U
#define CAPTURE_LINES 16U
#define CAPTURE_LINE_BYTES (CAPTURE_WIDTH * 2)
#define FRAME_TIMEOUT_US 900000U
#define FRAME_SETTLE_US 3000U
#define PIN_SETTLE_US 100U
#define BUSY_IMAGES 20U
#define BUSY_POLLS 20U
#define SD_CORE 0x00202000U
#define SD_CARD_SETTLE_US 3000U
#define SD_EVENTS_MASKED 0xFFFFU

enum block_reset {
	RESET_NONE,
	RESET_VIP,
	RESET_JPEG,
};

static void enable_interrupt_pins(void) {
	gpio_init_input(GPIO_MM_INT0, GPIO_IS_NONE, GPIO_PS_MANUAL, GPIO_PDPU_PULLUP, GPIO_ENAQ_OFF);
	gpio_init_input(GPIO_MM_INT1, GPIO_IS_NONE, GPIO_PS_MANUAL, GPIO_PDPU_PULLUP, GPIO_ENAQ_OFF);
	ati_mm_update(W218X_CIF_IO, 0, W218X_CIF_IO_INTB_SRP);
	ati_mm_update(W218X_CIF_CNTL, W218X_CIF_CNTL_INTERRUPT_ACTIVE_HIGH, W218X_CIF_CNTL_INTB_OE);
	ati_mm_update(W218X_CIF_CNTL_DBG, W218X_CIF_CNTL_DBG_INT1_ACTIVE_HIGH, W218X_CIF_CNTL_DBG_INT1_OE);
	ati_mm_write(W218X_GEN_INT_CNTL, 0);
}

static bool is_pin_low(uint32_t gpio) {
	stopwatch_usleep_wd(PIN_SETTLE_US);
	return !gpio_get(gpio);
}

static bool is_status_set(uint32_t status) {
	return (ati_mm_read(W218X_GEN_INT_STATUS) & status) != 0;
}

static void check_pins(uint32_t status, uint32_t enable, uint32_t mask) {
	test_check("the status is set while the source is masked", is_status_set(status));
	test_check("a masked source leaves MM_INT0 released", !is_pin_low(GPIO_MM_INT0));
	ati_mm_write(W218X_GEN_INT_CNTL, enable);
	test_check("the enabled source drives MM_INT0", is_pin_low(GPIO_MM_INT0));
	test_check("it does not reach MM_INT1", !is_pin_low(GPIO_MM_INT1));
	test_check("only its bit in DSP_INT_MASK hides it", ati_int0_is_masked_by(mask));
	ati_mm_write(W218X_GEN_INT_STATUS, status);
	test_check("the acknowledge releases MM_INT0", !is_pin_low(GPIO_MM_INT0));
	ati_mm_write(W218X_GEN_INT_CNTL, 0);
}

static void reset_block(enum block_reset reset) {
	if (reset == RESET_NONE)
		return;
	uint32_t block = reset == RESET_VIP ? W218X_RBBM_SOFT_RESET_VIP : W218X_RBBM_SOFT_RESET_JPEG;
	ati_mm_update(W218X_RBBM_SOFT_RESET, 0, block);
	ati_mm_update(W218X_RBBM_SOFT_RESET, block, 0);
}

static void set_image_interrupt(uint32_t number) {
	ati_mm_write(W218X_RTDMA_VP_WR_INT_CNTRL, W218X_RTDMA_VP_WR_INT_CNTRL_INT_EN |
		(number << W218X_RTDMA_VP_WR_INT_CNTRL_INT_NUM_OF_BUF_SHIFT));
}

static bool does_image_raise_interrupt(void) {
	uint32_t elapsed_us;
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_JPEG_STAT);
	return ati_image_path_run(&elapsed_us) && is_status_set(W218X_GEN_INT_STATUS_JPEG_STAT);
}

static void test_image_source(void) {
	test_category("Finished image on MM_INT0");
	struct ati_image_path path = ati_image_get_copy(SOURCE, OUTPUT, IMAGE_WIDTH, IMAGE_LINES);
	ati_image_path_reset();
	ati_image_path_configure(&path);
	set_image_interrupt(0);
	test_check("a finished image raises the interrupt", does_image_raise_interrupt());
	check_pins(W218X_GEN_INT_STATUS_JPEG_STAT, W218X_GEN_INT_CNTL_RTDMA_INT_EN, W218X_DSP_INT_MASK_RTDMA_INT_MASK);
}

static void check_image_counter(enum block_reset reset, const char *name) {
	struct ati_image_path path = ati_image_get_copy(SOURCE, OUTPUT, IMAGE_WIDTH, IMAGE_LINES);
	uint32_t raised = 0;
	uint32_t expected = 0;
	for (uint32_t finished = 0; finished < COUNTER_PERIOD; finished++) {
		ati_image_path_reset();
		ati_image_path_configure(&path);
		set_image_interrupt(COUNTER_PERIOD - 1);
		for (uint32_t i = 0; i < finished; i++)
			does_image_raise_interrupt();
		reset_block(reset);
		ati_image_path_configure(&path);
		set_image_interrupt(0);
		uint32_t silent = reset == RESET_JPEG ? 0 : (COUNTER_PERIOD - finished) % COUNTER_PERIOD;
		for (uint32_t i = 0; i < COUNTED_IMAGES; i++) {
			raised = (raised << 1) | does_image_raise_interrupt();
			expected = (expected << 1) | (i >= silent);
		}
	}
	test_eq_u32(name, expected, raised);
}

static void test_image_counter(void) {
	test_category("INT_NUM_OF_BUF counter of the image output");
	check_image_counter(RESET_NONE, "a shorter period starts after the 2-bit counter wraps");
	check_image_counter(RESET_VIP, "SOFT_RESET_VIP keeps the counter");
	check_image_counter(RESET_JPEG, "SOFT_RESET_JPEG clears the counter");
}

static void configure_capture(uint32_t interrupt, uint32_t mode) {
	ati_mm_write(W218X_VIP_H_WINDOW, CAPTURE_LINE_BYTES << W218X_VIP_H_WINDOW_WIDTH_SHIFT);
	ati_mm_write(W218X_VIP_V_WINDOW, (CAPTURE_LINES - 1) << W218X_VIP_V_WINDOW_END_SHIFT);
	ati_mm_write(W218X_VIP_FIELD_CNTL, 0);
	ati_mm_write(W218X_VIP_CAPTURE_CONF, mode);
	ati_mm_write(W218X_VIP_PORT_CONF, W218X_VIP_PORT_CONF_INPUT_EN);
	ati_mm_write(W218X_RTDMA_VIP_BUF, 0);
	ati_mm_write(W218X_RTDMA_VIP_BUF0_Y_PNTR, CAPTURE_OUTPUT);
	ati_mm_write(W218X_RTDMA_VIP_BUF_PITCH, CAPTURE_LINE_BYTES);
	ati_mm_write(W218X_RTDMA_VIP_PLANE_SIZE,
		((CAPTURE_WIDTH - 1) << W218X_RTDMA_VIP_PLANE_SIZE_PLANE_HSIZE_SHIFT) |
		((CAPTURE_LINES - 1) << W218X_RTDMA_VIP_PLANE_SIZE_PLANE_VSIZE_SHIFT));
	ati_mm_write(W218X_RTDMA_VIP_BLOCK_SIZE, (CAPTURE_LINES - 1) << W218X_RTDMA_VIP_BLOCK_SIZE_BLOCK_HSIZE_SHIFT);
	ati_mm_write(W218X_RTDMA_VIP_INT_CNTRL, interrupt);
}

static bool wait_capture_status(uint32_t status) {
	stopwatch_t started = stopwatch_get();
	while ((ati_mm_read(W218X_RTDMA_VIP_STA_ACK) & status) == 0) {
		if (stopwatch_elapsed_us(started) > FRAME_TIMEOUT_US)
			return false;
		test_watchdog_serve();
	}
	return true;
}

static bool start_and_wait_frame(uint32_t interrupt, uint32_t mode) {
	reset_block(RESET_VIP);
	configure_capture(interrupt, mode);
	ati_mm_write(W218X_RTDMA_VIP_STA_ACK, UINT32_MAX);
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_JPEG_STAT | W218X_GEN_INT_STATUS_VIP_STAT);
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, W218X_VIP_CAPTURE_CNTL_START);
	bool is_done = wait_capture_status(W218X_RTDMA_VIP_STA_ACK_BUF0_STA);
	stopwatch_usleep_wd(FRAME_SETTLE_US);
	test_watchdog_reset();
	return is_done;
}

static bool capture_frame(uint32_t interrupt) {
	bool is_done = start_and_wait_frame(interrupt, W218X_VIP_CAPTURE_CONF_ONE_FRAME);
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, 0);
	return is_done;
}

static uint32_t capture_silent_frames(uint32_t interrupt) {
	uint32_t frames = 0;
	while (frames < COUNTER_PERIOD) {
		if (!test_check("a frame is captured", capture_frame(interrupt)))
			break;
		if (is_status_set(W218X_GEN_INT_STATUS_JPEG_STAT))
			break;
		frames++;
	}
	return frames;
}

static void test_capture_source(void) {
	test_category("Captured frame on MM_INT0");
	uint32_t every_frame = W218X_RTDMA_VIP_INT_CNTRL_INT_EN;
	uint32_t every_fourth = every_frame | W218X_RTDMA_VIP_INT_CNTRL_INT_NUM_OF_BUF;
	ati_camera_start();
	ati_mm_write(W218X_GEN_INT_CNTL, 0);
	test_check("a frame is captured", capture_frame(every_frame));
	test_check("it does not set VIP_STAT", !is_status_set(W218X_GEN_INT_STATUS_VIP_STAT));
	check_pins(W218X_GEN_INT_STATUS_JPEG_STAT, W218X_GEN_INT_CNTL_RTDMA_INT_EN, W218X_DSP_INT_MASK_RTDMA_INT_MASK);
	test_check("a frame is captured without INT_EN", capture_frame(0));
	test_check("it raises nothing", !is_status_set(W218X_GEN_INT_STATUS_JPEG_STAT));

	test_check("a frame is captured with INT_IDLE",
		start_and_wait_frame(W218X_RTDMA_VIP_INT_CNTRL_INT_IDLE, W218X_VIP_CAPTURE_CONF_ONE_FRAME));
	test_check("the end of a one-frame capture raises it", is_status_set(W218X_GEN_INT_STATUS_JPEG_STAT));
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, 0);
	test_check("a continuous capture with INT_IDLE runs", start_and_wait_frame(W218X_RTDMA_VIP_INT_CNTRL_INT_IDLE, 0));
	test_check("its frame raises nothing", !is_status_set(W218X_GEN_INT_STATUS_JPEG_STAT));
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, 0);
	test_check("the stopped channel becomes idle", wait_capture_status(W218X_RTDMA_VIP_STA_ACK_IDLE));
	stopwatch_usleep_wd(FRAME_SETTLE_US);
	test_check("this raises the interrupt", is_status_set(W218X_GEN_INT_STATUS_JPEG_STAT));

	reset_block(RESET_JPEG);
	test_check("one frame of a period of four", capture_frame(every_fourth));
	test_eq_u32("a period of one starts after the 2-bit counter wraps", 3, capture_silent_frames(every_frame));
	test_check("one frame of a period of four", capture_frame(every_fourth));
	reset_block(RESET_JPEG);
	test_eq_u32("SOFT_RESET_JPEG clears the counter", 0, capture_silent_frames(every_frame));
	ati_camera_stop();
}

static void test_panel_source(void) {
	test_category("TFT-CLI frame on MM_INT0");
	ati_board_tft_cli_configure();
	ati_stream_port_enable();
	ati_stream_enable_display();
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_TFT_CLI_FRAME_STAT);
	ati_stream_request_frame();
	check_pins(W218X_GEN_INT_STATUS_TFT_CLI_FRAME_STAT, W218X_GEN_INT_CNTL_TFT_CLI_FRAME_INT_EN,
		W218X_DSP_INT_MASK_CRTC_INT_MASK);
	ati_stream_disable_display();
	ati_stream_port_disable();
}

static void test_sd_source(void) {
	test_category("SD card event on MM_INT0");
	ati_mm_update(W218X_SD_STATUS, W218X_SD_STATUS_SD_DISABLE, 0);
	ati_write32(SD_CORE + W218X_SD_SOFT_RST, W218X_SD_SOFT_RST_SDRST);
	ati_write32(SD_CORE + W218X_SD_OPTION, W218X_SD_OPTION_DETECT_TIME);
	ati_write32(SD_CORE + W218X_SD_CLK_CTRL, W218X_SD_CLK_CTRL_SCLKEN);
	ati_mm_write(W218X_MMREG_914, W218X_MMREG_914_CD_WP_PULL_UP);
	stopwatch_usleep_wd(SD_CARD_SETTLE_US);
	ati_write32(SD_CORE + W218X_SD_INFO1, 0);
	ati_write32(SD_CORE + W218X_SD_INFO1_MASK, SD_EVENTS_MASKED & ~W218X_SD_INFO1_CD_INSERTED);
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_SD_INT);
	ati_mm_write(W218X_MMREG_914, W218X_MMREG_914_CD_WP_PULL_DOWN);
	stopwatch_usleep_wd(SD_CARD_SETTLE_US);
	test_check("the inserted card sets SD_INT", is_status_set(W218X_GEN_INT_STATUS_SD_INT));
	ati_write32(SD_CORE + W218X_SD_INFO1, 0);
	check_pins(W218X_GEN_INT_STATUS_SD_INT, W218X_GEN_INT_CNTL_SD_INT_EN, W218X_DSP_INT_MASK_SD_INT_MASK);
}

static void test_image_busy(void) {
	test_category("RBBM_STATUS.JM_BUSY");
	struct ati_image_path path = ati_image_get_copy(SOURCE, OUTPUT, IMAGE_WIDTH, IMAGE_LINES);
	uint32_t collected = 0;
	for (uint32_t i = 0; i < BUSY_IMAGES; i++) {
		ati_image_path_reset();
		ati_image_path_configure(&path);
		ati_mm_update(W218X_RTDMA_CNTL, 0, W218X_RTDMA_CNTL_START);
		for (uint32_t poll = 0; poll < BUSY_POLLS; poll++)
			collected |= ati_mm_read(W218X_RBBM_STATUS) & W218X_RBBM_STATUS_JM_BUSY;
	}
	test_eq_u32("it is set while an image is processed", W218X_RBBM_STATUS_JM_BUSY, collected);
	stopwatch_usleep_wd(FRAME_SETTLE_US);
	test_eq_u32("and clear afterwards", 0, ati_mm_read(W218X_RBBM_STATUS) & W218X_RBBM_STATUS_JM_BUSY);
}

int main(void) {
	test_start("ATI interrupts of images, captures and panel frames");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	enable_interrupt_pins();
	test_image_source();
	test_image_counter();
	test_capture_source();
	test_panel_source();
	test_sd_source();
	test_image_busy();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
