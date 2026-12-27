#include <pmb887x.h>

#include "ati/image-path/image-path.h"
#include "test.h"

#define SOURCE 0x108000U
#define SOURCE_BYTES 0x8000U
#define OUTPUT 0x110000U
#define OUTPUT_BYTES 0x4000U
#define BUFFERS 4U
#define BUFFER_BYTES 0x800U
#define BUFFER_CHROMA_BYTES 0x200U
#define ALL_BUFFERS 0xFU
#define IMAGES 8U
#define DONE_ENTRIES 4U
#define DONE_PREVIEW 0xBU
#define DONE_ENCODE 0x9U
#define YUV420_PLANAR (W218X_RTDMA_VP_WR_BUF_NUM_OF_PLANES_PLANAR | W218X_RTDMA_VP_WR_BUF_BUF_FORMAT_YUV420)
#define BUFFER_REGISTERS (W218X_RTDMA_VP_WR_BUF1_Y_PNTR - W218X_RTDMA_VP_WR_BUF0_Y_PNTR)
#define LARGE_IMAGE 256U
#define LONG_IMAGE_WIDTH 128U
#define LONG_IMAGE_LINES 512U
#define LARGE_IMAGE_TOLERANCE_PERCENT 3U
#define RUNNING_US 100U
#define IMAGE_TIMEOUT_US 50000U

static uint32_t reference_words[OUTPUT_BYTES / 4];

static struct ati_image_path get_copy(uint32_t width, uint32_t lines) {
	struct ati_image_channel channel = {
		.config = YUV420_PLANAR,
		.width = width,
		.lines = lines,
		.pitch = width,
		.block_width = ATI_IMAGE_BLOCK,
		.block_lines = ATI_IMAGE_BLOCK,
	};
	struct ati_image_path path = {
		.control = W218X_JM_CONTROL_JM_CTL_MODE_JPEG_PREVIEW,
		.width = width,
		.lines = lines,
		.source = channel,
		.output = channel,
	};
	path.source.y = SOURCE;
	path.source.u = SOURCE + BUFFER_BYTES;
	path.source.v = path.source.u + BUFFER_CHROMA_BYTES;
	path.output.y = OUTPUT;
	path.output.u = OUTPUT + 2 * BUFFER_BYTES;
	path.output.v = path.output.u + 2 * BUFFER_CHROMA_BYTES;
	return path;
}

static void configure_buffers(uint32_t options) {
	struct ati_image_path path = get_copy(32, 16);
	ati_image_path_reset();
	path.output.config |= options;
	ati_image_path_configure(&path);
	for (uint32_t buffer = 0; buffer < BUFFERS; buffer++) {
		uint32_t registers = buffer * BUFFER_REGISTERS;
		uint32_t address = OUTPUT + buffer * BUFFER_BYTES;
		ati_mm_write(W218X_RTDMA_VP_WR_BUF0_Y_PNTR + registers, address);
		ati_mm_write(W218X_RTDMA_VP_WR_BUF0_U_PNTR + registers, address + 2 * BUFFER_CHROMA_BYTES);
		ati_mm_write(W218X_RTDMA_VP_WR_BUF0_V_PNTR + registers, address + 3 * BUFFER_CHROMA_BYTES);
	}
}

static bool run_image(void) {
	uint32_t elapsed_us;
	return ati_image_path_run(&elapsed_us);
}

static uint32_t find_written_buffers(void) {
	uint32_t written = 0;
	for (uint32_t buffer = 0; buffer < BUFFERS; buffer++) {
		if (ati_read(OUTPUT + buffer * BUFFER_BYTES) != ATI_IMAGE_FILL)
			written |= BIT(buffer);
	}
	return written;
}

static uint32_t get_done_status(uint32_t buffer, uint32_t image) {
	return W218X_RTDMA_VP_WR_STA_ACK_INT_STA | (W218X_RTDMA_VP_WR_STA_ACK_BUF0_STA << buffer) |
		(buffer << W218X_RTDMA_VP_WR_STA_ACK_INT_BUF_SHIFT) | W218X_RTDMA_VP_WR_STA_ACK_IDLE |
		W218X_RTDMA_VP_WR_STA_ACK_BUF_DONE | (image << W218X_RTDMA_VP_WR_STA_ACK_FRAME_COUNT_SHIFT);
}

