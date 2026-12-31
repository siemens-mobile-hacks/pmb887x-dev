#include <pmb887x.h>
#include <string.h>

#include "ati/common/ati.h"
#include "ati/common/camera.h"
#include "test.h"

#define FILL 0xA5A5A5A5U
#define BUFFER 0x111000U
#define PLANE_WIDTH 64U
#define PLANE_LINES 16U
#define PLANE_LINES_MAX 19U
#define PIXEL_BYTES 2U
#define LINE_BYTES (PLANE_WIDTH * PIXEL_BYTES)
#define LINE_WORDS (LINE_BYTES / sizeof(uint32_t))
#define FRAME_WORDS (LINE_WORDS * PLANE_LINES)
#define FRAME_BYTES (LINE_BYTES * PLANE_LINES)
#define AREA_BYTES 0x1000U
#define FRAME_TIMEOUT_US 450000U
#define FLUSH_US 3000U
#define PATTERN_SETTLE_US 500000U
#define PATTERN_LINE 100U
#define EDGE_CONTRAST 0x20U
/* Neighbouring frames and lines of the sensor pattern differ by this much. */
#define NOISE 6U
#define CLOCK_LOSS_US 400000U
#define WATERMARK_RESET 8U
#define STREAM_BLOCK_BYTES 16U
#define PAIR_BYTES 4U

struct capture {
	uint32_t left;
	uint32_t first_line;
	uint32_t port;
	uint32_t options;
	uint32_t plane_lines;
};

union frame {
	uint32_t words[FRAME_WORDS];
	uint8_t bytes[PLANE_LINES][LINE_BYTES];
};

static uint32_t edge_left;

static uint32_t get_frame_count(void) {
	return ati_mm_read(W218X_RTDMA_VIP_STA_ACK) & W218X_RTDMA_VIP_STA_ACK_FRAME_COUNT;
}

static void prepare_capture(const struct capture *capture) {
	for (uint32_t offset = 0; offset < AREA_BYTES; offset += sizeof(uint32_t))
		ati_write32(BUFFER + offset, FILL);
	ati_mm_update(W218X_RBBM_SOFT_RESET, 0, W218X_RBBM_SOFT_RESET_VIP);
	ati_mm_update(W218X_RBBM_SOFT_RESET, W218X_RBBM_SOFT_RESET_VIP, 0);
	ati_mm_write(W218X_VIP_H_WINDOW, (capture->left << W218X_VIP_H_WINDOW_OFFSET_SHIFT) |
		(LINE_BYTES << W218X_VIP_H_WINDOW_WIDTH_SHIFT));
	ati_mm_write(W218X_VIP_V_WINDOW, (capture->first_line << W218X_VIP_V_WINDOW_START_SHIFT) |
		((capture->first_line + PLANE_LINES - 1) << W218X_VIP_V_WINDOW_END_SHIFT));
	ati_mm_write(W218X_VIP_FIELD_CNTL, 0);
	ati_mm_write(W218X_VIP_CAPTURE_CONF, W218X_VIP_CAPTURE_CONF_ONE_FRAME | capture->options);
	ati_mm_write(W218X_VIP_PORT_CONF, W218X_VIP_PORT_CONF_INPUT_EN | capture->port);
	ati_mm_write(W218X_RTDMA_VIP_BUF, 0);
	ati_mm_write(W218X_RTDMA_VIP_BUF0_Y_PNTR, BUFFER);
	ati_mm_write(W218X_RTDMA_VIP_BUF_PITCH, LINE_BYTES);
	ati_mm_write(W218X_RTDMA_VIP_PLANE_SIZE, ((PLANE_WIDTH - 1) << W218X_RTDMA_VIP_PLANE_SIZE_PLANE_HSIZE_SHIFT) |
		((capture->plane_lines - 1) << W218X_RTDMA_VIP_PLANE_SIZE_PLANE_VSIZE_SHIFT));
	ati_mm_write(W218X_RTDMA_VIP_BLOCK_SIZE, (PLANE_LINES - 1) << W218X_RTDMA_VIP_BLOCK_SIZE_BLOCK_HSIZE_SHIFT);
}

static bool wait_frame(uint32_t before) {
	stopwatch_t started = stopwatch_get();
	while (get_frame_count() == before) {
		if (stopwatch_elapsed_us(started) > FRAME_TIMEOUT_US)
			return false;
		test_watchdog_serve();
	}
	stopwatch_usleep_wd(FLUSH_US);
	return true;
}

