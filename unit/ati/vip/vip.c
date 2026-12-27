#include <pmb887x.h>

#include "ati/common/ati.h"
#include "ati/common/camera.h"
#include "camera/camera-sensor.h"
#include "test.h"

#define PLANE_WIDTH 64U
#define PLANE_LINES 16U
#define LINE_BYTES (PLANE_WIDTH * 2)
#define PITCH (LINE_BYTES + 32)
#define GUARD_LINES 2U
#define BUFFER 0x110000U
#define BUFFER_BYTES (PITCH * (PLANE_LINES + GUARD_LINES))
#define FILL 0xA5A5A5A5U
#define CAPTURE_CONF_STILL (2U << W218X_VIP_CAPTURE_CONF_BUF_MODE_SHIFT)
#define FIELD_CNTL_KEEP_CHANNEL (1U << W218X_VIP_FIELD_CNTL_FIELD_CNTL_SHIFT)
#define STA_ACK_ALL (W218X_RTDMA_VIP_STA_ACK_INT_STA | W218X_RTDMA_VIP_STA_ACK_BUF0_STA | \
	W218X_RTDMA_VIP_STA_ACK_BUF1_STA | W218X_RTDMA_VIP_STA_ACK_BUF2_STA | W218X_RTDMA_VIP_STA_ACK_BUF3_STA)
#define FRAME_TIMEOUT_US 1000000U
#define PERIOD_FRAMES 4U

#define JPEG_SOURCE_Y 0x111000U
#define JPEG_SOURCE_U 0x111400U
#define JPEG_SOURCE_V 0x111600U
#define JPEG_OUTPUT 0x112000U
#define JPEG_OUTPUT_BYTES 0x400U
#define JPEG_OUTPUT_PITCH 64U
#define JPEG_OUTPUT_LINES 4U
#define JPEG_TIMEOUT_US 20000U
#define JPEG_RESET_US 2000U
#define JM_WATERMARK 8U
#define JM_CONTROL_FIRMWARE_FIELDS (W218X_JM_CONTROL_JM_CTL_ENABLE_EOI | \
	(JM_WATERMARK << W218X_JM_CONTROL_JM_CTL_WR_WMK_SHIFT) | (JM_WATERMARK << W218X_JM_CONTROL_JM_CTL_RD_WMK_SHIFT))
#define JM_C2C_FIRMWARE_HIGH 0x2AU
#define JM_C2C_FIRMWARE_LOW 0x15U
#define RTDMA_BLOCK 16U
#define RTDMA_WATERMARK 8U
#define RTDMA_VP_RD_BUF_YUV422_PLANAR \
	(W218X_RTDMA_VP_RD_BUF_NUM_OF_PLANES_PLANAR | W218X_RTDMA_VP_RD_BUF_BUF_FORMAT_YUV422)
#define RTDMA_VP_RD_BUF_YUV420_PLANAR \
	(W218X_RTDMA_VP_RD_BUF_NUM_OF_PLANES_PLANAR | W218X_RTDMA_VP_RD_BUF_BUF_FORMAT_YUV420)
#define RTDMA_VP_WR_BUF_YUV420 (W218X_RTDMA_VP_WR_BUF_NUM_OF_PLANES_PACKED | W218X_RTDMA_VP_WR_BUF_BUF_FORMAT_YUV420)
#define RTDMA_VP_WR_BUF_YUV420_PLANAR \
	(W218X_RTDMA_VP_WR_BUF_NUM_OF_PLANES_PLANAR | W218X_RTDMA_VP_WR_BUF_BUF_FORMAT_YUV420)
#define RTDMA_VP_WR_ENABLE (W218X_RTDMA_VP_WR_INT_CNTRL_INT_EN | W218X_RTDMA_VP_WR_INT_CNTRL_INT_IDLE)
#define SHUTTER_ROWS 64U
#define VP_RD_BUF_UNK16_FIRMWARE 8U
#define ZOOM_INPUT 10U
#define ZOOM_INPUT_WIDTH 80U
#define ZOOM_OUTPUT_WIDTH (ZOOM_INPUT_WIDTH * RTDMA_BLOCK / ZOOM_INPUT)
#define ZOOM_OUTPUT_LINES 48U
#define ZOOM_INPUT_LINES (ZOOM_OUTPUT_LINES * ZOOM_INPUT / RTDMA_BLOCK)
#define ZOOM_PLANE_BYTES (ZOOM_INPUT_WIDTH * PLANE_LINES)
#define ZOOM_SOURCE0_Y BUFFER
#define ZOOM_SOURCE0_U (ZOOM_SOURCE0_Y + ZOOM_PLANE_BYTES)
#define ZOOM_SOURCE0_V (ZOOM_SOURCE0_U + ZOOM_PLANE_BYTES / 2)
#define ZOOM_SOURCE1_Y (ZOOM_SOURCE0_V + ZOOM_PLANE_BYTES / 2)
#define ZOOM_SOURCE1_U (ZOOM_SOURCE1_Y + ZOOM_PLANE_BYTES)
#define ZOOM_SOURCE1_V (ZOOM_SOURCE1_U + ZOOM_PLANE_BYTES / 2)
#define ZOOM_BUFFERS_PER_FRAME 2U
#define ZOOM_FRAMES 4U
#define STOP_SETTLE_US 400000U
#define ZOOM_ROUTE_FIRMWARE ((2U << W218X_DZ_CHANNEL_SELECT_UNK0_SHIFT) | (1U << W218X_DZ_CHANNEL_SELECT_UNK2_SHIFT) | \
	(1U << W218X_DZ_CHANNEL_SELECT_UNK4_SHIFT) | (1U << W218X_DZ_CHANNEL_SELECT_UNK6_SHIFT))
#define SCALED_Y 0x112800U
#define SCALED_U 0x112C80U
#define SCALED_V 0x112E00U
#define SCALED_BYTES 0x800U
#define RTDMA_BUFFER_COUNT 4U
#define RTDMA_BUFFER_REGISTERS_STEP (W218X_RTDMA_VP_WR_BUF1_Y_PNTR - W218X_RTDMA_VP_WR_BUF0_Y_PNTR)

enum jpeg_table {
	JPEG_TABLE_LUMA = 0,
	JPEG_TABLE_CHROMA = 1,
};

static const uint32_t ANNEX_K_LUMA_RECIPROCALS[16] = {
	0x0F171512, 0x15190F12, 0x13120E0F, 0x0F0D0A06, 0x090A0B0B, 0x0A050706, 0x08060405, 0x04040405,
	0x04040303, 0x02030303, 0x02030404, 0x03020302, 0x02020202, 0x02040302, 0x02020202, 0x02020202,
};

static const uint32_t ANNEX_K_CHROMA_RECIPROCALS[16] = {
	0x0F0E0E0A, 0x0C0A0509, 0x09050203, 0x04030202, 0x02020202, 0x02020202, 0x02020202, 0x02020202,
	0x02020202, 0x02020202, 0x02020202, 0x02020202, 0x02020202, 0x02020202, 0x02020202, 0x02020202,
};

static const uint8_t JPEG_FLAT_GREY[] = {
	0x28, 0xA2, 0x8A, 0x28, 0xA2, 0x8A, 0x28, 0xA2, 0x8A, 0x28, 0xA2, 0x8A, 0x28, 0xA2, 0x8A, 0x28,
	0xA2, 0x8A, 0xFF, 0xD9,
};

static const uint8_t JPEG_LEVELS[] = {
	0xBF, 0x45, 0x14, 0x55, 0xFA, 0xA1, 0x45, 0x14, 0x51, 0x45, 0x14, 0x51, 0x45, 0x14, 0x51, 0x45,
	0x14, 0x51, 0x45, 0x15, 0xFF, 0xFF, 0xFF, 0xD9,
};

