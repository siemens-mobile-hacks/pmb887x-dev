#include <pmb887x.h>
#include <string.h>

#include "ati/image-path/image-path.h"
#include "test.h"

#define RECIPROCAL 16U
#define SOURCE 0x10C000U
#define OUTPUT 0x110000U
#define PLANES 3U
#define PLANE_BYTES 0x1000U
#define PLANE_WORDS (PLANE_BYTES / 4)
#define MEMORY_WORDS (PLANES * PLANE_WORDS)
#define PITCH 64U
#define IMAGE_SIZE 32U
#define MAX_BLOCKS 3U
#define MCU_WORDS 96U
#define MAX_STREAM_WORDS (MAX_BLOCKS * MAX_BLOCKS * MCU_WORDS)
#define SETTLE_US 1000U
#define LONG_IMAGE_WIDTH 128U
#define LONG_IMAGE_LINES 512U
/* Longer than the whole image takes. */
#define INTERRUPTED_US 6000U
#define ROUTES 256U
#define FRAME_COUNT_LIMIT 32U
#define DONE_FIFO_ENTRIES 4U
#define YUV420_PLANAR (W218X_RTDMA_VP_WR_BUF_NUM_OF_PLANES_PLANAR | W218X_RTDMA_VP_WR_BUF_BUF_FORMAT_YUV420)

enum path_end {
	PATH_END_SOURCE,
	PATH_END_OUTPUT,
};

struct image_size {
	uint32_t width;
	uint32_t lines;
};

struct path_sizes {
	struct image_size jm;
	struct image_size source;
	struct image_size output;
};

struct word_list {
	uint32_t count;
	uint16_t words[MAX_STREAM_WORDS];
};

static uint32_t source_words[MEMORY_WORDS];
static uint32_t expected_words[MEMORY_WORDS];
static uint32_t actual_words[MEMORY_WORDS];
static struct word_list source_list;
static struct word_list output_list;

static uint32_t divide_round_up(uint32_t value, uint32_t divisor) {
	return (value + divisor - 1) / divisor;
}

static uint32_t count_mcus(const struct image_size *size) {
	return divide_round_up(size->width, ATI_IMAGE_BLOCK) * divide_round_up(size->lines, ATI_IMAGE_BLOCK);
}

static struct ati_image_channel get_channel(uint32_t address, const struct image_size *size) {
	return (struct ati_image_channel) {
		.config = YUV420_PLANAR,
		.y = address,
		.u = address + PLANE_BYTES,
		.v = address + 2 * PLANE_BYTES,
		.pitch = PITCH,
		.width = size->width,
		.lines = size->lines,
		.block_width = ATI_IMAGE_BLOCK,
		.block_lines = ATI_IMAGE_BLOCK,
	};
}

static struct ati_image_path get_path(uint32_t mode, const struct path_sizes *sizes) {
	return (struct ati_image_path) {
		.control = mode,
		.width = sizes->jm.width,
		.lines = sizes->jm.lines,
		.source = get_channel(SOURCE, &sizes->source),
		.output = get_channel(OUTPUT, &sizes->output),
	};
}

static struct path_sizes get_equal_sizes(uint32_t width, uint32_t lines) {
	struct image_size size = { width, lines };
	return (struct path_sizes) { size, size, size };
}

/* The source repeats its last word and line up to a whole block, the output skips what is outside of the image. */
static void add_plane_block(
	struct word_list *list,
	enum path_end end,
	const struct image_size *size,
	uint32_t block_x,
	uint32_t block_y,
	uint32_t plane
) {
	uint32_t subsampling = plane == 0 ? 1 : 2;
	uint32_t block = ATI_IMAGE_BLOCK / subsampling;
	uint32_t pitch = PITCH / subsampling;
	uint32_t line_words = divide_round_up(divide_round_up(size->width, subsampling), 4);
	uint32_t lines = divide_round_up(size->lines, subsampling);

	for (uint32_t y = block_y * block; y < (block_y + 1) * block; y++) {
		for (uint32_t x = block_x * block / 4; x < (block_x + 1) * block / 4; x++) {
			if (end == PATH_END_OUTPUT && (x >= line_words || y >= lines))
				continue;
			list->words[list->count++] = plane * PLANE_WORDS + MIN(y, lines - 1) * pitch / 4 + MIN(x, line_words - 1);
		}
	}
}

