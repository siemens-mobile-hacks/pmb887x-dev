#include <pmb887x.h>

#include "ati/common/ati.h"
#include "ati/common/camera.h"
#include "test.h"

#define FILL 0xA5A5A5A5U
#define PITCH 160U
#define PLANE_WIDTH 64U
#define PLANE_LINES 16U
#define PLANE_LINES_MAX 19U
#define PIXEL_BYTES 2U
#define LUMA 0x111000U
#define CHROMA_U 0x112000U
#define CHROMA_V 0x113000U
#define AREA_BYTES 0x1000U
#define GUARD_BYTES (PITCH * PLANE_LINES)
#define FRAME_TIMEOUT_US 450000U
#define MIN_FIELD_WAIT_US 20000U
#define FLUSH_US 3000U
#define LINE_AFTER_FRAME 3000U
/* The last block of a decimated frame may be written partly or with padding. */
#define DECIMATION_TOLERANCE 8U
#define FLY_LINE_BYTES 64U
#define FLY_LINES 64U
#define FLY_FRAME_BYTES (FLY_LINE_BYTES * FLY_LINES)
#define PLANAR W218X_RTDMA_VIP_BUF_NUM_OF_PLANES_PLANAR

struct capture {
	const char *name;
	uint32_t left;
	uint32_t width;
	uint32_t first_line;
	uint32_t last_line;
	uint32_t options;
	uint32_t port;
	uint32_t field;
	uint32_t channel;
	uint32_t plane_lines;
	bool is_continuous;
};

static const struct capture DEFAULT_CAPTURE = {
	.width = PLANE_WIDTH,
	.last_line = PLANE_LINES - 1,
	.plane_lines = PLANE_LINES,
};

static uint32_t get_frame_count(void) {
	return ati_mm_read(W218X_RTDMA_VIP_STA_ACK) & W218X_RTDMA_VIP_STA_ACK_FRAME_COUNT;
}

static void configure_channel(const struct capture *capture) {
	ati_mm_write(W218X_RTDMA_VIP_BUF, capture->channel);
	ati_mm_write(W218X_RTDMA_VIP_BUF0_Y_PNTR, LUMA);
	ati_mm_write(W218X_RTDMA_VIP_BUF0_U_PNTR, CHROMA_U);
	ati_mm_write(W218X_RTDMA_VIP_BUF0_V_PNTR, CHROMA_V);
	ati_mm_write(W218X_RTDMA_VIP_BUF_PITCH, PITCH);
	ati_mm_write(W218X_RTDMA_VIP_PLANE_SIZE, ((PLANE_WIDTH - 1) << W218X_RTDMA_VIP_PLANE_SIZE_PLANE_HSIZE_SHIFT) |
		((capture->plane_lines - 1) << W218X_RTDMA_VIP_PLANE_SIZE_PLANE_VSIZE_SHIFT));
	ati_mm_write(W218X_RTDMA_VIP_BLOCK_SIZE, (PLANE_LINES - 1) << W218X_RTDMA_VIP_BLOCK_SIZE_BLOCK_HSIZE_SHIFT);
}

static void configure_port(const struct capture *capture) {
	ati_mm_update(W218X_RBBM_SOFT_RESET, 0, W218X_RBBM_SOFT_RESET_VIP);
	ati_mm_update(W218X_RBBM_SOFT_RESET, W218X_RBBM_SOFT_RESET_VIP, 0);
	ati_mm_write(W218X_VIP_H_WINDOW, (capture->left << W218X_VIP_H_WINDOW_OFFSET_SHIFT) |
		((capture->width * PIXEL_BYTES) << W218X_VIP_H_WINDOW_WIDTH_SHIFT));
	ati_mm_write(W218X_VIP_V_WINDOW, (capture->first_line << W218X_VIP_V_WINDOW_START_SHIFT) |
		(capture->last_line << W218X_VIP_V_WINDOW_END_SHIFT));
	ati_mm_write(W218X_VIP_FIELD_CNTL, capture->field);
	ati_mm_write(W218X_VIP_CAPTURE_CONF, (capture->is_continuous ? 0 : W218X_VIP_CAPTURE_CONF_ONE_FRAME) |
		capture->options);
	ati_mm_write(W218X_VIP_PORT_CONF, W218X_VIP_PORT_CONF_INPUT_EN | capture->port);
}

