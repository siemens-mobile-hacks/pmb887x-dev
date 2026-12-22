#include <pmb887x.h>
#include <string.h>

#include "s1d/common/jpeg-file.h"
#include "s1d/common/s1d.h"
#include "s1d/s1d13732/common/s1d13732-board.h"
#include "s1d/s1d13732/common/s1d13732-capture.h"
#include "s1d/s1d13732/common/s1d13732-host.h"
#include "s1d/s1d13732/common/s1d13732-jpeg.h"
#include "s1d/s1d13732/common/s1d13732-yuv.h"
#include "test.h"

#define FRAME_WIDTH 64U
#define FRAME_HEIGHT 16U
#define FRAME_PIXELS (FRAME_WIDTH * FRAME_HEIGHT)
#define SOURCE_ADDRESS 0U
#define OUTPUT_ADDRESS 0x20000U
#define FIFO_ENTRIES 1024U
#define FIFO_SIZE (FIFO_ENTRIES * S1D13732_JPEG_FIFO_ENTRY_SIZE)
#define FILE_BUFFER_SIZE 1024U
#define MARKER_SIZE 36U
#define DQT_VALUES_OFFSET 7U
#define LAST_RESTART_MARKER_OFFSET 9U
#define UNTOUCHED 0x5A5AU
#define LEFT_COLOR 0x3C78C8U
#define RIGHT_COLOR 0xC81E5AU
#define YRC_MODE (S1D13732_YRC_MODE_BYPASS_EN | S1D13732_YRC_MODE_OUTPUT_DATA_FORMAT)

enum jpeg_sampling {
	JPEG_SAMPLING_444 = 0x11,
	JPEG_SAMPLING_422 = 0x21,
	JPEG_SAMPLING_420 = 0x22,
	JPEG_SAMPLING_411 = 0x41,
};

struct format_case {
	const char *name;
	uint16_t format;
	uint8_t sampling;
	uint8_t restart_interval;
	const uint8_t *scan;
	uint32_t scan_size;
};

/* DC-only scans of a 64x16 frame: left half Y 6Fh, Cb B2h, Cr 5Bh, right half Y 57h, Cb 81h, Cr D0h. */
static const uint8_t SCAN_444[] = {
	0xA9, 0x5F, 0x42, 0x78, 0xC1, 0x40, 0x05, 0x00, 0x14, 0x01, 0x9F, 0x5F, 0x3E, 0x7E, 0x9C, 0x14,
	0x00, 0x50, 0x01, 0x40, 0x1A, 0x15, 0xF4, 0x07, 0xE6, 0x21, 0x40, 0x05, 0x00, 0x14, 0x01, 0x9F,
	0x5F, 0x3E, 0x7E, 0x9C, 0x14, 0x00, 0x50, 0x01, 0x40, 0x1F, 0xFF, 0xD9,
};
static const uint8_t SCAN_422[] = {
	0xA9, 0x45, 0x7D, 0x09, 0xE3, 0x05, 0x14, 0x01, 0x9F, 0x45, 0x7C, 0xF9, 0xFA, 0x70, 0x51, 0x40,
	0x1A, 0x14, 0x57, 0xD0, 0x1F, 0x98, 0x85, 0x14, 0x01, 0x9F, 0x45, 0x7C, 0xF9, 0xFA, 0x70, 0x51,
	0x40, 0x1F, 0xFF, 0xD9,
};
static const uint8_t SCAN_420[] = {
	0xA9, 0x45, 0x14, 0x57, 0xD0, 0x9E, 0x30, 0x51, 0x45, 0x14, 0x01, 0x9F, 0x45, 0x14, 0x57, 0xCF,
	0x9F, 0xA7, 0x05, 0x14, 0x51, 0x40, 0x1F, 0xFF, 0xD9,
};
static const uint8_t SCAN_411[] = {
	0xA9, 0x45, 0x14, 0x57, 0xD0, 0x9E, 0x31, 0x9F, 0x45, 0x14, 0x57, 0xCF, 0x9F, 0xA7, 0x1A, 0x14,
	0x51, 0x45, 0x7D, 0x01, 0xF9, 0x89, 0x9F, 0x45, 0x14, 0x57, 0xCF, 0x9F, 0xA7, 0x1F, 0xFF, 0xD9,
};
static const uint8_t SCAN_422_RESTART[] = {
	0xA9, 0x45, 0x7D, 0x09, 0xE3, 0x1F, 0xFF, 0xD0, 0xA9, 0x45, 0x7D, 0x09, 0xE3, 0x1F, 0xFF, 0xD1,
	0xC4, 0xA2, 0x99, 0xF6, 0xA7, 0xFF, 0xD2, 0xC4, 0xA2, 0x99, 0xF6, 0xA7, 0xFF, 0xD3, 0xA9, 0x45,
	0x7D, 0x09, 0xE3, 0x1F, 0xFF, 0xD4, 0xA9, 0x45, 0x7D, 0x09, 0xE3, 0x1F, 0xFF, 0xD5, 0xC4, 0xA2,
	0x99, 0xF6, 0xA7, 0xFF, 0xD6, 0xC4, 0xA2, 0x99, 0xF6, 0xA7, 0xFF, 0xD9,
};

