#include <pmb887x.h>
#include <string.h>

#include "ati/image-path/image-path.h"
#include "test.h"

#define SOURCE 0x10C000U
#define PLANE_BYTES 0x400U
#define PLANES 3U
#define SOURCE_BYTES (PLANES * PLANE_BYTES)
#define OUTPUT 0x110000U
#define OUTPUT_BYTES 0x1000U
#define OUTPUT_LINE 64U
#define BLOCK_SIZE 8U
#define LUMA_BLOCKS 4U
#define MCU_BLOCKS 6U
#define MCUS 2U
#define IMAGE_WIDTH (MCUS * ATI_IMAGE_BLOCK)
#define LEVEL_SHIFT 128
#define LEVEL_MASK 0xFFFU
#define BURST_WORDS 4U

struct byte_stream {
	uint32_t size;
	uint32_t bits;
	uint32_t bit_count;
	uint8_t bytes[OUTPUT_BYTES];
};

struct mode_case {
	const char *name;
	uint32_t mode;
	int level_shift;
};

static const struct mode_case MODES[] = {
	{ "MPEG_ENCODE", W218X_JM_CONTROL_JM_CTL_MODE_MPEG_ENCODE, LEVEL_SHIFT },
	{ "MPEG_DIFF_ENCODE", W218X_JM_CONTROL_JM_CTL_MODE_MPEG_DIFF_ENCODE, 0 },
};

static uint8_t source[SOURCE_BYTES] __attribute__((aligned(4)));
static uint32_t output_words[OUTPUT_BYTES / 4];
static struct byte_stream expected;

static uint8_t *get_source_block(uint32_t mcu, uint32_t block, uint32_t *pitch) {
	if (block < LUMA_BLOCKS) {
		*pitch = IMAGE_WIDTH;
		return &source[mcu * ATI_IMAGE_BLOCK + (block / 2) * BLOCK_SIZE * IMAGE_WIDTH + (block % 2) * BLOCK_SIZE];
	}
	*pitch = IMAGE_WIDTH / 2;
	return &source[(block - LUMA_BLOCKS + 1) * PLANE_BYTES + mcu * BLOCK_SIZE];
}

static void fill_block(uint32_t mcu, uint32_t block, uint8_t value) {
	uint32_t pitch;
	uint8_t *pixels = get_source_block(mcu, block, &pitch);
	for (uint32_t y = 0; y < BLOCK_SIZE; y++) {
		for (uint32_t x = 0; x < BLOCK_SIZE; x++)
			pixels[y * pitch + x] = value;
	}
}

static bool run_image(uint32_t control, uint32_t mcus) {
	struct ati_image_path path = {
		.control = control,
		.width = mcus * ATI_IMAGE_BLOCK,
		.lines = ATI_IMAGE_BLOCK,
		.source = {
			.config = W218X_RTDMA_VP_RD_BUF_NUM_OF_PLANES_PLANAR | W218X_RTDMA_VP_RD_BUF_BUF_FORMAT_YUV420,
			.y = SOURCE,
			.u = SOURCE + PLANE_BYTES,
			.v = SOURCE + 2 * PLANE_BYTES,
			.pitch = IMAGE_WIDTH,
			.width = mcus * ATI_IMAGE_BLOCK,
			.lines = ATI_IMAGE_BLOCK,
			.block_width = ATI_IMAGE_BLOCK,
			.block_lines = ATI_IMAGE_BLOCK,
		},
		.output = {
			.config = W218X_RTDMA_VP_WR_BUF_NUM_OF_PLANES_PACKED | W218X_RTDMA_VP_WR_BUF_BUF_FORMAT_YUV420,
			.y = OUTPUT,
			.u = OUTPUT,
			.v = OUTPUT,
			.pitch = 2 * OUTPUT_LINE,
			.width = OUTPUT_LINE,
			.lines = OUTPUT_BYTES / (2 * OUTPUT_LINE),
			.block_width = ATI_IMAGE_BLOCK,
			.block_lines = 1,
		},
	};
	uint32_t elapsed_us;
	ati_write_words(SOURCE, (const uint32_t *) source, SOURCE_BYTES / 4);
	ati_image_path_reset();
	ati_image_fill(OUTPUT, OUTPUT_BYTES, ATI_IMAGE_FILL);
	ati_image_path_configure(&path);
	bool is_finished = ati_image_path_run(&elapsed_us);
	ati_read_words(OUTPUT, output_words, ARRAY_SIZE(output_words));
	test_watchdog_reset();
	return is_finished;
}

