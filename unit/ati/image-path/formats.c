#include <pmb887x.h>

#include "ati/image-path/image-path.h"
#include "ati/image-path/reference.h"
#include "test.h"

#define SOURCE 0x10C000U
#define SOURCE_PLANE_BYTES 0x1000U
#define SOURCE_POINTER 0x200U
#define SOURCE_BYTES (3 * SOURCE_PLANE_BYTES)
#define OUTPUT 0x110000U
#define OUTPUT_PLANE_BYTES 0x1000U
#define OUTPUT_POINTER 0x800U
#define OUTPUT_BYTES (3 * OUTPUT_PLANE_BYTES)
#define IMAGE_WIDTH 32U
#define IMAGE_LINES 48U
#define OUTPUT_PITCH 40U
#define PACKED_SOURCE_LINES 64U
#define FLIPPED_SOURCE_SHIFT 0x600U
#define SOURCE_PITCH 32U
#define PLANES(value) ((value) << W218X_RTDMA_VP_WR_BUF_NUM_OF_PLANES_SHIFT)
#define FORMAT(value) ((value) << W218X_RTDMA_VP_WR_BUF_BUF_FORMAT_SHIFT)
#define FLIP(value) ((value) << W218X_RTDMA_VP_WR_BUF_FLIP_SHIFT)
#define YUV420_PLANAR (W218X_RTDMA_VP_WR_BUF_NUM_OF_PLANES_PLANAR | W218X_RTDMA_VP_WR_BUF_BUF_FORMAT_YUV420)
#define YUV422_TO_YUV420 (W218X_JM_CONTROL_JM_CTL_INPUT_FMT_YUV422 | W218X_JM_CONTROL_JM_CTL_FMT_CONV_YUV420)
#define DONE_STATUS (W218X_RTDMA_VP_WR_STA_ACK_INT_STA | W218X_RTDMA_VP_WR_STA_ACK_BUF0_STA | \
	W218X_RTDMA_VP_WR_STA_ACK_IDLE | W218X_RTDMA_VP_WR_STA_ACK_BUF_DONE | \
	(1U << W218X_RTDMA_VP_WR_STA_ACK_FRAME_COUNT_SHIFT))

static uint32_t source_words[SOURCE_BYTES / 4];
static uint32_t expected_words[OUTPUT_BYTES / 4];
static uint32_t actual_words[OUTPUT_BYTES / 4];

static const struct reference_memory SOURCE_MEMORY = {
	.base = SOURCE, .size = SOURCE_BYTES, .bytes = (uint8_t *) source_words,
};
static struct reference_memory expected_memory = {
	.base = OUTPUT, .size = OUTPUT_BYTES, .bytes = (uint8_t *) expected_words,
};

static struct ati_image_path get_copy(uint32_t source_config, uint32_t output_config) {
	return (struct ati_image_path) {
		.control = W218X_JM_CONTROL_JM_CTL_MODE_JPEG_PREVIEW,
		.width = IMAGE_WIDTH,
		.lines = IMAGE_LINES,
		.source = {
			.config = source_config,
			.y = SOURCE + SOURCE_POINTER,
			.u = SOURCE + SOURCE_PLANE_BYTES + SOURCE_POINTER,
			.v = SOURCE + 2 * SOURCE_PLANE_BYTES + SOURCE_POINTER,
			.pitch = SOURCE_PITCH,
			.width = IMAGE_WIDTH,
			.lines = IMAGE_LINES,
			.block_width = ATI_IMAGE_BLOCK,
			.block_lines = ATI_IMAGE_BLOCK,
		},
		.output = {
			.config = output_config,
			.y = OUTPUT + OUTPUT_POINTER,
			.u = OUTPUT + OUTPUT_PLANE_BYTES + OUTPUT_POINTER,
			.v = OUTPUT + 2 * OUTPUT_PLANE_BYTES + OUTPUT_POINTER,
			.pitch = OUTPUT_PITCH,
			.width = IMAGE_WIDTH,
			.lines = IMAGE_LINES,
			.block_width = ATI_IMAGE_BLOCK,
			.block_lines = ATI_IMAGE_BLOCK,
		},
	};
}

static bool start_path(const struct ati_image_path *path) {
	uint32_t elapsed_us;
	ati_image_path_reset();
	ati_image_fill(OUTPUT, OUTPUT_BYTES, ATI_IMAGE_FILL);
	ati_image_path_configure(path);
	return ati_image_path_run(&elapsed_us);
}

static void check_copy(const char *name, uint32_t variant, const struct ati_image_path *path) {
	for (uint32_t i = 0; i < ARRAY_SIZE(expected_words); i++)
		expected_words[i] = ATI_IMAGE_FILL;
	reference_copy(path, &SOURCE_MEMORY, &expected_memory);

	bool is_finished = start_path(path);
	ati_read_words(OUTPUT, actual_words, ARRAY_SIZE(actual_words));
	uint32_t mismatches = 0;
	uint32_t first_mismatch = 0;
	for (uint32_t i = ARRAY_SIZE(actual_words); i-- > 0;) {
		if (actual_words[i] == expected_words[i])
			continue;
		mismatches++;
		first_mismatch = i;
	}
	if (mismatches != 0) {
		printf("# %s 0x%lX: %lu words differ, first at 0x%lX: expected 0x%08lX, got 0x%08lX\n", name, variant,
			mismatches, OUTPUT + first_mismatch * 4, expected_words[first_mismatch], actual_words[first_mismatch]);
	}
	uint32_t status = ati_mm_read(W218X_RTDMA_VP_WR_STA_ACK);
	test_check(name, is_finished && status == DONE_STATUS && mismatches == 0);
}