static uint8_t file_data[FILE_BUFFER_SIZE];
static uint16_t word_buffer[FRAME_PIXELS];

static uint32_t build_file(uint8_t sampling, uint8_t restart_interval, const uint8_t *scan, uint32_t scan_size) {
	struct jpeg_file file = {
		.width = FRAME_WIDTH,
		.height = FRAME_HEIGHT,
		.luma_sampling = sampling,
		.restart_interval = restart_interval,
		.scan = scan,
		.scan_size = scan_size,
	};
	return jpeg_file_build(file_data, &file);
}

static uint32_t align_entries(uint32_t size) {
	return (size + S1D13732_JPEG_FIFO_ENTRY_SIZE - 1) / S1D13732_JPEG_FIFO_ENTRY_SIZE * S1D13732_JPEG_FIFO_ENTRY_SIZE;
}

static void prepare_source(void) {
	uint32_t line[FRAME_WIDTH];

	for (uint32_t x = 0; x < FRAME_WIDTH; x++)
		line[x] = x < FRAME_WIDTH / 2 ? LEFT_COLOR : RIGHT_COLOR;
	for (uint32_t y = 0; y < FRAME_HEIGHT; y++)
		s1d_memory_write(SOURCE_ADDRESS + y * sizeof(line), line, sizeof(line));

	s1d13732_register_write(
		S1D13732_DISP_MODE_0,
		S1D13732_DISP_MODE_0_MAIN_WIN_BPP_BPP32 | S1D13732_DISP_MODE_0_LUT1_BYPASS_EN
	);
	s1d13732_register_write(S1D13732_MAIN_WIN_LINE_ADDR_OFFSET, sizeof(line));
	s1d13732_register_write(S1D13732_RYC_CFG, S1D13732_RYC_CFG_TRANSFER_MODE_ITU_R_BT_470_6_SYSTEM_B_G);
	s1d13732_capture_init();
	s1d13732_capture_configure(
		FRAME_WIDTH,
		FRAME_HEIGHT,
		(struct s1d13732_capture_window) { 0, 0, FRAME_WIDTH, FRAME_HEIGHT }
	);
}

static void encoder_configure(uint16_t mode, uint8_t restart_interval) {
	struct s1d13732_jpeg_frame frame = {
		.mode = mode,
		.width = FRAME_WIDTH,
		.height = FRAME_HEIGHT,
		.restart_interval = restart_interval,
	};
	s1d13732_jpeg_encoder_configure(&frame);
}

static bool is_codec_busy(void) {
	return s1d13732_register_read(S1D13732_JPEG_CODEC_OP_STATUS) & S1D13732_JPEG_CODEC_OP_STATUS_BUSY;
}

static bool is_status_flag_set(uint16_t flag) {
	return s1d13732_register_read(S1D13732_JPEG_STATUS_FLAG) & flag;
}

static bool is_codec_flag_set(void) {
	return s1d13732_register_read(S1D13732_JPEG_RAW_STATUS_FLAG) & S1D13732_JPEG_RAW_STATUS_FLAG_CODEC_INT_FLAG;
}

static uint32_t read_byte_pair(uint16_t high_register, uint16_t low_register) {
	return (s1d13732_register_read(high_register) << 8) | s1d13732_register_read(low_register);
}