static uint32_t count_output_words(void) {
	uint32_t count = ARRAY_SIZE(output_words);
	while (count > 0 && output_words[count - 1] == ATI_IMAGE_FILL)
		count--;
	return count;
}

static int quantize_dc(uint8_t value, int level_shift, uint32_t reciprocal) {
	return (value - level_shift) * (int) (BLOCK_SIZE * reciprocal) / 256;
}

/* A coefficient is a big-endian halfword: the zeros before it in bits 15:12 and its value in bits 11:0. */
static void put_coefficient(struct byte_stream *stream, uint32_t zeros, int value) {
	uint32_t code = (zeros << 12) | ((uint32_t) value & LEVEL_MASK);
	stream->bytes[stream->size++] = code >> 8;
	stream->bytes[stream->size++] = code;
}

static void put_block_end(struct byte_stream *stream) {
	put_coefficient(stream, 0, 0);
}

static bool is_expected_output(void) {
	const uint8_t *actual = (const uint8_t *) output_words;
	uint32_t size = count_output_words() * 4;
	if (size == expected.size && memcmp(actual, expected.bytes, size) == 0)
		return true;
	printf("# %lu bytes, expected %lu\n", size, expected.size);
	for (uint32_t i = 0; i < MIN(MAX(size, expected.size), 48U); i += 4)
		printf("# %02lX: %08lX, expected %08lX\n", i, output_words[i / 4], ((const uint32_t *) expected.bytes)[i / 4]);
	return false;
}

static void test_flat_blocks(const struct mode_case *mode) {
	test_category("Flat blocks: DC coefficient and the end of the block");
	static const uint8_t RECIPROCALS[][2] = { { 1, 255 }, { 16, 32 }, { 100, 7 }, { 255, 64 } };
	printf("# %s\n", mode->name);
	for (uint32_t i = 0; i < ARRAY_SIZE(RECIPROCALS); i++) {
		uint32_t failures = 0;
		ati_image_load_flat_table(ATI_JPEG_TABLE_LUMA, RECIPROCALS[i][0]);
		ati_image_load_flat_table(ATI_JPEG_TABLE_CHROMA, RECIPROCALS[i][1]);
		for (uint32_t first = 0; first < 256; first += 5) {
			expected = (struct byte_stream) { 0 };
			for (uint32_t block = 0; block < MCUS * MCU_BLOCKS; block++) {
				uint8_t value = first + block * 21;
				bool is_chroma = block % MCU_BLOCKS >= LUMA_BLOCKS;
				fill_block(block / MCU_BLOCKS, block % MCU_BLOCKS, value);
				put_coefficient(&expected, 0, quantize_dc(value, mode->level_shift, RECIPROCALS[i][is_chroma]));
				put_block_end(&expected);
			}
			run_image(mode->mode, MCUS);
			failures += !is_expected_output();
		}
		printf("# reciprocals %u and %u\n", RECIPROCALS[i][0], RECIPROCALS[i][1]);
		test_eq_u32("images with another output", 0, failures);
	}
}