static void build_word_list(struct word_list *list, enum path_end end, const struct image_size *size) {
	list->count = 0;
	for (uint32_t block_y = 0; block_y < divide_round_up(size->lines, ATI_IMAGE_BLOCK); block_y++) {
		for (uint32_t block_x = 0; block_x < divide_round_up(size->width, ATI_IMAGE_BLOCK); block_x++) {
			for (uint32_t plane = 0; plane < PLANES; plane++)
				add_plane_block(list, end, size, block_x, block_y, plane);
		}
	}
}

/*
 * The JM starts a new image as long as the source has data. The end of a JM image also ends the image of the output
 * channel, a full output image is followed by another one at the same address. Returns the finished output images.
 */
static uint32_t build_expected(const struct path_sizes *sizes) {
	uint32_t image_words = count_mcus(&sizes->jm) * MCU_WORDS;
	uint32_t finished = 0;
	for (uint32_t i = 0; i < MEMORY_WORDS; i++)
		expected_words[i] = ATI_IMAGE_FILL;
	build_word_list(&source_list, PATH_END_SOURCE, &sizes->source);
	build_word_list(&output_list, PATH_END_OUTPUT, &sizes->output);

	for (uint32_t start = 0; start < source_list.count; start += image_words) {
		uint32_t words = MIN(image_words, source_list.count - start);
		uint32_t position = 0;
		for (uint32_t i = 0; i < words; i++) {
			if (position == output_list.count) {
				finished++;
				position = 0;
			}
			expected_words[output_list.words[position++]] = source_words[source_list.words[start + i]];
		}
		if (position == output_list.count || words == image_words)
			finished++;
	}
	return finished;
}

static bool run_path(void) {
	test_watchdog_reset();
	uint32_t elapsed_us;
	ati_image_fill(OUTPUT, PLANES * PLANE_BYTES, ATI_IMAGE_FILL);
	bool is_finished = ati_image_path_run(&elapsed_us);
	stopwatch_usleep_wd(SETTLE_US);
	ati_read_words(OUTPUT, actual_words, MEMORY_WORDS);
	return is_finished;
}

static bool is_path_as_expected(const struct path_sizes *sizes) {
	struct ati_image_path path = get_path(W218X_JM_CONTROL_JM_CTL_MODE_JPEG_PREVIEW, sizes);
	uint32_t expected_images = build_expected(sizes);
	ati_image_path_reset();
	ati_image_path_configure(&path);
	run_path();
	uint32_t images = ati_image_get_count();
	uint32_t done = ati_mm_read(W218X_RTDMA_VP_WR_DONE_COUNT);
	uint32_t mismatches = 0;
	for (uint32_t i = 0; i < MEMORY_WORDS; i++)
		mismatches += actual_words[i] != expected_words[i];
	bool is_counted = images == expected_images % FRAME_COUNT_LIMIT && done == MIN(expected_images, DONE_FIFO_ENTRIES);
	if (mismatches == 0 && is_counted)
		return true;
	printf("# JM %lux%lu, source %lux%lu, output %lux%lu: %lu words differ, %lu images (%lu), expected %lu\n",
		sizes->jm.width, sizes->jm.lines, sizes->source.width, sizes->source.lines, sizes->output.width,
		sizes->output.lines, mismatches, images, done, expected_images);
	return false;
}

