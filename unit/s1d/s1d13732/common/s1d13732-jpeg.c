#include "s1d13732-jpeg.h"

#include "s1d/common/jpeg-file.h"
#include "s1d13732-capture.h"
#include "s1d13732-host.h"

#define FIFO_ADDRESS_UNIT 0x400U
#define FIFO_SIZE_UNIT 0x1000U
#define FIFO_POINTER_BASE 0x8000U
#define HEADER_ENTRIES 146U
#define ENCODE_PERF_UNK1 7U
#define TIMEOUT_MS 100U

bool s1d13732_jpeg_wait_register(uint16_t reg, uint16_t mask, uint16_t value) {
	stopwatch_t start = stopwatch_get();
	while ((s1d13732_register_read(reg) & mask) != value) {
		if (stopwatch_elapsed_ms(start) >= TIMEOUT_MS)
			return false;
	}
	return true;
}

void s1d13732_jpeg_write_bytes(uint16_t reg, const uint8_t *data, uint32_t count) {
	for (uint32_t i = 0; i < count; i++)
		s1d13732_register_write(reg + i * 2, data[i]);
}

void s1d13732_jpeg_codec_start(void) {
	s1d13732_register_read(S1D13732_JPEG_CODEC_OP_STATUS);
	s1d13732_register_write(S1D13732_JPEG_CODEC_CMD, S1D13732_JPEG_CODEC_CMD_OP_START);
}

void s1d13732_jpeg_fifo_configure(uint32_t size, uint16_t threshold) {
	s1d13732_register_write(S1D13732_JPEG_FIFO_ADDR_OFFSET, S1D13732_JPEG_FIFO_ADDRESS / FIFO_ADDRESS_UNIT);
	s1d13732_register_write(S1D13732_JPEG_FIFO_SIZE, size / FIFO_SIZE_UNIT - 1);
	s1d13732_register_write(S1D13732_JPEG_FIFO_CTRL, S1D13732_JPEG_FIFO_CTRL_CLEAR);
	s1d13732_register_write(S1D13732_JPEG_FIFO_CTRL, threshold);
}

void s1d13732_jpeg_encoder_configure(const struct s1d13732_jpeg_frame *frame) {
	s1d13732_register_write(S1D13732_JPEG_CTRL, S1D13732_JPEG_CTRL_MODULE_EN | S1D13732_JPEG_CTRL_DATA_CTRL_CODEC);
	s1d13732_register_write(S1D13732_JPEG_CODEC_CMD, S1D13732_JPEG_CODEC_CMD_SW_RESET);
	s1d13732_register_write(S1D13732_JPEG_CODEC_OP_MODE, frame->mode);
	s1d13732_capture_set_output_size(frame->width, frame->height);
	s1d13732_register_write(
		S1D13732_JPEG_CODEC_QUANT_TABLE_NUM,
		S1D13732_JPEG_CODEC_QUANT_TABLE_NUM_COLOR_2_TABLE | S1D13732_JPEG_CODEC_QUANT_TABLE_NUM_COLOR_3_TABLE
	);
	s1d13732_register_write(
		S1D13732_JPEG_CODEC_HUFFMAN_TABLE_NUM,
		S1D13732_JPEG_CODEC_HUFFMAN_TABLE_NUM_DC_COLOR_2_TABLE |
			S1D13732_JPEG_CODEC_HUFFMAN_TABLE_NUM_AC_COLOR_2_TABLE |
			S1D13732_JPEG_CODEC_HUFFMAN_TABLE_NUM_DC_COLOR_3_TABLE |
			S1D13732_JPEG_CODEC_HUFFMAN_TABLE_NUM_AC_COLOR_3_TABLE
	);
	s1d13732_register_write(S1D13732_JPEG_CODEC_DRI_0, 0);
	s1d13732_register_write(S1D13732_JPEG_CODEC_DRI_1, frame->restart_interval);
	s1d13732_register_write(
		S1D13732_JPEG_ENCODE_PERF,
		S1D13732_JPEG_ENCODE_PERF_FIXED_TABLE_MODE | (ENCODE_PERF_UNK1 << S1D13732_JPEG_ENCODE_PERF_UNK1_SHIFT)
	);
	s1d13732_jpeg_write_bytes(S1D13732_JPEG_DC_HUFFMAN_0_COUNTS(0), JPEG_HUFFMAN[0].dc_counts, JPEG_HUFFMAN_COUNTS);
	s1d13732_jpeg_write_bytes(S1D13732_JPEG_DC_HUFFMAN_0_VALUES(0), JPEG_HUFFMAN[0].dc_values, JPEG_DC_HUFFMAN_VALUES);
	s1d13732_jpeg_write_bytes(S1D13732_JPEG_AC_HUFFMAN_0_COUNTS(0), JPEG_HUFFMAN[0].ac_counts, JPEG_HUFFMAN_COUNTS);
	s1d13732_jpeg_write_bytes(S1D13732_JPEG_AC_HUFFMAN_0_VALUES(0), JPEG_HUFFMAN[0].ac_values, JPEG_AC_HUFFMAN_VALUES);
	s1d13732_jpeg_write_bytes(S1D13732_JPEG_DC_HUFFMAN_1_COUNTS(0), JPEG_HUFFMAN[1].dc_counts, JPEG_HUFFMAN_COUNTS);
	s1d13732_jpeg_write_bytes(S1D13732_JPEG_DC_HUFFMAN_1_VALUES(0), JPEG_HUFFMAN[1].dc_values, JPEG_DC_HUFFMAN_VALUES);
	s1d13732_jpeg_write_bytes(S1D13732_JPEG_AC_HUFFMAN_1_COUNTS(0), JPEG_HUFFMAN[1].ac_counts, JPEG_HUFFMAN_COUNTS);
	s1d13732_jpeg_write_bytes(S1D13732_JPEG_AC_HUFFMAN_1_VALUES(0), JPEG_HUFFMAN[1].ac_values, JPEG_AC_HUFFMAN_VALUES);
}