static void fill_planes(void) {
	for (uint32_t address = LUMA - GUARD_BYTES; address < CHROMA_V + AREA_BYTES; address += 4)
		ati_write32(address, FILL);
}

static bool wait_frame(uint32_t before) {
	stopwatch_t started = stopwatch_get();
	while (get_frame_count() == before) {
		if (stopwatch_elapsed_us(started) > FRAME_TIMEOUT_US)
			return false;
		test_watchdog_serve();
	}
	return true;
}

static bool capture_frame(const struct capture *capture) {
	fill_planes();
	configure_port(capture);
	configure_channel(capture);
	uint32_t before = get_frame_count();
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, W218X_VIP_CAPTURE_CNTL_START);
	bool is_done = wait_frame(before);
	stopwatch_usleep_wd(FLUSH_US);
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, 0);
	test_watchdog_reset();
	return is_done;
}

static uint32_t count_written_bytes(uint32_t address, uint32_t size) {
	uint32_t count = 0;
	for (uint32_t offset = 0; offset < size; offset += 4)
		count += ati_read(address + offset) != FILL ? 4 : 0;
	return count;
}

/* The data fills the first bytes of a plane line by line and nothing else around it. */
static bool is_plane_filled(uint32_t address, uint32_t pitch, uint32_t line_bytes, uint32_t bytes) {
	uint32_t inside = 0;
	for (uint32_t line = 0; line * line_bytes < bytes; line++)
		inside += count_written_bytes(address + line * pitch, MIN(line_bytes, bytes - line * line_bytes));
	uint32_t written = count_written_bytes(address, AREA_BYTES);
	if (inside != bytes || written != bytes)
		printf("# expected %lu bytes, got %lu, %lu of them in place\n", bytes, written, inside);
	return inside == bytes && written == bytes;
}

static void check_packed(const struct capture *capture, uint32_t pixels) {
	bool is_done = capture_frame(capture);
	test_check(capture->name, is_done && is_plane_filled(LUMA, PITCH, PLANE_WIDTH * PIXEL_BYTES, pixels * PIXEL_BYTES));
}

static void test_window(void) {
	test_category("Window");
	static const struct {
		const char *name;
		uint32_t left;
		uint32_t width;
		uint32_t first_line;
		uint32_t last_line;
		uint32_t lines;
	} CASES[] = {
		{ "END is the last captured line", 0, PLANE_WIDTH, 0, 4, 5 },
		{ "START and END on one line", 0, PLANE_WIDTH, 5, 5, 1 },
		{ "a window in the middle of the frame", 640, PLANE_WIDTH, 700, 715, 16 },
		{ "END before START does not end the window", 0, PLANE_WIDTH, 5, 4, PLANE_LINES },
		{ "lines after the plane are dropped", 0, PLANE_WIDTH, 0, 31, PLANE_LINES },
		{ "narrow lines join into full lines of the plane", 0, PLANE_WIDTH / 2, 0, PLANE_LINES - 1, PLANE_LINES },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		struct capture capture = DEFAULT_CAPTURE;
		capture.name = CASES[i].name;
		capture.left = CASES[i].left;
		capture.width = CASES[i].width;
		capture.first_line = CASES[i].first_line;
		capture.last_line = CASES[i].last_line;
		check_packed(&capture, CASES[i].width * CASES[i].lines);
	}
}

static void test_missing_frames(void) {
	test_category("No frame arrives");
	static const struct capture CASES[] = {
		{ .name = "the window is below the frame", .first_line = LINE_AFTER_FRAME,
			.last_line = LINE_AFTER_FRAME + PLANE_LINES - 1 },
		{ .name = "START_FIELD waits for the second field", .options = W218X_VIP_CAPTURE_CONF_START_FIELD },
		{ .name = "TO_JPEG takes the frames from the channel", .field = W218X_VIP_FIELD_CNTL_TO_JPEG },
		{ .name = "port format 1", .port = 1U << W218X_VIP_PORT_CONF_FORMAT_SHIFT },
		{ .name = "port format 2", .port = 2U << W218X_VIP_PORT_CONF_FORMAT_SHIFT },
		{ .name = "port format 3", .port = 3U << W218X_VIP_PORT_CONF_FORMAT_SHIFT },
		{ .name = "PORT_SELECT listens to the port without a sensor", .port = W218X_VIP_PORT_CONF_PORT_SELECT },
		{ .name = "port option UNK13", .port = W218X_VIP_PORT_CONF_UNK13 },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		struct capture capture = CASES[i];
		capture.width = PLANE_WIDTH;
		capture.plane_lines = PLANE_LINES;
		if (capture.last_line == 0)
			capture.last_line = PLANE_LINES - 1;
		bool is_done = capture_frame(&capture);
		test_check(capture.name, !is_done && count_written_bytes(LUMA, AREA_BYTES) == 0);
	}
}

