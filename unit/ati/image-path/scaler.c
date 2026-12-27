#include <pmb887x.h>

#include "ati/image-path/image-path.h"
#include "test.h"

#define SOURCE 0x10C000U
#define SOURCE_PLANE_BYTES 0x800U
#define SOURCE_BYTES (3 * SOURCE_PLANE_BYTES)
#define OUTPUT 0x110000U
#define OUTPUT_PLANE_BYTES 0x800U
#define OUTPUT_BYTES (3 * OUTPUT_PLANE_BYTES)
#define IMAGE_WIDTH 48U
#define IMAGE_LINES 32U
#define MAX_PIXELS (IMAGE_WIDTH * IMAGE_LINES)
#define ZOOM_UNIT 16U
#define WEIGHT_SHIFT 7U
#define TAPS 4U
#define SCALE_TAPS 5U
#define CHROMA_WORD 4U
#define YUV420_PLANAR (W218X_RTDMA_VP_WR_BUF_NUM_OF_PLANES_PLANAR | W218X_RTDMA_VP_WR_BUF_BUF_FORMAT_YUV420)
#define YUV422_PLANAR (W218X_RTDMA_VP_WR_BUF_NUM_OF_PLANES_PLANAR | W218X_RTDMA_VP_WR_BUF_BUF_FORMAT_YUV422)
#define VIDEO_OUTPUT ((1U << W218X_RTDMA_VP_WR_BUF_NUM_OF_BUF_SHIFT) | \
	W218X_RTDMA_VP_WR_BUF_NUM_OF_PLANES_SEMI_PLANAR | \
	W218X_RTDMA_VP_WR_BUF_BUF_FORMAT_YUV420 | W218X_RTDMA_VP_WR_BUF_SKIP_BUSY | \
	((BIT(2) | BIT(3)) << W218X_RTDMA_VP_WR_BUF_BUSY_INIT_SHIFT))

struct scaler_case {
	uint32_t zoom_input;
	uint32_t zoom_mode;
	bool has_vertical_filter;
	bool is_yuv422;
	uint32_t scale_shift;
	bool has_nv12_output;
};

struct plane {
	uint32_t width;
	uint32_t lines;
	uint8_t pixels[MAX_PIXELS];
};

/* Weights in 1/128 of the pixels -1, 0, 1 and 2 for the positions n/16; positions above 8 mirror the table. */
static const int8_t SHARP_WEIGHTS[ZOOM_UNIT / 2 + 1][TAPS] = {
	{ 0, 127, 0, 0 },
	{ -2, 123, 8, -1 },
	{ -4, 117, 17, -3 },
	{ -6, 111, 26, -4 },
	{ -7, 104, 35, -5 },
	{ -8, 97, 44, -6 },
	{ -8, 89, 53, -7 },
	{ -8, 80, 62, -7 },
	{ -8, 71, 71, -8 },
};

static uint32_t source_words[SOURCE_BYTES / 4];
static struct plane input;
static struct plane enlarged;

static void get_zoom_weights(uint32_t mode, bool is_chroma, uint32_t position, int weights[TAPS]) {
	bool is_sharp = mode == W218X_DZ_CNTL_MODE_SHARP || (mode == W218X_DZ_CNTL_MODE_SHARP_LUMA && !is_chroma);
	if (is_sharp) {
		bool is_mirrored = position > ZOOM_UNIT / 2;
		const int8_t *row = SHARP_WEIGHTS[is_mirrored ? ZOOM_UNIT - position : position];
		for (uint32_t tap = 0; tap < TAPS; tap++)
			weights[tap] = row[is_mirrored ? TAPS - 1 - tap : tap];
		if (is_chroma)
			weights[0] = weights[TAPS - 1] = 0;
		return;
	}
	int right = mode == W218X_DZ_CNTL_MODE_REPEAT ? 0 : 8 * position;
	weights[0] = 0;
	weights[1] = 127 - right;
	weights[2] = right;
	weights[3] = 0;
}

/* The line is fetched in words: beyond its last word that word repeats. */
static uint32_t clamp_zoom_column(int column, uint32_t width) {
	uint32_t fetched = (width + 3) & ~3U;
	if (column < 0)
		return 0;
	if ((uint32_t) column < fetched)
		return column;
	return fetched - 4 + column % 4;
}