static void test_sizes(void) {
	test_category("Sizes that are not a multiple of a block");
	static const uint8_t SIZES[] = { 1, 2, 5, 8, 15, 16, 17, 24, 31, 33, 40, 48 };
	static const struct {
		const char *name;
		bool has_jm;
		bool has_source;
		bool has_output;
	} CASES[] = {
		{ "whole path", true, true, true },
		{ "JM alone", true, false, false },
		{ "source alone", false, true, false },
		{ "output alone", false, false, true },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		for (uint32_t is_lines = 0; is_lines < 2; is_lines++) {
			uint32_t failures = 0;
			for (uint32_t j = 0; j < ARRAY_SIZE(SIZES); j++) {
				if (is_lines && CASES[i].has_source && SIZES[j] == 1)
					continue;
				struct image_size size = {
					.width = is_lines ? IMAGE_SIZE : SIZES[j],
					.lines = is_lines ? SIZES[j] : IMAGE_SIZE,
				};
				struct path_sizes sizes = get_equal_sizes(IMAGE_SIZE, IMAGE_SIZE);
				if (CASES[i].has_jm)
					sizes.jm = size;
				if (CASES[i].has_source)
					sizes.source = size;
				if (CASES[i].has_output)
					sizes.output = size;
				failures += !is_path_as_expected(&sizes);
			}
			printf("# %s, %s\n", CASES[i].name, is_lines ? "lines" : "width");
			test_eq_u32("sizes with another content or number of images", 0, failures);
		}
	}
}

static void test_one_line_source(void) {
	test_category("A 4:2:0 source of one line");
	for (uint32_t lines = 1; lines <= 2; lines++) {
		struct path_sizes sizes = get_equal_sizes(IMAGE_SIZE, IMAGE_SIZE);
		sizes.source.lines = lines;
		struct ati_image_path path = get_path(W218X_JM_CONTROL_JM_CTL_MODE_JPEG_PREVIEW, &sizes);
		ati_image_path_reset();
		ati_image_path_configure(&path);
		run_path();
		bool is_idle = (ati_mm_read(W218X_RTDMA_VP_RD_STA_ACK) & W218X_RTDMA_VP_RD_STA_ACK_IDLE) != 0;
		test_eq_u32(lines == 1 ? "one line is read for ever" : "two lines end", lines == 2, is_idle);
	}
}

static bool is_output_equal(const uint32_t *words) {
	for (uint32_t i = 0; i < MEMORY_WORDS; i++) {
		if (actual_words[i] != words[i])
			return false;
	}
	return true;
}

static void test_second_image(void) {
	test_category("A second image without a reset");
	static const struct {
		const char *name;
		uint32_t mode;
		bool is_finished;
		bool is_repeated;
	} CASES[] = {
		{ "JPEG_PREVIEW", W218X_JM_CONTROL_JM_CTL_MODE_JPEG_PREVIEW, true, true },
		{ "JPEG_ENCODE", W218X_JM_CONTROL_JM_CTL_MODE_JPEG_ENCODE, true, true },
		{ "JPEG_ENCODE with an end marker", W218X_JM_CONTROL_JM_CTL_MODE_JPEG_ENCODE |
			W218X_JM_CONTROL_JM_CTL_ENABLE_EOI, true, true },
		{ "MPEG_ENCODE", W218X_JM_CONTROL_JM_CTL_MODE_MPEG_ENCODE, false, false },
		{ "MPEG_DIFF_ENCODE", W218X_JM_CONTROL_JM_CTL_MODE_MPEG_DIFF_ENCODE, false, false },
		{ "JPEG_ENCODE_DC", W218X_JM_CONTROL_JM_CTL_MODE_JPEG_ENCODE_DC, true, false },
	};
	static uint32_t first_words[MEMORY_WORDS];
	struct path_sizes sizes = get_equal_sizes(IMAGE_SIZE, IMAGE_SIZE);
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		struct ati_image_path path = get_path(CASES[i].mode, &sizes);
		printf("# %s\n", CASES[i].name);
		ati_image_path_reset();
		ati_image_load_flat_table(ATI_JPEG_TABLE_LUMA, RECIPROCAL);
		ati_image_load_flat_table(ATI_JPEG_TABLE_CHROMA, RECIPROCAL);
		ati_image_path_configure(&path);
		test_eq_u32("the first image finishes or stops as on the chip", CASES[i].is_finished, run_path());
		memcpy(first_words, actual_words, sizeof(first_words));
		bool is_finished = run_path();
		test_eq_u32("the second START repeats the image", CASES[i].is_repeated,
			is_finished == CASES[i].is_finished && is_output_equal(first_words));
		ati_image_jm_reset();
		test_check("JM_SOFT_RESET brings the first image back",
			run_path() == CASES[i].is_finished && is_output_equal(first_words));
	}
}