static bool rtdma_vip_is_idle(void) {
	return (ati_mm_read(W218X_RTDMA_VIP_STA_ACK) & W218X_RTDMA_VIP_STA_ACK_IDLE) != 0;
}

static bool rtdma_vp_wr_is_idle(void) {
	return (ati_mm_read(W218X_RTDMA_VP_WR_STA_ACK) & W218X_RTDMA_VP_WR_STA_ACK_IDLE) != 0;
}

static bool rtdma_vp_rd_is_idle(void) {
	return (ati_mm_read(W218X_RTDMA_VP_RD_STA_ACK) & W218X_RTDMA_VP_RD_STA_ACK_IDLE) != 0;
}

static uint32_t frame_count(void) {
	return (ati_mm_read(W218X_RTDMA_VIP_STA_ACK) & W218X_RTDMA_VIP_STA_ACK_FRAME_COUNT) >>
		W218X_RTDMA_VIP_STA_ACK_FRAME_COUNT_SHIFT;
}

static uint8_t sram_read8(uint32_t address) {
	return ati_read(address & ~3U) >> ((address & 3) * 8);
}

static void sram_fill(uint32_t address, uint32_t bytes, uint32_t value) {
	for (uint32_t offset = 0; offset < bytes; offset += 4)
		ati_write32(address + offset, value);
}

static uint32_t plane_size(uint32_t width, uint32_t lines) {
	return ((width - 1) << W218X_RTDMA_VIP_PLANE_SIZE_PLANE_HSIZE_SHIFT) |
		((lines - 1) << W218X_RTDMA_VIP_PLANE_SIZE_PLANE_VSIZE_SHIFT);
}

static uint32_t block_size(uint32_t width, uint32_t lines) {
	return ((width - 1) << W218X_RTDMA_VP_WR_BLOCK_SIZE_BLOCK_HSIZE_SHIFT) |
		((lines - 1) << W218X_RTDMA_VP_WR_BLOCK_SIZE_BLOCK_VSIZE_SHIFT);
}

static uint32_t jm_image_size(uint32_t width, uint32_t lines) {
	return (width << W218X_JM_IMAGE_CNTRL_WIDTH_SHIFT) | (lines << W218X_JM_IMAGE_CNTRL_HEIGHT_SHIFT);
}

static void jpeg_reset(void) {
	uint32_t blocks = W218X_RBBM_SOFT_RESET_VIP | W218X_RBBM_SOFT_RESET_JPEG;
	ati_mm_update(W218X_RBBM_SOFT_RESET, 0, blocks);
	stopwatch_usleep_wd(JPEG_RESET_US);
	ati_mm_update(W218X_RBBM_SOFT_RESET, blocks, 0);
	stopwatch_usleep_wd(JPEG_RESET_US);
	ati_mm_update(W218X_JM_CONTROL, 0, W218X_JM_CONTROL_JM_SOFT_RESET);
	ati_mm_update(W218X_JM_CONTROL, W218X_JM_CONTROL_JM_SOFT_RESET, 0);
}

static void jpeg_load_table(enum jpeg_table table, const uint32_t *reciprocals) {
	uint32_t select = table << W218X_JM_CONTROL_JM_QTABLE_SELECT_SHIFT;
	ati_mm_update(W218X_JM_CONTROL, W218X_JM_CONTROL_JM_QTABLE_SELECT, select);
	for (uint32_t i = 0; i < 16; i++)
		ati_mm_write(W218X_JM_QTABLE, reciprocals[i]);
}

static void jpeg_configure_source(uint32_t format) {
	ati_mm_write(W218X_RTDMA_VP_RD_BUF, format);
	ati_mm_write(W218X_RTDMA_VP_RD_BUF0_Y_PNTR, JPEG_SOURCE_Y);
	ati_mm_write(W218X_RTDMA_VP_RD_BUF0_U_PNTR, JPEG_SOURCE_U);
	ati_mm_write(W218X_RTDMA_VP_RD_BUF0_V_PNTR, JPEG_SOURCE_V);
	for (uint32_t offset = W218X_RTDMA_VP_RD_BUF1_Y_PNTR; offset <= W218X_RTDMA_VP_RD_BUF3_V_PNTR; offset += 4)
		ati_mm_write(offset, 0);
	ati_mm_write(W218X_RTDMA_VP_RD_BUF_PITCH, PLANE_WIDTH);
	ati_mm_write(W218X_RTDMA_VP_RD_PLANE_SIZE, plane_size(PLANE_WIDTH, PLANE_LINES));
	ati_mm_write(W218X_RTDMA_VP_RD_BLOCK_SIZE, block_size(RTDMA_BLOCK, RTDMA_BLOCK));
	ati_mm_write(W218X_RTDMA_VP_RD_WATERMARK, RTDMA_WATERMARK);
}

static void jpeg_configure_output(void) {
	ati_mm_write(W218X_RTDMA_VP_WR_BUF, RTDMA_VP_WR_BUF_YUV420);
	ati_mm_write(W218X_RTDMA_VP_WR_BUF0_Y_PNTR, JPEG_OUTPUT);
	for (uint32_t offset = W218X_RTDMA_VP_WR_BUF0_U_PNTR; offset <= W218X_RTDMA_VP_WR_BUF3_V_PNTR; offset += 4)
		ati_mm_write(offset, 0);
	ati_mm_write(W218X_RTDMA_VP_WR_BUF_PITCH, 2 * JPEG_OUTPUT_PITCH);
	ati_mm_write(W218X_RTDMA_VP_WR_PLANE_SIZE, plane_size(JPEG_OUTPUT_PITCH, JPEG_OUTPUT_LINES));
	ati_mm_write(W218X_RTDMA_VP_WR_BLOCK_SIZE, block_size(RTDMA_BLOCK, 1));
	ati_mm_write(W218X_RTDMA_VP_WR_WATERMARK, RTDMA_WATERMARK);
	ati_mm_write(W218X_RTDMA_VP_WR_INT_CNTRL, RTDMA_VP_WR_ENABLE);
}

static bool jpeg_encode(uint32_t *elapsed_us) {
	jpeg_reset();
	sram_fill(JPEG_OUTPUT, JPEG_OUTPUT_BYTES, FILL);
	ati_mm_write(W218X_JM_CONTROL, 0);
	jpeg_load_table(JPEG_TABLE_LUMA, ANNEX_K_LUMA_RECIPROCALS);
	jpeg_load_table(JPEG_TABLE_CHROMA, ANNEX_K_CHROMA_RECIPROCALS);
	ati_mm_update(W218X_MMREG_C2C, W218X_MMREG_C2C_UNK0 | W218X_MMREG_C2C_UNK8,
		(JM_C2C_FIRMWARE_HIGH << W218X_MMREG_C2C_UNK8_SHIFT) | (JM_C2C_FIRMWARE_LOW << W218X_MMREG_C2C_UNK0_SHIFT));
	ati_mm_write(W218X_DZ_CNTL, 0);
	ati_mm_write(W218X_JM_IMAGE_CNTRL, jm_image_size(PLANE_WIDTH, PLANE_LINES));
	jpeg_configure_source(RTDMA_VP_RD_BUF_YUV422_PLANAR);
	jpeg_configure_output();
	ati_mm_write(W218X_JM_CONTROL, JM_CONTROL_FIRMWARE_FIELDS |
		W218X_JM_CONTROL_JM_CTL_FMT_CONV_YUV420 | W218X_JM_CONTROL_JM_CTL_INPUT_FMT_YUV422 |
		W218X_JM_CONTROL_JM_CTL_MODE_JPEG_ENCODE);

	ati_mm_write(W218X_RTDMA_VP_WR_STA_ACK, STA_ACK_ALL);
	ati_mm_write(W218X_RTDMA_VP_RD_STA_ACK, STA_ACK_ALL);
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_JPEG_STAT);
	stopwatch_t started = stopwatch_get();
	ati_mm_update(W218X_RTDMA_CNTL, 0, W218X_RTDMA_CNTL_START);
	while ((ati_mm_read(W218X_RTDMA_VP_WR_STA_ACK) & W218X_RTDMA_VP_WR_STA_ACK_IDLE) == 0) {
		if (stopwatch_elapsed_us(started) > JPEG_TIMEOUT_US)
			return false;
	}
	*elapsed_us = stopwatch_elapsed_us(started);
	return true;
}