static void test_layouts(void) {
	test_category("Planes");
	static const struct {
		const char *name;
		uint32_t channel;
		uint32_t chroma_line_bytes;
		uint32_t chroma_lines;
		bool has_v_plane;
	} CASES[] = {
		{ "semi-planar YUV 4:2:2",
			W218X_RTDMA_VIP_BUF_NUM_OF_PLANES_SEMI_PLANAR | W218X_RTDMA_VIP_BUF_BUF_FORMAT_YUV422,
			PLANE_WIDTH, PLANE_LINES, false },
		{ "semi-planar YUV 4:2:0",
			W218X_RTDMA_VIP_BUF_NUM_OF_PLANES_SEMI_PLANAR | W218X_RTDMA_VIP_BUF_BUF_FORMAT_YUV420,
			PLANE_WIDTH, PLANE_LINES / 2, false },
		{ "planar YUV 4:2:2", PLANAR | W218X_RTDMA_VIP_BUF_BUF_FORMAT_YUV422, PLANE_WIDTH / 2, PLANE_LINES, true },
		{ "planar YUV 4:2:0", PLANAR | W218X_RTDMA_VIP_BUF_BUF_FORMAT_YUV420, PLANE_WIDTH / 2, PLANE_LINES / 2, true },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		struct capture capture = DEFAULT_CAPTURE;
		capture.channel = CASES[i].channel;
		uint32_t line_bytes = CASES[i].chroma_line_bytes;
		uint32_t chroma_bytes = line_bytes * CASES[i].chroma_lines;
		uint32_t chroma_pitch = CASES[i].has_v_plane ? PITCH / 2 : PITCH;
		bool is_done = capture_frame(&capture);
		test_check(CASES[i].name, is_done && is_plane_filled(LUMA, PITCH, PLANE_WIDTH, PLANE_WIDTH * PLANE_LINES) &&
			is_plane_filled(CHROMA_U, chroma_pitch, line_bytes, chroma_bytes) &&
			is_plane_filled(CHROMA_V, chroma_pitch, line_bytes, CASES[i].has_v_plane ? chroma_bytes : 0));
	}
}

static void test_directions(void) {
	test_category("Directions");
	uint32_t line_bytes = PLANE_WIDTH * PIXEL_BYTES;
	struct capture capture = DEFAULT_CAPTURE;
	capture.channel = W218X_RTDMA_VIP_BUF_MIRROR;
	bool is_done = capture_frame(&capture);
	uint32_t last_word = LUMA + 4 - line_bytes;
	uint32_t in_place = 0;
	for (uint32_t line = 0; line < PLANE_LINES; line++)
		in_place += count_written_bytes(last_word + line * PITCH, line_bytes);
	test_check("MIRROR writes to the left from the word at the pointer",
		is_done && in_place == line_bytes * PLANE_LINES);

	capture.channel = W218X_RTDMA_VIP_BUF_FLIP;
	is_done = capture_frame(&capture);
	in_place = 0;
	for (uint32_t line = 0; line < PLANE_LINES; line++)
		in_place += count_written_bytes(LUMA - line * PITCH, line_bytes);
	test_check("FLIP writes the lines up from the pointer", is_done && in_place == line_bytes * PLANE_LINES);
}

static uint32_t count_kept(uint32_t count, uint32_t period) {
	return period ? count - count / period : count;
}