static void test_stripes(const struct mode_case *mode) {
	test_category("Stripes: runs of zeros in zigzag order");
	static const struct {
		const char *name;
		bool is_horizontal;
		uint8_t zeros[3];
	} CASES[] = {
		{ "values change along the line", true, { 0, 4, 8 } },
		{ "values change along the column", false, { 1, 6, 10 } },
	};
	static const int LEVELS[] = { -36, -3, -1 };
	printf("# %s\n", mode->name);
	ati_image_load_flat_table(ATI_JPEG_TABLE_LUMA, 16);
	ati_image_load_flat_table(ATI_JPEG_TABLE_CHROMA, 16);
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		for (uint32_t offset = 0; offset < SOURCE_BYTES; offset++) {
			uint32_t pitch = offset < PLANE_BYTES ? IMAGE_WIDTH : IMAGE_WIDTH / 2;
			uint32_t line = offset % PLANE_BYTES / pitch;
			source[offset] = (CASES[i].is_horizontal ? offset : line) % BLOCK_SIZE * 32;
		}
		expected = (struct byte_stream) { 0 };
		for (uint32_t block = 0; block < MCUS * MCU_BLOCKS; block++) {
			put_coefficient(&expected, 0, (112 - mode->level_shift) / 2);
			for (uint32_t level = 0; level < ARRAY_SIZE(LEVELS); level++)
				put_coefficient(&expected, CASES[i].zeros[level], LEVELS[level]);
			put_block_end(&expected);
		}
		expected.size -= expected.size % (BURST_WORDS * 4);
		run_image(mode->mode, MCUS);
		test_check(CASES[i].name, is_expected_output());
	}
}

static void test_unfinished_tail(const struct mode_case *mode) {
	test_category("The end of the output");
	printf("# %s\n", mode->name);
	memset(source, 0, sizeof(source));
	ati_image_load_flat_table(ATI_JPEG_TABLE_LUMA, 16);
	ati_image_load_flat_table(ATI_JPEG_TABLE_CHROMA, 16);
	test_check("the image never finishes", !run_image(mode->mode, 1));
	test_eq_u32("only whole bursts of 4 words reach the memory", BURST_WORDS, count_output_words());
}

static void test_recorded_images(void) {
	test_category("Outputs recorded from the chip");
	static const struct {
		const char *name;
		uint32_t mode;
		uint32_t reciprocal;
		bool is_checkerboard;
		uint32_t words;
		uint32_t hash;
	} CASES[] = {
		{ "MPEG_ENCODE, noise", W218X_JM_CONTROL_JM_CTL_MODE_MPEG_ENCODE, 16, false, 316, 0x355CE8E6 },
		{ "MPEG_ENCODE, noise", W218X_JM_CONTROL_JM_CTL_MODE_MPEG_ENCODE, 255, false, 376, 0xF4AE5FDC },
		{ "MPEG_DIFF_ENCODE, noise", W218X_JM_CONTROL_JM_CTL_MODE_MPEG_DIFF_ENCODE, 32, false, 348, 0x91D13D99 },
		{ "MPEG_ENCODE, noise, few coefficients", W218X_JM_CONTROL_JM_CTL_MODE_MPEG_ENCODE, 2, false, 56, 0xF5CF4AE0 },
		{ "MPEG_ENCODE, checkerboard", W218X_JM_CONTROL_JM_CTL_MODE_MPEG_ENCODE, 1, true, 40, 0x012F9AEA },
		{ "JPEG_ENCODE_DC, noise", W218X_JM_CONTROL_JM_CTL_MODE_JPEG_ENCODE_DC, 16, false, 3, 0x01E60211 },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		ati_image_write_noise(SOURCE, (uint32_t *) source, SOURCE_BYTES / 4);
		for (uint32_t offset = 0; CASES[i].is_checkerboard && offset < SOURCE_BYTES; offset++) {
			uint32_t pitch = offset < PLANE_BYTES ? IMAGE_WIDTH : IMAGE_WIDTH / 2;
			source[offset] = ((offset + offset % PLANE_BYTES / pitch) & 1) * 255;
		}
		ati_image_load_flat_table(ATI_JPEG_TABLE_LUMA, CASES[i].reciprocal);
		ati_image_load_flat_table(ATI_JPEG_TABLE_CHROMA, CASES[i].reciprocal);
		run_image(CASES[i].mode, MCUS);
		uint32_t words = count_output_words();
		uint32_t hash = ati_image_get_hash(output_words, words);
		printf("# reciprocal %lu: %lu, 0x%08lX\n", CASES[i].reciprocal, words, hash);
		test_check(CASES[i].name, words == CASES[i].words && hash == CASES[i].hash);
	}
}