static void test_start_buffer(void) {
	test_category("Every START fills START_BUF");
	for (uint32_t start = 0; start < BUFFERS; start++) {
		for (uint32_t last = 0; last < BUFFERS; last++) {
			configure_buffers((last << W218X_RTDMA_VP_WR_BUF_NUM_OF_BUF_SHIFT) |
				(start << W218X_RTDMA_VP_WR_BUF_START_BUF_SHIFT));
			for (uint32_t image = 1; image <= 3; image++) {
				ati_image_fill(OUTPUT, OUTPUT_BYTES, ATI_IMAGE_FILL);
				test_check("the image finishes", run_image());
				test_eq_u32("only START_BUF is written, NUM_OF_BUF does not move it", BIT(start),
					find_written_buffers());
				test_eq_u32("status", get_done_status(start, image), ati_mm_read(W218X_RTDMA_VP_WR_STA_ACK));
				test_eq_u32("START_BUF is busy", BIT(start), ati_mm_read(W218X_RTDMA_VP_WR_BUF_STATUS));
				test_eq_u32("finished images", image, ati_mm_read(W218X_RTDMA_VP_WR_DONE_COUNT));
			}
		}
	}
}

static void test_initial_busy(void) {
	test_category("BUSY_INIT");
	for (uint32_t start = 0; start < BUFFERS; start++) {
		for (uint32_t busy = 0; busy <= ALL_BUFFERS; busy++) {
			configure_buffers((start << W218X_RTDMA_VP_WR_BUF_START_BUF_SHIFT) |
				(busy << W218X_RTDMA_VP_WR_BUF_BUSY_INIT_SHIFT));
			for (uint32_t image = 0; image < 2; image++) {
				run_image();
				test_eq_u32("every image marks START_BUF and BUSY_INIT busy", busy | BIT(start),
					ati_mm_read(W218X_RTDMA_VP_WR_BUF_STATUS));
				ati_mm_write(W218X_RTDMA_VP_WR_BUF_STATUS, ALL_BUFFERS);
				test_eq_u32("writing 1 releases every buffer", 0, ati_mm_read(W218X_RTDMA_VP_WR_BUF_STATUS));
			}
		}
	}
}

static void test_dropped_images(void) {
	test_category("Images without a free buffer");
	static const uint32_t OPTIONS[] = {
		0, W218X_RTDMA_VP_WR_BUF_SKIP_BUSY, W218X_RTDMA_VP_WR_BUF_DROP_BUSY,
		W218X_RTDMA_VP_WR_BUF_SKIP_BUSY | W218X_RTDMA_VP_WR_BUF_DROP_BUSY,
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(OPTIONS); i++) {
		bool is_dropped = OPTIONS[i] == (W218X_RTDMA_VP_WR_BUF_SKIP_BUSY | W218X_RTDMA_VP_WR_BUF_DROP_BUSY);
		configure_buffers(OPTIONS[i] | (ALL_BUFFERS << W218X_RTDMA_VP_WR_BUF_BUSY_INIT_SHIFT));
		run_image();
		ati_image_fill(OUTPUT, OUTPUT_BYTES, ATI_IMAGE_FILL);
		uint32_t count = ati_mm_read(W218X_RTDMA_VP_WR_DONE_COUNT);
		uint32_t frames = ati_image_get_count();
		test_check("the image finishes", run_image());
		test_eq_u32("the data reaches START_BUF", BIT(0), find_written_buffers());
		uint32_t status = is_dropped
			? W218X_RTDMA_VP_WR_STA_ACK_IDLE | ((frames + 1) << W218X_RTDMA_VP_WR_STA_ACK_FRAME_COUNT_SHIFT)
			: get_done_status(0, frames + 1);
		test_eq_u32("only SKIP_BUSY with DROP_BUSY hides the image", status, ati_mm_read(W218X_RTDMA_VP_WR_STA_ACK));
		test_eq_u32("finished images", count + (is_dropped ? 0 : 1), ati_mm_read(W218X_RTDMA_VP_WR_DONE_COUNT));
	}
}

