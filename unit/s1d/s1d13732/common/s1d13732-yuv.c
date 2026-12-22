#include "s1d13732-yuv.h"

#include "s1d13732-host.h"

#define LINE_BUFFER_BANK 5U
#define FRAME_TIMEOUT_MS 100U
#define MODULE_MODE (S1D13732_JPEG_CTRL_MODULE_EN | S1D13732_JPEG_CTRL_DATA_CTRL_YUV422_FROM_HOST)
#define RESIZER_MODE (S1D13732_VIEW_RESIZE_CTRL_EN | S1D13732_VIEW_RESIZE_CTRL_INDEPENDENT_H_V_SCALING)

void s1d13732_yuv_configure(uint32_t width, uint32_t height, uint32_t address) {
	s1d13732_register_write(S1D13732_JPEG_CTRL, MODULE_MODE);
	s1d13732_register_write(S1D13732_JPEG_CODEC_CMD, S1D13732_JPEG_CODEC_CMD_SW_RESET);
	s1d13732_register_write(S1D13732_JPEG_EXTEND_ADDR, LINE_BUFFER_BANK);
	s1d13732_register_write(S1D13732_JPEG_LINE_BUF_ADDR_OFFSET, 0);
	s1d13732_register_write(S1D13732_JPEG_CODEC_V_PIX_SIZE_0, height >> 8);
	s1d13732_register_write(S1D13732_JPEG_CODEC_V_PIX_SIZE_1, height & 0xFF);
	s1d13732_register_write(S1D13732_JPEG_CODEC_H_PIX_SIZE_0, width >> 8);
	s1d13732_register_write(S1D13732_JPEG_CODEC_H_PIX_SIZE_1, width & 0xFF);
	s1d13732_register_write(S1D13732_JPEG_INT_CTRL, S1D13732_JPEG_INT_CTRL_DECODE_COMPLETE_INT_EN);
	s1d13732_register_write(S1D13732_CAPTURE_RESIZE_CTRL, 0);
	s1d13732_register_write(S1D13732_GLOBAL_RESIZE_CTRL, 0);
	s1d13732_register_write(S1D13732_YRC_WRITE_START_ADDR_0_0, address & 0xFFFF);
	s1d13732_register_write(S1D13732_YRC_WRITE_START_ADDR_0_1, address >> 16);
	s1d13732_yuv_set_window(0, 0, width, height);
	s1d13732_yuv_set_scaling(1, 1, S1D13732_VIEW_RESIZE_OP_1_VALUE_NONE);
}

void s1d13732_yuv_set_window(uint32_t x, uint32_t y, uint32_t width, uint32_t height) {
	s1d13732_register_write(S1D13732_VIEW_RESIZE_START_X_POS, x);
	s1d13732_register_write(S1D13732_VIEW_RESIZE_START_Y_POS, y);
	s1d13732_register_write(S1D13732_VIEW_RESIZE_END_X_POS, x + width - 1);
	s1d13732_register_write(S1D13732_VIEW_RESIZE_END_Y_POS, y + height - 1);
}

void s1d13732_yuv_set_scaling(uint32_t horizontal, uint32_t vertical, uint16_t mode) {
	s1d13732_register_write(S1D13732_VIEW_RESIZE_CTRL, RESIZER_MODE);
	s1d13732_register_write(
		S1D13732_VIEW_RESIZE_OP_0,
		(horizontal << S1D13732_VIEW_RESIZE_OP_0_H_SCALING_RATE_SHIFT) |
			(vertical << S1D13732_VIEW_RESIZE_OP_0_V_SCALING_RATE_SHIFT)
	);
	s1d13732_register_write(S1D13732_VIEW_RESIZE_OP_1, mode);
}

static bool wait_complete(void) {
	stopwatch_t start = stopwatch_get();
	while ((s1d13732_register_read(S1D13732_JPEG_STATUS_FLAG) & S1D13732_JPEG_STATUS_FLAG_DECODE_COMPLETE_FLAG) == 0) {
		if (stopwatch_elapsed_ms(start) >= FRAME_TIMEOUT_MS)
			return false;
	}
	return true;
}

void s1d13732_yuv_start(uint16_t yrc_mode) {
	s1d13732_register_write(S1D13732_YRC_MODE, yrc_mode | S1D13732_YRC_MODE_RESET);
	s1d13732_register_write(S1D13732_YRC_MODE, yrc_mode);
	s1d13732_register_write(S1D13732_JPEG_CTRL, MODULE_MODE | S1D13732_JPEG_CTRL_SW_RESET);
	s1d13732_register_write(S1D13732_VIEW_RESIZE_CTRL, RESIZER_MODE | S1D13732_VIEW_RESIZE_CTRL_SW_RESET);
}

bool s1d13732_yuv_send(const uint16_t *data, uint32_t count) {
	s1d13732_register_write(S1D13732_JPEG_STATUS_FLAG, S1D13732_JPEG_STATUS_FLAG_DECODE_COMPLETE_FLAG);
	s1d13732_burst_write(S1D13732_JPEG_LINE_BUF_WRITE_PORT, data, count);
	return wait_complete();
}