static uint8_t zoom_pixel(
	const struct scaler_case *test,
	bool is_chroma,
	const uint8_t *line,
	uint32_t width,
	uint32_t x
) {
	int weights[TAPS];
	int column = x * test->zoom_input / ZOOM_UNIT;
	int sum = 1 << (WEIGHT_SHIFT - 1);
	if (test->zoom_input == ZOOM_UNIT)
		return line[x];
	get_zoom_weights(test->zoom_mode, is_chroma, x * test->zoom_input % ZOOM_UNIT, weights);
	for (uint32_t tap = 0; tap < TAPS; tap++)
		sum += weights[tap] * line[clamp_zoom_column(column - 1 + (int) tap, width)];
	return MIN(MAX(sum >> WEIGHT_SHIFT, 0), 255);
}

static void zoom_plane(
	const struct scaler_case *test,
	bool is_chroma,
	const uint8_t *source,
	uint32_t pitch,
	struct plane *out
) {
	uint32_t width = out->width * test->zoom_input / ZOOM_UNIT;
	uint32_t lines = out->lines * test->zoom_input / ZOOM_UNIT;
	bool is_interpolated = test->has_vertical_filter && test->zoom_input != ZOOM_UNIT;
	for (uint32_t y = 0; y < out->lines; y++) {
		uint32_t top = y * test->zoom_input / ZOOM_UNIT;
		uint32_t bottom = MIN(top + 1, lines - 1);
		uint32_t weight = is_interpolated ? 8 * (y * test->zoom_input % ZOOM_UNIT) : 0;
		for (uint32_t x = 0; x < out->width; x++) {
			uint32_t upper = zoom_pixel(test, is_chroma, &source[top * pitch], width, x);
			uint32_t lower = zoom_pixel(test, is_chroma, &source[bottom * pitch], width, x);
			out->pixels[y * out->width + x] = (upper * (128 - weight) + lower * weight) >> WEIGHT_SHIFT;
		}
	}
}

/*
 * Without an enlargement a 4:2:0 line is the average of two 4:2:2 lines. The zoom hands its lines over in another
 * order: each half of an 8 pixel wide block line is the average of both halves of one 4:2:2 line.
 */
static void convert_chroma(const struct plane *in, bool is_enlarged, struct plane *out) {
	for (uint32_t y = 0; y < out->lines; y++) {
		for (uint32_t x = 0; x < out->width; x++) {
			uint32_t first = 2 * y * in->width + x;
			uint32_t second = first + in->width;
			if (is_enlarged) {
				uint32_t is_right_half = (x / CHROMA_WORD) % 2;
				first = (2 * y + is_right_half) * in->width + x - is_right_half * CHROMA_WORD;
				second = first + CHROMA_WORD;
			}
			out->pixels[y * out->width + x] = (in->pixels[first] + in->pixels[second]) / 2;
		}
	}
}

static uint32_t get_scale_weight(uint32_t shift, bool is_chroma, uint32_t tap) {
	static const uint8_t HALF[SCALE_TAPS] = { 1, 2, 1, 0, 0 };
	static const uint8_t LUMA[SCALE_TAPS] = { 1, 2, 2, 2, 1 };
	static const uint8_t CHROMA[SCALE_TAPS] = { 1, 1, 1, 1, 0 };
	if (shift == 1)
		return HALF[tap];
	return is_chroma ? CHROMA[tap] : LUMA[tap];
}

/* The scale 1/8 keeps every second pixel and line of the scale 1/4. */
static uint8_t scale_pixel(const struct plane *in, uint32_t shift, bool is_chroma, uint32_t x, uint32_t y) {
	uint32_t step = 1U << shift;
	uint32_t skipped = shift == 3 ? step / 2 : 0;
	uint32_t left_edge = shift == 1 ? 1 : 0;
	uint32_t sum = 0;
	uint32_t total = 0;
	if (shift == 0)
		return in->pixels[y * in->width + x];
	for (uint32_t line = y * step + skipped; line < (y + 1) * step; line++) {
		for (uint32_t tap = 0; tap < SCALE_TAPS; tap++) {
			int column = (int) (x * step + skipped + tap) - 1;
			uint32_t weight = get_scale_weight(shift, is_chroma, tap);
			uint32_t position = column < 0 ? left_edge : MIN((uint32_t) column, in->width - 1);
			sum += weight * in->pixels[line * in->width + position];
			total += weight;
		}
	}
	return (sum + total / 2) / total;
}