static void check_interrupt(uint32_t write_control, uint32_t read_control, bool is_idle_enabled) {
	uint32_t period = ((write_control & W218X_RTDMA_VP_WR_INT_CNTRL_INT_NUM_OF_BUF) >>
		W218X_RTDMA_VP_WR_INT_CNTRL_INT_NUM_OF_BUF_SHIFT) + 1;
	bool is_enabled = (write_control & W218X_RTDMA_VP_WR_INT_CNTRL_INT_EN) != 0;
	configure_buffers(0);
	ati_mm_write(W218X_RTDMA_VP_WR_INT_CNTRL, write_control);
	ati_mm_write(W218X_RTDMA_VP_RD_INT_CNTRL, read_control);
	uint32_t raised = 0;
	uint32_t expected_raised = 0;
	uint32_t status = 0;
	uint32_t expected_status = 0;
	for (uint32_t image = 0; image < IMAGES; image++) {
		ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_JPEG_STAT);
		run_image();
		bool is_due = (image + 1) % period == 0;
		if ((ati_mm_read(W218X_GEN_INT_STATUS) & W218X_GEN_INT_STATUS_JPEG_STAT) != 0)
			raised |= BIT(image);
		if ((ati_mm_read(W218X_RTDMA_VP_WR_STA_ACK) & W218X_RTDMA_VP_WR_STA_ACK_INT_STA) != 0)
			status |= BIT(image);
		if (is_idle_enabled || (is_enabled && is_due))
			expected_raised |= BIT(image);
		if (is_due)
			expected_status |= BIT(image);
	}
	test_eq_u32("INT_STA is set for one image of INT_NUM_OF_BUF + 1", expected_status, status);
	test_eq_u32("images that raise the interrupt", expected_raised, raised);
}

static void test_interrupts(void) {
	test_category("Interrupts");
	for (uint32_t number = 0; number < BUFFERS; number++) {
		uint32_t control = number << W218X_RTDMA_VP_WR_INT_CNTRL_INT_NUM_OF_BUF_SHIFT;
		check_interrupt(control, 0, false);
		check_interrupt(control | W218X_RTDMA_VP_WR_INT_CNTRL_INT_EN, 0, false);
		check_interrupt(control | W218X_RTDMA_VP_WR_INT_CNTRL_INT_IDLE, 0, true);
		check_interrupt(control, W218X_RTDMA_VP_RD_INT_CNTRL_INT_EN, true);
	}
}

static void test_source_channel(void) {
	test_category("Source channel after a host START");
	for (uint32_t i = 0; i < BUFFERS * BUFFERS; i++) {
		uint32_t options = ((i % BUFFERS) << W218X_RTDMA_VP_RD_BUF_NUM_OF_BUF_SHIFT) |
			((i / BUFFERS) << W218X_RTDMA_VP_RD_BUF_START_BUF_SHIFT);
		configure_buffers(0);
		ati_mm_update(W218X_RTDMA_VP_RD_BUF, 0, options);
		for (uint32_t buffer = 1; buffer < BUFFERS; buffer++)
			ati_mm_write(W218X_RTDMA_VP_RD_BUF0_Y_PNTR + buffer * BUFFER_REGISTERS, SOURCE + buffer * BUFFER_BYTES);
		ati_image_fill(OUTPUT, sizeof(uint32_t), ATI_IMAGE_FILL);
		test_check("the image finishes", run_image());
		test_eq_u32("NUM_OF_BUF and START_BUF do not select another source", ati_read(SOURCE), ati_read(OUTPUT));
		test_eq_u32("status", W218X_RTDMA_VP_RD_STA_ACK_INT_STA | W218X_RTDMA_VP_RD_STA_ACK_BUF0_STA |
			W218X_RTDMA_VP_RD_STA_ACK_IDLE | W218X_RTDMA_VP_RD_STA_ACK_BUF_DONE,
			ati_mm_read(W218X_RTDMA_VP_RD_STA_ACK));
	}
	for (uint32_t number = 0; number < BUFFERS; number++) {
		configure_buffers(0);
		ati_mm_write(W218X_RTDMA_VP_RD_INT_CNTRL, W218X_RTDMA_VP_RD_INT_CNTRL_INT_EN |
			(number << W218X_RTDMA_VP_RD_INT_CNTRL_INT_NUM_OF_BUF_SHIFT));
		uint32_t raised = 0;
		uint32_t expected = 0;
		uint32_t status = 0;
		for (uint32_t image = 0; image < IMAGES; image++) {
			ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_JPEG_STAT);
			run_image();
			if ((ati_mm_read(W218X_GEN_INT_STATUS) & W218X_GEN_INT_STATUS_JPEG_STAT) != 0)
				raised |= BIT(image);
			if ((ati_mm_read(W218X_RTDMA_VP_RD_STA_ACK) & W218X_RTDMA_VP_RD_STA_ACK_INT_STA) != 0)
				status |= BIT(image);
			if ((image + 1) % (number + 1) == 0)
				expected |= BIT(image);
		}
		test_eq_u32("INT_STA is set for one image of INT_NUM_OF_BUF + 1", expected, status);
		test_eq_u32("and raises the interrupt", expected, raised);
	}
}