static uint32_t jpeg_written_bytes(void) {
	uint32_t last = 0;
	for (uint32_t offset = 0; offset < JPEG_OUTPUT_BYTES; offset += 4) {
		if (ati_read(JPEG_OUTPUT + offset) != FILL)
			last = offset + 4;
	}
	return last;
}

static void jpeg_check_done(void) {
	uint32_t status = ati_mm_read(W218X_RTDMA_VP_WR_STA_ACK);
	uint32_t known = W218X_RTDMA_VP_WR_STA_ACK_INT_STA | W218X_RTDMA_VP_WR_STA_ACK_BUF0_STA |
		W218X_RTDMA_VP_WR_STA_ACK_IDLE | W218X_RTDMA_VP_WR_STA_ACK_FRAME_COUNT;
	uint32_t expected = W218X_RTDMA_VP_WR_STA_ACK_INT_STA | W218X_RTDMA_VP_WR_STA_ACK_BUF0_STA |
		W218X_RTDMA_VP_WR_STA_ACK_IDLE | (1 << W218X_RTDMA_VP_WR_STA_ACK_FRAME_COUNT_SHIFT);
	test_eq_u32("output channel: stream done, buffer 0 written, idle, one stream", expected, status & known);
	bool interrupt = (ati_mm_read(W218X_GEN_INT_STATUS) & W218X_GEN_INT_STATUS_JPEG_STAT) != 0;
	test_check("the JPEG interrupt status is set", interrupt);
	test_eq_u32("the word count covers exactly the bytes written", jpeg_written_bytes(),
		ati_mm_read(W218X_JM_JPEG_CNT) * 4);
}

static void jpeg_check_stream(const char *name, const uint8_t *expected, uint32_t size) {
	uint32_t mismatches = 0;
	for (uint32_t i = 0; i < size; i++)
		mismatches += sram_read8(JPEG_OUTPUT + i) != expected[i];
	test_eq_u32(name, 0, mismatches);
	test_eq_u32("stream length", size, ati_mm_read(W218X_JM_JPEG_CNT) * 4);
}

static void test_jpeg_known_streams(void) {
	test_category("JPEG encode of known images");
	uint32_t us = 0;
	sram_fill(JPEG_SOURCE_Y, PLANE_WIDTH * PLANE_LINES, 0x80808080);
	sram_fill(JPEG_SOURCE_U, PLANE_WIDTH * PLANE_LINES / 2, 0x80808080);
	sram_fill(JPEG_SOURCE_V, PLANE_WIDTH * PLANE_LINES / 2, 0x80808080);
	if (test_check("flat grey encode finishes", jpeg_encode(&us))) {
		jpeg_check_done();
		jpeg_check_stream("flat grey: 24 blocks of DC 0 and EOB in 4:2:0 order, then FF D9", JPEG_FLAT_GREY,
			sizeof(JPEG_FLAT_GREY));
	}

	sram_fill(JPEG_SOURCE_Y, PLANE_WIDTH * PLANE_LINES, 0xA0A0A0A0);
	sram_fill(JPEG_SOURCE_U, PLANE_WIDTH * PLANE_LINES / 2, 0xA0A0A0A0);
	sram_fill(JPEG_SOURCE_V, PLANE_WIDTH * PLANE_LINES / 2, 0x60606060);
	if (test_check("level encode finishes", jpeg_encode(&us))) {
		jpeg_check_stream("Y +32, Cb +32, Cr -32: DC 15, 15, -15 with luma Huffman codes, FF fill before D9",
			JPEG_LEVELS, sizeof(JPEG_LEVELS));
	}
}

static const struct camera_sensor *camera_open(void) {
	test_category("Camera sensor");
	ati_camera_start();
	uint32_t id = 0;
	const struct camera_sensor *sensor = camera_sensor_detect(&id);
	if (!test_check("a known sensor answers on the camera bus", sensor != NULL)) {
		printf("# sensor ID 0x%08lX\n", id);
		return NULL;
	}
	test_id_u32(sensor->name, sensor->id, id);
	bool controllable = sensor->set_fixed_exposure != NULL && sensor->set_vertical_blanking != NULL;
	if (!test_check("the sensor driver controls exposure and vertical blanking", controllable))
		return NULL;
	bool ready = sensor->initialize() && sensor->set_fixed_exposure(SHUTTER_ROWS);
	return test_check("sensor initializes with a fixed exposure", ready) ? sensor : NULL;
}

static void capture_configure(uint32_t capture_conf) {
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, 0);
	ati_mm_update(W218X_RBBM_SOFT_RESET, 0, W218X_RBBM_SOFT_RESET_VIP);
	ati_mm_update(W218X_RBBM_SOFT_RESET, W218X_RBBM_SOFT_RESET_VIP, 0);
	ati_mm_write(W218X_VIP_V_WINDOW, (PLANE_LINES - 1) << W218X_VIP_V_WINDOW_END_SHIFT);
	ati_mm_update(W218X_VIP_H_WINDOW, W218X_VIP_H_WINDOW_OFFSET | W218X_VIP_H_WINDOW_WIDTH | W218X_VIP_H_WINDOW_UNK28,
		LINE_BYTES << W218X_VIP_H_WINDOW_WIDTH_SHIFT);
	ati_mm_write(W218X_VIP_CAPTURE_CONF, capture_conf);
	ati_mm_write(W218X_VIP_PORT_CONF, W218X_VIP_PORT_CONF_INPUT_EN);
	ati_mm_write(W218X_RTDMA_VIP_BUF, 0);
	ati_mm_write(W218X_RTDMA_VIP_BUF0_Y_PNTR, BUFFER);
	ati_mm_write(W218X_RTDMA_VIP_BUF_PITCH, PITCH);
	ati_mm_write(W218X_RTDMA_VIP_PLANE_SIZE, plane_size(PLANE_WIDTH, PLANE_LINES));
	ati_mm_write(W218X_RTDMA_VIP_BLOCK_SIZE, (PLANE_LINES - 1) << W218X_RTDMA_VIP_BLOCK_SIZE_BLOCK_HSIZE_SHIFT);
	ati_mm_write(W218X_RTDMA_VIP_STA_ACK, STA_ACK_ALL);
}

static bool frame_count_wait_change(uint32_t from, stopwatch_t *at) {
	stopwatch_t started = stopwatch_get();
	while (frame_count() == from) {
		if (stopwatch_elapsed_us(started) > FRAME_TIMEOUT_US)
			return false;
		test_watchdog_serve();
	}
	*at = stopwatch_get();
	return true;
}

static bool frame_period_us(uint32_t *period_us) {
	stopwatch_t first;
	stopwatch_t last;
	if (!frame_count_wait_change(frame_count(), &first))
		return false;
	for (uint32_t i = 0; i < PERIOD_FRAMES; i++) {
		if (!frame_count_wait_change(frame_count(), &last))
			return false;
	}
	*period_us = (uint32_t) (stopwatch_elapsed_us(first) - stopwatch_elapsed_us(last)) / PERIOD_FRAMES;
	return true;
}

