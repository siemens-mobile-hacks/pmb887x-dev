#include <pmb887x.h>

#include "ati/common/camera.h"
#include "ati/dsp/monitor.h"
#include "ati/image-path/image-path.h"
#include "test.h"

#include "ati/dsp/video-code.inc"

#define SOURCE_WIDTH 96U
#define SOURCE_LINES 64U
#define SOURCE_PLANE_BYTES (SOURCE_WIDTH * SOURCE_LINES)
#define FRAME_COUNT 8U
#define SOURCE_Y ATI_SDRAM_BASE
#define SOURCE_U (SOURCE_Y + FRAME_COUNT * SOURCE_PLANE_BYTES)
#define SOURCE_V (SOURCE_U + FRAME_COUNT * SOURCE_PLANE_BYTES / 2)
#define NOISE_STEP 16U
#define FRAME_WIDTH (SOURCE_WIDTH / 2)
#define FRAME_LINES (SOURCE_LINES / 2)
#define FRAME_PLANE_BYTES (FRAME_WIDTH * FRAME_LINES)
#define BUFFERS 0x112000U
#define BUFFER_BYTES 0x1000U
#define BUFFER_COUNT 2U
#define BUFFER_REGISTERS (W218X_RTDMA_VP_WR_BUF1_Y_PNTR - W218X_RTDMA_VP_WR_BUF0_Y_PNTR)
#define LOG 0x114000U
#define LOG_ENTRY_BYTES 8U
#define CHECKED_WORDS 64U
#define CHAIN_US 20000U
#define SLOW_RELEASE_CLOCKS 100000U
#define SLOW_US 80000U
#define SKIP W218X_RTDMA_VP_WR_BUF_SKIP_BUSY
#define DROP W218X_RTDMA_VP_WR_BUF_DROP_BUSY
#define ALL_BUFFERS W218X_RTDMA_VP_WR_BUF_STATUS_BUSY
#define CAMERA_US 2000000U
#define CAMERA_BUFFERS 0x109000U
#define CAMERA_LINES (4 * SOURCE_LINES)
#define CAMERA_SETTLE_US 200000U
#define FOLLOW_VIP W218X_RTDMA_VP_RD_BUF_FOLLOW_VIP
#define FIFO_MODE W218X_RTDMA_VP_RD_BUF_FIFO_MODE
#define VIDEO_CONTROL (W218X_JM_CONTROL_JM_CTL_MODE_JPEG_PREVIEW | W218X_JM_CONTROL_JM_CTL_INPUT_FMT_YUV422 | \
	W218X_JM_CONTROL_JM_CTL_FMT_CONV_YUV420 | (1U << W218X_JM_CONTROL_JM_DECODE_SCALE_SHIFT) | \
	W218X_JM_CONTROL_JM_CTL_ENABLE_EOI)
#define VIDEO_OUTPUT (((BUFFER_COUNT - 1) << W218X_RTDMA_VP_WR_BUF_NUM_OF_BUF_SHIFT) | \
	W218X_RTDMA_VP_WR_BUF_NUM_OF_PLANES_SEMI_PLANAR | W218X_RTDMA_VP_WR_BUF_BUF_FORMAT_YUV420 | \
	((BIT(2) | BIT(3)) << W218X_RTDMA_VP_WR_BUF_BUSY_INIT_SHIFT))

struct log_entry {
	uint8_t buffer;
	uint8_t frame;
};

struct pipe_case {
	const char *name;
	uint32_t options;
	uint32_t kept_count;
	uint8_t kept_buffers[BUFFER_COUNT];
	uint32_t slow_count;
	struct log_entry slow_log[FRAME_COUNT];
	struct log_entry late_log[FRAME_COUNT];
};

/*
 * The slow DSP takes the checksum of its first frame before the second one ends and frees it after the chain. The late
 * DSP finds the frames of a finished chain, then the next chain starts. With both options the path writes over its last
 * frame while the other buffer is busy, and publishes it when the next image starts.
 */
