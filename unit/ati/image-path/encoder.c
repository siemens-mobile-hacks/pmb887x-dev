#include <pmb887x.h>

#include "ati/image-path/image-path.h"
#include "test.h"

#define SOURCE 0x10C000U
#define SOURCE_PLANE_BYTES 0x800U
#define SOURCE_BYTES (3 * SOURCE_PLANE_BYTES)
#define OUTPUT 0x110000U
#define OUTPUT_BYTES 0x2000U
#define OUTPUT_LINE 64U
#define FLAT_GREY 0x80808080U
#define COLUMN_STRIPES 0xFF00FF00U
#define RECIPROCAL_MAX 255U
#define LONG_LEVELS_BYTES 2800U
#define LONG_LEVELS_HASH 0x06DC181CU
#define FLAT_BLOCK_CODE 0x0AU
#define FLAT_BLOCK_BITS 6U
#define MCU_BLOCKS 6U
#define RESTART_UNIT_MCUS 4U
#define MARKER_PREFIX 0xFFU
#define MARKER_RESTART 0xD0U
#define MARKER_END 0xD9U
#define NOISE_MCUS 6U
#define NOISE_WIDTH (NOISE_MCUS * ATI_IMAGE_BLOCK)
#define YUV420_PLANAR (W218X_RTDMA_VP_RD_BUF_NUM_OF_PLANES_PLANAR | W218X_RTDMA_VP_RD_BUF_BUF_FORMAT_YUV420)

struct byte_stream {
	uint32_t size;
	uint8_t bytes[OUTPUT_BYTES];
};

static uint32_t source_words[SOURCE_BYTES / 4];
static uint32_t output_words[OUTPUT_BYTES / 4];
static struct byte_stream expected;

