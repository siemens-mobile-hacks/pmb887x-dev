#include <pmb887x.h>

#include "ati/common/ati-board.h"
#include "ati/common/camera.h"
#include "ati/image-path/image-path.h"
#include "ati/media/video-kernel.h"
#include "test.h"

#define PLL2_START_US 2000U
/* The scaler halves the camera window. */
#define SOURCE_WIDTH (2 * VIDEO_KERNEL_WIDTH)
#define SOURCE_LINES (2 * VIDEO_KERNEL_LINES)
/* The capture passes the frame on in strips. */
#define STRIP_COUNT 3U
#define STRIP_LINES ATI_IMAGE_BLOCK
#define STRIP_LUMA_BYTES (SOURCE_WIDTH * STRIP_LINES)
#define STRIPS ATI_SRAM_BASE
#define BUFFER_REGISTERS (W218X_RTDMA_VP_WR_BUF1_Y_PNTR - W218X_RTDMA_VP_WR_BUF0_Y_PNTR)
#define SCALE_CONTROL (W218X_JM_CONTROL_JM_CTL_MODE_JPEG_PREVIEW | W218X_JM_CONTROL_JM_CTL_INPUT_FMT_YUV422 | \
	W218X_JM_CONTROL_JM_CTL_FMT_CONV_YUV420 | (1U << W218X_JM_CONTROL_JM_DECODE_SCALE_SHIFT) | \
	W218X_JM_CONTROL_JM_CTL_ENABLE_EOI)
#define SOURCE_CONFIG (((STRIP_COUNT - 1) << W218X_RTDMA_VP_RD_BUF_NUM_OF_BUF_SHIFT) | \
	W218X_RTDMA_VP_RD_BUF_NUM_OF_PLANES_PLANAR | W218X_RTDMA_VP_RD_BUF_BUF_FORMAT_YUV422 | \
	((STRIP_LINES / 2) << W218X_RTDMA_VP_RD_BUF_UNK16_SHIFT) | W218X_RTDMA_VP_RD_BUF_FIFO_MODE | \
	W218X_RTDMA_VP_RD_BUF_FOLLOW_VIP)
#define OUTPUT_CONFIG (((VIDEO_KERNEL_BUFFER_COUNT - 1) << W218X_RTDMA_VP_WR_BUF_NUM_OF_BUF_SHIFT) | \
	W218X_RTDMA_VP_WR_BUF_NUM_OF_PLANES_SEMI_PLANAR | W218X_RTDMA_VP_WR_BUF_BUF_FORMAT_YUV420 | \
	W218X_RTDMA_VP_WR_BUF_SKIP_BUSY | ((BIT(2) | BIT(3)) << W218X_RTDMA_VP_WR_BUF_BUSY_INIT_SHIFT))
#define RECORD_US 4000000U
#define LAST_IMAGE_US 400000U
#define IMAGE_COUNTER_VALUES \
	((W218X_RTDMA_VP_WR_STA_ACK_FRAME_COUNT >> W218X_RTDMA_VP_WR_STA_ACK_FRAME_COUNT_SHIFT) + 1U)

struct recording {
	uint32_t path_images;
	uint32_t path_us;
	uint32_t rings;
	uint32_t entries;
	uint32_t images;
	uint32_t duration;
	uint32_t stream_bytes;
	uint32_t period_min_us;
	uint32_t period_max_us;
};

static struct recording recording;

