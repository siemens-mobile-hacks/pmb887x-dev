#include <pmb887x.h>

#include "ati/common/camera.h"
#include "ati/image-path/image-path.h"
#include "test.h"

#define WIDTH 64U
#define LINES 32U
#define LUMA_BYTES (WIDTH * LINES)
#define CHROMA_BYTES (LUMA_BYTES / 2)
#define FRAME_BYTES (LUMA_BYTES + 2 * CHROMA_BYTES)
#define BUFFER_COUNT 4U
#define CAPTURED 0x100000U
#define COPIED 0x108000U
#define BUFFER_REGISTERS (W218X_RTDMA_VP_WR_BUF1_Y_PNTR - W218X_RTDMA_VP_WR_BUF0_Y_PNTR)
#define PLANAR_BUFFERS (((BUFFER_COUNT - 1) << W218X_RTDMA_VP_WR_BUF_NUM_OF_BUF_SHIFT) | \
	W218X_RTDMA_VP_WR_BUF_NUM_OF_PLANES_PLANAR | W218X_RTDMA_VP_WR_BUF_BUF_FORMAT_YUV422)
#define BUFFER_STATUS (W218X_RTDMA_VP_RD_STA_ACK_BUF0_STA | W218X_RTDMA_VP_RD_STA_ACK_BUF1_STA | \
	W218X_RTDMA_VP_RD_STA_ACK_BUF2_STA | W218X_RTDMA_VP_RD_STA_ACK_BUF3_STA)
#define FRAMES_US 3000000U
#define SETTLE_US 1000U

struct plane {
	const char *name;
	uint32_t offset;
	uint32_t bytes;
	uint32_t register_offset;
};

static const struct plane PLANES[] = {
	{ "Y", 0, LUMA_BYTES, 0 },
	{ "U", LUMA_BYTES, CHROMA_BYTES, W218X_RTDMA_VP_WR_BUF0_U_PNTR - W218X_RTDMA_VP_WR_BUF0_Y_PNTR },
	{ "V", LUMA_BYTES + CHROMA_BYTES, CHROMA_BYTES, W218X_RTDMA_VP_WR_BUF0_V_PNTR - W218X_RTDMA_VP_WR_BUF0_Y_PNTR },
};

static uint32_t statuses[BUFFER_COUNT];

static void configure_buffers(uint32_t first_register, uint32_t address) {
	for (uint32_t buffer = 0; buffer < BUFFER_COUNT; buffer++) {
		for (uint32_t i = 0; i < ARRAY_SIZE(PLANES); i++) {
			ati_mm_write(first_register + buffer * BUFFER_REGISTERS + PLANES[i].register_offset,
				address + buffer * FRAME_BYTES + PLANES[i].offset);
		}
	}
}

static void configure_capture(void) {
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, 0);
	ati_mm_write(W218X_VIP_V_WINDOW, (LINES - 1) << W218X_VIP_V_WINDOW_END_SHIFT);
	ati_mm_write(W218X_VIP_H_WINDOW, (2 * WIDTH) << W218X_VIP_H_WINDOW_WIDTH_SHIFT);
	ati_mm_write(W218X_VIP_CAPTURE_CONF, 2U << W218X_VIP_CAPTURE_CONF_BUF_MODE_SHIFT);
	ati_mm_write(W218X_VIP_PORT_CONF, W218X_VIP_PORT_CONF_INPUT_EN);
	ati_mm_write(W218X_RTDMA_VIP_BUF, PLANAR_BUFFERS | W218X_RTDMA_VIP_BUF_SKIP_BUSY);
	ati_mm_write(W218X_RTDMA_VIP_BUF_PITCH, WIDTH);
	ati_mm_write(W218X_RTDMA_VIP_PLANE_SIZE, ((WIDTH - 1) << W218X_RTDMA_VIP_PLANE_SIZE_PLANE_HSIZE_SHIFT) |
		((LINES - 1) << W218X_RTDMA_VIP_PLANE_SIZE_PLANE_VSIZE_SHIFT));
	ati_mm_write(W218X_RTDMA_VIP_BLOCK_SIZE, (ATI_IMAGE_BLOCK - 1) << W218X_RTDMA_VIP_BLOCK_SIZE_BLOCK_HSIZE_SHIFT);
}