static void test_capture_enable(void) {
	test_category("VIP capture enable and RTDMA channel 0");
	test_check("channel 0 is idle at reset", rtdma_vip_is_idle());
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, W218X_VIP_CAPTURE_CNTL_START);
	test_eq_u32("START reads back 0 while capture is enabled", 0, ati_mm_read(W218X_VIP_CAPTURE_CNTL));
	test_check("capture enable takes channel 0 out of idle", !rtdma_vip_is_idle());
	test_check("channel 1 stays idle", rtdma_vp_wr_is_idle());
	test_check("channel 2 stays idle", rtdma_vp_rd_is_idle());
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, 0);
	test_check("capture disable returns channel 0 to idle", rtdma_vip_is_idle());
}

static void test_one_frame(void) {
	test_category("One-frame capture");
	sram_fill(BUFFER, BUFFER_BYTES, FILL);
	capture_configure(CAPTURE_CONF_STILL | W218X_VIP_CAPTURE_CONF_ONE_FRAME);
	uint32_t before = frame_count();
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, W218X_VIP_CAPTURE_CNTL_START);
	stopwatch_t done;
	if (!test_check("a frame arrives", frame_count_wait_change(before, &done)))
		return;
	stopwatch_usleep_wd(5000);
	uint32_t status = ati_mm_read(W218X_RTDMA_VIP_STA_ACK);
	uint32_t expected = W218X_RTDMA_VIP_STA_ACK_INT_STA | W218X_RTDMA_VIP_STA_ACK_BUF0_STA |
		W218X_RTDMA_VIP_STA_ACK_IDLE | ((before + 1) << W218X_RTDMA_VIP_STA_ACK_FRAME_COUNT_SHIFT);
	uint32_t known = W218X_RTDMA_VIP_STA_ACK_INT_STA | W218X_RTDMA_VIP_STA_ACK_BUF0_STA |
		W218X_RTDMA_VIP_STA_ACK_IDLE | W218X_RTDMA_VIP_STA_ACK_FRAME_COUNT;
	test_eq_u32("buffer 0 done, interrupt status, channel idle, frame count + 1", expected, status & known);

	uint32_t unwritten = 0;
	uint32_t gap_written = 0;
	for (uint32_t line = 0; line < PLANE_LINES; line++) {
		for (uint32_t offset = 0; offset < LINE_BYTES; offset += 4)
			unwritten += ati_read(BUFFER + line * PITCH + offset) == FILL;
		for (uint32_t offset = LINE_BYTES; offset < PITCH; offset += 4)
			gap_written += ati_read(BUFFER + line * PITCH + offset) != FILL;
	}
	uint32_t guard_written = 0;
	for (uint32_t offset = PLANE_LINES * PITCH; offset < BUFFER_BYTES; offset += 4)
		guard_written += ati_read(BUFFER + offset) != FILL;
	test_eq_u32("every word of the 64 x 16 plane is written", 0, unwritten);
	test_eq_u32("the bytes between the line end and the pitch stay untouched", 0, gap_written);
	test_eq_u32("the lines after the plane stay untouched", 0, guard_written);

	stopwatch_usleep_wd(400000);
	test_eq_u32("no second frame follows", before + 1, frame_count());
	uint32_t acknowledged = W218X_RTDMA_VIP_STA_ACK_INT_STA | W218X_RTDMA_VIP_STA_ACK_BUF0_STA;
	ati_mm_write(W218X_RTDMA_VIP_STA_ACK, acknowledged);
	test_eq_u32("writing 1 acknowledges the interrupt and buffer status", 0,
		ati_mm_read(W218X_RTDMA_VIP_STA_ACK) & acknowledged);
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, 0);
}

static void test_continuous_frames(void) {
	test_category("Continuous capture");
	capture_configure(CAPTURE_CONF_STILL);
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, W218X_VIP_CAPTURE_CNTL_START);
	stopwatch_t at;
	bool stepped = true;
	uint32_t count = frame_count();
	uint32_t count_mask = W218X_RTDMA_VIP_STA_ACK_FRAME_COUNT >> W218X_RTDMA_VIP_STA_ACK_FRAME_COUNT_SHIFT;
	for (uint32_t frame = 0; frame < 20; frame++) {
		if (!frame_count_wait_change(count, &at)) {
			stepped = false;
			break;
		}
		uint32_t next = frame_count();
		stepped &= next == ((count + 1) & count_mask);
		count = next;
	}
	test_check("the frame count steps by one per frame for 20 frames and wraps", stepped);
	test_check("the channel stays busy while capturing", !rtdma_vip_is_idle());
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, 0);
}

static uint32_t vip_filled_buffer_wait(void) {
	stopwatch_t at;
	ati_mm_write(W218X_RTDMA_VIP_STA_ACK, STA_ACK_ALL);
	if (!test_check_invariant("a frame arrives", frame_count_wait_change(frame_count(), &at)))
		return 0;
	uint32_t filled = ati_mm_read(W218X_RTDMA_VIP_STA_ACK) & (W218X_RTDMA_VIP_STA_ACK_BUF0_STA |
		W218X_RTDMA_VIP_STA_ACK_BUF1_STA | W218X_RTDMA_VIP_STA_ACK_BUF2_STA | W218X_RTDMA_VIP_STA_ACK_BUF3_STA);
	return filled / W218X_RTDMA_VIP_STA_ACK_BUF0_STA;
}

static uint32_t vip_get_busy_buffers(void) {
	return ati_mm_read(W218X_RTDMA_VIP_BUF_STATUS) & W218X_RTDMA_VIP_BUF_STATUS_BUSY;
}

static void capture_start_buffers(uint32_t options) {
	capture_configure(0);
	for (uint32_t i = 0; i < RTDMA_BUFFER_COUNT; i++)
		ati_mm_write(W218X_RTDMA_VIP_BUF0_Y_PNTR + i * RTDMA_BUFFER_REGISTERS_STEP, BUFFER);
	ati_mm_write(W218X_RTDMA_VIP_BUF, ((RTDMA_BUFFER_COUNT - 1) << W218X_RTDMA_VIP_BUF_NUM_OF_BUF_SHIFT) | options);
	ati_mm_write(W218X_RTDMA_VIP_BUF_STATUS, W218X_RTDMA_VIP_BUF_STATUS_BUSY);
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, W218X_VIP_CAPTURE_CNTL_START);
}

