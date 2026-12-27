#include <pmb887x.h>

#include "ati/image-path/image-path.h"
#include "test.h"

#define RESET_US 1000U
#define TIMEOUT_US 50000U
#define WATERMARK 8U
#define SMALL_WIDTH 32U
#define SMALL_LINES 16U
#define TABLE_WORDS 16U
#define HASH_START 2166136261U
#define HASH_MULTIPLIER 16777619U
#define BUFFER_COUNT 4U
#define BUFFER_REGISTERS (W218X_RTDMA_VP_WR_BUF1_Y_PNTR - W218X_RTDMA_VP_WR_BUF0_Y_PNTR)
#define CHANNEL_REGISTERS (W218X_RTDMA_VP_RD_BUF - W218X_RTDMA_VP_WR_BUF)

void ati_image_fill(uint32_t address, uint32_t bytes, uint32_t value) {
	for (uint32_t offset = 0; offset < bytes; offset += 4)
		ati_write32(address + offset, value);
}

void ati_image_write_noise(uint32_t address, uint32_t *words, uint32_t count) {
	uint32_t noise = 1;
	for (uint32_t i = 0; i < count; i++) {
		noise ^= noise << 13;
		noise ^= noise >> 17;
		noise ^= noise << 5;
		words[i] = noise;
	}
	ati_write_words(address, words, count);
}

void ati_image_jm_reset(void) {
	ati_mm_update(W218X_JM_CONTROL, 0, W218X_JM_CONTROL_JM_SOFT_RESET);
	ati_mm_update(W218X_JM_CONTROL, W218X_JM_CONTROL_JM_SOFT_RESET, 0);
}

void ati_image_path_reset(void) {
	uint32_t blocks = W218X_RBBM_SOFT_RESET_VIP | W218X_RBBM_SOFT_RESET_JPEG;
	ati_mm_update(W218X_RBBM_SOFT_RESET, 0, blocks);
	stopwatch_usleep_wd(RESET_US);
	ati_mm_update(W218X_RBBM_SOFT_RESET, blocks, 0);
	stopwatch_usleep_wd(RESET_US);
	ati_image_jm_reset();
}

static uint32_t encode_size(uint32_t width, uint32_t lines) {
	return ((width - 1) << W218X_RTDMA_VP_WR_PLANE_SIZE_PLANE_HSIZE_SHIFT) |
		((lines - 1) << W218X_RTDMA_VP_WR_PLANE_SIZE_PLANE_VSIZE_SHIFT);
}

/* Channel 2 has the register layout of channel 1. */
static void configure_channel(uint32_t registers, const struct ati_image_channel *channel) {
	ati_mm_write(registers + W218X_RTDMA_VP_WR_BUF, channel->config);
	for (uint32_t i = 0; i < BUFFER_COUNT; i++) {
		uint32_t buffer = registers + i * BUFFER_REGISTERS;
		ati_mm_write(buffer + W218X_RTDMA_VP_WR_BUF0_Y_PNTR, channel->y);
		ati_mm_write(buffer + W218X_RTDMA_VP_WR_BUF0_U_PNTR, channel->u);
		ati_mm_write(buffer + W218X_RTDMA_VP_WR_BUF0_V_PNTR, channel->v);
	}
	ati_mm_write(registers + W218X_RTDMA_VP_WR_BUF_PITCH, channel->pitch);
	ati_mm_write(registers + W218X_RTDMA_VP_WR_PLANE_SIZE, encode_size(channel->width, channel->lines));
	ati_mm_write(registers + W218X_RTDMA_VP_WR_BLOCK_SIZE, encode_size(channel->block_width, channel->block_lines));
	ati_mm_write(registers + W218X_RTDMA_VP_WR_WATERMARK, WATERMARK);
	ati_mm_write(registers + W218X_RTDMA_VP_WR_INT_CNTRL, 0);
}