static bool encoder_send_frame(void) {
	s1d13732_register_write(S1D13732_JPEG_CODE_START_STOP_CTRL, S1D13732_JPEG_CODE_START_STOP_CTRL_START);
	s1d13732_register_update(S1D13732_DISP_MODE_0, 0, S1D13732_DISP_MODE_0_LCD_MEM_IMAGE_JPEG_EN);
	s1d13732_register_write(S1D13732_LCD_IF_FRAME_TRANSFER, S1D13732_LCD_IF_FRAME_TRANSFER_TRIGGER);
	uint16_t output_flag = S1D13732_JPEG_RAW_STATUS_FLAG_CODEC_FILE_OUT_STATUS;
	bool complete = s1d13732_jpeg_wait_register(S1D13732_JPEG_CODEC_OP_STATUS, S1D13732_JPEG_CODEC_OP_STATUS_BUSY, 0) &&
		s1d13732_jpeg_wait_register(S1D13732_JPEG_RAW_STATUS_FLAG, output_flag, 0);
	s1d13732_register_write(S1D13732_JPEG_CODE_START_STOP_CTRL, 0);
	s1d13732_register_update(S1D13732_DISP_MODE_0, S1D13732_DISP_MODE_0_LCD_MEM_IMAGE_JPEG_EN, 0);
	return complete;
}

static uint8_t stream_byte(uint32_t offset) {
	return word_buffer[offset / 2] >> (offset % 2 * 8);
}

static bool is_stream_equal(uint32_t size) {
	uint32_t mismatches = 0;
	for (uint32_t i = 0; i < size; i++) {
		if (stream_byte(i) == file_data[i])
			continue;
		if (mismatches++ < 8)
			printf("# byte %lu: expected %02X, actual %02X\n", i, file_data[i], stream_byte(i));
	}
	return mismatches == 0;
}

static bool encode_to_buffer(const uint8_t *quant_table_0, const uint8_t *quant_table_1, uint32_t size_limit) {
	memset(word_buffer, 0, FILE_BUFFER_SIZE);
	s1d_memory_write(S1D13732_JPEG_FIFO_ADDRESS, word_buffer, FILE_BUFFER_SIZE);
	s1d13732_jpeg_encoder_load_quant(quant_table_0, quant_table_1);
	bool complete = s1d13732_jpeg_encoder_start(FIFO_SIZE, size_limit) && encoder_send_frame();
	s1d_memory_read(S1D13732_JPEG_FIFO_ADDRESS, word_buffer, FILE_BUFFER_SIZE);
	return complete;
}

static void check_stream(const char *name, uint32_t expected_size) {
	bool complete = encode_to_buffer(JPEG_QUANT[0], JPEG_QUANT[1], 0);
	uint32_t size = s1d13732_jpeg_encoder_get_size();
	if (size != expected_size)
		printf("# size: expected %lu, actual %lu\n", expected_size, size);
	test_check(name, complete && size == expected_size && is_stream_equal(expected_size));
}

static void test_encode_formats(void) {
	static const struct format_case CASES[] = {
		{ "YUV 4:2:2", S1D13732_JPEG_CODEC_OP_MODE_YUV_FORMAT_YUV422, JPEG_SAMPLING_422, 0,
			SCAN_422, sizeof(SCAN_422) },
		{ "YUV 4:2:0", S1D13732_JPEG_CODEC_OP_MODE_YUV_FORMAT_YUV420, JPEG_SAMPLING_420, 0,
			SCAN_420, sizeof(SCAN_420) },
		{ "restart interval of one MCU", S1D13732_JPEG_CODEC_OP_MODE_YUV_FORMAT_YUV422, JPEG_SAMPLING_422, 1,
			SCAN_422_RESTART, sizeof(SCAN_422_RESTART) },
	};

	test_category("JPEG encoder output");
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		encoder_configure(CASES[i].format, CASES[i].restart_interval);
		uint32_t size = build_file(CASES[i].sampling, CASES[i].restart_interval, CASES[i].scan, CASES[i].scan_size);
		check_stream(CASES[i].name, size);
	}
}