static void test_buffer_ownership(void) {
	test_category("Capture into four buffers");
	capture_start_buffers(0);
	for (uint32_t frame = 0; frame < RTDMA_BUFFER_COUNT + 2; frame++)
		test_eq_u32("without SKIP_BUSY the buffers take turns", BIT(frame % RTDMA_BUFFER_COUNT), vip_filled_buffer_wait());
	test_eq_u32("all buffers are busy", 0xF, vip_get_busy_buffers());
	test_eq_u32("RTDMA_VIP_DONE_FIFO stays empty", 0, ati_mm_read(W218X_RTDMA_VIP_DONE_COUNT));

	for (uint32_t start = 0; start < RTDMA_BUFFER_COUNT; start++) {
		capture_start_buffers(start << W218X_RTDMA_VIP_BUF_START_BUF_SHIFT);
		uint32_t next = (start + 1) % RTDMA_BUFFER_COUNT;
		test_eq_u32("the first frame fills START_BUF", BIT(start), vip_filled_buffer_wait());
		uint32_t status = ati_mm_read(W218X_RTDMA_VIP_STA_ACK);
		test_eq_u32("INT_BUF names it", start, (status & W218X_RTDMA_VIP_STA_ACK_INT_BUF) >>
			W218X_RTDMA_VIP_STA_ACK_INT_BUF_SHIFT);
		test_check("BUF_DONE is set", (status & W218X_RTDMA_VIP_STA_ACK_BUF_DONE) != 0);
		test_eq_u32("the second one fills the next buffer", BIT(next), vip_filled_buffer_wait());
		ati_mm_write(W218X_RTDMA_VIP_BUF_STATUS, BIT(start));
		test_eq_u32("UNK8 remembers both, also the released one",
			((BIT(start) | BIT(next)) << W218X_RTDMA_VIP_BUF_STATUS_UNK8_SHIFT) | BIT(next),
			ati_mm_read(W218X_RTDMA_VIP_BUF_STATUS));
	}

	capture_start_buffers(W218X_RTDMA_VIP_BUF_SKIP_BUSY);
	for (uint32_t frame = 0; frame < RTDMA_BUFFER_COUNT; frame++)
		test_eq_u32("SKIP_BUSY fills the free buffers in turn", BIT(frame), vip_filled_buffer_wait());
	test_eq_u32("a frame without a free buffer counts but fills none", 0, vip_filled_buffer_wait());
	ati_mm_write(W218X_RTDMA_VIP_BUF_STATUS, BIT(2));
	test_eq_u32("writing 1 releases one buffer", 0xB, vip_get_busy_buffers());
	test_eq_u32("the next frame fills it", BIT(2), vip_filled_buffer_wait());

	uint32_t firmware_buffers = (BIT(2) | BIT(3)) << W218X_RTDMA_VIP_BUF_BUSY_INIT_SHIFT;
	capture_start_buffers(W218X_RTDMA_VIP_BUF_SKIP_BUSY | firmware_buffers);
	test_eq_u32("BUSY_INIT 2 and 3: frame 0 fills buffer 0", BIT(0), vip_filled_buffer_wait());
	test_eq_u32("and marks buffers 2 and 3 busy", 0xD, vip_get_busy_buffers());
	test_eq_u32("frame 1 fills buffer 1", BIT(1), vip_filled_buffer_wait());
	test_eq_u32("frame 2 finds no free buffer", 0, vip_filled_buffer_wait());
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, 0);
}

static uint32_t preview_image_count(void) {
	return (ati_mm_read(W218X_RTDMA_VP_WR_STA_ACK) & W218X_RTDMA_VP_WR_STA_ACK_FRAME_COUNT) >>
		W218X_RTDMA_VP_WR_STA_ACK_FRAME_COUNT_SHIFT;
}

static void zoom_configure(void) {
	jpeg_reset();
	capture_configure(CAPTURE_CONF_STILL);
	ati_mm_write(W218X_VIP_V_WINDOW, (ZOOM_INPUT_LINES - 1) << W218X_VIP_V_WINDOW_END_SHIFT);
	ati_mm_write(W218X_VIP_H_WINDOW, (ZOOM_INPUT_WIDTH * 2) << W218X_VIP_H_WINDOW_WIDTH_SHIFT);
	ati_mm_write(W218X_RTDMA_VIP_BUF, (1U << W218X_RTDMA_VIP_BUF_NUM_OF_BUF_SHIFT) |
		W218X_RTDMA_VIP_BUF_NUM_OF_PLANES_PLANAR | W218X_RTDMA_VIP_BUF_BUF_FORMAT_YUV422);
	ati_mm_write(W218X_RTDMA_VIP_BUF_PITCH, ZOOM_INPUT_WIDTH);
	ati_mm_write(W218X_RTDMA_VIP_PLANE_SIZE, plane_size(ZOOM_INPUT_WIDTH, PLANE_LINES));
	jpeg_configure_source(RTDMA_VP_RD_BUF_YUV422_PLANAR | W218X_RTDMA_VP_RD_BUF_FOLLOW_VIP |
		W218X_RTDMA_VP_RD_BUF_FIFO_MODE | (VP_RD_BUF_UNK16_FIRMWARE << W218X_RTDMA_VP_RD_BUF_UNK16_SHIFT));
	ati_mm_write(W218X_RTDMA_VIP_BUF0_Y_PNTR, ZOOM_SOURCE0_Y);
	ati_mm_write(W218X_RTDMA_VIP_BUF0_U_PNTR, ZOOM_SOURCE0_U);
	ati_mm_write(W218X_RTDMA_VIP_BUF0_V_PNTR, ZOOM_SOURCE0_V);
	ati_mm_write(W218X_RTDMA_VIP_BUF1_Y_PNTR, ZOOM_SOURCE1_Y);
	ati_mm_write(W218X_RTDMA_VIP_BUF1_U_PNTR, ZOOM_SOURCE1_U);
	ati_mm_write(W218X_RTDMA_VIP_BUF1_V_PNTR, ZOOM_SOURCE1_V);
	ati_mm_write(W218X_RTDMA_VP_RD_BUF0_Y_PNTR, ZOOM_SOURCE0_Y);
	ati_mm_write(W218X_RTDMA_VP_RD_BUF0_U_PNTR, ZOOM_SOURCE0_U);
	ati_mm_write(W218X_RTDMA_VP_RD_BUF0_V_PNTR, ZOOM_SOURCE0_V);
	ati_mm_write(W218X_RTDMA_VP_RD_BUF1_Y_PNTR, ZOOM_SOURCE1_Y);
	ati_mm_write(W218X_RTDMA_VP_RD_BUF1_U_PNTR, ZOOM_SOURCE1_U);
	ati_mm_write(W218X_RTDMA_VP_RD_BUF1_V_PNTR, ZOOM_SOURCE1_V);
	ati_mm_write(W218X_RTDMA_VP_RD_BUF_PITCH, ZOOM_INPUT_WIDTH);
	ati_mm_write(W218X_RTDMA_VP_RD_PLANE_SIZE, plane_size(ZOOM_INPUT_WIDTH, ZOOM_INPUT_LINES));
	ati_mm_write(W218X_RTDMA_VP_RD_BLOCK_SIZE, block_size(ZOOM_INPUT, ZOOM_INPUT));
	ati_mm_write(W218X_JM_IMAGE_CNTRL, jm_image_size(ZOOM_OUTPUT_WIDTH, ZOOM_OUTPUT_LINES));
	ati_mm_write(W218X_DZ_CNTL, W218X_DZ_CNTL_ENABLE | (ZOOM_INPUT << W218X_DZ_CNTL_ZOOM_SHIFT));
	ati_mm_write(W218X_DZ_CHANNEL_SELECT, ZOOM_ROUTE_FIRMWARE);
	ati_mm_write(W218X_RTDMA_VP_WR_BUF, RTDMA_VP_WR_BUF_YUV420_PLANAR);
	ati_mm_write(W218X_RTDMA_VP_WR_BUF0_Y_PNTR, SCALED_Y);
	ati_mm_write(W218X_RTDMA_VP_WR_BUF0_U_PNTR, SCALED_U);
	ati_mm_write(W218X_RTDMA_VP_WR_BUF0_V_PNTR, SCALED_V);
	ati_mm_write(W218X_RTDMA_VP_WR_BUF_PITCH, PLANE_WIDTH);
	ati_mm_write(W218X_RTDMA_VP_WR_PLANE_SIZE, plane_size(ZOOM_OUTPUT_WIDTH / 4, ZOOM_OUTPUT_LINES / 4));
	ati_mm_write(W218X_RTDMA_VP_WR_BLOCK_SIZE, block_size(RTDMA_BLOCK / 4, RTDMA_BLOCK / 4));
	ati_mm_write(W218X_RTDMA_VP_WR_WATERMARK, RTDMA_WATERMARK);
	ati_mm_write(W218X_RTDMA_VP_WR_INT_CNTRL, 0);
	ati_mm_write(W218X_JM_CONTROL, JM_CONTROL_FIRMWARE_FIELDS | (2U << W218X_JM_CONTROL_JM_DECODE_SCALE_SHIFT) |
		W218X_JM_CONTROL_JM_CTL_MODE_JPEG_PREVIEW | W218X_JM_CONTROL_JM_CTL_INPUT_FMT_YUV422 |
		W218X_JM_CONTROL_JM_CTL_FMT_CONV_YUV420);
}