static void write_source(void) {
	for (uint32_t offset = 0; offset < SOURCE_BYTES; offset += 4)
		ati_write32(SOURCE + offset, offset * 2654435761U);
}

/* Returns true when the change came during the image and the image finished. */
static bool run_image_with_change(const struct ati_image_path *path, uint32_t offset, uint32_t value) {
	ati_image_path_reset();
	ati_image_fill(OUTPUT, OUTPUT_BYTES, ATI_IMAGE_FILL);
	ati_image_path_configure(path);
	ati_mm_update(W218X_RTDMA_CNTL, 0, W218X_RTDMA_CNTL_START);
	stopwatch_t started = stopwatch_get();
	stopwatch_usleep_wd(RUNNING_US);
	bool was_running = (ati_mm_read(W218X_RTDMA_VP_WR_STA_ACK) & W218X_RTDMA_VP_WR_STA_ACK_IDLE) == 0;
	ati_mm_write(offset, value);
	while ((ati_mm_read(W218X_RTDMA_VP_WR_STA_ACK) & W218X_RTDMA_VP_WR_STA_ACK_IDLE) == 0) {
		if (stopwatch_elapsed_us(started) > IMAGE_TIMEOUT_US)
			return false;
	}
	return was_running;
}

static uint32_t get_entry(uint32_t buffer, uint32_t kind) {
	return (buffer << W218X_RTDMA_VP_WR_DONE_FIFO_BUF_SHIFT) | (kind << W218X_RTDMA_VP_WR_DONE_FIFO_UNK2_SHIFT);
}

static void test_done_entries(void) {
	test_category("RTDMA_VP_WR_DONE_FIFO");
	for (uint32_t number = 0; number < BUFFERS; number++) {
		configure_buffers(number << W218X_RTDMA_VP_WR_BUF_START_BUF_SHIFT);
		ati_mm_write(W218X_RTDMA_VP_WR_INT_CNTRL, number << W218X_RTDMA_VP_WR_INT_CNTRL_INT_NUM_OF_BUF_SHIFT);
		for (uint32_t image = 0; image < IMAGES; image++)
			run_image();
		uint32_t expected = MIN(IMAGES / (number + 1), DONE_ENTRIES);
		test_eq_u32("one entry for INT_NUM_OF_BUF + 1 images, at most four", expected,
			ati_mm_read(W218X_RTDMA_VP_WR_DONE_COUNT));
		for (uint32_t i = 0; i < expected; i++)
			test_eq_u32("entry", get_entry(number, DONE_PREVIEW), ati_mm_read(W218X_RTDMA_VP_WR_DONE_FIFO));
	}
	static const struct {
		const char *name;
		uint32_t mode;
		uint32_t kind;
	} CASES[] = {
		{ "JPEG_PREVIEW", W218X_JM_CONTROL_JM_CTL_MODE_JPEG_PREVIEW, DONE_PREVIEW },
		{ "JPEG_ENCODE", W218X_JM_CONTROL_JM_CTL_MODE_JPEG_ENCODE, DONE_ENCODE },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		configure_buffers(0);
		ati_mm_update(W218X_JM_CONTROL, W218X_JM_CONTROL_JM_CTL_MODE, CASES[i].mode);
		run_image();
		test_eq_u32(CASES[i].name, get_entry(0, CASES[i].kind), ati_mm_read(W218X_RTDMA_VP_WR_DONE_FIFO));
	}
}