static void test_decimation(void) {
	test_category("Decimation");
	static const struct {
		const char *name;
		uint32_t options;
		uint32_t pixel_period;
		uint32_t line_period;
		bool is_halved;
	} CODES[] = {
		{ "2 of 3 pixels and lines", W218X_VIP_CAPTURE_CONF_DECIMATION_KEEP_2_OF_3, 3, 3, false },
		{ "4 of 5 pixels and lines", W218X_VIP_CAPTURE_CONF_DECIMATION_KEEP_4_OF_5, 5, 5, false },
		{ "1 of 2 pixels and lines", W218X_VIP_CAPTURE_CONF_DECIMATION_KEEP_1_OF_2, 2, 2, false },
		{ "6 of 7 pixels and lines", W218X_VIP_CAPTURE_CONF_DECIMATION_KEEP_6_OF_7, 7, 7, false },
		{ "8 of 9 pixels and lines", W218X_VIP_CAPTURE_CONF_DECIMATION_KEEP_8_OF_9, 9, 9, false },
		{ "code 6 keeps all", 6U << W218X_VIP_CAPTURE_CONF_DECIMATION_SHIFT, 0, 0, false },
		{ "code 7 keeps all", 7U << W218X_VIP_CAPTURE_CONF_DECIMATION_SHIFT, 0, 0, false },
		{ "V_DECIMATION and H_DECIMATION need SEPARATE_DECIMATION",
			W218X_VIP_CAPTURE_CONF_V_DECIMATION_KEEP_2_OF_3 | W218X_VIP_CAPTURE_CONF_H_DECIMATION_KEEP_2_OF_3,
			0, 0, false },
		{ "V_DECIMATION drops lines only",
			W218X_VIP_CAPTURE_CONF_SEPARATE_DECIMATION | W218X_VIP_CAPTURE_CONF_V_DECIMATION_KEEP_2_OF_3, 0, 3, false },
		{ "H_DECIMATION drops pixels only",
			W218X_VIP_CAPTURE_CONF_SEPARATE_DECIMATION | W218X_VIP_CAPTURE_CONF_H_DECIMATION_KEEP_2_OF_3, 3, 0, false },
		{ "2 of 3 pixels and 4 of 5 lines",
			W218X_VIP_CAPTURE_CONF_SEPARATE_DECIMATION | W218X_VIP_CAPTURE_CONF_H_DECIMATION_KEEP_2_OF_3 |
				W218X_VIP_CAPTURE_CONF_V_DECIMATION_KEEP_4_OF_5, 3, 5, false },
		{ "SEPARATE_DECIMATION hides DECIMATION",
			W218X_VIP_CAPTURE_CONF_SEPARATE_DECIMATION | W218X_VIP_CAPTURE_CONF_DECIMATION_KEEP_1_OF_2, 0, 0, false },
		{ "H_HALVE keeps every second pixel",
			W218X_VIP_CAPTURE_CONF_SEPARATE_DECIMATION | W218X_VIP_CAPTURE_CONF_H_HALVE, 0, 0, true },
		{ "H_HALVE comes before H_DECIMATION",
			W218X_VIP_CAPTURE_CONF_SEPARATE_DECIMATION | W218X_VIP_CAPTURE_CONF_H_HALVE |
				W218X_VIP_CAPTURE_CONF_H_DECIMATION_KEEP_2_OF_3, 3, 0, true },
	};
	static const struct {
		uint32_t width;
		uint32_t lines;
	} SIZES[] = { { 64, 16 }, { 128, 8 }, { 256, 4 }, { 512, 2 } };
	for (uint32_t i = 0; i < ARRAY_SIZE(CODES); i++) {
		bool is_expected = true;
		for (uint32_t size = 0; size < ARRAY_SIZE(SIZES); size++) {
			struct capture capture = DEFAULT_CAPTURE;
			capture.width = SIZES[size].width;
			capture.last_line = SIZES[size].lines - 1;
			capture.options = CODES[i].options;
			capture.channel = PLANAR;
			capture.plane_lines = PLANE_LINES_MAX;
			bool is_done = capture_frame(&capture);
			uint32_t source_pixels = CODES[i].is_halved ? SIZES[size].width / 2 : SIZES[size].width;
			uint32_t line_pixels = (count_kept(source_pixels, CODES[i].pixel_period) + 1) & ~1U;
			uint32_t expected = line_pixels * count_kept(SIZES[size].lines, CODES[i].line_period);
			uint32_t pixels = count_written_bytes(LUMA, AREA_BYTES);
			if (is_done && pixels + DECIMATION_TOLERANCE >= expected && pixels <= expected + DECIMATION_TOLERANCE)
				continue;
			is_expected = false;
			printf("# %lu x %lu: expected %lu pixels, got %lu\n", SIZES[size].width, SIZES[size].lines, expected,
				pixels);
		}
		test_check(CODES[i].name, is_expected);
	}
}