static void test_zoomed_preview(void) {
	test_category("Zoomed preview from the capture buffers");
	zoom_configure();
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, W218X_VIP_CAPTURE_CNTL_START);
	bool is_aligned = true;
	for (uint32_t frame = 1; frame <= ZOOM_FRAMES; frame++) {
		stopwatch_t started = stopwatch_get();
		while (preview_image_count() < frame && stopwatch_elapsed_us(started) < FRAME_TIMEOUT_US)
			test_watchdog_serve();
		is_aligned &= preview_image_count() == frame && frame_count() == frame * ZOOM_BUFFERS_PER_FRAME;
	}
	test_check("blocks of 10 lines cross the ends of the 16-line buffers: every frame gives one image", is_aligned);
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, 0);
	jpeg_reset();
	ati_mm_write(W218X_DZ_CNTL, 0);
	ati_mm_write(W218X_DZ_CHANNEL_SELECT, 0);
}

static void test_stop_in_frame(uint32_t capture_conf, const char *name) {
	zoom_configure();
	ati_mm_write(W218X_VIP_CAPTURE_CONF, capture_conf);
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, W218X_VIP_CAPTURE_CNTL_START);
	stopwatch_t first_buffer;
	bool is_started = frame_count_wait_change(0, &first_buffer);
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, 0);
	stopwatch_usleep_wd(STOP_SETTLE_US);
	uint32_t mask = W218X_RTDMA_VP_WR_STA_ACK_IDLE | W218X_RTDMA_VP_WR_STA_ACK_FRAME_COUNT;
	uint32_t expected = W218X_RTDMA_VP_WR_STA_ACK_IDLE | (1 << W218X_RTDMA_VP_WR_STA_ACK_FRAME_COUNT_SHIFT);
	bool is_complete = is_started && frame_count() == ZOOM_BUFFERS_PER_FRAME && rtdma_vip_is_idle() &&
		(ati_mm_read(W218X_RTDMA_VP_WR_STA_ACK) & mask) == expected;
	test_check(name, is_complete);
	jpeg_reset();
	ati_mm_write(W218X_DZ_CNTL, 0);
	ati_mm_write(W218X_DZ_CHANNEL_SELECT, 0);
}

static void test_stops_in_frame(void) {
	test_category("Stop in the middle of a frame");
	test_stop_in_frame(CAPTURE_CONF_STILL | W218X_VIP_CAPTURE_CONF_ONE_FRAME,
		"one-frame capture: the frame and its image complete, both channels are idle");
	test_stop_in_frame(CAPTURE_CONF_STILL,
		"continuous capture: the frame and its image complete, both channels are idle");
}

static void test_frame_period(const struct camera_sensor *sensor) {
	test_category("Frame period follows the sensor");
	static const uint16_t BLANKING_ROWS[] = { 100, 400, 700 };
	uint32_t period_us[ARRAY_SIZE(BLANKING_ROWS)] = { 0 };
	capture_configure(CAPTURE_CONF_STILL);
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, W218X_VIP_CAPTURE_CNTL_START);
	for (uint32_t i = 0; i < ARRAY_SIZE(BLANKING_ROWS); i++) {
		if (!test_check("vertical blanking write", sensor->set_vertical_blanking(BLANKING_ROWS[i])))
			return;
		if (!test_check("frames keep arriving", frame_period_us(&period_us[i])))
			return;
		printf("# vertical blanking %u rows: frame period %lu us\n", BLANKING_ROWS[i], period_us[i]);
	}
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, 0);
	uint32_t first_step = period_us[1] - period_us[0];
	uint32_t second_step = period_us[2] - period_us[1];
	bool longer = period_us[1] > period_us[0] && period_us[2] > period_us[1];
	test_check("more blanking rows give a longer frame period", longer);
	test_check("equal blanking steps give equal period steps within 3 %",
		first_step * 100 <= second_step * 103 && second_step * 100 <= first_step * 103);
}

static void test_jpeg_route(void) {
	test_category("VIP frames routed to the JPEG path");
	sram_fill(BUFFER, BUFFER_BYTES, FILL);
	capture_configure(CAPTURE_CONF_STILL);
	ati_mm_write(W218X_VIP_FIELD_CNTL, W218X_VIP_FIELD_CNTL_TO_JPEG);
	uint32_t before = frame_count();
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, W218X_VIP_CAPTURE_CNTL_START);
	stopwatch_usleep_wd(500000);
	test_eq_u32("VIP_FIELD_CNTL.TO_JPEG set: no frame reaches channel 0", before, frame_count());
	test_eq_u32("the channel 0 buffer stays untouched", FILL, ati_read(BUFFER));

	capture_configure(CAPTURE_CONF_STILL);
	ati_mm_write(W218X_VIP_FIELD_CNTL, W218X_VIP_FIELD_CNTL_TO_JPEG | FIELD_CNTL_KEEP_CHANNEL);
	before = frame_count();
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, W218X_VIP_CAPTURE_CNTL_START);
	stopwatch_t kept_at;
	test_check("TO_JPEG with FIELD_CNTL 1: frames reach channel 0 too", frame_count_wait_change(before, &kept_at));

	capture_configure(CAPTURE_CONF_STILL);
	ati_mm_write(W218X_VIP_FIELD_CNTL, 0);
	before = frame_count();
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, W218X_VIP_CAPTURE_CNTL_START);
	stopwatch_t at;
	test_check("TO_JPEG clear: frames reach channel 0 again", frame_count_wait_change(before, &at));
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, 0);
}

static bool jpeg_scale_run(void) {
	ati_mm_write(W218X_RTDMA_VP_WR_STA_ACK, STA_ACK_ALL);
	ati_mm_write(W218X_RTDMA_VP_RD_STA_ACK, STA_ACK_ALL);
	stopwatch_t started = stopwatch_get();
	ati_mm_update(W218X_RTDMA_CNTL, 0, W218X_RTDMA_CNTL_START);
	while (!rtdma_vp_wr_is_idle()) {
		if (stopwatch_elapsed_us(started) > JPEG_TIMEOUT_US)
			return false;
	}
	return true;
}