static bool start_and_wait(void) {
	uint32_t before = get_frame_count();
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, W218X_VIP_CAPTURE_CNTL_START);
	return wait_frame(before);
}

static bool capture_frame(const struct capture *capture) {
	prepare_capture(capture);
	bool is_done = start_and_wait();
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, 0);
	test_watchdog_reset();
	return is_done;
}

static bool read_frame(uint32_t port, uint32_t first_line, union frame *frame) {
	struct capture capture = { .left = edge_left, .first_line = first_line, .port = port, .plane_lines = PLANE_LINES };
	bool is_done = capture_frame(&capture);
	ati_read_words(BUFFER, frame->words, FRAME_WORDS);
	return is_done;
}

static uint32_t count_written_bytes(void) {
	uint32_t count = 0;
	for (uint32_t offset = 0; offset < AREA_BYTES; offset += sizeof(uint32_t))
		count += ati_read(BUFFER + offset) != FILL ? sizeof(uint32_t) : 0;
	return count;
}

static uint32_t get_difference(uint8_t first, uint8_t second) {
	return first > second ? first - second : second - first;
}

static bool is_line_near(const uint8_t *expected, const uint8_t *actual, uint32_t bytes) {
	for (uint32_t i = 0; i < bytes; i++) {
		if (get_difference(expected[i], actual[i]) > NOISE)
			return false;
	}
	return true;
}

/* A wrong byte order shows only where the brightness changes and the two chroma bytes differ. */
static bool find_pattern_edge(uint32_t line_bytes) {
	static union frame frame;
	for (edge_left = 0; edge_left + LINE_BYTES < line_bytes; edge_left += LINE_BYTES / 2) {
		if (!read_frame(0, PATTERN_LINE, &frame))
			return false;
		const uint8_t *first = &frame.bytes[0][LINE_BYTES / 4];
		const uint8_t *last = &frame.bytes[0][LINE_BYTES * 3 / 4];
		if (get_difference(first[1], last[1]) > EDGE_CONTRAST && get_difference(last[0], last[2]) > 2 * NOISE)
			return true;
	}
	return false;
}

static void order_bytes(uint32_t port, const uint8_t *in, uint8_t *out) {
	uint32_t skipped = (port & W218X_VIP_PORT_CONF_SCHMIDT_EN) != 0 ? 1 : 0;
	uint32_t byte_flip = (port & W218X_VIP_PORT_CONF_SWAP_BYTES) != 0 ? 1 : 0;
	for (uint32_t i = 0; i < LINE_BYTES - sizeof(uint32_t); i++) {
		uint32_t chroma_flip = (port & W218X_VIP_PORT_CONF_SWAP_CHROMA) != 0 && (i & 1) == 0 ? 2 : 0;
		out[i] = in[((i ^ chroma_flip) ^ byte_flip) + skipped];
	}
}

static void test_byte_order(void) {
	test_category("VIP_PORT_CONF: byte order");
	static const struct {
		const char *name;
		uint32_t port;
	} CASES[] = {
		{ "INV_VIP_CLK keeps the order", W218X_VIP_PORT_CONF_INV_VIP_CLK },
		{ "SCHMIDT_EN starts one byte later", W218X_VIP_PORT_CONF_SCHMIDT_EN },
		{ "SWAP_CHROMA swaps bytes 0 and 2 of a dword", W218X_VIP_PORT_CONF_SWAP_CHROMA },
		{ "SWAP_BYTES swaps the bytes of a halfword", W218X_VIP_PORT_CONF_SWAP_BYTES },
		{ "SWAP_BYTES comes before SWAP_CHROMA", W218X_VIP_PORT_CONF_SWAP_BYTES | W218X_VIP_PORT_CONF_SWAP_CHROMA },
		{ "SCHMIDT_EN comes before both", W218X_VIP_PORT_CONF_SCHMIDT_EN | W218X_VIP_PORT_CONF_SWAP_BYTES |
			W218X_VIP_PORT_CONF_SWAP_CHROMA },
	};
	static union frame plain, ordered;
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		bool is_right = read_frame(0, PATTERN_LINE, &plain) && read_frame(CASES[i].port, PATTERN_LINE, &ordered);
		for (uint32_t line = 0; line < PLANE_LINES; line++) {
			uint8_t expected[LINE_BYTES];
			order_bytes(CASES[i].port, plain.bytes[line], expected);
			is_right &= is_line_near(expected, ordered.bytes[line], LINE_BYTES - sizeof(uint32_t));
		}
		test_check(CASES[i].name, is_right);
	}
}

