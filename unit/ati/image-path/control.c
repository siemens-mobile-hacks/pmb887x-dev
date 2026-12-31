#include <pmb887x.h>
#include <string.h>

#include "ati/image-path/image-path.h"
#include "test.h"

#define SOURCE ATI_SRAM_BASE
#define OUTPUT 0x110000U
#define SDRAM_SOURCE ATI_SDRAM_BASE
#define SDRAM_OUTPUT (ATI_SDRAM_BASE + 0x10000U)
#define TAIL_BYTES 0x1000U
#define SDRAM_START_FILL 0x3C3C3C3CU
#define SRAM_TAIL (ATI_SRAM_BASE + ATI_SRAM_SIZE - TAIL_BYTES)
#define SDRAM_TAIL (ATI_SDRAM_BASE + ATI_SDRAM_SIZE - TAIL_BYTES)
#define IMAGE_WIDTH 96U
#define IMAGE_LINES 64U
#define PLANE_BYTES (IMAGE_WIDTH * IMAGE_LINES)
#define IMAGE_WORDS (PLANE_BYTES * 3 / 2 / 4)
#define STREAM_WORDS 0x1000U
#define STREAM_LINE 64U
#define STREAM_LINE_WORDS (2 * STREAM_LINE / 4)
#define STREAM_LINES (STREAM_WORDS / STREAM_LINE_WORDS)
#define TABLE_WORDS 16U
#define TABLE_RECIPROCAL 16U
#define SMALL_RECIPROCAL 1U
#define IMAGE_US 3000U
#define FRAME_COUNT_LIMIT 32U
#define ENCODER_BIT_WORDS 2718U
#define ENCODER_BIT_HASH 0xDB7A5603U
#define PREVIEW W218X_JM_CONTROL_JM_CTL_MODE_JPEG_PREVIEW
#define ENCODE W218X_JM_CONTROL_JM_CTL_MODE_JPEG_ENCODE

/* Moments inside an image. */
static const uint16_t DELAYS_US[] = { 20, 60, 100, 200, 300 };

static uint32_t source_words[STREAM_WORDS];
static uint32_t expected_words[STREAM_WORDS];
static uint32_t actual_words[STREAM_WORDS];

static struct ati_image_path get_path(uint32_t mode, uint32_t source, uint32_t output) {
	struct ati_image_channel channel = {
		.config = W218X_RTDMA_VP_WR_BUF_NUM_OF_PLANES_PLANAR | W218X_RTDMA_VP_WR_BUF_BUF_FORMAT_YUV420,
		.y = source,
		.u = source + PLANE_BYTES,
		.v = source + PLANE_BYTES * 5 / 4,
		.pitch = IMAGE_WIDTH,
		.width = IMAGE_WIDTH,
		.lines = IMAGE_LINES,
		.block_width = ATI_IMAGE_BLOCK,
		.block_lines = ATI_IMAGE_BLOCK,
	};
	struct ati_image_path path = {
		.control = mode,
		.width = IMAGE_WIDTH,
		.lines = IMAGE_LINES,
		.source = channel,
		.output = channel,
	};
	if (mode == PREVIEW) {
		path.output.y = output;
		path.output.u = output + PLANE_BYTES;
		path.output.v = output + PLANE_BYTES * 5 / 4;
		return path;
	}
	path.output = (struct ati_image_channel) {
		.config = W218X_RTDMA_VP_WR_BUF_NUM_OF_PLANES_PACKED | W218X_RTDMA_VP_WR_BUF_BUF_FORMAT_YUV420,
		.y = output,
		.u = output,
		.v = output,
		.pitch = 2 * STREAM_LINE,
		.width = STREAM_LINE,
		.lines = STREAM_LINES,
		.block_width = ATI_IMAGE_BLOCK,
		.block_lines = 1,
	};
	return path;
}