static bool jpeg_scale(uint32_t scale_shift) {
	uint32_t divider = 1U << scale_shift;
	jpeg_reset();
	sram_fill(SCALED_Y, SCALED_BYTES, FILL);
	ati_mm_write(W218X_JM_CONTROL, 0);
	ati_mm_write(W218X_DZ_CNTL, 0);
	ati_mm_write(W218X_JM_IMAGE_CNTRL, jm_image_size(PLANE_WIDTH, PLANE_LINES));
	jpeg_configure_source(RTDMA_VP_RD_BUF_YUV420_PLANAR);
	ati_mm_write(W218X_RTDMA_VP_WR_BUF, RTDMA_VP_WR_BUF_YUV420_PLANAR);
	ati_mm_write(W218X_RTDMA_VP_WR_BUF0_Y_PNTR, SCALED_Y);
	ati_mm_write(W218X_RTDMA_VP_WR_BUF0_U_PNTR, SCALED_U);
	ati_mm_write(W218X_RTDMA_VP_WR_BUF0_V_PNTR, SCALED_V);
	for (uint32_t offset = W218X_RTDMA_VP_WR_BUF1_Y_PNTR; offset <= W218X_RTDMA_VP_WR_BUF3_V_PNTR; offset += 4)
		ati_mm_write(offset, 0);
	ati_mm_write(W218X_RTDMA_VP_WR_BUF_PITCH, PLANE_WIDTH);
	ati_mm_write(W218X_RTDMA_VP_WR_PLANE_SIZE, plane_size(PLANE_WIDTH / divider, PLANE_LINES / divider));
	ati_mm_write(W218X_RTDMA_VP_WR_BLOCK_SIZE, block_size(RTDMA_BLOCK / divider, RTDMA_BLOCK / divider));
	ati_mm_write(W218X_RTDMA_VP_WR_WATERMARK, RTDMA_WATERMARK);
	ati_mm_write(W218X_RTDMA_VP_WR_INT_CNTRL, 0);
	ati_mm_write(W218X_JM_CONTROL, JM_CONTROL_FIRMWARE_FIELDS |
		(scale_shift << W218X_JM_CONTROL_JM_DECODE_SCALE_SHIFT) |
		W218X_JM_CONTROL_JM_CTL_MODE_JPEG_PREVIEW);
	return jpeg_scale_run();
}

static uint32_t plane_mismatches(
	uint32_t plane,
	uint32_t pitch,
	uint32_t width,
	uint32_t lines,
	uint8_t value,
	uint8_t column_step
) {
	uint32_t mismatches = 0;
	for (uint32_t line = 0; line <= lines; line++) {
		for (uint32_t x = 0; x < pitch; x++) {
			bool inside = line < lines && x < width;
			uint8_t expected = inside ? value + (x & ~3U) * column_step : (FILL & 0xFF);
			mismatches += sram_read8(plane + line * pitch + x) != expected;
		}
	}
	return mismatches;
}

static void scale_configure_buffers(uint32_t start_buffer, uint32_t options) {
	ati_mm_write(W218X_RTDMA_VP_WR_BUF, RTDMA_VP_WR_BUF_YUV420_PLANAR | options |
		((RTDMA_BUFFER_COUNT - 1) << W218X_RTDMA_VP_WR_BUF_NUM_OF_BUF_SHIFT) |
		(start_buffer << W218X_RTDMA_VP_WR_BUF_START_BUF_SHIFT));
}

static uint32_t done_fifo_pop(void) {
	return ati_mm_read(W218X_RTDMA_VP_WR_DONE_FIFO) & W218X_RTDMA_VP_WR_DONE_FIFO_BUF;
}

static void done_fifo_drain(void) {
	for (uint32_t i = 0; i < RTDMA_BUFFER_COUNT && ati_mm_read(W218X_RTDMA_VP_WR_DONE_COUNT) != 0; i++)
		done_fifo_pop();
}

static void test_done_fifo(void) {
	static const uint8_t BUFFERS[] = { 2, 3, 0, 1 };
	test_category("RTDMA channel 1 finished buffers");
	if (!test_check("the scaler works", jpeg_scale(0)))
		return;
	for (uint32_t i = 1; i < RTDMA_BUFFER_COUNT; i++) {
		uint32_t registers = i * RTDMA_BUFFER_REGISTERS_STEP;
		ati_mm_write(W218X_RTDMA_VP_WR_BUF0_Y_PNTR + registers, SCALED_Y);
		ati_mm_write(W218X_RTDMA_VP_WR_BUF0_U_PNTR + registers, SCALED_U);
		ati_mm_write(W218X_RTDMA_VP_WR_BUF0_V_PNTR + registers, SCALED_V);
	}
	done_fifo_drain();
	for (uint32_t i = 0; i < ARRAY_SIZE(BUFFERS); i++) {
		scale_configure_buffers(BUFFERS[i], W218X_RTDMA_VP_WR_BUF_SKIP_BUSY);
		test_check("the image finishes", jpeg_scale_run());
		test_eq_u32("only its buffer is busy", BIT(BUFFERS[i]), ati_mm_read(W218X_RTDMA_VP_WR_BUF_STATUS));
		test_eq_u32("the FIFO grows by one", i + 1, ati_mm_read(W218X_RTDMA_VP_WR_DONE_COUNT));
	}
	scale_configure_buffers(3, W218X_RTDMA_VP_WR_BUF_SKIP_BUSY);
	test_check("the fifth image finishes", jpeg_scale_run());
	test_eq_u32("the full FIFO keeps four entries", 4, ati_mm_read(W218X_RTDMA_VP_WR_DONE_COUNT));
	for (uint32_t i = 0; i < ARRAY_SIZE(BUFFERS); i++)
		test_eq_u32("reads return the first four in order", BUFFERS[i], done_fifo_pop());
	test_eq_u32("the FIFO is empty", 0, ati_mm_read(W218X_RTDMA_VP_WR_DONE_COUNT));
	ati_mm_write(W218X_RTDMA_VP_WR_BUF_STATUS, BIT(3));
	test_eq_u32("writing 1 releases the buffer", 0, ati_mm_read(W218X_RTDMA_VP_WR_BUF_STATUS));

	uint32_t drop = W218X_RTDMA_VP_WR_BUF_SKIP_BUSY | W218X_RTDMA_VP_WR_BUF_DROP_BUSY;
	scale_configure_buffers(0, drop | W218X_RTDMA_VP_WR_BUF_BUSY_INIT);
	ati_mm_write(W218X_RTDMA_VP_WR_BUF_STATUS, W218X_RTDMA_VP_WR_BUF_STATUS_BUSY);
	test_check("an image with BUSY_INIT finishes", jpeg_scale_run());
	test_eq_u32("all buffers are busy", 0xF, ati_mm_read(W218X_RTDMA_VP_WR_BUF_STATUS));
	uint32_t count = ati_mm_read(W218X_RTDMA_VP_WR_DONE_COUNT);
	test_check("the next image finishes", jpeg_scale_run());
	test_eq_u32("DROP_BUSY keeps it out of the FIFO", count, ati_mm_read(W218X_RTDMA_VP_WR_DONE_COUNT));
	ati_mm_write(W218X_RTDMA_VP_WR_BUF_STATUS, BIT(2));
	done_fifo_drain();
	test_check("an image after the release of buffer 2 finishes", jpeg_scale_run());
	test_eq_u32("it is not dropped", 1, ati_mm_read(W218X_RTDMA_VP_WR_DONE_COUNT));
	test_eq_u32("and goes to the start buffer", 0, done_fifo_pop());
}