static uint8_t average(uint8_t first, uint8_t second) {
	return (first + second) / 2;
}

/* A line of the camera bytes Cb Y0 Cr Y1 as blocks of 8 luma bytes and 4 chroma pairs. */
static uint32_t build_line(uint32_t mode, bool has_chroma, const uint8_t *in, uint8_t *out) {
	uint32_t size = 0;
	for (uint32_t block = 0; block < LINE_BYTES; block += STREAM_BLOCK_BYTES) {
		for (uint32_t i = 1; i < STREAM_BLOCK_BYTES; i += 2)
			out[size++] = in[block + i];
		for (uint32_t i = 0; i < STREAM_BLOCK_BYTES / 2 && has_chroma; i++)
			out[size++] = in[block + (mode == 1 ? i * 2 : (i * 4) % STREAM_BLOCK_BYTES + (i / 4) * 2)];
	}
	return size;
}

static uint32_t build_modes(uint32_t mode, bool is_shortened, const union frame *plain, uint8_t *out) {
	uint32_t size = 0;
	for (uint32_t line = 0; line < PLANE_LINES; line++) {
		bool is_short = is_shortened && (line & 1) != 0;
		if (is_short && mode == 3) {
			for (uint32_t i = LINE_BYTES - 2 * PAIR_BYTES + 1; i < LINE_BYTES; i += 2)
				out[size++] = plain->bytes[line - 1][i];
		} else {
			size += build_line(mode, !is_short, plain->bytes[line], &out[size]);
		}
	}
	return size;
}

static void check_stream(const char *name, uint32_t options, const uint8_t *expected, uint32_t bytes) {
	static union frame actual;
	struct capture capture = {
		.left = edge_left, .first_line = PATTERN_LINE, .options = options, .plane_lines = PLANE_LINES,
	};
	bool is_done = capture_frame(&capture);
	ati_read_words(BUFFER, actual.words, FRAME_WORDS);
	test_check(name, is_done && is_line_near(expected, actual.bytes[0], bytes) && count_written_bytes() == bytes);
}

static void test_stream_order(void) {
	test_category("VIP_CAPTURE_CONF: BUF_MODE");
	static const struct {
		const char *name;
		uint32_t mode;
		bool is_shortened;
	} CASES[] = {
		{ "mode 1: 8 Y, then 4 pairs of Cb and Cr", 1, false },
		{ "mode 2: 8 Y, 4 Cb, 4 Cr", 2, false },
		{ "mode 3: the same as mode 2", 3, false },
		{ "mode 1: a shortened line has only luma", 1, true },
		{ "mode 2: a shortened line has only luma", 2, true },
		{ "mode 3: a shortened line repeats the last 4 luma bytes", 3, true },
	};
	static union frame plain, expected;
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		test_check("the camera order arrives", read_frame(0, PATTERN_LINE, &plain));
		uint32_t bytes = build_modes(CASES[i].mode, CASES[i].is_shortened, &plain, expected.bytes[0]);
		check_stream(CASES[i].name, (CASES[i].mode << W218X_VIP_CAPTURE_CONF_BUF_MODE_SHIFT) |
			(CASES[i].is_shortened ? W218X_VIP_CAPTURE_CONF_SHORTEN_ODD_LINES : 0), expected.bytes[0], bytes);
	}
}

static uint32_t build_halved(const union frame *plain, uint8_t *out) {
	uint32_t size = 0;
	for (uint32_t line = 0; line < PLANE_LINES; line += 2) {
		for (uint32_t i = 0; i < LINE_BYTES; i += 2 * PAIR_BYTES) {
			const uint8_t *in = &plain->bytes[line][i];
			out[size++] = average(in[0], in[4]);
			out[size++] = average(in[1], in[3]);
			out[size++] = average(in[2], in[6]);
			out[size++] = average(in[5], in[7]);
		}
	}
	return size;
}

/* 4 of 5 lines and all pixels of them. */
static uint32_t build_thinned_lines(const union frame *plain, uint8_t *out) {
	uint32_t size = 0;
	for (uint32_t line = 0; line < PLANE_LINES; line++) {
		if (line % 5 == 4)
			continue;
		memcpy(&out[size], plain->bytes[line], LINE_BYTES);
		size += LINE_BYTES;
	}
	return size;
}