void ati_image_path_configure(const struct ati_image_path *path) {
	ati_mm_write(W218X_JM_IMAGE_CNTRL, path->image_type | (path->width << W218X_JM_IMAGE_CNTRL_WIDTH_SHIFT) |
		(path->lines << W218X_JM_IMAGE_CNTRL_HEIGHT_SHIFT));
	ati_mm_write(W218X_JM_OUTPUT_CNTL, path->output_options);
	configure_channel(CHANNEL_REGISTERS, &path->source);
	configure_channel(0, &path->output);
	ati_mm_write(W218X_DZ_CNTL, path->zoom);
	ati_mm_write(W218X_DZ_CHANNEL_SELECT, path->route);
	ati_mm_write(W218X_JM_CONTROL, path->control | (WATERMARK << W218X_JM_CONTROL_JM_CTL_WR_WMK_SHIFT) |
		(WATERMARK << W218X_JM_CONTROL_JM_CTL_RD_WMK_SHIFT));
}

bool ati_image_path_run(uint32_t *elapsed_us) {
	ati_mm_write(W218X_RTDMA_VP_WR_STA_ACK, ATI_IMAGE_STATUS_ALL);
	ati_mm_write(W218X_RTDMA_VP_RD_STA_ACK, ATI_IMAGE_STATUS_ALL);
	stopwatch_t started = stopwatch_get();
	ati_mm_update(W218X_RTDMA_CNTL, 0, W218X_RTDMA_CNTL_START);
	while ((ati_mm_read(W218X_RTDMA_VP_WR_STA_ACK) & W218X_RTDMA_VP_WR_STA_ACK_IDLE) == 0) {
		if (stopwatch_elapsed_us(started) > TIMEOUT_US)
			return false;
	}
	*elapsed_us = stopwatch_elapsed_us(started);
	return true;
}

uint32_t ati_image_get_count(void) {
	return (ati_mm_read(W218X_RTDMA_VP_WR_STA_ACK) & W218X_RTDMA_VP_WR_STA_ACK_FRAME_COUNT) >>
		W218X_RTDMA_VP_WR_STA_ACK_FRAME_COUNT_SHIFT;
}

struct ati_image_path ati_image_get_copy(uint32_t source, uint32_t output, uint32_t width, uint32_t lines) {
	uint32_t pixels = width * lines;
	struct ati_image_channel channel = {
		.config = W218X_RTDMA_VP_WR_BUF_NUM_OF_PLANES_PLANAR | W218X_RTDMA_VP_WR_BUF_BUF_FORMAT_YUV420,
		.y = source,
		.u = source + pixels,
		.v = source + pixels * 5 / 4,
		.pitch = width,
		.width = width,
		.lines = lines,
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
	path.output.y = output;
	path.output.u = output + pixels;
	path.output.v = output + pixels * 5 / 4;
	return path;
}

bool ati_image_finish_buffer(uint32_t buffer, uint32_t output) {
	struct ati_image_path path = ati_image_get_copy(ATI_SRAM_BASE, output, SMALL_WIDTH, SMALL_LINES);
	path.output.config |= buffer << W218X_RTDMA_VP_WR_BUF_START_BUF_SHIFT;
	ati_image_path_configure(&path);
	uint32_t elapsed_us;
	return ati_image_path_run(&elapsed_us);
}

void ati_image_load_flat_table(enum ati_jpeg_table table, uint32_t reciprocal) {
	ati_mm_write(W218X_JM_CONTROL, (uint32_t) table << W218X_JM_CONTROL_JM_QTABLE_SELECT_SHIFT);
	for (uint32_t i = 0; i < TABLE_WORDS; i++)
		ati_mm_write(W218X_JM_QTABLE, reciprocal * 0x01010101U);
}

uint32_t ati_image_get_hash(const uint32_t *words, uint32_t count) {
	uint32_t hash = HASH_START;
	for (uint32_t i = 0; i < count; i++)
		hash = (hash ^ words[i]) * HASH_MULTIPLIER;
	return hash;
}