static void test_encode_marker(void) {
	uint8_t marker[MARKER_SIZE] = { 0xFF, 0xFE, 0, MARKER_SIZE - 2 };
	struct jpeg_file file = {
		.width = FRAME_WIDTH,
		.height = FRAME_HEIGHT,
		.luma_sampling = JPEG_SAMPLING_422,
		.marker = marker,
		.marker_size = sizeof(marker),
		.scan = SCAN_422,
		.scan_size = sizeof(SCAN_422),
	};

	for (uint32_t i = 4; i < sizeof(marker); i++)
		marker[i] = 0x40 + i;
	encoder_configure(
		S1D13732_JPEG_CODEC_OP_MODE_YUV_FORMAT_YUV422 | S1D13732_JPEG_CODEC_OP_MODE_MARKER_INSERT_EN,
		0
	);
	s1d13732_jpeg_write_bytes(S1D13732_JPEG_CODEC_INSERT_MARKER(0), marker, sizeof(marker));
	check_stream("inserted marker follows SOI", jpeg_file_build(file_data, &file));
}

static void test_encode_status(void) {
	uint32_t size = build_file(JPEG_SAMPLING_422, 0, SCAN_422, sizeof(SCAN_422));

	test_category("JPEG encoder status and FIFO");
	encoder_configure(S1D13732_JPEG_CODEC_OP_MODE_YUV_FORMAT_YUV422, 0);
	s1d13732_jpeg_encoder_load_quant(JPEG_QUANT[0], JPEG_QUANT[1]);
	bool complete = s1d13732_jpeg_encoder_start(FIFO_SIZE, size);
	test_check("encoder is busy before the frame", is_codec_busy());
	complete = complete && encoder_send_frame();
	uint16_t limit_flag = S1D13732_JPEG_STATUS_FLAG_ENCODE_SIZE_LIMIT_VIOLATION_FLAG;
	test_check("stream of the limit size is accepted", complete && !is_status_flag_set(limit_flag));

	s1d13732_burst_read(S1D13732_JPEG_FIFO_READ_WRITE, word_buffer, align_entries(size) / sizeof(uint16_t));
	test_check("stream is read through the FIFO port", is_stream_equal(size));
	test_check(
		"FIFO is empty after the last entry",
		s1d13732_register_read(S1D13732_JPEG_FIFO_STATUS) & S1D13732_JPEG_FIFO_STATUS_BUF_EMPTY_STATUS
	);

	complete = encode_to_buffer(JPEG_QUANT[0], JPEG_QUANT[1], size - 1);
	test_check("limit violation is flagged", complete && is_status_flag_set(limit_flag));
	bool size_valid = s1d13732_jpeg_encoder_get_size() == size;
	test_check("stream is complete after a limit violation", size_valid && is_stream_equal(size));
}

static void test_encode_quality(void) {
	static const struct {
		const char *name;
		uint8_t quality;
		uint16_t factor;
	} CASES[] = {
		{ "quality 1", 1, 12800 }, { "quality 10", 10, 1280 }, { "quality 16", 16, 800 }, { "quality 25", 25, 512 },
		{ "quality 32", 32, 417 }, { "quality 50", 50, 257 }, { "quality 68", 68, 165 }, { "quality 90", 90, 52 },
		{ "quality 100", 100, 4 }, { "quality 127", 127, 4 },
	};
	uint8_t tables[JPEG_QUANT_TABLES * JPEG_QUANT_TABLE_SIZE];

	test_category("Quantization table scaling");
	for (uint32_t i = 0; i < sizeof(tables); i++)
		tables[i] = i * 2 + 1;
	encoder_configure(S1D13732_JPEG_CODEC_OP_MODE_YUV_FORMAT_YUV422, 0);
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		uint32_t mismatches = 0;
		s1d13732_register_write(
			S1D13732_JPEG_ENCODE_QUALITY,
			S1D13732_JPEG_ENCODE_QUALITY_SCALING_EN | (CASES[i].quality << S1D13732_JPEG_ENCODE_QUALITY_VALUE_SHIFT)
		);
		bool complete = encode_to_buffer(tables, &tables[JPEG_QUANT_TABLE_SIZE], 0);
		for (uint32_t value = 0; value < sizeof(tables); value++) {
			uint32_t table = value / JPEG_QUANT_TABLE_SIZE;
			uint32_t source = tables[table * JPEG_QUANT_TABLE_SIZE + JPEG_ZIGZAG[value % JPEG_QUANT_TABLE_SIZE]];
			uint32_t expected = MIN(MAX((source * CASES[i].factor + 128) / 256, 1U), 255U);
			if (stream_byte(DQT_VALUES_OFFSET + value + table) != expected)
				mismatches++;
		}
		test_check(CASES[i].name, complete && mismatches == 0);
	}
	s1d13732_register_write(S1D13732_JPEG_ENCODE_QUALITY, 0);
}