static void load_tables(void) {
	ati_image_load_flat_table(ATI_JPEG_TABLE_CHROMA, TABLE_RECIPROCAL);
	ati_image_load_flat_table(ATI_JPEG_TABLE_LUMA, TABLE_RECIPROCAL);
}

static void prepare(const struct ati_image_path *path) {
	ati_image_path_reset();
	ati_image_fill(path->output.y, sizeof(actual_words), ATI_IMAGE_FILL);
	ati_image_path_configure(path);
	test_watchdog_reset();
}

static bool run_path(const struct ati_image_path *path, uint32_t *words) {
	uint32_t elapsed_us;
	bool is_finished = ati_image_path_run(&elapsed_us);
	ati_read_words(path->output.y, words, STREAM_WORDS);
	return is_finished;
}

static uint32_t count_equal_words(const uint32_t *first, const uint32_t *second, uint32_t count) {
	uint32_t equal = 0;
	while (equal < count && first[equal] == second[equal])
		equal++;
	return equal;
}

static void test_ineffective_bits(void) {
	test_category("Bits that do not change an image started by RTDMA_CNTL.START");
	static const struct {
		const char *name;
		uint32_t offset;
		uint32_t bits;
	} CASES[] = {
		{ "VP_WR_BUF.Y_ONLY_LINE", W218X_RTDMA_VP_WR_BUF, W218X_RTDMA_VP_WR_BUF_Y_ONLY_LINE },
		{ "VP_RD_BUF.Y_ONLY_LINE", W218X_RTDMA_VP_RD_BUF, W218X_RTDMA_VP_RD_BUF_Y_ONLY_LINE },
		{ "VP_RD_BUF.FOLLOW_VIP", W218X_RTDMA_VP_RD_BUF, W218X_RTDMA_VP_RD_BUF_FOLLOW_VIP },
		{ "VP_RD_BUF.FIFO_MODE", W218X_RTDMA_VP_RD_BUF, W218X_RTDMA_VP_RD_BUF_FIFO_MODE },
		{ "VP_RD_BUF.UNK16", W218X_RTDMA_VP_RD_BUF, W218X_RTDMA_VP_RD_BUF_UNK16 },
		{ "RTDMA_CNTL.UNK1", W218X_RTDMA_CNTL, W218X_RTDMA_CNTL_UNK1 },
		{ "MMREG_13F4", W218X_MMREG_13F4, W218X_MMREG_13F4_UNK0 },
		{ "MMREG_C2C", W218X_MMREG_C2C, W218X_MMREG_C2C_UNK0 | W218X_MMREG_C2C_UNK8 },
		{ "MMREG_C30", W218X_MMREG_C30, UINT32_MAX },
		{ "MMREG_C38", W218X_MMREG_C38, W218X_MMREG_C38_UNK24 | W218X_MMREG_C38_UNK28 },
		{ "MMREG_C3C.UNK9", W218X_MMREG_C3C, W218X_MMREG_C3C_UNK9 },
	};
	static const struct {
		const char *name;
		uint32_t mode;
		bool is_finished;
	} MODES[] = {
		{ "JPEG_PREVIEW", PREVIEW, true },
		{ "JPEG_ENCODE", ENCODE, true },
		{ "MPEG_ENCODE", W218X_JM_CONTROL_JM_CTL_MODE_MPEG_ENCODE, false },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(MODES); i++) {
		struct ati_image_path path = get_path(MODES[i].mode, SOURCE, OUTPUT);
		prepare(&path);
		bool is_finished = run_path(&path, expected_words);
		printf("# %s\n", MODES[i].name);
		test_check("the reference image is written",
			is_finished == MODES[i].is_finished && expected_words[0] != ATI_IMAGE_FILL);
		for (uint32_t j = 0; j < ARRAY_SIZE(CASES); j++) {
			prepare(&path);
			uint32_t value = ati_mm_read(CASES[j].offset);
			ati_mm_write(CASES[j].offset, value ^ CASES[j].bits);
			bool is_same = run_path(&path, actual_words) == is_finished;
			ati_mm_write(CASES[j].offset, value);
			test_check(CASES[j].name, is_same && memcmp(expected_words, actual_words, sizeof(actual_words)) == 0);
		}
	}
}