/* Returns the size of the stream in bytes, 0 when the encoder did not finish or the stream is too long. */
static uint32_t encode(
	uint32_t mcus_per_line,
	uint32_t mcu_lines,
	uint32_t source_pitch,
	uint32_t options,
	uint32_t image_type
) {
	struct ati_image_path path = {
		.control = W218X_JM_CONTROL_JM_CTL_MODE_JPEG_ENCODE | options,
		.width = mcus_per_line * ATI_IMAGE_BLOCK,
		.lines = mcu_lines * ATI_IMAGE_BLOCK,
		.image_type = image_type << W218X_JM_IMAGE_CNTRL_UNK28_SHIFT,
		.source = {
			.config = YUV420_PLANAR,
			.y = SOURCE,
			.u = SOURCE + SOURCE_PLANE_BYTES,
			.v = SOURCE + 2 * SOURCE_PLANE_BYTES,
			.pitch = source_pitch,
			.width = mcus_per_line * ATI_IMAGE_BLOCK,
			.lines = mcu_lines * ATI_IMAGE_BLOCK,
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
	ati_image_path_reset();
	ati_image_fill(OUTPUT, OUTPUT_BYTES, ATI_IMAGE_FILL);
	ati_image_path_configure(&path);
	if (!ati_image_path_run(&elapsed_us))
		return 0;
	ati_read_words(OUTPUT, output_words, ARRAY_SIZE(output_words));
	uint32_t size = ati_mm_read(W218X_JM_JPEG_CNT) * 4;
	return size < OUTPUT_BYTES ? size : 0;
}

static bool is_same_output(uint32_t size, uint32_t hash) {
	return ati_image_get_hash(output_words, size / 4) == hash;
}

static void put_byte(struct byte_stream *stream, uint8_t value) {
	stream->bytes[stream->size++] = value;
}

/* Every block of a flat image is the same code: no DC difference and the end of the block. */
static void put_flat_blocks(struct byte_stream *stream, uint32_t blocks) {
	uint32_t bits = 0;
	uint32_t bit_count = 0;
	for (uint32_t i = 0; i < blocks; i++) {
		bits = (bits << FLAT_BLOCK_BITS) | FLAT_BLOCK_CODE;
		bit_count += FLAT_BLOCK_BITS;
		while (bit_count >= 8) {
			bit_count -= 8;
			put_byte(stream, bits >> bit_count);
		}
	}
	if (bit_count > 0)
		put_byte(stream, (bits << (8 - bit_count)) | (0xFF >> bit_count));
}

static void build_flat_stream(struct byte_stream *stream, uint32_t mcus, uint32_t restart, bool has_end) {
	uint32_t interval = restart > 0 ? restart * RESTART_UNIT_MCUS : mcus;
	uint32_t marker = 0;
	stream->size = 0;
	for (uint32_t done = 0; done < mcus; done += interval) {
		if (done > 0) {
			put_byte(stream, MARKER_PREFIX);
			put_byte(stream, MARKER_RESTART | (marker++ % 8));
		}
		put_flat_blocks(stream, MIN(interval, mcus - done) * MCU_BLOCKS);
	}
	while ((stream->size + (has_end ? 2 : 0)) % 4 != 0)
		put_byte(stream, 0xFF);
	if (has_end) {
		put_byte(stream, MARKER_PREFIX);
		put_byte(stream, MARKER_END);
	}
}

static void check_flat_stream(const char *name, uint32_t size) {
	const uint8_t *actual = (const uint8_t *) output_words;
	uint32_t mismatches = 0;
	for (uint32_t i = 0; i < expected.size; i++) {
		if (actual[i] == expected.bytes[i])
			continue;
		if (mismatches++ == 0)
			printf("# byte %lu: expected %02X, got %02X\n", i, expected.bytes[i], actual[i]);
	}
	if (size != expected.size)
		printf("# expected %lu bytes, got %lu\n", expected.size, size);
	test_check(name, size == expected.size && mismatches == 0 && output_words[size / 4] == ATI_IMAGE_FILL);
}

static void test_restart_markers(void) {
	test_category("Restart markers and the end marker of a flat image");
	static const uint32_t SIZES[][2] = { { 1, 1 }, { 4, 1 }, { 5, 1 }, { 40, 1 }, { 2, 23 }, { 11, 9 } };
	ati_image_fill(SOURCE, SOURCE_BYTES, FLAT_GREY);
	for (uint32_t i = 0; i < ARRAY_SIZE(SIZES); i++) {
		for (uint32_t restart = 0; restart < 8; restart++) {
			for (uint32_t end = 0; end < 2; end++) {
				uint32_t options = (restart << W218X_JM_CONTROL_JM_CTL_RESTART_FREQ_SHIFT) |
					(end == 1 ? W218X_JM_CONTROL_JM_CTL_ENABLE_EOI : 0);
				uint32_t size = encode(SIZES[i][0], SIZES[i][1], 0, options, 0);
				build_flat_stream(&expected, SIZES[i][0] * SIZES[i][1], restart, end == 1);
				check_flat_stream("a marker follows every 4 * RESTART_FREQ MCUs", size);
			}
		}
	}
}

static void test_noise(void) {
	test_category("Noise, streams recorded from the chip");
	static const struct {
		uint32_t luma;
		uint32_t chroma;
		uint32_t size;
		uint32_t hash;
	} CASES[] = {
		{ 0, 0, 32, 0x6E7E4320 },
		{ 1, 1, 32, 0x6E7E4320 },
		{ 16, 32, 1512, 0x4CF18CA9 },
		{ 128, 64, 2780, 0x66A8506A },
		{ 255, 255, 3644, 0xD14DFD7C },
	};
	ati_image_write_noise(SOURCE, source_words, ARRAY_SIZE(source_words));
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		ati_image_load_flat_table(ATI_JPEG_TABLE_LUMA, CASES[i].luma);
		ati_image_load_flat_table(ATI_JPEG_TABLE_CHROMA, CASES[i].chroma);
		uint32_t size = encode(NOISE_MCUS, 1, NOISE_WIDTH, W218X_JM_CONTROL_JM_CTL_ENABLE_EOI, 0);
		uint32_t hash = ati_image_get_hash(output_words, size / 4);
		printf("# reciprocals %lu and %lu: { %lu, 0x%08lX }\n", CASES[i].luma, CASES[i].chroma, size, hash);
		test_check("the stream has the size and hash of the chip", size == CASES[i].size && hash == CASES[i].hash);
	}
}

/* The stripes leave a coefficient that gives AC levels of 11 bits, one more than the code tables have. */
static void test_long_levels(void) {
	test_category("MMREG_C3C.DCT_BYPASS with levels of 11 bits");
	ati_image_load_flat_table(ATI_JPEG_TABLE_LUMA, RECIPROCAL_MAX);
	ati_image_load_flat_table(ATI_JPEG_TABLE_CHROMA, RECIPROCAL_MAX);
	ati_image_fill(SOURCE, SOURCE_BYTES, COLUMN_STRIPES);
	test_check("the image before finishes", encode(NOISE_MCUS, 1, NOISE_WIDTH, 0, 0) != 0);
	ati_image_write_noise(SOURCE, source_words, ARRAY_SIZE(source_words));
	ati_mm_write(W218X_MMREG_C3C, W218X_MMREG_C3C_DCT_BYPASS);
	uint32_t size = encode(NOISE_MCUS, 1, NOISE_WIDTH, W218X_JM_CONTROL_JM_CTL_ENABLE_EOI, 0);
	ati_mm_write(W218X_MMREG_C3C, 0);
	uint32_t hash = ati_image_get_hash(output_words, size / 4);
	printf("# { %lu, 0x%08lX }\n", size, hash);
	test_check("the stream has the size and hash of the chip", size == LONG_LEVELS_BYTES && hash == LONG_LEVELS_HASH);
}

static void test_options(void) {
	test_category("Options");
	ati_image_load_flat_table(ATI_JPEG_TABLE_LUMA, 16);
	ati_image_load_flat_table(ATI_JPEG_TABLE_CHROMA, 32);
	uint32_t size = encode(NOISE_MCUS, 1, NOISE_WIDTH, W218X_JM_CONTROL_JM_CTL_ENABLE_EOI, 0);
	uint32_t hash = ati_image_get_hash(output_words, size / 4);
	if (!test_check("the reference stream finishes", size != 0))
		return;
	for (uint32_t type = 1; type < 8; type++) {
		uint32_t typed_size = encode(NOISE_MCUS, 1, NOISE_WIDTH, W218X_JM_CONTROL_JM_CTL_ENABLE_EOI, type);
		test_check("JM_IMAGE_CNTRL.UNK28 does not change the stream", typed_size == size && is_same_output(size, hash));
	}
	for (uint32_t table = 1; table < 4; table++) {
		uint32_t selected_size = encode(NOISE_MCUS, 1, NOISE_WIDTH, W218X_JM_CONTROL_JM_CTL_ENABLE_EOI |
			(table << W218X_JM_CONTROL_JM_QTABLE_SELECT_SHIFT), 0);
		test_check("JM_QTABLE_SELECT does not change the stream", selected_size == size && is_same_output(size, hash));
	}
	uint32_t swapped_size = encode(NOISE_MCUS, 1, NOISE_WIDTH, W218X_JM_CONTROL_JM_CTL_ENABLE_EOI |
		W218X_JM_CONTROL_JM_CTL_BIGENDIAN, 0);
	for (uint32_t i = 0; i < swapped_size / 4; i++)
		output_words[i] = __builtin_bswap32(output_words[i]);
	test_check("JM_CTL_BIGENDIAN swaps the bytes of every word", swapped_size == size && is_same_output(size, hash));
}

int main(void) {
	test_start("ATI W218x image path: JPEG encoder options");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	ati_image_load_flat_table(ATI_JPEG_TABLE_LUMA, 16);
	ati_image_load_flat_table(ATI_JPEG_TABLE_CHROMA, 32);
	test_restart_markers();
	test_noise();
	test_long_levels();
	test_options();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