static void decoder_start(uint16_t restart_mode, uint16_t interrupts, uint16_t threshold, uint32_t file_size) {
	s1d13732_register_write(S1D13732_JPEG_CTRL, S1D13732_JPEG_CTRL_MODULE_EN | S1D13732_JPEG_CTRL_DATA_CTRL_CODEC);
	s1d13732_register_write(S1D13732_JPEG_CODEC_CMD, S1D13732_JPEG_CODEC_CMD_SW_RESET);
	s1d13732_register_write(S1D13732_JPEG_ENCODE_PERF, 0);
	s1d13732_register_write(S1D13732_JPEG_CODEC_OP_MODE, S1D13732_JPEG_CODEC_OP_MODE_DECODE);
	s1d13732_register_write(S1D13732_JPEG_CODEC_RST_MARKER_OP, restart_mode);
	s1d13732_register_write(
		S1D13732_JPEG_CTRL,
		S1D13732_JPEG_CTRL_MODULE_EN | S1D13732_JPEG_CTRL_DATA_CTRL_CODEC | S1D13732_JPEG_CTRL_SW_RESET
	);
	s1d13732_register_write(S1D13732_JPEG_FILE_SIZE_0, file_size);
	s1d13732_register_write(S1D13732_JPEG_FILE_SIZE_1, 0);
	s1d13732_jpeg_fifo_configure(FIFO_SIZE, threshold);
	s1d13732_register_write(S1D13732_YRC_MODE, YRC_MODE | S1D13732_YRC_MODE_RESET);
	s1d13732_register_write(S1D13732_YRC_MODE, YRC_MODE);
	s1d13732_register_update(S1D13732_VIEW_RESIZE_CTRL, 0, S1D13732_VIEW_RESIZE_CTRL_SW_RESET);
	s1d13732_register_write(S1D13732_JPEG_INT_CTRL, interrupts);
	s1d13732_register_write(S1D13732_JPEG_STATUS_FLAG, 0xFFFF);
	s1d13732_jpeg_codec_start();
}

static bool decoder_wait_flag(uint16_t flag) {
	return s1d13732_jpeg_wait_register(S1D13732_JPEG_STATUS_FLAG, flag, flag);
}

static void decoder_send_file(uint32_t size) {
	uint32_t aligned_size = align_entries(size);
	for (uint32_t i = 0; i < aligned_size; i += 2) {
		uint8_t low = i < size ? file_data[i] : 0;
		uint8_t high = i + 1 < size ? file_data[i + 1] : 0;
		word_buffer[i / 2] = (high << 8) | low;
	}
	s1d13732_burst_write(S1D13732_JPEG_FIFO_READ_WRITE, word_buffer, aligned_size / sizeof(uint16_t));
}

static void clear_output(void) {
	for (uint32_t i = 0; i < FRAME_PIXELS; i++)
		word_buffer[i] = UNTOUCHED;
	s1d_memory_write(OUTPUT_ADDRESS, word_buffer, sizeof(word_buffer));
}

static uint32_t count_output_mismatches(void) {
	static const uint16_t EXPECTED[2][2] = { { 0x6FB1, 0x6F5A }, { 0x5781, 0x57CF } };
	uint32_t mismatches = 0;

	s1d_memory_read(OUTPUT_ADDRESS, word_buffer, sizeof(word_buffer));
	for (uint32_t i = 0; i < FRAME_PIXELS; i++) {
		uint32_t half = i % FRAME_WIDTH / (FRAME_WIDTH / 2);
		if (word_buffer[i] == EXPECTED[half][i % 2])
			continue;
		if (mismatches++ < 4)
			printf("# pixel %lu: expected %04X, actual %04X\n", i, EXPECTED[half][i % 2], word_buffer[i]);
	}
	return mismatches;
}