static struct ati_image_path get_path(const struct scaler_case *test) {
	uint32_t zoom = (test->zoom_input % ZOOM_UNIT) << W218X_DZ_CNTL_ZOOM_SHIFT;
	return (struct ati_image_path) {
		.control = W218X_JM_CONTROL_JM_CTL_MODE_JPEG_PREVIEW |
			(test->scale_shift << W218X_JM_CONTROL_JM_DECODE_SCALE_SHIFT) |
			(test->is_yuv422 ? W218X_JM_CONTROL_JM_CTL_INPUT_FMT_YUV422 | W218X_JM_CONTROL_JM_CTL_FMT_CONV_YUV420 : 0),
		.width = IMAGE_WIDTH,
		.lines = IMAGE_LINES,
		.output_options = test->has_nv12_output ? W218X_JM_OUTPUT_CNTL_NV12 : 0,
		.zoom = W218X_DZ_CNTL_ENABLE | zoom | test->zoom_mode |
			(test->has_vertical_filter ? W218X_DZ_CNTL_V_FILTER : 0),
		.route = ATI_IMAGE_ZOOM_ROUTE,
		.source = {
			.config = test->is_yuv422 ? YUV422_PLANAR : YUV420_PLANAR,
			.y = SOURCE,
			.u = SOURCE + SOURCE_PLANE_BYTES,
			.v = SOURCE + 2 * SOURCE_PLANE_BYTES,
			.pitch = IMAGE_WIDTH,
			.width = IMAGE_WIDTH * test->zoom_input / ZOOM_UNIT,
			.lines = IMAGE_LINES * test->zoom_input / ZOOM_UNIT,
			.block_width = test->zoom_input,
			.block_lines = test->zoom_input,
		},
		.output = {
			.config = test->has_nv12_output ? VIDEO_OUTPUT : YUV420_PLANAR,
			.y = OUTPUT,
			.u = OUTPUT + OUTPUT_PLANE_BYTES,
			.v = OUTPUT + 2 * OUTPUT_PLANE_BYTES,
			.pitch = IMAGE_WIDTH,
			.width = IMAGE_WIDTH >> test->scale_shift,
			.lines = IMAGE_LINES >> test->scale_shift,
			.block_width = ATI_IMAGE_BLOCK >> test->scale_shift,
			.block_lines = ATI_IMAGE_BLOCK >> test->scale_shift,
		},
	};
}

static uint8_t read_output_byte(uint32_t address) {
	return ati_read(address & ~3U) >> (8 * (address & 3U));
}

/* An NV12 output has one chroma plane at the U pointer with U in the even and V in the odd bytes. */
static uint8_t read_output(const struct scaler_case *test, uint32_t index, uint32_t x, uint32_t y) {
	bool is_chroma = index > 0;
	if (is_chroma && test->has_nv12_output)
		return read_output_byte(OUTPUT + OUTPUT_PLANE_BYTES + y * IMAGE_WIDTH + 2 * x + index - 1);
	return read_output_byte(OUTPUT + index * OUTPUT_PLANE_BYTES + y * (is_chroma ? IMAGE_WIDTH / 2 : IMAGE_WIDTH) + x);
}

static uint32_t count_mismatches(const struct scaler_case *test, uint32_t index) {
	bool is_chroma = index > 0;
	uint32_t pitch = is_chroma ? IMAGE_WIDTH / 2 : IMAGE_WIDTH;
	const uint8_t *source = (const uint8_t *) source_words + index * SOURCE_PLANE_BYTES;
	const struct plane *scaler_input = &enlarged;
	enlarged.width = pitch;
	enlarged.lines = is_chroma && !test->is_yuv422 ? IMAGE_LINES / 2 : IMAGE_LINES;
	zoom_plane(test, is_chroma, source, pitch, &enlarged);
	if (is_chroma && test->is_yuv422) {
		input.width = pitch;
		input.lines = IMAGE_LINES / 2;
		convert_chroma(&enlarged, test->zoom_input != ZOOM_UNIT, &input);
		scaler_input = &input;
	}

	uint32_t mismatches = 0;
	uint32_t width = scaler_input->width >> test->scale_shift;
	uint32_t lines = scaler_input->lines >> test->scale_shift;
	for (uint32_t y = 0; y < lines; y++) {
		for (uint32_t x = 0; x < width; x++) {
			uint8_t value = scale_pixel(scaler_input, test->scale_shift, is_chroma, x, y);
			uint8_t got = read_output(test, index, x, y);
			if (value == got)
				continue;
			if (mismatches == 0)
				printf("# plane %lu, x %lu, y %lu: expected %u, got %u\n", index, x, y, value, got);
			mismatches++;
		}
	}
	return mismatches;
}