static void test_short_odd_lines(void) {
	test_category("SHORTEN_ODD_LINES");
	static const struct {
		const char *name;
		uint32_t mode;
		uint32_t odd_line_pixels;
		uint32_t tail_pixels_max;
	} MODES[] = {
		{ "BUF_MODE 0 keeps odd lines whole", 0, PLANE_WIDTH, 0 },
		{ "BUF_MODE 1 keeps half of odd lines", 1, PLANE_WIDTH / 2, 0 },
		{ "BUF_MODE 2 keeps half of odd lines", 2, PLANE_WIDTH / 2, 0 },
		{ "BUF_MODE 3 drops odd lines up to a short tail of the frame", 3, 0, 16 },
	};
	static const uint32_t LINES[] = { 1, 2, 5, 16 };
	for (uint32_t i = 0; i < ARRAY_SIZE(MODES); i++) {
		bool is_expected = true;
		for (uint32_t j = 0; j < ARRAY_SIZE(LINES); j++) {
			struct capture capture = DEFAULT_CAPTURE;
			capture.last_line = LINES[j] - 1;
			capture.options = W218X_VIP_CAPTURE_CONF_SHORTEN_ODD_LINES |
				(MODES[i].mode << W218X_VIP_CAPTURE_CONF_BUF_MODE_SHIFT);
			capture.channel = PLANAR;
			bool is_done = capture_frame(&capture);
			uint32_t odd_lines = LINES[j] / 2;
			uint32_t pixels = (LINES[j] - odd_lines) * PLANE_WIDTH + odd_lines * MODES[i].odd_line_pixels;
			uint32_t written = count_written_bytes(LUMA, AREA_BYTES);
			is_expected &= is_done && is_plane_filled(LUMA, PITCH, PLANE_WIDTH, written);
			is_expected &= written >= pixels && written <= pixels + MODES[i].tail_pixels_max;
		}
		test_check(MODES[i].name, is_expected);
	}
}

/* Leaves the channel just after the end of a frame with empty planes. */
static bool capture_continuously(const struct capture *capture) {
	configure_port(capture);
	configure_channel(capture);
	uint32_t before = get_frame_count();
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, W218X_VIP_CAPTURE_CNTL_START);
	bool is_done = wait_frame(before);
	fill_planes();
	return is_done;
}

static bool wait_written(uint32_t address) {
	stopwatch_t started = stopwatch_get();
	while (ati_read(address) == FILL) {
		if (stopwatch_elapsed_us(started) > FRAME_TIMEOUT_US)
			return false;
	}
	return true;
}

static uint32_t capture_next_frame(void) {
	fill_planes();
	wait_frame(get_frame_count());
	return count_written_bytes(LUMA, FLY_FRAME_BYTES * 2);
}