static void test_decode_formats(void) {
	static const struct format_case CASES[] = {
		{ "YUV 4:4:4", S1D13732_JPEG_CODEC_OP_MODE_YUV_FORMAT_YUV444, JPEG_SAMPLING_444, 0,
			SCAN_444, sizeof(SCAN_444) },
		{ "YUV 4:2:2", S1D13732_JPEG_CODEC_OP_MODE_YUV_FORMAT_YUV422, JPEG_SAMPLING_422, 0,
			SCAN_422, sizeof(SCAN_422) },
		{ "YUV 4:2:0", S1D13732_JPEG_CODEC_OP_MODE_YUV_FORMAT_YUV420, JPEG_SAMPLING_420, 0,
			SCAN_420, sizeof(SCAN_420) },
		{ "YUV 4:1:1", S1D13732_JPEG_CODEC_OP_MODE_YUV_FORMAT_YUV411, JPEG_SAMPLING_411, 0,
			SCAN_411, sizeof(SCAN_411) },
		{ "restart interval of one MCU", S1D13732_JPEG_CODEC_OP_MODE_YUV_FORMAT_YUV422, JPEG_SAMPLING_422, 1,
			SCAN_422_RESTART, sizeof(SCAN_422_RESTART) },
	};
	uint16_t complete_flag = S1D13732_JPEG_STATUS_FLAG_DECODE_COMPLETE_FLAG;

	test_category("JPEG decoder");
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		uint32_t size = build_file(CASES[i].sampling, CASES[i].restart_interval, CASES[i].scan, CASES[i].scan_size);
		clear_output();
		decoder_start(
			S1D13732_JPEG_CODEC_RST_MARKER_OP_VALUE_OFF,
			S1D13732_JPEG_INT_CTRL_DECODE_COMPLETE_INT_EN,
			S1D13732_JPEG_FIFO_CTRL_TRIGGER_THR_NO_TRIGGER,
			align_entries(size)
		);
		decoder_send_file(size);
		bool complete = decoder_wait_flag(complete_flag);
		uint16_t format = s1d13732_register_read(S1D13732_JPEG_CODEC_OP_MODE) & S1D13732_JPEG_CODEC_OP_MODE_YUV_FORMAT;
		uint16_t restart_interval = s1d13732_register_read(S1D13732_JPEG_CODEC_DRI_1);
		if (format != CASES[i].format || restart_interval != CASES[i].restart_interval)
			printf("# format %u, restart interval %u\n", format, restart_interval);
		bool header_valid = format == CASES[i].format && restart_interval == CASES[i].restart_interval;
		test_check(CASES[i].name, complete && header_valid && count_output_mismatches() == 0);
	}
}

static void test_decode_marker_pause(void) {
	uint32_t size = build_file(JPEG_SAMPLING_422, 0, SCAN_422, sizeof(SCAN_422));
	uint16_t marker_flag = S1D13732_JPEG_STATUS_FLAG_DECODE_MARKER_READ_FLAG;
	uint16_t complete_flag = S1D13732_JPEG_STATUS_FLAG_DECODE_COMPLETE_FLAG;

	test_category("JPEG decoder pause after the header");
	clear_output();
	decoder_start(
		S1D13732_JPEG_CODEC_RST_MARKER_OP_VALUE_OFF,
		S1D13732_JPEG_INT_CTRL_DECODE_MARKER_READ_INT_EN | S1D13732_JPEG_INT_CTRL_DECODE_COMPLETE_INT_EN,
		S1D13732_JPEG_FIFO_CTRL_TRIGGER_THR_NO_TRIGGER,
		align_entries(size)
	);
	decoder_send_file(size);
	test_check("header is reported", decoder_wait_flag(marker_flag));
	uint32_t width = read_byte_pair(S1D13732_JPEG_CODEC_H_PIX_SIZE_0, S1D13732_JPEG_CODEC_H_PIX_SIZE_1);
	uint32_t height = read_byte_pair(S1D13732_JPEG_CODEC_V_PIX_SIZE_0, S1D13732_JPEG_CODEC_V_PIX_SIZE_1);
	test_eq_u32("width from the header", FRAME_WIDTH, width);
	test_eq_u32("height from the header", FRAME_HEIGHT, height);
	stopwatch_msleep_wd(5);
	test_check("codec waits", is_codec_busy());

	s1d13732_register_write(S1D13732_JPEG_INT_CTRL, S1D13732_JPEG_INT_CTRL_DECODE_COMPLETE_INT_EN);
	bool complete = decoder_wait_flag(complete_flag);
	test_check("disabling the marker interrupt resumes decoding", complete && count_output_mismatches() == 0);
}