static const struct pipe_case PIPE_CASES[] = {
	{
		"no options", 0, 4, { 6, 7 },
		5, { { 0, 0 }, { 1, 7 }, { 0, 6 }, { 1, 7 }, { 0, 6 } },
		{ { 0, 6 }, { 1, 7 }, { 0, 6 }, { 1, 7 }, { 0, 0 }, { 1, 1 }, { 0, 2 }, { 1, 3 } },
	},
	{
		"DROP_BUSY", DROP, 4, { 6, 7 },
		5, { { 0, 0 }, { 1, 7 }, { 0, 6 }, { 1, 7 }, { 0, 6 } },
		{ { 0, 6 }, { 1, 7 }, { 0, 6 }, { 1, 7 }, { 0, 0 }, { 1, 1 }, { 0, 2 }, { 1, 3 } },
	},
	{
		"SKIP_BUSY", SKIP, 2, { 0, 1 },
		2, { { 0, 0 }, { 1, 1 } },
		{ { 0, 0 }, { 1, 1 }, { 0, 0 }, { 1, 1 }, { 0, 2 }, { 1, 3 }, { 0, 4 }, { 1, 5 } },
	},
	{
		"SKIP_BUSY and DROP_BUSY", SKIP | DROP, 1, { 0, 7 },
		1, { { 0, 0 } },
		{ { 0, 0 }, { 1, 7 }, { 0, 0 }, { 1, 1 }, { 0, 2 }, { 1, 3 }, { 0, 4 }, { 1, 5 } },
	},
};

static uint32_t noise_words[SOURCE_PLANE_BYTES / 4 + FRAME_COUNT * NOISE_STEP];
static uint32_t frame_words[CHECKED_WORDS];
static uint32_t checksums[FRAME_COUNT];

static void configure(uint32_t output_options, uint32_t first_frame, uint32_t frames) {
	struct ati_image_path path = {
		.control = VIDEO_CONTROL,
		.width = SOURCE_WIDTH,
		.lines = SOURCE_LINES,
		.zoom = W218X_DZ_CNTL_ENABLE | (ATI_IMAGE_BLOCK << W218X_DZ_CNTL_ZOOM_SHIFT),
		.route = ATI_IMAGE_ZOOM_ROUTE,
		.source = {
			.config = W218X_RTDMA_VP_RD_BUF_NUM_OF_PLANES_PLANAR | W218X_RTDMA_VP_RD_BUF_BUF_FORMAT_YUV422,
			.y = SOURCE_Y + first_frame * SOURCE_PLANE_BYTES,
			.u = SOURCE_U + first_frame * SOURCE_PLANE_BYTES / 2,
			.v = SOURCE_V + first_frame * SOURCE_PLANE_BYTES / 2,
			.pitch = SOURCE_WIDTH,
			.width = SOURCE_WIDTH,
			.lines = SOURCE_LINES * frames,
			.block_width = ATI_IMAGE_BLOCK,
			.block_lines = ATI_IMAGE_BLOCK,
		},
		.output = {
			.config = VIDEO_OUTPUT | output_options,
			.y = BUFFERS,
			.u = BUFFERS + FRAME_PLANE_BYTES,
			.v = BUFFERS + FRAME_PLANE_BYTES,
			.pitch = FRAME_WIDTH,
			.width = FRAME_WIDTH,
			.lines = FRAME_LINES,
			.block_width = ATI_IMAGE_BLOCK / 2,
			.block_lines = ATI_IMAGE_BLOCK / 2,
		},
	};
	ati_image_path_reset();
	ati_image_fill(BUFFERS, BUFFER_COUNT * BUFFER_BYTES, ATI_IMAGE_FILL);
	ati_image_path_configure(&path);
	ati_mm_write(W218X_RTDMA_VP_WR_BUF1_Y_PNTR, BUFFERS + BUFFER_BYTES);
	ati_mm_write(W218X_RTDMA_VP_WR_BUF1_U_PNTR, BUFFERS + BUFFER_BYTES + FRAME_PLANE_BYTES);
	ati_mm_write(W218X_RTDMA_VP_WR_BUF1_V_PNTR, BUFFERS + BUFFER_BYTES + FRAME_PLANE_BYTES);
	test_watchdog_reset();
}

static uint32_t get_checksum(uint32_t buffer) {
	uint32_t sum = 0;
	ati_read_words(BUFFERS + buffer * BUFFER_BYTES, frame_words, CHECKED_WORDS);
	for (uint32_t i = 0; i < CHECKED_WORDS; i++)
		sum = ((sum << 1) | (sum >> 31)) ^ frame_words[i];
	return sum;
}

static uint32_t find_frame(uint32_t checksum) {
	uint32_t frame = 0;
	while (frame < FRAME_COUNT && checksums[frame] != checksum)
		frame++;
	return frame;
}