static void test_changes_while_capturing(void) {
	test_category("Changes while capturing");
	static const struct {
		const char *name;
		uint32_t offset;
		uint32_t value;
		uint32_t bytes_min;
		uint32_t bytes_max;
		uint32_t next_bytes;
		bool is_in_frame;
	} CASES[] = {
		{ "V_WINDOW waits for a new start", W218X_VIP_V_WINDOW, (FLY_LINES / 2 - 1) << W218X_VIP_V_WINDOW_END_SHIFT,
			FLY_FRAME_BYTES, FLY_FRAME_BYTES, FLY_FRAME_BYTES, false },
		{ "H_WINDOW between frames", W218X_VIP_H_WINDOW, (FLY_LINE_BYTES / 2) << W218X_VIP_H_WINDOW_WIDTH_SHIFT,
			FLY_FRAME_BYTES / 2, FLY_FRAME_BYTES / 2, FLY_FRAME_BYTES / 2, false },
		{ "H_WINDOW in a frame waits for the next one", W218X_VIP_H_WINDOW,
			(FLY_LINE_BYTES / 2) << W218X_VIP_H_WINDOW_WIDTH_SHIFT,
			FLY_FRAME_BYTES, FLY_FRAME_BYTES, FLY_FRAME_BYTES / 2, true },
		{ "DECIMATION between frames", W218X_VIP_CAPTURE_CONF, W218X_VIP_CAPTURE_CONF_DECIMATION_KEEP_1_OF_2,
			FLY_FRAME_BYTES / 4, FLY_FRAME_BYTES / 4, FLY_FRAME_BYTES / 4, false },
		{ "DECIMATION in a frame applies at once", W218X_VIP_CAPTURE_CONF,
			W218X_VIP_CAPTURE_CONF_DECIMATION_KEEP_1_OF_2,
			FLY_FRAME_BYTES / 4 + 4, FLY_FRAME_BYTES - 4, FLY_FRAME_BYTES / 4, true },
		{ "ONE_FRAME between frames ends the capture", W218X_VIP_CAPTURE_CONF, W218X_VIP_CAPTURE_CONF_ONE_FRAME,
			0, 0, 0, false },
		{ "ONE_FRAME in a frame makes it the last one", W218X_VIP_CAPTURE_CONF, W218X_VIP_CAPTURE_CONF_ONE_FRAME,
			FLY_FRAME_BYTES, FLY_FRAME_BYTES, 0, true },
		{ "clearing INPUT_EN between frames ends the capture", W218X_VIP_PORT_CONF, 0, 0, 0, 0, false },
		{ "clearing INPUT_EN in a frame cuts it", W218X_VIP_PORT_CONF, 0, 4, FLY_FRAME_BYTES - 4, 0, true },
	};
	struct capture capture = DEFAULT_CAPTURE;
	capture.width = FLY_LINE_BYTES / PIXEL_BYTES;
	capture.last_line = FLY_LINES - 1;
	capture.plane_lines = FLY_FRAME_BYTES * 2 / PITCH;
	capture.is_continuous = true;
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		bool is_done = capture_continuously(&capture);
		uint32_t before = get_frame_count();
		if (CASES[i].is_in_frame)
			is_done &= wait_written(LUMA);
		ati_mm_write(CASES[i].offset, CASES[i].value);
		wait_frame(before);
		uint32_t bytes = count_written_bytes(LUMA, FLY_FRAME_BYTES * 2);
		uint32_t next_bytes = capture_next_frame();
		ati_mm_write(W218X_VIP_CAPTURE_CNTL, 0);
		test_watchdog_reset();
		printf("# %lu bytes, then %lu\n", bytes, next_bytes);
		test_check(CASES[i].name, is_done && bytes >= CASES[i].bytes_min && bytes <= CASES[i].bytes_max &&
			next_bytes == CASES[i].next_bytes);
	}
}

static bool is_idle(void) {
	return (ati_mm_read(W218X_RTDMA_VIP_STA_ACK) & W218X_RTDMA_VIP_STA_ACK_IDLE) != 0;
}

static bool wait_idle(void) {
	stopwatch_t started = stopwatch_get();
	while (!is_idle()) {
		if (stopwatch_elapsed_us(started) > FRAME_TIMEOUT_US)
			return false;
		test_watchdog_serve();
	}
	return true;
}

/* The window lies at the top of the frame, so the next frame starts almost a frame period later. */
static void test_field_mode(void) {
	test_category("FIELD_MODE");
	struct capture capture = DEFAULT_CAPTURE;
	for (uint32_t mode = 0; mode < 2; mode++) {
		capture.options = mode != 0 ? W218X_VIP_CAPTURE_CONF_FIELD_MODE : 0;
		fill_planes();
		configure_port(&capture);
		configure_channel(&capture);
		uint32_t before = get_frame_count();
		ati_mm_write(W218X_VIP_CAPTURE_CNTL, W218X_VIP_CAPTURE_CNTL_START);
		test_check("one frame arrives", wait_frame(before));
		uint32_t after = get_frame_count();
		stopwatch_usleep_wd(FLUSH_US);
		test_eq_u32("the channel stays busy after it only with FIELD_MODE", mode == 0, is_idle());
		stopwatch_t started = stopwatch_get();
		bool is_ended = wait_idle();
		uint32_t idle_us = stopwatch_elapsed_us(started);
		test_check("only FIELD_MODE keeps it busy up to the next frame",
			is_ended && (idle_us > MIN_FIELD_WAIT_US) == (mode != 0));
		printf("# idle %lu us later\n", idle_us);
		test_eq_u32("without another frame", after, get_frame_count());
		test_check("the plane is whole", is_plane_filled(LUMA, PITCH, PLANE_WIDTH * PIXEL_BYTES,
			PLANE_WIDTH * PLANE_LINES * PIXEL_BYTES));
		ati_mm_write(W218X_VIP_CAPTURE_CNTL, 0);
		test_watchdog_reset();
	}
}