static void configure_capture(void) {
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, 0);
	ati_mm_write(W218X_VIP_V_WINDOW, (SOURCE_LINES - 1) << W218X_VIP_V_WINDOW_END_SHIFT);
	ati_mm_write(W218X_VIP_H_WINDOW, (2 * SOURCE_WIDTH) << W218X_VIP_H_WINDOW_WIDTH_SHIFT);
	ati_mm_write(W218X_VIP_CAPTURE_CONF, 2U << W218X_VIP_CAPTURE_CONF_BUF_MODE_SHIFT);
	ati_mm_write(W218X_VIP_PORT_CONF, W218X_VIP_PORT_CONF_INPUT_EN);
	ati_mm_write(W218X_RTDMA_VIP_BUF, ((STRIP_COUNT - 1) << W218X_RTDMA_VIP_BUF_NUM_OF_BUF_SHIFT) |
		W218X_RTDMA_VIP_BUF_NUM_OF_PLANES_PLANAR | W218X_RTDMA_VIP_BUF_BUF_FORMAT_YUV422);
	ati_mm_write(W218X_RTDMA_VIP_BUF_PITCH, SOURCE_WIDTH);
	ati_mm_write(W218X_RTDMA_VIP_PLANE_SIZE, ((SOURCE_WIDTH - 1) << W218X_RTDMA_VIP_PLANE_SIZE_PLANE_HSIZE_SHIFT) |
		((STRIP_LINES - 1) << W218X_RTDMA_VIP_PLANE_SIZE_PLANE_VSIZE_SHIFT));
	ati_mm_write(W218X_RTDMA_VIP_BLOCK_SIZE, (ATI_IMAGE_BLOCK - 1) << W218X_RTDMA_VIP_BLOCK_SIZE_BLOCK_HSIZE_SHIFT);
}

static void configure_path(void) {
	struct ati_image_path path = {
		.control = SCALE_CONTROL,
		.width = SOURCE_WIDTH,
		.lines = SOURCE_LINES,
		.zoom = W218X_DZ_CNTL_ENABLE | (ATI_IMAGE_BLOCK << W218X_DZ_CNTL_ZOOM_SHIFT),
		.route = ATI_IMAGE_ZOOM_ROUTE,
		.source = {
			.config = SOURCE_CONFIG,
			.pitch = SOURCE_WIDTH,
			.width = SOURCE_WIDTH,
			.lines = SOURCE_LINES,
			.block_width = ATI_IMAGE_BLOCK,
			.block_lines = ATI_IMAGE_BLOCK,
		},
		.output = {
			.config = OUTPUT_CONFIG,
			.pitch = VIDEO_KERNEL_PITCH,
			.width = VIDEO_KERNEL_WIDTH,
			.lines = VIDEO_KERNEL_LINES,
			.block_width = ATI_IMAGE_BLOCK / 2,
			.block_lines = ATI_IMAGE_BLOCK / 2,
		},
	};
	ati_image_path_reset();
	ati_image_path_configure(&path);
	for (uint32_t i = 0; i < STRIP_COUNT; i++) {
		uint32_t luma = STRIPS + i * 2 * STRIP_LUMA_BYTES;
		uint32_t blue = luma + STRIP_LUMA_BYTES;
		uint32_t red = blue + STRIP_LUMA_BYTES / 2;
		uint32_t registers = i * BUFFER_REGISTERS;
		ati_mm_write(registers + W218X_RTDMA_VIP_BUF0_Y_PNTR, luma);
		ati_mm_write(registers + W218X_RTDMA_VIP_BUF0_U_PNTR, blue);
		ati_mm_write(registers + W218X_RTDMA_VIP_BUF0_V_PNTR, red);
		ati_mm_write(registers + W218X_RTDMA_VP_RD_BUF0_Y_PNTR, luma);
		ati_mm_write(registers + W218X_RTDMA_VP_RD_BUF0_U_PNTR, blue);
		ati_mm_write(registers + W218X_RTDMA_VP_RD_BUF0_V_PNTR, red);
	}
	for (uint32_t i = 0; i < VIDEO_KERNEL_BUFFER_COUNT; i++) {
		uint32_t registers = i * BUFFER_REGISTERS;
		ati_mm_write(registers + W218X_RTDMA_VP_WR_BUF0_Y_PNTR, VIDEO_KERNEL_BUFFER(i));
		ati_mm_write(registers + W218X_RTDMA_VP_WR_BUF0_U_PNTR, VIDEO_KERNEL_BUFFER(i) + VIDEO_KERNEL_LUMA_BYTES);
		ati_mm_write(registers + W218X_RTDMA_VP_WR_BUF0_V_PNTR, VIDEO_KERNEL_BUFFER(i) + VIDEO_KERNEL_LUMA_BYTES);
	}
}

static void take_entries(void) {
	uint32_t write_index = video_kernel_get_entry_index();
	while (recording.entries % VIDEO_KERNEL_ENTRY_COUNT != write_index) {
		struct video_kernel_entry entry = video_kernel_get_entry(recording.entries % VIDEO_KERNEL_ENTRY_COUNT);
		recording.entries++;
		recording.duration += entry.duration;
		recording.stream_bytes += entry.bytes;
		recording.images += entry.bytes != VIDEO_KERNEL_EMPTY_IMAGE_BYTES;
		video_kernel_release_entry(&entry);
	}
}