/* Other values damage the image or stop the path. */
static void test_watermarks(void) {
	test_category("Watermarks that keep the image intact");
	static const struct {
		const char *name;
		uint32_t offset;
		uint32_t mask;
		uint8_t first;
		uint8_t last;
		uint32_t mode;
	} CASES[] = {
		{ "preview: source channel 1 to 8", W218X_RTDMA_VP_RD_WATERMARK,
			W218X_RTDMA_VP_RD_WATERMARK_WATERMARK, 1, 8, PREVIEW },
		{ "preview: JM_CTL_WR_WMK 0 to 8", W218X_JM_CONTROL, W218X_JM_CONTROL_JM_CTL_WR_WMK, 0, 8, PREVIEW },
		{ "preview: any JM_CTL_RD_WMK", W218X_JM_CONTROL, W218X_JM_CONTROL_JM_CTL_RD_WMK, 0, 15, PREVIEW },
		{ "encoder: source channel 1 to 8", W218X_RTDMA_VP_RD_WATERMARK,
			W218X_RTDMA_VP_RD_WATERMARK_WATERMARK, 1, 8, ENCODE },
		{ "encoder: JM_CTL_WR_WMK 0 to 3", W218X_JM_CONTROL, W218X_JM_CONTROL_JM_CTL_WR_WMK, 0, 3, ENCODE },
		{ "encoder: any JM_CTL_RD_WMK", W218X_JM_CONTROL, W218X_JM_CONTROL_JM_CTL_RD_WMK, 0, 15, ENCODE },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		struct ati_image_path path = get_path(CASES[i].mode, SOURCE, OUTPUT);
		uint32_t failures = 0;
		prepare(&path);
		bool is_finished = run_path(&path, expected_words);
		for (uint32_t value = CASES[i].first; value <= CASES[i].last; value++) {
			prepare(&path);
			ati_mm_update(CASES[i].offset, CASES[i].mask, value << __builtin_ctz(CASES[i].mask));
			bool is_same = run_path(&path, actual_words) &&
				memcmp(expected_words, actual_words, sizeof(actual_words)) == 0;
			failures += !is_same;
		}
		test_check(CASES[i].name, is_finished && failures == 0);
	}
}

static void test_memories(void) {
	test_category("SRAM and SDRAM");
	static const struct {
		const char *name;
		uint32_t source;
		uint32_t output;
	} CASES[] = {
		{ "SRAM to SDRAM", SOURCE, SDRAM_OUTPUT },
		{ "SDRAM to SRAM", SDRAM_SOURCE, OUTPUT },
		{ "SDRAM to SDRAM", SDRAM_SOURCE, SDRAM_OUTPUT },
	};
	ati_write_words(SDRAM_SOURCE, source_words, STREAM_WORDS);
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		struct ati_image_path path = get_path(PREVIEW, CASES[i].source, CASES[i].output);
		prepare(&path);
		test_check(CASES[i].name, run_path(&path, actual_words) &&
			memcmp(source_words, actual_words, IMAGE_WORDS * 4) == 0);
	}
}