static void test_jpeg_scale(void) {
	test_category("JPEG block YUV scaling (firmware decode-scale mode)");
	for (uint32_t line = 0; line < PLANE_LINES; line++) {
		for (uint32_t x = 0; x < PLANE_WIDTH; x += 4)
			ati_write32(JPEG_SOURCE_Y + line * PLANE_WIDTH + x, (x * 4) * 0x01010101U);
	}
	sram_fill(JPEG_SOURCE_U, PLANE_WIDTH * PLANE_LINES / 4, 0x70707070);
	sram_fill(JPEG_SOURCE_V, PLANE_WIDTH * PLANE_LINES / 4, 0x90909090);
	if (test_check("scale 1/1 finishes", jpeg_scale(0))) {
		uint32_t known = W218X_RTDMA_VP_WR_STA_ACK_INT_STA | W218X_RTDMA_VP_WR_STA_ACK_BUF0_STA |
			W218X_RTDMA_VP_WR_STA_ACK_IDLE | W218X_RTDMA_VP_WR_STA_ACK_FRAME_COUNT;
		uint32_t expected = W218X_RTDMA_VP_WR_STA_ACK_INT_STA | W218X_RTDMA_VP_WR_STA_ACK_BUF0_STA |
			W218X_RTDMA_VP_WR_STA_ACK_IDLE | (1 << W218X_RTDMA_VP_WR_STA_ACK_FRAME_COUNT_SHIFT);
		test_eq_u32("output channel: done, buffer 0 written, idle, one frame", expected,
			ati_mm_read(W218X_RTDMA_VP_WR_STA_ACK) & known);
		test_eq_u32("1/1: the Y ramp is copied exactly", 0,
			plane_mismatches(SCALED_Y, PLANE_WIDTH, PLANE_WIDTH, PLANE_LINES, 0x00, 4));
		test_eq_u32("1/1: the 32 x 8 U plane is copied exactly", 0,
			plane_mismatches(SCALED_U, PLANE_WIDTH / 2, PLANE_WIDTH / 2, PLANE_LINES / 2, 0x70, 0));
	}

	if (test_check("scale 1/8 finishes", jpeg_scale(3))) {
		uint32_t luma[] = { ati_read(SCALED_Y), ati_read(SCALED_Y + 4), ati_read(SCALED_Y + PLANE_WIDTH),
			ati_read(SCALED_Y + PLANE_WIDTH + 4) };
		static const uint32_t EXPECTED[] = { 0x6E4E2E0E, 0xEECEAE8E, 0x6E4E2E0E, 0xEECEAE8E };
		test_eq_memory("1/8: Y is pixels 3 to 7 of every 8, weighted 1 2 2 2 1", EXPECTED, luma, sizeof(luma));
		test_eq_u32("1/8: U becomes 4 x 1", 0x70707070, ati_read(SCALED_U));
	}

	sram_fill(JPEG_SOURCE_Y, PLANE_WIDTH * PLANE_LINES, 0xA0A0A0A0);
	if (test_check("scale 1/2 finishes", jpeg_scale(1))) {
		test_eq_u32("1/2: a flat Y plane becomes flat 32 x 8, the rest of each pitch untouched", 0,
			plane_mismatches(SCALED_Y, PLANE_WIDTH, PLANE_WIDTH / 2, PLANE_LINES / 2, 0xA0, 0));
		test_eq_u32("1/2: U becomes 16 x 4 with a pitch of 32", 0,
			plane_mismatches(SCALED_U, PLANE_WIDTH / 2, PLANE_WIDTH / 4, PLANE_LINES / 4, 0x70, 0));
		test_eq_u32("1/2: V becomes 16 x 4 with a pitch of 32", 0,
			plane_mismatches(SCALED_V, PLANE_WIDTH / 2, PLANE_WIDTH / 4, PLANE_LINES / 4, 0x90, 0));
	}
}

static void test_jpeg_camera_frame(void) {
	test_category("JPEG encode of a camera frame");
	sram_fill(JPEG_SOURCE_Y, JPEG_OUTPUT - JPEG_SOURCE_Y, FILL);
	capture_configure(CAPTURE_CONF_STILL | W218X_VIP_CAPTURE_CONF_ONE_FRAME);
	ati_mm_write(W218X_RTDMA_VIP_BUF, W218X_RTDMA_VIP_BUF_NUM_OF_PLANES_PLANAR | W218X_RTDMA_VIP_BUF_BUF_FORMAT_YUV422);
	ati_mm_write(W218X_RTDMA_VIP_BUF0_Y_PNTR, JPEG_SOURCE_Y);
	ati_mm_write(W218X_RTDMA_VIP_BUF0_U_PNTR, JPEG_SOURCE_U);
	ati_mm_write(W218X_RTDMA_VIP_BUF0_V_PNTR, JPEG_SOURCE_V);
	ati_mm_write(W218X_RTDMA_VIP_BUF_PITCH, PLANE_WIDTH);
	uint32_t before = frame_count();
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, W218X_VIP_CAPTURE_CNTL_START);
	stopwatch_t at;
	bool captured = frame_count_wait_change(before, &at);
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, 0);
	if (!test_check("a planar frame arrives", captured))
		return;
	uint32_t unwritten = 0;
	for (uint32_t offset = 0; offset < PLANE_WIDTH * PLANE_LINES; offset += 4)
		unwritten += ati_read(JPEG_SOURCE_Y + offset) == FILL;
	for (uint32_t offset = 0; offset < PLANE_WIDTH * PLANE_LINES / 2; offset += 4) {
		unwritten += ati_read(JPEG_SOURCE_U + offset) == FILL;
		unwritten += ati_read(JPEG_SOURCE_V + offset) == FILL;
	}
	test_eq_u32("the frame fills the Y, U and V source planes", 0, unwritten);

	uint32_t us = 0;
	if (!test_check("the encode finishes", jpeg_encode(&us)))
		return;
	uint32_t size = ati_mm_read(W218X_JM_JPEG_CNT) * 4;
	printf("# 64 x 16 camera frame: %lu bytes in %lu us\n", size, us);
	jpeg_check_done();
	bool eoi = size >= 2 && sram_read8(JPEG_OUTPUT + size - 2) == 0xFF && sram_read8(JPEG_OUTPUT + size - 1) == 0xD9;
	if (!test_check("the stream ends with FF D9", eoi))
		return;
	uint32_t end = size - 2;
	while (end > 0 && sram_read8(JPEG_OUTPUT + end - 1) == 0xFF)
		end--;
	uint32_t unstuffed = 0;
	for (uint32_t i = 0; i + 1 < end; i++) {
		if (sram_read8(JPEG_OUTPUT + i) == 0xFF && sram_read8(JPEG_OUTPUT + i + 1) != 0x00)
			unstuffed++;
	}
	test_eq_u32("every FF inside the scan is followed by a stuffed 00", 0, unstuffed);
}

static void test_jpeg_start(void) {
	test_category("RTDMA start for channels 1 and 2");
	ati_mm_update(W218X_RTDMA_CNTL, 0, W218X_RTDMA_CNTL_START);
	test_check("RTDMA_CNTL.START takes channel 1 out of idle", !rtdma_vp_wr_is_idle());
	test_eq_u32("RTDMA_CNTL.START reads 0 while the channels run", 0,
		ati_mm_read(W218X_RTDMA_CNTL) & W218X_RTDMA_CNTL_START);
	test_check("RTDMA_CNTL.START takes channel 2 out of idle", !rtdma_vp_rd_is_idle());
	test_check("channel 0 stays idle", rtdma_vip_is_idle());
}

static void test_source_loss(void) {
	test_category("Camera power lost in the middle of a frame");
	zoom_configure();
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, W218X_VIP_CAPTURE_CNTL_START);
	stopwatch_t first_buffer;
	bool is_started = frame_count_wait_change(0, &first_buffer);
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, 0);
	ati_camera_stop();
	stopwatch_usleep_wd(STOP_SETTLE_US);
	test_check("the stopped frame never completes: all channels stay busy", is_started && frame_count() == 1 &&
		!rtdma_vip_is_idle() && !rtdma_vp_wr_is_idle() && !rtdma_vp_rd_is_idle());
}

int main(void) {
	test_start("ATI W218x VIP, RTDMA and JPEG encode");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	test_capture_enable();
	test_jpeg_start();
	test_jpeg_known_streams();
	test_jpeg_scale();
	test_done_fifo();
	const struct camera_sensor *sensor = camera_open();
	if (sensor != NULL) {
		test_one_frame();
		test_continuous_frames();
		test_buffer_ownership();
		test_zoomed_preview();
		test_stops_in_frame();
		test_frame_period(sensor);
		test_jpeg_route();
		test_jpeg_camera_frame();
		test_source_loss();
	}
	ati_camera_stop();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