static void test_codec_interrupt(void) {
	uint32_t size = build_file(JPEG_SAMPLING_422, 0, SCAN_422, sizeof(SCAN_422));
	uint16_t complete_flag = S1D13732_JPEG_STATUS_FLAG_DECODE_COMPLETE_FLAG;

	test_category("JPEG codec interrupt flag");
	decoder_start(
		S1D13732_JPEG_CODEC_RST_MARKER_OP_VALUE_OFF,
		S1D13732_JPEG_INT_CTRL_DECODE_COMPLETE_INT_EN,
		S1D13732_JPEG_FIFO_CTRL_TRIGGER_THR_NO_TRIGGER,
		align_entries(size)
	);
	test_check("flag is clear after the start", !is_codec_flag_set());
	decoder_send_file(size);
	bool complete = decoder_wait_flag(complete_flag);
	test_check("flag is set by the end of the operation", complete && is_codec_flag_set());
	s1d13732_register_write(S1D13732_JPEG_STATUS_FLAG, S1D13732_JPEG_STATUS_FLAG_CODEC_INT_FLAG);
	test_check("status write does not clear the flag", is_codec_flag_set());
	s1d13732_register_read(S1D13732_JPEG_CODEC_OP_STATUS);
	test_check("codec status read clears the flag", !is_codec_flag_set());
}

static void test_decode_restart_error(void) {
	uint32_t size = build_file(JPEG_SAMPLING_422, 1, SCAN_422_RESTART, sizeof(SCAN_422_RESTART));
	uint16_t complete_flag = S1D13732_JPEG_STATUS_FLAG_DECODE_COMPLETE_FLAG;
	uint32_t last_marker = size - LAST_RESTART_MARKER_OFFSET;

	test_category("JPEG restart marker errors");
	file_data[last_marker] = 0;
	decoder_start(
		S1D13732_JPEG_CODEC_RST_MARKER_OP_VALUE_ERROR_DETECT,
		S1D13732_JPEG_INT_CTRL_DECODE_COMPLETE_INT_EN,
		S1D13732_JPEG_FIFO_CTRL_TRIGGER_THR_NO_TRIGGER,
		align_entries(size)
	);
	decoder_send_file(size);
	bool stopped = s1d13732_jpeg_wait_register(S1D13732_JPEG_CODEC_OP_STATUS, S1D13732_JPEG_CODEC_OP_STATUS_BUSY, 0);
	test_check("error detection stops the codec", stopped);
	test_eq_u32(
		"error status",
		S1D13732_JPEG_CODEC_RST_MARKER_STATUS_ERROR_STATUS_RESTART_INTERVAL_ERROR,
		s1d13732_register_read(S1D13732_JPEG_CODEC_RST_MARKER_STATUS)
	);
	test_check("frame is not complete", !is_status_flag_set(complete_flag));

	decoder_start(
		S1D13732_JPEG_CODEC_RST_MARKER_OP_VALUE_DATA_REVISE,
		S1D13732_JPEG_INT_CTRL_DECODE_COMPLETE_INT_EN,
		S1D13732_JPEG_FIFO_CTRL_TRIGGER_THR_NO_TRIGGER,
		align_entries(size)
	);
	decoder_send_file(size);
	bool complete = decoder_wait_flag(complete_flag);
	test_check("data revision completes the frame", complete);
	test_eq_u32(
		"revise status",
		S1D13732_JPEG_CODEC_RST_MARKER_STATUS_REVISE_CODE,
		s1d13732_register_read(S1D13732_JPEG_CODEC_RST_MARKER_STATUS)
	);
}

static bool is_fifo_write_error_set(void) {
	uint16_t status = s1d13732_register_read(S1D13732_IND_IF_INT_STATUS);
	return (status & S1D13732_IND_IF_INT_STATUS_JPEG_FIFO_WRITE_ERROR_INT_FLAG) != 0;
}

static void fifo_write_entry(void) {
	s1d13732_register_write(S1D13732_JPEG_FIFO_READ_WRITE, 0);
	s1d13732_register_write(S1D13732_JPEG_FIFO_READ_WRITE, 0);
}

static void fifo_fill(uint32_t entries) {
	for (uint32_t i = s1d13732_register_read(S1D13732_JPEG_FIFO_VALID_DATA_SIZE); i < entries; i++) {
		fifo_write_entry();
		test_watchdog_serve();
	}
}

static void check_fifo_level(const char *name, uint32_t entries, uint16_t status) {
	fifo_fill(entries);
	test_eq_u32(name, status, s1d13732_register_read(S1D13732_JPEG_FIFO_STATUS));
}