static bool start_consumer(const struct dsp_core *core, uint32_t release_clocks) {
	struct dsp_input input = {
		.ar = {
			[2] = DSP_MMREG_BASE + W218X_RTDMA_VP_WR_DONE_COUNT,
			[3] = DSP_MMREG_BASE + W218X_RTDMA_VP_WR_DONE_FIFO,
			[4] = DSP_MMREG_BASE + W218X_RTDMA_VP_WR_BUF_STATUS,
			[5] = DSP_NCW1_BASE + LOG - ATI_SRAM_BASE,
			[6] = FRAME_COUNT,
			[7] = DSP_NCW1_BASE + BUFFERS - ATI_SRAM_BASE,
			[8] = BUFFER_BYTES,
			[9] = CHECKED_WORDS,
			[10] = release_clocks,
		},
	};
	if (!dsp_monitor_start(core))
		return false;
	dsp_window_set(core, DSP_WINDOW_NCW1, ATI_SRAM_BASE);
	dsp_code_write(core, DSP_CODE(VIDEO_CONSUME));
	ati_image_fill(LOG, FRAME_COUNT * LOG_ENTRY_BYTES, ATI_IMAGE_FILL);
	dsp_run_start(core, &input, 1, false);
	return true;
}

static uint32_t count_log_entries(void) {
	uint32_t count = 0;
	while (count < FRAME_COUNT && ati_read(LOG + count * LOG_ENTRY_BYTES + 4) != ATI_IMAGE_FILL)
		count++;
	return count;
}

static bool is_log_equal(const struct log_entry *expected, uint32_t count) {
	bool is_equal = true;
	for (uint32_t i = 0; i < count; i++) {
		uint32_t buffer = ati_read(LOG + i * LOG_ENTRY_BYTES);
		uint32_t frame = find_frame(ati_read(LOG + i * LOG_ENTRY_BYTES + 4));
		if (buffer == expected[i].buffer && frame == expected[i].frame)
			continue;
		printf("# entry %lu: buffer %lu, frame %lu\n", i, buffer, frame);
		is_equal = false;
	}
	return is_equal;
}

static void load_frames(void) {
	ati_image_write_noise(ATI_SDRAM_BASE, noise_words, ARRAY_SIZE(noise_words));
	for (uint32_t frame = 0; frame < FRAME_COUNT; frame++) {
		const uint32_t *words = &noise_words[frame * NOISE_STEP];
		uint32_t chroma_bytes = SOURCE_PLANE_BYTES / 2;
		ati_write_words(SOURCE_Y + frame * SOURCE_PLANE_BYTES, words, SOURCE_PLANE_BYTES / 4);
		ati_write_words(SOURCE_U + frame * chroma_bytes, words, chroma_bytes / 4);
		ati_write_words(SOURCE_V + frame * chroma_bytes, words, chroma_bytes / 4);
	}
}

static bool measure_checksums(void) {
	bool are_finished = true;
	bool are_distinct = true;
	for (uint32_t frame = 0; frame < FRAME_COUNT; frame++) {
		uint32_t elapsed_us;
		configure(0, frame, 1);
		are_finished &= ati_image_path_run(&elapsed_us);
		uint32_t checksum = get_checksum(0);
		are_distinct &= find_frame(checksum) == FRAME_COUNT;
		checksums[frame] = checksum;
	}
	return are_finished && are_distinct;
}

static void run_chain(uint32_t duration_us) {
	ati_mm_update(W218X_RTDMA_CNTL, 0, W218X_RTDMA_CNTL_START);
	stopwatch_usleep_wd(duration_us);
}

static void test_fast_consumer(const struct dsp_core *core, const struct pipe_case *test) {
	static const struct log_entry EXPECTED[FRAME_COUNT] = {
		{ 0, 0 }, { 1, 1 }, { 0, 2 }, { 1, 3 }, { 0, 4 }, { 1, 5 }, { 0, 6 }, { 1, 7 },
	};
	configure(test->options, 0, FRAME_COUNT);
	if (!test_check("the fast DSP starts", start_consumer(core, 0)))
		return;
	run_chain(CHAIN_US);
	test_eq_u32("the path makes every frame", FRAME_COUNT, ati_image_get_count());
	test_eq_u32("the DSP gets every frame", FRAME_COUNT, count_log_entries());
	test_check("the frames come in order from both buffers in turn", is_log_equal(EXPECTED, FRAME_COUNT));
	test_check("the DSP program ends", dsp_run_wait(core));
	test_eq_u32("both buffers are free again", BIT(2) | BIT(3), ati_mm_read(W218X_RTDMA_VP_WR_BUF_STATUS));
}