static void test_memory_ends(void) {
	test_category("Images across the end of a memory");
	static const struct {
		const char *name;
		uint32_t tail;
	} CASES[] = {
		{ "SRAM", SRAM_TAIL },
		{ "SDRAM", SDRAM_TAIL },
	};
	uint32_t tail_words = TAIL_BYTES / 4;
	ati_image_fill(ATI_SDRAM_BASE, IMAGE_WORDS * 4, SDRAM_START_FILL);
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		printf("# %s\n", CASES[i].name);
		struct ati_image_path path = get_path(PREVIEW, SOURCE, CASES[i].tail);
		ati_image_path_reset();
		ati_image_fill(CASES[i].tail, TAIL_BYTES, ATI_IMAGE_FILL);
		ati_image_path_configure(&path);
		uint32_t elapsed_us;
		test_check("the output channel does not become idle", !ati_image_path_run(&elapsed_us));
		test_eq_u32("the image is counted", 1, ati_image_get_count());
		ati_read_words(CASES[i].tail, actual_words, tail_words);
		test_eq_u32("words before the end are written", tail_words,
			count_equal_words(source_words, actual_words, tail_words));
		ati_read_words(SOURCE, actual_words, IMAGE_WORDS);
		test_eq_u32("words behind the end are lost", IMAGE_WORDS,
			count_equal_words(source_words, actual_words, IMAGE_WORDS));
		uint32_t changed = 0;
		for (uint32_t word = 0; word < IMAGE_WORDS; word++)
			changed += ati_read(ATI_SDRAM_BASE + word * 4) != SDRAM_START_FILL;
		test_eq_u32("the start of the SDRAM does not change", 0, changed);

		path = get_path(PREVIEW, CASES[i].tail, SDRAM_OUTPUT);
		prepare(&path);
		test_check("a source across the end finishes", run_path(&path, actual_words));
		uint32_t behind_words = IMAGE_WORDS - tail_words;
		test_eq_u32("the source behind the end is the start of the SRAM", behind_words,
			count_equal_words(source_words, &actual_words[tail_words], behind_words));
	}
}

static void test_stream_wrap(uint32_t stream_words) {
	test_category("Encoder stream longer than the output plane");
	struct ati_image_path path = get_path(ENCODE, SOURCE, OUTPUT);
	for (uint32_t lines = STREAM_LINES / 2; lines > 0; lines /= 2) {
		uint32_t plane_words = lines * STREAM_LINE_WORDS;
		uint32_t mismatches = 0;
		path.output.lines = lines;
		prepare(&path);
		bool is_finished = run_path(&path, actual_words);
		uint32_t last_image = (stream_words - 1) / plane_words;
		for (uint32_t i = 0; i < plane_words; i++) {
			uint32_t position = last_image * plane_words + i;
			if (position >= stream_words && last_image > 0)
				position -= plane_words;
			mismatches += actual_words[i] != expected_words[position];
		}
		printf("# %lu words\n", plane_words);
		test_check("the encoder finishes", is_finished);
		test_eq_u32("JM_JPEG_CNT counts the whole stream", stream_words, ati_mm_read(W218X_JM_JPEG_CNT));
		test_eq_u32("every full plane is an image", (last_image + 1) % FRAME_COUNT_LIMIT,
			ati_image_get_count());
		test_eq_u32("the stream wraps to the start of the plane", 0, mismatches);
	}
}

static void test_running_count(uint32_t stream_words) {
	test_category("Word count of a running encoder");
	struct ati_image_path path = get_path(ENCODE, SOURCE, OUTPUT);
	uint32_t count = 0;
	uint32_t steps = 0;
	prepare(&path);
	bool is_growing = true;
	stopwatch_t started = stopwatch_get();
	ati_mm_update(W218X_RTDMA_CNTL, 0, W218X_RTDMA_CNTL_START);
	while (stopwatch_elapsed_us(started) < IMAGE_US) {
		uint32_t next = ati_mm_read(W218X_JM_JPEG_CNT);
		is_growing &= next >= count;
		steps += next != count;
		count = next;
	}
	printf("# %lu steps\n", steps);
	test_check("JM_JPEG_CNT grows during the image", is_growing && steps > 2);
	test_eq_u32("it ends at the size of the stream", stream_words, count);
}