static void test_decimated_data(void) {
	test_category("VIP_CAPTURE_CONF: decimated data");
	static union frame plain, expected;
	test_check("the camera order arrives", read_frame(0, PATTERN_LINE, &plain));
	uint32_t bytes = build_halved(&plain, expected.bytes[0]);
	check_stream("1 of 2 averages the pixels of a line", W218X_VIP_CAPTURE_CONF_DECIMATION_KEEP_1_OF_2,
		expected.bytes[0], bytes);
	bytes = build_thinned_lines(&plain, expected.bytes[0]);
	check_stream("4 of 5 lines drops the last line of five", W218X_VIP_CAPTURE_CONF_SEPARATE_DECIMATION |
		W218X_VIP_CAPTURE_CONF_V_DECIMATION_KEEP_4_OF_5, expected.bytes[0], bytes);
}

/* The first line of a sensor frame has other colours than the second one. */
static void test_dropped_line(void) {
	test_category("Y_ONLY_LINE");
	static union frame whole, shifted;
	bool is_done = read_frame(0, 0, &whole) && read_frame(W218X_VIP_PORT_CONF_Y_ONLY_LINE, 0, &shifted);
	test_check("the first two lines differ", !is_line_near(whole.bytes[0], whole.bytes[1], LINE_BYTES));
	bool is_shifted = is_done;
	for (uint32_t line = 0; line + 1 < PLANE_LINES; line++)
		is_shifted &= is_line_near(whole.bytes[line + 1], shifted.bytes[line], LINE_BYTES);
	test_check("the first line of the window is dropped", is_shifted);
	test_eq_u32("the frame keeps its size", FRAME_BYTES, count_written_bytes());
}

static void test_invalid_code(void) {
	test_category("VIP_INVALID_PIXEL_CODE_CNTL");
	static union frame plain, coded;
	bool is_done = read_frame(0, PATTERN_LINE, &plain);
	for (uint32_t i = 0; i < sizeof(uint32_t); i++) {
		ati_mm_write(W218X_VIP_INVALID_PIXEL_CODE_CNTL, W218X_VIP_INVALID_PIXEL_CODE_CNTL_INVALID_PIX_CODE_EN |
			(plain.bytes[0][i] << W218X_VIP_INVALID_PIXEL_CODE_CNTL_INVALID_PIX_CODE_SHIFT));
		is_done &= read_frame(0, PATTERN_LINE, &coded);
		for (uint32_t line = 0; line < PLANE_LINES; line++)
			is_done &= is_line_near(plain.bytes[line], coded.bytes[line], LINE_BYTES);
	}
	ati_mm_write(W218X_VIP_INVALID_PIXEL_CODE_CNTL, 0);
	test_check("a code from the stream changes nothing", is_done);
}

static uint32_t capture_with_watermark(uint32_t watermark, uint32_t mode, uint32_t decimation) {
	struct capture capture = {
		.options = (mode << W218X_VIP_CAPTURE_CONF_BUF_MODE_SHIFT) | decimation,
		.plane_lines = PLANE_LINES_MAX,
	};
	ati_mm_write(W218X_VIP_FIFO_CNTL, watermark << W218X_VIP_FIFO_CNTL_WATERMARK_SHIFT);
	bool is_done = capture_frame(&capture);
	ati_mm_write(W218X_VIP_FIFO_CNTL, WATERMARK_RESET << W218X_VIP_FIFO_CNTL_WATERMARK_SHIFT);
	return is_done ? count_written_bytes() : 0;
}