/* The image is written many times over the same lines, so every part of it sees the changed register. */
static void test_register_latching(void) {
	test_category("Registers written during an image");
	static const struct {
		const char *name;
		uint32_t offset;
		uint32_t value;
		bool is_latched;
	} CASES[] = {
		{ "output pointer", W218X_RTDMA_VP_WR_BUF0_Y_PNTR, OUTPUT + 0x40, true },
		{ "source pointer", W218X_RTDMA_VP_RD_BUF0_Y_PNTR, SOURCE + 0x40, true },
		{ "JM_CONTROL", W218X_JM_CONTROL, W218X_JM_CONTROL_JM_CTL_MODE_JPEG_PREVIEW |
			W218X_JM_CONTROL_JM_CTL_INPUT_FMT_YUV422, true },
		{ "JM_OUTPUT_CNTL", W218X_JM_OUTPUT_CNTL, W218X_JM_OUTPUT_CNTL_NV12, true },
		{ "DZ_CNTL", W218X_DZ_CNTL, W218X_DZ_CNTL_ENABLE, true },
		{ "output plane size", W218X_RTDMA_VP_WR_PLANE_SIZE,
			(31U << W218X_RTDMA_VP_WR_PLANE_SIZE_PLANE_HSIZE_SHIFT) |
			(15U << W218X_RTDMA_VP_WR_PLANE_SIZE_PLANE_VSIZE_SHIFT), true },
		{ "output pitch", W218X_RTDMA_VP_WR_BUF_PITCH, LONG_IMAGE_WIDTH, false },
		{ "source pitch", W218X_RTDMA_VP_RD_BUF_PITCH, LONG_IMAGE_WIDTH, false },
	};
	struct ati_image_path path = get_copy(LONG_IMAGE_WIDTH, LONG_IMAGE_LINES);
	path.source.pitch = path.output.pitch = 0;
	test_check("the unchanged image finishes", run_image_with_change(&path, W218X_DZ_CNTL, 0));
	ati_read_words(OUTPUT, reference_words, ARRAY_SIZE(reference_words));
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		bool is_changed_in_time = run_image_with_change(&path, CASES[i].offset, CASES[i].value);
		uint32_t mismatches = 0;
		for (uint32_t word = 0; word < ARRAY_SIZE(reference_words); word++) {
			if (ati_read(OUTPUT + word * 4) != reference_words[word])
				mismatches++;
		}
		printf("# %s: %lu words differ\n", CASES[i].name, mismatches);
		test_check(CASES[i].is_latched ? "the change waits for the next image" : "the change takes effect at once",
			is_changed_in_time && (mismatches == 0) == CASES[i].is_latched);
	}
}