void s1d13732_jpeg_encoder_load_quant(const uint8_t *table_0, const uint8_t *table_1) {
	s1d13732_jpeg_write_bytes(S1D13732_JPEG_QUANT_TABLE_0(0), table_0, JPEG_QUANT_TABLE_SIZE);
	s1d13732_jpeg_write_bytes(S1D13732_JPEG_QUANT_TABLE_1(0), table_1, JPEG_QUANT_TABLE_SIZE);
}

/* The codec builds its tables while it writes the header; after a chip reset an earlier frame is encoded wrong. */
static bool encoder_wait_header(void) {
	stopwatch_t start = stopwatch_get();
	while (s1d13732_register_read(S1D13732_JPEG_FIFO_WRITE_POINTER) < FIFO_POINTER_BASE + HEADER_ENTRIES) {
		if (stopwatch_elapsed_ms(start) >= TIMEOUT_MS)
			return false;
	}
	return true;
}

bool s1d13732_jpeg_encoder_start(uint32_t fifo_size, uint32_t size_limit) {
	s1d13732_jpeg_fifo_configure(fifo_size, S1D13732_JPEG_FIFO_CTRL_TRIGGER_THR_NO_TRIGGER);
	s1d13732_register_write(S1D13732_JPEG_CTRL, S1D13732_JPEG_CTRL_MODULE_EN | S1D13732_JPEG_CTRL_SW_RESET);
	s1d13732_register_write(S1D13732_ENCODE_SIZE_LIMIT_0, size_limit);
	s1d13732_register_write(S1D13732_ENCODE_SIZE_LIMIT_1, 0);
	s1d13732_register_update(S1D13732_CAPTURE_RESIZE_CTRL, 0, S1D13732_CAPTURE_RESIZE_CTRL_SW_RESET);
	s1d13732_register_write(S1D13732_JPEG_INT_CTRL, S1D13732_JPEG_INT_CTRL_ENCODE_SIZE_LIMIT_VIOLATION_INT_EN);
	s1d13732_register_write(S1D13732_JPEG_STATUS_FLAG, S1D13732_JPEG_STATUS_FLAG_ENCODE_SIZE_LIMIT_VIOLATION_FLAG);
	s1d13732_jpeg_codec_start();
	return encoder_wait_header();
}

uint32_t s1d13732_jpeg_encoder_get_size(void) {
	uint32_t high = s1d13732_register_read(S1D13732_ENCODE_SIZE_RESULT_1);
	return (high << 16) | s1d13732_register_read(S1D13732_ENCODE_SIZE_RESULT_0);
}