static void put_bits(struct byte_stream *stream, uint32_t value, uint32_t count) {
	while (count-- > 0) {
		stream->bits = (stream->bits << 1) | ((value >> count) & 1);
		if (++stream->bit_count % 8 != 0)
			continue;
		stream->bytes[stream->size++] = stream->bits;
		if ((stream->bits & 0xFF) == 0xFF)
			stream->bytes[stream->size++] = 0;
	}
}

/* The luminance DC code of JPEG Annex K, also for chroma. */
static void put_dc_difference(struct byte_stream *stream, int difference) {
	static const struct {
		uint8_t length;
		uint8_t code;
	} CATEGORIES[] = {
		{ 2, 0 }, { 3, 2 }, { 3, 3 }, { 3, 4 }, { 3, 5 }, { 3, 6 }, { 4, 14 }, { 5, 30 }, { 6, 62 }, { 7, 126 },
	};
	uint32_t magnitude = difference < 0 ? -difference : difference;
	uint32_t category = magnitude == 0 ? 0 : 32 - __builtin_clz(magnitude);
	put_bits(stream, CATEGORIES[category].code, CATEGORIES[category].length);
	put_bits(stream, difference < 0 ? difference + (1 << category) - 1 : difference, category);
}

static void test_dc_scan(void) {
	test_category("JPEG_ENCODE_DC: a JPEG stream of the DC coefficients");
	static const uint8_t STEPS[] = { 0, 1, 7, 21, 90, 128, 201, 255 };
	uint32_t failures = 0;
	ati_image_load_flat_table(ATI_JPEG_TABLE_LUMA, 16);
	ati_image_load_flat_table(ATI_JPEG_TABLE_CHROMA, 32);
	for (uint32_t i = 0; i < ARRAY_SIZE(STEPS); i++) {
		for (uint32_t first = 0; first < 256; first += 51) {
			int previous[PLANES] = { 0 };
			expected = (struct byte_stream) { 0 };
			for (uint32_t block = 0; block < MCUS * MCU_BLOCKS; block++) {
				uint8_t value = first + block * STEPS[i];
				uint32_t mcu_block = block % MCU_BLOCKS;
				uint32_t component = mcu_block < LUMA_BLOCKS ? 0 : mcu_block - LUMA_BLOCKS + 1;
				int coefficient = quantize_dc(value, LEVEL_SHIFT, component == 0 ? 16 : 32);
				fill_block(block / MCU_BLOCKS, mcu_block, value);
				put_dc_difference(&expected, coefficient - previous[component]);
				previous[component] = coefficient;
			}
			while (expected.bit_count % 8 != 0)
				put_bits(&expected, 1, 1);
			while (expected.size % 4 != 0)
				expected.bytes[expected.size++] = 0xFF;
			bool is_finished = run_image(W218X_JM_CONTROL_JM_CTL_MODE_JPEG_ENCODE_DC, MCUS);
			failures += !is_finished || !is_expected_output() || ati_mm_read(W218X_JM_JPEG_CNT) * 4 != expected.size;
		}
	}
	test_eq_u32("images with another stream", 0, failures);
}

int main(void) {
	test_start("ATI W218x image path: coefficients");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	for (uint32_t i = 0; i < ARRAY_SIZE(MODES); i++) {
		test_flat_blocks(&MODES[i]);
		test_stripes(&MODES[i]);
		test_unfinished_tail(&MODES[i]);
	}
	test_dc_scan();
	test_recorded_images();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