static void test_slow_consumer(const struct dsp_core *core, const struct pipe_case *test) {
	configure(test->options, 0, FRAME_COUNT);
	if (!test_check("the slow DSP starts", start_consumer(core, SLOW_RELEASE_CLOCKS)))
		return;
	run_chain(SLOW_US);
	test_eq_u32("the path does not wait for the DSP", FRAME_COUNT, ati_image_get_count());
	test_eq_u32("frames for the slow DSP", test->slow_count, count_log_entries());
	test_check("buffers and frames that it finds", is_log_equal(test->slow_log, test->slow_count));
}

static void test_without_consumer(const struct dsp_core *core, const struct pipe_case *test) {
	dsp_reset_assert(core);
	configure(test->options, 0, FRAME_COUNT);
	run_chain(CHAIN_US);
	test_eq_u32("without the DSP the path makes every frame", FRAME_COUNT, ati_image_get_count());
	test_eq_u32("all buffers stay busy", ALL_BUFFERS, ati_mm_read(W218X_RTDMA_VP_WR_BUF_STATUS));
	test_eq_u32("entries in the FIFO", test->kept_count, ati_mm_read(W218X_RTDMA_VP_WR_DONE_COUNT));
	for (uint32_t i = 0; i < BUFFER_COUNT; i++)
		test_eq_u32("frame left in the buffer", test->kept_buffers[i], find_frame(get_checksum(i)));

	if (!test_check("the DSP starts late", start_consumer(core, 0)))
		return;
	stopwatch_usleep_wd(CHAIN_US);
	test_eq_u32("it empties the FIFO", 0, ati_mm_read(W218X_RTDMA_VP_WR_DONE_COUNT));
	run_chain(CHAIN_US);
	test_eq_u32("and gets the frames of the next chain", FRAME_COUNT, count_log_entries());
	test_check("all in order", is_log_equal(test->late_log, FRAME_COUNT));
}

static void configure_camera(uint32_t buffer_lines, uint32_t source_options) {
	uint32_t luma_bytes = SOURCE_WIDTH * buffer_lines;
	configure(SKIP, 0, 1);
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, 0);
	ati_mm_write(W218X_VIP_V_WINDOW, (SOURCE_LINES - 1) << W218X_VIP_V_WINDOW_END_SHIFT);
	ati_mm_write(W218X_VIP_H_WINDOW, (2 * SOURCE_WIDTH) << W218X_VIP_H_WINDOW_WIDTH_SHIFT);
	ati_mm_write(W218X_VIP_CAPTURE_CONF, 2U << W218X_VIP_CAPTURE_CONF_BUF_MODE_SHIFT);
	ati_mm_write(W218X_VIP_PORT_CONF, W218X_VIP_PORT_CONF_INPUT_EN);
	ati_mm_write(W218X_RTDMA_VIP_BUF, ((BUFFER_COUNT - 1) << W218X_RTDMA_VIP_BUF_NUM_OF_BUF_SHIFT) |
		W218X_RTDMA_VIP_BUF_NUM_OF_PLANES_PLANAR | W218X_RTDMA_VIP_BUF_BUF_FORMAT_YUV422);
	for (uint32_t i = 0; i < BUFFER_COUNT; i++) {
		uint32_t registers = i * BUFFER_REGISTERS;
		uint32_t luma = CAMERA_BUFFERS + i * 2 * luma_bytes;
		uint32_t blue = luma + luma_bytes;
		uint32_t red = blue + luma_bytes / 2;
		ati_mm_write(registers + W218X_RTDMA_VIP_BUF0_Y_PNTR, luma);
		ati_mm_write(registers + W218X_RTDMA_VIP_BUF0_U_PNTR, blue);
		ati_mm_write(registers + W218X_RTDMA_VIP_BUF0_V_PNTR, red);
		ati_mm_write(registers + W218X_RTDMA_VP_RD_BUF0_Y_PNTR, luma);
		ati_mm_write(registers + W218X_RTDMA_VP_RD_BUF0_U_PNTR, blue);
		ati_mm_write(registers + W218X_RTDMA_VP_RD_BUF0_V_PNTR, red);
	}
	ati_mm_write(W218X_RTDMA_VIP_BUF_PITCH, SOURCE_WIDTH);
	ati_mm_write(W218X_RTDMA_VIP_PLANE_SIZE,
		((SOURCE_WIDTH - 1) << W218X_RTDMA_VIP_PLANE_SIZE_PLANE_HSIZE_SHIFT) |
		((buffer_lines - 1) << W218X_RTDMA_VIP_PLANE_SIZE_PLANE_VSIZE_SHIFT));
	ati_mm_write(W218X_RTDMA_VIP_BLOCK_SIZE,
		(ATI_IMAGE_BLOCK - 1) << W218X_RTDMA_VIP_BLOCK_SIZE_BLOCK_HSIZE_SHIFT);
	ati_mm_update(W218X_RTDMA_VP_RD_BUF, W218X_RTDMA_VP_RD_BUF_UNK16, source_options);
}