static void test_output_layouts(void) {
	test_category("Output layouts");
	static const char *const NAMES[] = {
		"packed output", "semi-planar output", "planar output", "planes 3 are planar",
	};
	for (uint32_t planes = 0; planes < 4; planes++) {
		for (uint32_t format = 0; format < 4; format++) {
			for (uint32_t options = 0; options < 4; options++) {
				struct ati_image_path path = get_copy(YUV420_PLANAR, PLANES(planes) | FORMAT(format));
				path.output_options = options;
				if (planes == 0)
					path.output.pitch = 2 * OUTPUT_PITCH;
				check_copy(NAMES[planes], (format << 4) | options, &path);
			}
		}
	}
}

/* The source must hold whole MCUs of the stream: the chip starts another image with the bytes that are left. */
static void test_source_layouts(void) {
	test_category("Source layouts");
	static const char *const NAMES[] = {
		"packed source", "semi-planar source", "planar source", "planes 3 are planar",
	};
	for (uint32_t planes = 0; planes < 4; planes++) {
		for (uint32_t format = 0; format < 4; format++) {
			struct ati_image_path path = get_copy(PLANES(planes) | FORMAT(format), YUV420_PLANAR);
			if (planes == 0) {
				path.source.pitch = 2 * SOURCE_PITCH;
				path.lines = path.output.lines = PACKED_SOURCE_LINES;
			}
			bool is_yuv420 = planes == 0 || (format & 1) != 0;
			if (!is_yuv420)
				path.control |= YUV422_TO_YUV420;
			check_copy(NAMES[planes], format, &path);
		}
	}
	struct ati_image_path path = get_copy(PLANES(0) | FORMAT(0), YUV420_PLANAR);
	path.source.pitch = 2 * SOURCE_PITCH;
	path.control |= YUV422_TO_YUV420;
	check_copy("packed 4:2:2 source", 0, &path);
}

static void test_flips(void) {
	test_category("Mirror and flip of the output");
	static const char *const NAMES[] = { "packed output", "semi-planar output", "planar output" };
	for (uint32_t planes = 0; planes < ARRAY_SIZE(NAMES); planes++) {
		for (uint32_t flip = 0; flip < 16; flip++) {
			uint32_t mirror = (flip & 1) != 0 ? W218X_RTDMA_VP_WR_BUF_MIRROR : 0;
			uint32_t config = PLANES(planes) | FORMAT(1) | FLIP(flip >> 1) | mirror;
			struct ati_image_path path = get_copy(YUV420_PLANAR, config);
			path.output_options = W218X_JM_OUTPUT_CNTL_NV12;
			if (planes == 0) {
				path.output.y = OUTPUT + OUTPUT_BYTES / 2;
				path.output.pitch = 2 * OUTPUT_PITCH;
			}
			check_copy(NAMES[planes], flip, &path);
		}
		for (uint32_t format = 0; format < 4; format++) {
			uint32_t config = PLANES(planes) | FORMAT(format) | W218X_RTDMA_VP_WR_BUF_MIRROR;
			struct ati_image_path path = get_copy(YUV420_PLANAR, config);
			path.output.pitch = planes == 0 ? 2 * OUTPUT_PITCH : OUTPUT_PITCH;
			check_copy("mirrored words follow the format", (planes << 4) | format, &path);
		}
	}
}

static void test_source_flips(void) {
	test_category("Mirror and flip of the source");
	for (uint32_t planes = 1; planes < 3; planes++) {
		for (uint32_t flip = 0; flip < 4; flip++) {
			uint32_t bits = ((flip & 1) != 0 ? W218X_RTDMA_VP_RD_BUF_MIRROR : 0) |
				((flip & 2) != 0 ? W218X_RTDMA_VP_RD_BUF_FLIP_VERTICAL : 0);
			struct ati_image_path path = get_copy(PLANES(planes) | FORMAT(1) | bits, YUV420_PLANAR);
			path.source.y += FLIPPED_SOURCE_SHIFT;
			path.source.u += FLIPPED_SOURCE_SHIFT;
			path.source.v += FLIPPED_SOURCE_SHIFT;
			check_copy(planes == 1 ? "semi-planar source" : "planar source", flip, &path);
		}
	}
}

static void test_alignment(void) {
	test_category("Pointer alignment");
	for (uint32_t offset = 1; offset < 8; offset++) {
		struct ati_image_path path = get_copy(YUV420_PLANAR, YUV420_PLANAR);
		path.output.y += offset;
		path.output.u += offset;
		path.output.v += offset;
		check_copy("the output pointers drop bits 1:0", offset, &path);
		path = get_copy(YUV420_PLANAR, YUV420_PLANAR);
		path.source.y += offset;
		path.source.u += offset;
		path.source.v += offset;
		check_copy("the source pointers drop bits 1:0", offset, &path);
	}
}

int main(void) {
	test_start("ATI W218x image path: memory layouts");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	ati_image_write_noise(SOURCE, source_words, ARRAY_SIZE(source_words));
	test_output_layouts();
	test_source_layouts();
	test_flips();
	test_source_flips();
	test_alignment();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