static void test_reset_in_image(void) {
	test_category("JM_SOFT_RESET in the middle of an image");
	static const uint8_t DELAYS_US[] = { 10, 27, 44, 61, 95, 146, 197 };
	struct path_sizes long_sizes = get_equal_sizes(LONG_IMAGE_WIDTH, LONG_IMAGE_LINES);
	struct path_sizes sizes = get_equal_sizes(IMAGE_SIZE, IMAGE_SIZE);
	struct ati_image_path long_path = get_path(W218X_JM_CONTROL_JM_CTL_MODE_JPEG_PREVIEW, &long_sizes);
	struct ati_image_path path = get_path(W218X_JM_CONTROL_JM_CTL_MODE_JPEG_PREVIEW, &sizes);
	uint32_t finished = 0;
	uint32_t clean = 0;
	uint32_t restored = 0;
	long_path.source.pitch = long_path.output.pitch = 0;
	build_expected(&sizes);

	for (uint32_t i = 0; i < ARRAY_SIZE(DELAYS_US); i++) {
		ati_image_path_reset();
		ati_image_path_configure(&long_path);
		ati_mm_update(W218X_RTDMA_CNTL, 0, W218X_RTDMA_CNTL_START);
		stopwatch_usleep_wd(DELAYS_US[i]);
		ati_image_jm_reset();
		stopwatch_usleep_wd(INTERRUPTED_US);
		finished += ati_mm_read(W218X_RTDMA_VP_WR_DONE_COUNT);
		ati_image_path_configure(&path);
		run_path();
		clean += is_output_equal(expected_words);
		ati_image_path_reset();
		ati_image_path_configure(&path);
		restored += run_path() && is_output_equal(expected_words);
	}
	test_eq_u32("the interrupted images do not finish", 0, finished);
	test_eq_u32("the next image is damaged", 0, clean);
	test_eq_u32("a reset of the whole path helps", ARRAY_SIZE(DELAYS_US), restored);
}

static void test_zoom_routes(void) {
	test_category("DZ_CHANNEL_SELECT");
	struct path_sizes sizes = get_equal_sizes(IMAGE_SIZE, IMAGE_SIZE);
	struct ati_image_path path = get_path(W218X_JM_CONTROL_JM_CTL_MODE_JPEG_PREVIEW, &sizes);
	build_expected(&sizes);
	ati_image_fill(OUTPUT, PLANES * PLANE_BYTES, ATI_IMAGE_FILL);
	for (uint32_t has_zoom = 0; has_zoom < 2; has_zoom++) {
		uint32_t right_route = has_zoom ? ATI_IMAGE_ZOOM_ROUTE : 0;
		uint32_t failures = 0;
		path.zoom = has_zoom ? W218X_DZ_CNTL_ENABLE : 0;
		for (path.route = 0; path.route < ROUTES; path.route++) {
			ati_image_path_reset();
			ati_image_path_configure(&path);
			ati_mm_update(W218X_RTDMA_CNTL, 0, W218X_RTDMA_CNTL_START);
			stopwatch_usleep_wd(SETTLE_US);
			bool is_right = ati_mm_read(W218X_RTDMA_VP_WR_DONE_COUNT) == 1;
			if (is_right) {
				ati_read_words(OUTPUT, actual_words, MEMORY_WORDS);
				is_right = is_output_equal(expected_words);
				ati_image_fill(OUTPUT, PLANES * PLANE_BYTES, ATI_IMAGE_FILL);
			}
			if (is_right != (path.route == right_route)) {
				printf("# zoom %lu: unexpected result of the route %02lX\n", has_zoom, path.route);
				failures++;
			}
			test_watchdog_reset();
		}
		test_eq_u32(has_zoom ? "one route passes the image through the zoom" : "only route 0 works without the zoom", 0,
			failures);
	}
}

int main(void) {
	test_start("ATI W218x image path: sizes, restarts and routes");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	ati_image_write_noise(SOURCE, source_words, ARRAY_SIZE(source_words));
	test_sizes();
	test_one_line_source();
	test_second_image();
	test_reset_in_image();
	test_zoom_routes();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