static void configure_chain(void) {
	struct ati_image_channel channel = {
		.pitch = WIDTH,
		.width = WIDTH,
		.lines = LINES,
		.block_width = ATI_IMAGE_BLOCK,
		.block_lines = ATI_IMAGE_BLOCK,
	};
	struct ati_image_path path = {
		.control = W218X_JM_CONTROL_JM_CTL_MODE_JPEG_PREVIEW | W218X_JM_CONTROL_JM_CTL_INPUT_FMT_YUV422,
		.width = WIDTH,
		.lines = LINES,
		.source = channel,
		.output = channel,
	};
	path.source.config = PLANAR_BUFFERS | W218X_RTDMA_VP_RD_BUF_FOLLOW_VIP;
	path.output.config = PLANAR_BUFFERS | W218X_RTDMA_VP_WR_BUF_SKIP_BUSY;
	ati_image_path_reset();
	ati_image_fill(CAPTURED, BUFFER_COUNT * FRAME_BYTES, ATI_IMAGE_FILL);
	ati_image_fill(COPIED, BUFFER_COUNT * FRAME_BYTES, ATI_IMAGE_FILL);
	ati_image_path_configure(&path);
	configure_capture();
	configure_buffers(W218X_RTDMA_VIP_BUF0_Y_PNTR, CAPTURED);
	configure_buffers(W218X_RTDMA_VP_RD_BUF0_Y_PNTR, CAPTURED);
	configure_buffers(W218X_RTDMA_VP_WR_BUF0_Y_PNTR, COPIED);
	ati_mm_write(W218X_RTDMA_VP_RD_STA_ACK, ATI_IMAGE_STATUS_ALL);
	ati_mm_write(W218X_RTDMA_VP_WR_STA_ACK, ATI_IMAGE_STATUS_ALL);
	test_watchdog_reset();
}

static uint32_t run_capture(void) {
	uint32_t images = 0;
	stopwatch_t started = stopwatch_get();
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, W218X_VIP_CAPTURE_CNTL_START);
	while (images < BUFFER_COUNT && stopwatch_elapsed_us(started) < FRAMES_US) {
		test_watchdog_serve();
		if (ati_image_get_count() == images)
			continue;
		stopwatch_usleep(SETTLE_US);
		statuses[images++] = ati_mm_read(W218X_RTDMA_VP_RD_STA_ACK);
		ati_mm_write(W218X_RTDMA_VP_RD_STA_ACK, ATI_IMAGE_STATUS_ALL);
	}
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, 0);
	return images;
}

static void check_planes(uint32_t buffer) {
	for (uint32_t i = 0; i < ARRAY_SIZE(PLANES); i++) {
		uint32_t offset = buffer * FRAME_BYTES + PLANES[i].offset;
		uint32_t unwritten = 0;
		uint32_t mismatches = 0;
		for (uint32_t byte = 0; byte < PLANES[i].bytes; byte += 4) {
			uint32_t captured = ati_read(CAPTURED + offset + byte);
			unwritten += captured == ATI_IMAGE_FILL;
			mismatches += captured != ati_read(COPIED + offset + byte);
		}
		printf("# buffer %lu, plane %s\n", buffer, PLANES[i].name);
		test_eq_u32("the capture fills the plane", 0, unwritten);
		test_eq_u32("the path copies it into the same plane of its own buffer", 0, mismatches);
	}
}

int main(void) {
	test_start("ATI W218x image path: four camera buffers");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	if (!test_check("the camera starts", ati_camera_start_sensor() != NULL))
		return test_finish();
	configure_chain();
	test_eq_u32("every frame gives an image", BUFFER_COUNT, run_capture());
	for (uint32_t buffer = 0; buffer < BUFFER_COUNT; buffer++) {
		uint32_t expected = W218X_RTDMA_VP_RD_STA_ACK_INT_STA | (W218X_RTDMA_VP_RD_STA_ACK_BUF0_STA << buffer) |
			(buffer << W218X_RTDMA_VP_RD_STA_ACK_INT_BUF_SHIFT);
		if (buffer == 0)
			expected |= W218X_RTDMA_VP_RD_STA_ACK_BUF_DONE;
		uint32_t mask = W218X_RTDMA_VP_RD_STA_ACK_INT_STA | BUFFER_STATUS | W218X_RTDMA_VP_RD_STA_ACK_INT_BUF |
			W218X_RTDMA_VP_RD_STA_ACK_BUF_DONE;
		printf("# channel 2 status 0x%08lX\n", statuses[buffer]);
		test_eq_u32("channel 2 reports the buffer it read, BUF_DONE only with the first", expected,
			statuses[buffer] & mask);
		check_planes(buffer);
	}
	ati_camera_stop();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