static void test_watermark(void) {
	test_category("VIP_FIFO_CNTL.WATERMARK");
	const uint32_t half = W218X_VIP_CAPTURE_CONF_DECIMATION_KEEP_1_OF_2;
	static const uint8_t WATERMARKS[] = { 0, 4, 8, 11, 12, 15 };
	for (uint32_t mode = 1; mode < 4; mode++) {
		uint32_t wrong = 0;
		for (uint32_t i = 0; i < ARRAY_SIZE(WATERMARKS); i++)
			wrong += capture_with_watermark(WATERMARKS[i], mode, half) != FRAME_BYTES / 4 ? 1 : 0;
		printf("# BUF_MODE %lu\n", mode);
		test_eq_u32("no value changes a decimated frame", 0, wrong);
	}
	printf("# BUF_MODE 0\n");
	static const uint8_t WHOLE_LINE_WORDS[] = { 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 20, 19, 18, 17 };
	static const uint8_t HALF_LINE_WORDS[] = { 32, 32, 32, 32, 20, 22, 20, 17, 16, 23, 22, 16, 16, 16, 16, 16 };
	for (uint32_t watermark = 0; watermark < ARRAY_SIZE(WHOLE_LINE_WORDS); watermark++) {
		uint32_t whole_bytes = WHOLE_LINE_WORDS[watermark] * PLANE_LINES * sizeof(uint32_t);
		uint32_t half_bytes = HALF_LINE_WORDS[watermark] * PLANE_LINES / 2 * sizeof(uint32_t);
		printf("# WATERMARK %lu\n", watermark);
		test_eq_u32("bytes of a whole frame", whole_bytes, capture_with_watermark(watermark, 0, 0));
		test_eq_u32("bytes of a frame with 1 of 2 pixels", half_bytes, capture_with_watermark(watermark, 0, half));
	}
}

/* The first burst of 8 dwords finds only 4 in the FIFO, the second one finds all of them. */
static void test_repeated_words(void) {
	test_category("VIP_FIFO_CNTL.WATERMARK: repeated dwords");
	static union frame plain, expected;
	uint8_t halved[FRAME_BYTES / 4];
	test_check("the camera order arrives", read_frame(0, PATTERN_LINE, &plain));
	build_halved(&plain, halved);
	uint32_t size = 0;
	for (uint32_t line = 0; line < sizeof(halved); line += LINE_BYTES / 2) {
		for (uint32_t i = 0; i < LINE_BYTES / 2; i += sizeof(uint32_t)) {
			uint32_t copies = i == 3 * sizeof(uint32_t) ? 5 : 1;
			for (uint32_t copy = 0; copy < copies; copy++) {
				memcpy(&expected.bytes[0][size], &halved[line + i], sizeof(uint32_t));
				size += sizeof(uint32_t);
			}
		}
	}
	ati_mm_write(W218X_VIP_FIFO_CNTL, 4U << W218X_VIP_FIFO_CNTL_WATERMARK_SHIFT);
	check_stream("4 repeats the fourth dword of a line four times", W218X_VIP_CAPTURE_CONF_DECIMATION_KEEP_1_OF_2,
		expected.bytes[0], size);
	ati_mm_write(W218X_VIP_FIFO_CNTL, WATERMARK_RESET << W218X_VIP_FIFO_CNTL_WATERMARK_SHIFT);
}

static void test_overflow(void) {
	test_category("VIP_FIFO_STATUS.OVERFLOW");
	test_eq_u32("a whole frame arrives", FRAME_BYTES, capture_with_watermark(WATERMARK_RESET, 0, 0));
	test_eq_u32("it leaves the flag clear", 0, ati_mm_read(W218X_VIP_FIFO_STATUS));
	for (uint32_t i = 0; i < 2; i++) {
		uint32_t bytes = capture_with_watermark(12, 0, 0);
		test_check("a frame loses data", bytes != 0 && bytes < FRAME_BYTES);
		test_eq_u32("the flag is set", W218X_VIP_FIFO_STATUS_OVERFLOW, ati_mm_read(W218X_VIP_FIFO_STATUS));
		ati_mm_write(W218X_VIP_FIFO_STATUS, ~W218X_VIP_FIFO_STATUS_OVERFLOW);
		test_eq_u32("writing 0 keeps it", W218X_VIP_FIFO_STATUS_OVERFLOW, ati_mm_read(W218X_VIP_FIFO_STATUS));
		if (i == 0) {
			ati_mm_write(W218X_VIP_FIFO_STATUS, W218X_VIP_FIFO_STATUS_OVERFLOW);
			test_eq_u32("writing 1 clears it", 0, ati_mm_read(W218X_VIP_FIFO_STATUS));
		}
	}
	ati_mm_update(W218X_RBBM_SOFT_RESET, 0, W218X_RBBM_SOFT_RESET_VIP);
	ati_mm_update(W218X_RBBM_SOFT_RESET, W218X_RBBM_SOFT_RESET_VIP, 0);
	test_eq_u32("a reset of the block clears it", 0, ati_mm_read(W218X_VIP_FIFO_STATUS));
}