static void record(void) {
	uint32_t first_us = 0;
	uint32_t last_us = 0;
	bool is_capturing = true;
	recording = (struct recording) { .period_min_us = UINT32_MAX };
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, W218X_VIP_CAPTURE_CNTL_START);
	stopwatch_t started = stopwatch_get();
	while (stopwatch_elapsed_us(started) < RECORD_US + LAST_IMAGE_US) {
		test_watchdog_serve();
		if (is_capturing && stopwatch_elapsed_us(started) >= RECORD_US) {
			ati_mm_write(W218X_VIP_CAPTURE_CNTL, 0);
			is_capturing = false;
		}
		uint32_t new_images = (ati_image_get_count() - recording.path_images) % IMAGE_COUNTER_VALUES;
		if (new_images != 0) {
			uint32_t now_us = stopwatch_elapsed_us(started);
			if (recording.path_images == 0) {
				first_us = now_us;
			} else {
				recording.period_min_us = MIN(recording.period_min_us, now_us - last_us);
				recording.period_max_us = MAX(recording.period_max_us, now_us - last_us);
			}
			last_us = now_us;
			recording.path_images += new_images;
		}
		if (video_kernel_interrupt_take()) {
			recording.rings++;
			take_entries();
		}
	}
	recording.path_us = last_us - first_us;
}

static void test_recording(void) {
	video_kernel_load();
	configure_path();
	configure_capture();
	if (!test_check("the encoder starts", video_kernel_start()))
		return;
	video_kernel_interrupts_enable();
	video_kernel_request(VIDEO_KERNEL_RUNNING);
	record();
	uint32_t duration_us = (uint32_t) ((uint64_t) recording.duration * 1000000 / VIDEO_KERNEL_DURATION_PER_SECOND);
	printf("# %lu images in %lu us, %lu to %lu us apart\n", recording.path_images, recording.path_us,
		recording.period_min_us, recording.period_max_us);
	printf("# %lu rings, %lu entries, %lu images, %lu us, %lu bytes\n", recording.rings, recording.entries,
		recording.images, duration_us, recording.stream_bytes);
	test_check("the camera gives images", recording.path_images > 1);
	test_check("the capture misses no camera frame", recording.period_max_us < recording.period_min_us * 3 / 2);
	test_eq_u32("the encoder gets every image", recording.path_images, recording.images);
	test_eq_u32("the rings announce every entry", video_kernel_get_entry_index(),
		recording.entries % VIDEO_KERNEL_ENTRY_COUNT);
	uint32_t tolerance_us = 1000000 / VIDEO_KERNEL_IMAGES_PER_SECOND;
	test_check("the recording is as long as the camera ran", test_u32_in_interval(duration_us,
		recording.path_us - tolerance_us, recording.path_us + tolerance_us));
	video_kernel_interrupts_disable();
}

int main(void) {
	test_start("ATI camera recording");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	if (!video_kernel_is_present()) {
		test_skip("ATI camera recording", "the board firmware has no video encoder at the known address");
		return test_finish();
	}
	if (!test_check("the camera starts", ati_camera_start_sensor() != NULL))
		return test_finish();
	ati_pll2_start();
	stopwatch_usleep_wd(PLL2_START_US);
	/* At PLL2 / 2 an image takes as long to encode as the camera needs for the next one. */
	ati_mm_update(W218X_SCLK_CNTL, W218X_SCLK_CNTL_SCLK_SRC_SEL | W218X_SCLK_CNTL_SCLK_POST_DIV_FAST,
		W218X_SCLK_CNTL_SCLK_SRC_SEL_PLL2);
	ati_sdram_start();
	ati_mm_write(W218X_TIMER_PERIOD, ATI_BOARD_REFERENCE_KHZ * 1000 / VIDEO_KERNEL_TICKS_PER_SECOND - 1);
	ati_mm_write(W218X_TIMER_CNTL, W218X_TIMER_CNTL_TIMER_EN);
	test_recording();
	video_kernel_stop();
	ati_camera_stop();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