static void check_case(const char *name, const struct scaler_case *test) {
	struct ati_image_path path = get_path(test);
	uint32_t elapsed_us;
	/* An odd block has no whole chroma block. */
	uint32_t planes = test->zoom_input % 2 == 0 ? 3 : 1;
	uint32_t mismatches = 0;
	ati_image_path_reset();
	ati_image_fill(OUTPUT, OUTPUT_BYTES, ATI_IMAGE_FILL);
	ati_image_path_configure(&path);
	bool is_finished = ati_image_path_run(&elapsed_us);
	for (uint32_t plane = 0; plane < planes; plane++)
		mismatches += count_mismatches(test, plane);
	if (mismatches != 0) {
		printf("# zoom %lu, mode %lX, vertical %u, 4:2:2 %u, scale 1/%u: %lu pixels differ\n", test->zoom_input,
			test->zoom_mode, test->has_vertical_filter, test->is_yuv422, 1U << test->scale_shift, mismatches);
	}
	test_check(name, is_finished && mismatches == 0);
}

static void test_scale(void) {
	test_category("Scale");
	static const char *const NAMES[] = { "1/1", "1/2", "1/4", "1/8" };
	for (uint32_t shift = 0; shift < ARRAY_SIZE(NAMES); shift++) {
		for (uint32_t format = 0; format < 2; format++) {
			struct scaler_case test = { .zoom_input = ZOOM_UNIT, .is_yuv422 = format == 1, .scale_shift = shift };
			check_case(NAMES[shift], &test);
		}
	}
}

static void test_zoom(void) {
	test_category("Digital zoom");
	static const struct {
		const char *name;
		uint32_t mode;
	} MODES[] = {
		{ "pixels repeat", W218X_DZ_CNTL_MODE_REPEAT },
		{ "linear filter", W218X_DZ_CNTL_MODE_LINEAR },
		{ "sharp luma, linear chroma", W218X_DZ_CNTL_MODE_SHARP_LUMA },
		{ "sharp luma and chroma", W218X_DZ_CNTL_MODE_SHARP },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(MODES); i++) {
		for (uint32_t zoom_input = 1; zoom_input <= ZOOM_UNIT; zoom_input++) {
			for (uint32_t vertical = 0; vertical < 2; vertical++) {
				struct scaler_case test = {
					.zoom_input = zoom_input, .zoom_mode = MODES[i].mode, .has_vertical_filter = vertical == 1,
				};
				check_case(MODES[i].name, &test);
			}
		}
	}
}

static void test_zoom_with_conversion(void) {
	test_category("Zoom, 4:2:2 conversion and scale together");
	for (uint32_t zoom_input = 2; zoom_input <= ZOOM_UNIT; zoom_input += 2) {
		for (uint32_t shift = 0; shift < 4; shift++) {
			struct scaler_case test = {
				.zoom_input = zoom_input, .zoom_mode = W218X_DZ_CNTL_MODE_LINEAR, .has_vertical_filter = true,
				.is_yuv422 = true, .scale_shift = shift,
			};
			check_case("the stages run in the order zoom, conversion, scale", &test);
		}
	}
}

static void test_video_recording(void) {
	test_category("Preview for the video encoder");
	struct scaler_case test = {
		.zoom_input = ZOOM_UNIT, .zoom_mode = W218X_DZ_CNTL_MODE_LINEAR, .is_yuv422 = true, .has_nv12_output = true,
	};
	for (test.scale_shift = 0; test.scale_shift < 4; test.scale_shift++)
		check_case("semi-planar output with SKIP_BUSY and two spare buffers", &test);
}

int main(void) {
	test_start("ATI W218x image path: digital zoom and scale");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	ati_image_write_noise(SOURCE, source_words, ARRAY_SIZE(source_words));
	test_scale();
	test_zoom();
	test_zoom_with_conversion();
	test_video_recording();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
