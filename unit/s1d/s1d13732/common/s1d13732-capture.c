#include "s1d13732-capture.h"

#include "s1d/common/s1d.h"
#include "s1d13732-host.h"

#define LINE_BUFFER_BANK 5U
#define FIFO_ADDRESS 0x60000U
#define FIFO_ADDRESS_UNIT 0x400U
#define FIFO_SIZE 0xF000U
#define FIFO_SIZE_UNIT 0x1000U
#define FIFO_WORDS_PER_ENTRY 2U
#define FIFO_POINTER_BASE 0x8000U
#define FRAME_TIMEOUT_MS 100U
#define MODULE_MODE (S1D13732_JPEG_CTRL_MODULE_EN | S1D13732_JPEG_CTRL_DATA_CTRL_YUV422_TO_HOST)

static void reset_fifo(void) {
	s1d13732_register_write(S1D13732_JPEG_FIFO_CTRL, S1D13732_JPEG_FIFO_CTRL_CLEAR);
	s1d13732_register_write(S1D13732_JPEG_CTRL, MODULE_MODE | S1D13732_JPEG_CTRL_SW_RESET);
}

void s1d13732_capture_init(void) {
	s1d13732_register_write(S1D13732_LCD_IF_CFG, S1D13732_LCD_IF_CFG_PANEL_TYPE_MODE_2);
	s1d13732_register_write(S1D13732_LCD_IF_CLK, 1);
	s1d13732_register_write(S1D13732_DISP_MODE_1, S1D13732_DISP_MODE_1_LCD_OUTPUT_PORT_LCD1);

	s1d13732_register_write(S1D13732_JPEG_CTRL, MODULE_MODE);
	s1d13732_register_write(S1D13732_JPEG_CODEC_CMD, S1D13732_JPEG_CODEC_CMD_SW_RESET);
	s1d13732_register_write(S1D13732_JPEG_FIFO_ADDR_OFFSET, FIFO_ADDRESS / FIFO_ADDRESS_UNIT);
	s1d13732_register_write(S1D13732_JPEG_FIFO_SIZE, FIFO_SIZE / FIFO_SIZE_UNIT - 1);
	s1d13732_register_write(S1D13732_JPEG_EXTEND_ADDR, LINE_BUFFER_BANK);
	s1d13732_register_write(S1D13732_JPEG_LINE_BUF_ADDR_OFFSET, 0);
	s1d13732_register_write(S1D13732_CAPTURE_RESIZE_CTRL, S1D13732_CAPTURE_RESIZE_CTRL_EN);
	s1d13732_register_write(S1D13732_YRC_MODE, S1D13732_YRC_MODE_RESET);
	s1d13732_register_write(
		S1D13732_GLOBAL_RESIZE_CTRL,
		S1D13732_GLOBAL_RESIZE_CTRL_CAPTURED_DATA_INPUT | S1D13732_GLOBAL_RESIZE_CTRL_OUTPUT_SRC_SEL_TO_YRC
	);
	s1d13732_capture_set_scaling(1, 1, S1D13732_CAPTURE_RESIZE_OP_1_VALUE_NONE);
}

void s1d13732_capture_configure(uint32_t frame_width, uint32_t frame_height, struct s1d13732_capture_window window) {
	s1d13732_register_write(S1D13732_MEM_IMAGE_JPEG_ENCODE_HDP, frame_width / 2 - 1);
	s1d13732_register_write(S1D13732_MEM_IMAGE_JPEG_ENCODE_VDP, frame_height - 1);
	s1d13732_register_write(S1D13732_CAPTURE_RESIZE_START_X_POS, window.x);
	s1d13732_register_write(S1D13732_CAPTURE_RESIZE_START_Y_POS, window.y);
	s1d13732_register_write(S1D13732_CAPTURE_RESIZE_END_X_POS, window.x + window.width - 1);
	s1d13732_register_write(S1D13732_CAPTURE_RESIZE_END_Y_POS, window.y + window.height - 1);
	s1d13732_capture_set_output_size(window.width, window.height);
}

void s1d13732_capture_set_output_size(uint32_t width, uint32_t height) {
	s1d13732_register_write(S1D13732_JPEG_CODEC_V_PIX_SIZE_0, height >> 8);
	s1d13732_register_write(S1D13732_JPEG_CODEC_V_PIX_SIZE_1, height & 0xFF);
	s1d13732_register_write(S1D13732_JPEG_CODEC_H_PIX_SIZE_0, width >> 8);
	s1d13732_register_write(S1D13732_JPEG_CODEC_H_PIX_SIZE_1, width & 0xFF);
}

void s1d13732_capture_set_scaling(uint32_t horizontal, uint32_t vertical, uint16_t mode) {
	s1d13732_register_write(
		S1D13732_CAPTURE_RESIZE_CTRL,
		S1D13732_CAPTURE_RESIZE_CTRL_EN | S1D13732_CAPTURE_RESIZE_CTRL_INDEPENDENT_H_V_SCALING
	);
	s1d13732_register_write(
		S1D13732_CAPTURE_RESIZE_OP_0,
		(horizontal << S1D13732_CAPTURE_RESIZE_OP_0_H_SCALING_RATE_SHIFT) |
			(vertical << S1D13732_CAPTURE_RESIZE_OP_0_V_SCALING_RATE_SHIFT)
	);
	s1d13732_register_write(S1D13732_CAPTURE_RESIZE_OP_1, mode);
}

static bool wait_fifo(uint32_t entries) {
	stopwatch_t start = stopwatch_get();
	while (s1d13732_register_read(S1D13732_JPEG_FIFO_WRITE_POINTER) < FIFO_POINTER_BASE + entries) {
		if (stopwatch_elapsed_ms(start) >= FRAME_TIMEOUT_MS)
			return false;
	}
	return true;
}

static bool wait_frame_end(void) {
	stopwatch_t start = stopwatch_get();
	while ((s1d13732_register_read(S1D13732_LCD_IF_STATUS) & S1D13732_LCD_IF_STATUS_BUSY) != 0) {
		if (stopwatch_elapsed_ms(start) >= FRAME_TIMEOUT_MS)
			return false;
	}
	return true;
}

bool s1d13732_capture_run(uint16_t *data, uint32_t count) {
	reset_fifo();
	s1d13732_register_update(S1D13732_CAPTURE_RESIZE_CTRL, 0, S1D13732_CAPTURE_RESIZE_CTRL_SW_RESET);
	s1d13732_register_write(S1D13732_JPEG_CODEC_CMD, S1D13732_JPEG_CODEC_CMD_OP_START);
	s1d13732_register_write(S1D13732_JPEG_CODE_START_STOP_CTRL, S1D13732_JPEG_CODE_START_STOP_CTRL_START);
	s1d13732_register_update(S1D13732_DISP_MODE_0, 0, S1D13732_DISP_MODE_0_LCD_MEM_IMAGE_JPEG_EN);
	s1d13732_register_write(S1D13732_LCD_IF_FRAME_TRANSFER, S1D13732_LCD_IF_FRAME_TRANSFER_TRIGGER);

	bool complete = wait_frame_end() && wait_fifo(count / FIFO_WORDS_PER_ENTRY);
	if (complete)
		s1d_memory_read(FIFO_ADDRESS, data, count * sizeof(data[0]));

	s1d13732_register_write(S1D13732_JPEG_CODE_START_STOP_CTRL, 0);
	s1d13732_register_update(S1D13732_DISP_MODE_0, S1D13732_DISP_MODE_0_LCD_MEM_IMAGE_JPEG_EN, 0);
	return complete;
}