static void test_modes(void) {
	test_category("JM modes and conversions that finish");
	static const struct {
		const char *name;
		uint32_t control;
		uint32_t zoom;
		uint32_t route;
		bool is_finished;
		bool is_written;
	} CASES[] = {
		{ "IDCT waits for coefficients", W218X_JM_CONTROL_JM_CTL_MODE_IDCT, 0, 0, false, false },
		{ "JPEG_ENCODE", W218X_JM_CONTROL_JM_CTL_MODE_JPEG_ENCODE, 0, 0, true, true },
		{ "JPEG_PREVIEW", W218X_JM_CONTROL_JM_CTL_MODE_JPEG_PREVIEW, 0, 0, true, true },
		{ "MPEG_ENCODE", W218X_JM_CONTROL_JM_CTL_MODE_MPEG_ENCODE, 0, 0, false, true },
		{ "MPEG_DIFF_ENCODE", W218X_JM_CONTROL_JM_CTL_MODE_MPEG_DIFF_ENCODE, 0, 0, false, true },
		{ "JPEG_ENCODE_DC", W218X_JM_CONTROL_JM_CTL_MODE_JPEG_ENCODE_DC, 0, 0, true, true },
		{ "mode 6", 6U << W218X_JM_CONTROL_JM_CTL_MODE_SHIFT, 0, 0, false, false },
		{ "mode 7", 7U << W218X_JM_CONTROL_JM_CTL_MODE_SHIFT, 0, 0, false, false },
		{ "conversion of a 4:2:0 input", W218X_JM_CONTROL_JM_CTL_MODE_JPEG_PREVIEW |
			W218X_JM_CONTROL_JM_CTL_FMT_CONV_YUV420, 0, 0, false, false },
		{ "zoom without its route", W218X_JM_CONTROL_JM_CTL_MODE_JPEG_PREVIEW, W218X_DZ_CNTL_ENABLE, 0, true, false },
		{ "zoom route without the zoom", W218X_JM_CONTROL_JM_CTL_MODE_JPEG_PREVIEW, 0,
			ATI_IMAGE_ZOOM_ROUTE, true, false },
		{ "zoom with its route", W218X_JM_CONTROL_JM_CTL_MODE_JPEG_PREVIEW, W218X_DZ_CNTL_ENABLE,
			ATI_IMAGE_ZOOM_ROUTE, true, true },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		struct ati_image_path path = get_copy(32, 16);
		path.control = CASES[i].control;
		path.zoom = CASES[i].zoom;
		path.route = CASES[i].route;
		ati_image_path_reset();
		ati_image_fill(OUTPUT, OUTPUT_BYTES, ATI_IMAGE_FILL);
		ati_image_path_configure(&path);
		bool is_finished = run_image();
		bool is_written = find_written_buffers() != 0;
		printf("# finished %d, written %d, status %08lX\n", is_finished, is_written,
			ati_mm_read(W218X_RTDMA_VP_WR_STA_ACK));
		test_check(CASES[i].name,
			is_finished == CASES[i].is_finished && is_written == CASES[i].is_written);
	}
}

static void test_duration(void) {
	test_category("Duration of a 256 x 256 image");
	static const struct {
		const char *name;
		uint32_t control;
		uint32_t source_config;
		uint32_t zoom;
		uint32_t expected_us;
	} CASES[] = {
		{ "4:2:0 copy", 0, YUV420_PLANAR, 0, 3787 },
		{ "4:2:2 to 4:2:0", W218X_JM_CONTROL_JM_CTL_INPUT_FMT_YUV422 | W218X_JM_CONTROL_JM_CTL_FMT_CONV_YUV420,
			W218X_RTDMA_VP_RD_BUF_NUM_OF_PLANES_PLANAR, 0, 4730 },
		{ "4:2:0 through the zoom", 0, YUV420_PLANAR, W218X_DZ_CNTL_ENABLE, 5067 },
		{ "4:2:2 to 4:2:0 through the zoom", W218X_JM_CONTROL_JM_CTL_INPUT_FMT_YUV422 |
			W218X_JM_CONTROL_JM_CTL_FMT_CONV_YUV420, W218X_RTDMA_VP_RD_BUF_NUM_OF_PLANES_PLANAR,
			W218X_DZ_CNTL_ENABLE, 6660 },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		struct ati_image_path path = get_copy(LARGE_IMAGE, LARGE_IMAGE);
		path.source.pitch = path.output.pitch = 0;
		path.control |= CASES[i].control;
		path.source.config = CASES[i].source_config;
		path.zoom = CASES[i].zoom;
		if (CASES[i].zoom != 0)
			path.route = ATI_IMAGE_ZOOM_ROUTE;
		uint32_t elapsed_us = 0;
		ati_image_path_reset();
		ati_image_path_configure(&path);
		bool is_finished = ati_image_path_run(&elapsed_us);
		uint32_t tolerance_us = CASES[i].expected_us * LARGE_IMAGE_TOLERANCE_PERCENT / 100;
		printf("# %s: %lu us, expected %lu us\n", CASES[i].name, elapsed_us, CASES[i].expected_us);
		test_check("the duration is within 3 %", is_finished &&
			test_u32_in_interval(elapsed_us, CASES[i].expected_us - tolerance_us, CASES[i].expected_us + tolerance_us));
	}
}

int main(void) {
	test_start("ATI W218x image path: output buffers and control");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	write_source();
	test_start_buffer();
	test_initial_busy();
	test_dropped_images();
	test_interrupts();
	test_source_channel();
	test_register_latching();
	test_modes();
	test_duration();
	test_done_entries();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