static bool decoder_start_paused(uint16_t threshold, uint32_t file_size) {
	decoder_start(
		S1D13732_JPEG_CODEC_RST_MARKER_OP_VALUE_OFF,
		S1D13732_JPEG_INT_CTRL_DECODE_MARKER_READ_INT_EN | S1D13732_JPEG_INT_CTRL_FIFO_THR_TRIGGER_INT_EN,
		threshold,
		FIFO_SIZE * 2
	);
	decoder_send_file(file_size);
	return decoder_wait_flag(S1D13732_JPEG_STATUS_FLAG_DECODE_MARKER_READ_FLAG);
}

static uint32_t find_trigger_level(uint16_t threshold, uint32_t file_size) {
	uint16_t trigger = S1D13732_JPEG_STATUS_FLAG_FIFO_THR_TRIGGER_FLAG;

	if (!decoder_start_paused(threshold, file_size))
		return 0;
	s1d13732_register_write(S1D13732_JPEG_STATUS_FLAG, trigger);
	for (uint32_t entries = FIFO_ENTRIES / 4 - 1; entries <= FIFO_ENTRIES; entries++) {
		fifo_fill(entries);
		if (is_status_flag_set(trigger))
			return entries;
	}
	return 0;
}

static void test_fifo_levels(void) {
	uint32_t size = build_file(JPEG_SAMPLING_422, 0, SCAN_422, sizeof(SCAN_422));
	uint16_t quarter = S1D13732_JPEG_FIFO_CTRL_TRIGGER_THR_MORE_THAN_1_4_FIFO;
	uint16_t half = S1D13732_JPEG_FIFO_CTRL_TRIGGER_THR_MORE_THAN_1_2_FIFO;
	uint16_t write_error = S1D13732_IND_IF_INT_STATUS_JPEG_FIFO_WRITE_ERROR_INT_FLAG;

	test_category("JPEG FIFO levels");
	s1d13732_register_write(S1D13732_IND_IF_INT_STATUS, write_error);
	test_eq_u32("trigger at a quarter", FIFO_ENTRIES / 4, find_trigger_level(quarter, size));
	test_eq_u32("trigger at a half", FIFO_ENTRIES / 2, find_trigger_level(half, size));

	test_check("decoder pauses with a partly filled FIFO", decoder_start_paused(quarter, size));
	check_fifo_level("quarter", FIFO_ENTRIES / 4, S1D13732_JPEG_FIFO_STATUS_THR_STATUS_MORE_THAN_1_4_FIFO);
	check_fifo_level("below a half", FIFO_ENTRIES / 2 - 1, S1D13732_JPEG_FIFO_STATUS_THR_STATUS_MORE_THAN_1_4_FIFO);
	check_fifo_level("half", FIFO_ENTRIES / 2, S1D13732_JPEG_FIFO_STATUS_THR_STATUS_MORE_THAN_1_2_FIFO);
	check_fifo_level(
		"full",
		FIFO_ENTRIES,
		S1D13732_JPEG_FIFO_STATUS_THR_STATUS_MORE_THAN_1_2_FIFO | S1D13732_JPEG_FIFO_STATUS_BUF_FULL_STATUS
	);
	test_check("no write error up to the full FIFO", !is_fifo_write_error_set());
	fifo_write_entry();
	test_check("one more entry is accepted", !is_fifo_write_error_set());
	fifo_write_entry();
	test_check("write to the full FIFO is an error", is_fifo_write_error_set());
	test_eq_u32(
		"valid size stays at the FIFO size",
		FIFO_ENTRIES,
		s1d13732_register_read(S1D13732_JPEG_FIFO_VALID_DATA_SIZE)
	);
	s1d13732_register_write(S1D13732_IND_IF_INT_STATUS, write_error);
	test_check("write error is cleared", !is_fifo_write_error_set());
}

int main(void) {
	test_start("S1D13732 JPEG codec");
	s1d_init();
	s1d13732_board_release_fpdat();
	s1d_start();

	prepare_source();
	test_encode_formats();
	test_encode_marker();
	test_encode_status();
	test_encode_quality();

	s1d13732_yuv_configure(FRAME_WIDTH, FRAME_HEIGHT, OUTPUT_ADDRESS);
	test_decode_formats();
	test_decode_marker_pause();
	test_codec_interrupt();
	test_decode_restart_error();
	test_fifo_levels();
	return test_finish();
}