static uint32_t get_vip_buffer_count(void) {
	return (ati_mm_read(W218X_RTDMA_VIP_STA_ACK) & W218X_RTDMA_VIP_STA_ACK_FRAME_COUNT) >>
		W218X_RTDMA_VIP_STA_ACK_FRAME_COUNT_SHIFT;
}

static bool capture_frames(uint32_t buffers) {
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, W218X_VIP_CAPTURE_CNTL_START);
	stopwatch_t started = stopwatch_get();
	while (get_vip_buffer_count() < buffers && stopwatch_elapsed_us(started) < CAMERA_US)
		test_watchdog_serve();
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, 0);
	stopwatch_usleep_wd(CAMERA_SETTLE_US);
	return get_vip_buffer_count() == buffers;
}

/* UNK16 is the number of line pairs read after each filled buffer; 0 and 32 read the whole 64-line source plane. */
static void test_camera(const struct dsp_core *core) {
	static const struct {
		const char *name;
		uint32_t buffer_lines;
		uint32_t options;
		uint32_t line_pairs;
		uint32_t images;
	} CASES[] = {
		{ "buffers of 16 lines, 16 lines read", 16, FOLLOW_VIP | FIFO_MODE, 8, 4 },
		{ "buffers of 16 lines, 32 lines read", 16, FOLLOW_VIP | FIFO_MODE, 16, 8 },
		{ "buffers of 32 lines, 16 lines read", 32, FOLLOW_VIP | FIFO_MODE, 8, 2 },
		{ "buffers of 32 lines, 32 lines read", 32, FOLLOW_VIP | FIFO_MODE, 16, 4 },
		{ "buffers of 32 lines, 64 lines read", 32, FOLLOW_VIP | FIFO_MODE, 32, 8 },
		{ "buffers of 32 lines, the plane read", 32, FOLLOW_VIP | FIFO_MODE, 0, 8 },
		{ "buffers of 64 lines, 16 lines read", 64, FOLLOW_VIP | FIFO_MODE, 8, 1 },
		{ "buffers of 64 lines, 32 lines read", 64, FOLLOW_VIP | FIFO_MODE, 16, 2 },
		{ "buffers of 64 lines, 64 lines read", 64, FOLLOW_VIP | FIFO_MODE, 32, 4 },
		{ "without FIFO_MODE every buffer reads the plane", 32, FOLLOW_VIP, 8, 8 },
		{ "without FOLLOW_VIP nothing is read", 32, FIFO_MODE, 8, 0 },
	};
	test_category("From the camera to the DSP");
	if (!test_check("the camera starts", ati_camera_start_sensor() != NULL))
		return;
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		uint32_t line_pairs = CASES[i].line_pairs << W218X_RTDMA_VP_RD_BUF_UNK16_SHIFT;
		printf("# %s\n", CASES[i].name);
		configure_camera(CASES[i].buffer_lines, CASES[i].options | line_pairs);
		if (!test_check("the DSP starts", start_consumer(core, 0)))
			break;
		test_check("four camera frames arrive", capture_frames(CAMERA_LINES / CASES[i].buffer_lines));
		test_eq_u32("images", CASES[i].images, ati_image_get_count());
		test_eq_u32("the DSP gets them all", CASES[i].images, count_log_entries());
		uint32_t mismatches = 0;
		for (uint32_t image = 0; image < CASES[i].images; image++)
			mismatches += ati_read(LOG + image * LOG_ENTRY_BYTES) != image % BUFFER_COUNT;
		test_eq_u32("from both buffers in turn", 0, mismatches);
	}
	ati_camera_stop();
}

int main(void) {
	test_start("ATI W218x video pipe");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	const struct dsp_core *core = &DSP_CORES[0];
	ati_sdram_start();
	load_frames();
	test_check("every frame has its own checksum", measure_checksums());
	for (uint32_t i = 0; i < ARRAY_SIZE(PIPE_CASES); i++) {
		test_category(PIPE_CASES[i].name);
		test_fast_consumer(core, &PIPE_CASES[i]);
		test_slow_consumer(core, &PIPE_CASES[i]);
		test_without_consumer(core, &PIPE_CASES[i]);
	}
	test_camera(core);
	dsp_reset_assert(core);
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