static void test_stop_without_input(void) {
	test_category("A stop and a lost input in a frame");
	static const struct {
		const char *name;
		uint32_t offset;
		uint32_t input;
		bool is_stopped_first;
	} CASES[] = {
		{ "a stop, then no INPUT_EN", W218X_VIP_PORT_CONF, W218X_VIP_PORT_CONF_INPUT_EN, true },
		{ "no INPUT_EN, then a stop", W218X_VIP_PORT_CONF, W218X_VIP_PORT_CONF_INPUT_EN, false },
		{ "a stop, then no sensor clock", W218X_VCLK_CNTL, W218X_VCLK_CNTL_VIPCLKO_EN, true },
		{ "no sensor clock, then a stop", W218X_VCLK_CNTL, W218X_VCLK_CNTL_VIPCLKO_EN, false },
	};
	struct capture capture = DEFAULT_CAPTURE;
	capture.width = FLY_LINE_BYTES / PIXEL_BYTES;
	capture.last_line = FLY_LINES - 1;
	capture.plane_lines = FLY_FRAME_BYTES * 2 / PITCH;
	capture.is_continuous = true;
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		printf("# %s\n", CASES[i].name);
		test_check("a frame is in progress", capture_continuously(&capture) && wait_written(LUMA));
		uint32_t before = get_frame_count();
		if (CASES[i].is_stopped_first)
			ati_mm_write(W218X_VIP_CAPTURE_CNTL, 0);
		ati_mm_update(CASES[i].offset, CASES[i].input, 0);
		ati_mm_write(W218X_VIP_CAPTURE_CNTL, 0);
		test_check("the channel stays busy without the input", !wait_idle() && get_frame_count() == before);
		test_watchdog_reset();
		uint32_t cut_bytes = count_written_bytes(LUMA, FLY_FRAME_BYTES * 2);
		ati_mm_update(CASES[i].offset, 0, CASES[i].input);
		stopwatch_t started = stopwatch_get();
		bool is_ended = wait_idle();
		uint32_t idle_us = stopwatch_elapsed_us(started);
		uint32_t frames = (get_frame_count() - before) >> W218X_RTDMA_VIP_STA_ACK_FRAME_COUNT_SHIFT;
		test_check("the frame ends when the input returns", is_ended);
		test_eq_u32("and is counted once", 1, frames);
		test_eq_u32("and is whole", FLY_FRAME_BYTES, count_written_bytes(LUMA, FLY_FRAME_BYTES * 2));
		printf("# %lu bytes before, idle %lu us after\n", cut_bytes, idle_us);
		test_watchdog_reset();
	}
}

static uint32_t measure_frame_distance_us(uint32_t code) {
	struct capture capture = DEFAULT_CAPTURE;
	capture.is_continuous = true;
	capture.options = code << W218X_VIP_CAPTURE_CONF_FRAME_DECIMATION_SHIFT;
	configure_port(&capture);
	configure_channel(&capture);
	uint32_t before = get_frame_count();
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, W218X_VIP_CAPTURE_CNTL_START);
	bool is_done = wait_frame(before);
	stopwatch_t first = stopwatch_get();
	before = get_frame_count();
	while (get_frame_count() == before && stopwatch_elapsed_us(first) < 2 * FRAME_TIMEOUT_US)
		test_watchdog_serve();
	uint32_t distance_us = stopwatch_elapsed_us(first);
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, 0);
	test_watchdog_reset();
	return is_done ? distance_us : 0;
}

static void test_frame_decimation(void) {
	test_category("FRAME_DECIMATION");
	static const uint8_t PERIODS[] = { 1, 2, 3, 6 };
	/* The frame that the check before has cut may still be counted at the next start. */
	capture_frame(&DEFAULT_CAPTURE);
	uint32_t period_us = measure_frame_distance_us(0);
	if (!test_check("every frame arrives", period_us != 0))
		return;
	for (uint32_t code = 1; code < ARRAY_SIZE(PERIODS); code++) {
		uint32_t distance_us = measure_frame_distance_us(code);
		printf("# code %lu: %lu us, one frame %lu us\n", code, distance_us, period_us);
		test_eq_u32("one frame of 2, 3 or 6 arrives", PERIODS[code], (distance_us + period_us / 2) / period_us);
	}
}

int main(void) {
	test_start("ATI W218x camera capture window");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	if (!test_check("the camera sensor runs", ati_camera_start_sensor() != NULL))
		return test_finish();
	test_window();
	test_missing_frames();
	test_field_mode();
	test_layouts();
	test_directions();
	test_decimation();
	test_short_odd_lines();
	test_changes_while_capturing();
	test_stop_without_input();
	test_frame_decimation();
	ati_camera_stop();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