static void test_table_change(uint32_t stream_words) {
	test_category("Quantizer table written during an image");
	struct ati_image_path path = get_path(ENCODE, SOURCE, OUTPUT);
	uint32_t failures = 0;
	for (uint32_t i = 0; i < ARRAY_SIZE(DELAYS_US); i++) {
		load_tables();
		prepare(&path);
		ati_mm_update(W218X_RTDMA_CNTL, 0, W218X_RTDMA_CNTL_START);
		stopwatch_usleep_wd(DELAYS_US[i]);
		for (uint32_t word = 0; word < TABLE_WORDS; word++)
			ati_mm_write(W218X_JM_QTABLE, SMALL_RECIPROCAL * 0x01010101U);
		stopwatch_usleep_wd(IMAGE_US);
		ati_read_words(OUTPUT, actual_words, STREAM_WORDS);
		uint32_t count = ati_mm_read(W218X_JM_JPEG_CNT);
		uint32_t equal = count_equal_words(expected_words, actual_words, MIN(count, STREAM_WORDS));
		printf("# after %u us: %lu words, the first %lu stay\n", DELAYS_US[i], count, equal);
		failures += equal == 0 || count >= stream_words;
	}
	load_tables();
	test_eq_u32("the rest of the image takes the new table at once", 0, failures);
}

static void test_encoder_reset(void) {
	test_category("JM_SOFT_RESET of a running encoder");
	struct ati_image_path path = get_path(ENCODE, SOURCE, OUTPUT);
	uint32_t finished = 0;
	uint32_t restored = 0;
	for (uint32_t i = 0; i < ARRAY_SIZE(DELAYS_US); i++) {
		prepare(&path);
		ati_mm_update(W218X_RTDMA_CNTL, 0, W218X_RTDMA_CNTL_START);
		stopwatch_usleep_wd(DELAYS_US[i]);
		ati_image_jm_reset();
		stopwatch_usleep_wd(IMAGE_US);
		ati_image_path_configure(&path);
		finished += run_path(&path, actual_words);
		prepare(&path);
		restored += run_path(&path, actual_words) && memcmp(expected_words, actual_words, sizeof(actual_words)) == 0;
	}
	test_eq_u32("the next image does not finish", 0, finished);
	test_eq_u32("a reset of the whole path helps", ARRAY_SIZE(DELAYS_US), restored);
}

static void test_encoder_bit(void) {
	test_category("MMREG_C3C.DCT_BYPASS changes the encoder only");
	struct ati_image_path path = get_path(PREVIEW, SOURCE, OUTPUT);
	prepare(&path);
	ati_mm_write(W218X_MMREG_C3C, W218X_MMREG_C3C_DCT_BYPASS);
	test_check("the preview copies the source", run_path(&path, actual_words) &&
		memcmp(source_words, actual_words, IMAGE_WORDS * 4) == 0);

	path = get_path(ENCODE, SOURCE, OUTPUT);
	prepare(&path);
	bool is_finished = run_path(&path, actual_words);
	ati_mm_write(W218X_MMREG_C3C, 0);
	test_check("the encoder finishes", is_finished);
	test_eq_u32("words of the stream", ENCODER_BIT_WORDS, ati_mm_read(W218X_JM_JPEG_CNT));
	test_eq_u32("recorded hash of the stream", ENCODER_BIT_HASH, ati_image_get_hash(actual_words, ENCODER_BIT_WORDS));
}

int main(void) {
	test_start("ATI W218x image path: control and memories");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	ati_sdram_start();
	ati_image_write_noise(SOURCE, source_words, ARRAY_SIZE(source_words));
	load_tables();
	test_ineffective_bits();
	test_watermarks();
	test_encoder_bit();
	test_memories();
	test_memory_ends();

	struct ati_image_path path = get_path(ENCODE, SOURCE, OUTPUT);
	prepare(&path);
	bool is_finished = run_path(&path, expected_words);
	uint32_t stream_words = ati_mm_read(W218X_JM_JPEG_CNT);
	bool is_whole = is_finished && test_u32_in_interval(stream_words, 1, STREAM_WORDS);
	if (!test_check("the reference stream finishes", is_whole))
		return test_finish();
	test_stream_wrap(stream_words);
	test_running_count(stream_words);
	test_table_change(stream_words);
	test_encoder_reset();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