static uint32_t capture_blocks(uint32_t pixels, union frame *frame) {
	struct capture capture = { .left = edge_left, .first_line = PATTERN_LINE, .plane_lines = PLANE_LINES };
	prepare_capture(&capture);
	ati_mm_write(W218X_RTDMA_VIP_BLOCK_SIZE, (pixels - 1) << W218X_RTDMA_VIP_BLOCK_SIZE_BLOCK_HSIZE_SHIFT);
	bool is_done = start_and_wait();
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, 0);
	ati_read_words(BUFFER, frame->words, FRAME_WORDS);
	test_watchdog_reset();
	return is_done ? count_written_bytes() : 0;
}

static void test_blocks(void) {
	test_category("RTDMA_VIP_BLOCK_SIZE.BLOCK_HSIZE");
	static const uint8_t EVEN[] = { 2, 4, 8, 32, PLANE_WIDTH };
	static const uint8_t ODD[] = { 1, 7, 15 };
	static union frame expected, actual;
	capture_blocks(16, &expected);
	for (uint32_t i = 0; i < ARRAY_SIZE(EVEN); i++) {
		printf("# %u pixels\n", EVEN[i]);
		test_eq_u32("the frame is whole", FRAME_BYTES, capture_blocks(EVEN[i], &actual));
		uint32_t wrong_lines = 0;
		for (uint32_t line = 0; line < PLANE_LINES; line++)
			wrong_lines += !is_line_near(expected.bytes[line], actual.bytes[line], LINE_BYTES);
		test_eq_u32("every line is in its place", 0, wrong_lines);
	}
	for (uint32_t i = 0; i < ARRAY_SIZE(ODD); i++) {
		printf("# %u pixels\n", ODD[i]);
		uint32_t bytes = capture_blocks(ODD[i], &actual);
		test_check("an odd block loses data", bytes != 0 && bytes < FRAME_BYTES);
	}
}

static bool wait_first_word(void) {
	stopwatch_t started = stopwatch_get();
	while (ati_read(BUFFER) == FILL) {
		if (stopwatch_elapsed_us(started) > FRAME_TIMEOUT_US)
			return false;
	}
	return true;
}

static void test_clock_loss(void) {
	test_category("Lost sensor clock");
	const struct capture capture = { .plane_lines = PLANE_LINES };
	uint32_t clock = ati_mm_read(W218X_VCLK_CNTL);
	prepare_capture(&capture);
	uint32_t before = get_frame_count();
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, W218X_VIP_CAPTURE_CNTL_START);
	bool is_started = wait_first_word();
	ati_mm_write(W218X_VCLK_CNTL, clock & ~W218X_VCLK_CNTL_VIPCLKO_EN);
	stopwatch_usleep_wd(CLOCK_LOSS_US);
	test_watchdog_reset();
	uint32_t status = ati_mm_read(W218X_RTDMA_VIP_STA_ACK);
	test_check("the capture waits without an end and without IDLE", is_started && get_frame_count() == before &&
		(status & W218X_RTDMA_VIP_STA_ACK_IDLE) == 0);
	ati_mm_write(W218X_VCLK_CNTL, clock);
	test_check("the frame ends after the clock returns", wait_frame(before));
	test_eq_u32("and it is whole", FRAME_BYTES, count_written_bytes());
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, 0);
}

static void test_restart(void) {
	test_category("VIP_CAPTURE_CNTL.START");
	const struct capture capture = { .plane_lines = PLANE_LINES };
	prepare_capture(&capture);
	test_check("the first capture ends", start_and_wait());
	prepare_capture(&capture);
	test_check("a second start without a write of 0 brings no frame", !start_and_wait());
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, 0);
	test_check("after the write it does", capture_frame(&capture) && count_written_bytes() == FRAME_BYTES);
}

int main(void) {
	test_start("ATI W218x camera port");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	const struct camera_sensor *sensor = ati_camera_start_sensor();
	if (!test_check("the camera sensor sends its test pattern", sensor != NULL && sensor->set_test_pattern(true)))
		return test_finish();
	stopwatch_usleep_wd(PATTERN_SETTLE_US);
	if (!test_check("the pattern has a colour edge", find_pattern_edge(sensor->width * PIXEL_BYTES)))
		return test_finish();
	test_byte_order();
	test_stream_order();
	test_decimated_data();
	test_dropped_line();
	test_invalid_code();
	test_watermark();
	test_repeated_words();
	test_overflow();
	test_blocks();
	test_clock_loss();
	test_restart();
	ati_camera_stop();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
