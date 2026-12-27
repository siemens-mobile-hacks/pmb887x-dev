#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "ati/common/ati.h"

#define ATI_IMAGE_FILL 0xA5A5A5A5U
#define ATI_IMAGE_BLOCK 16U
#define ATI_IMAGE_STATUS_ALL (W218X_RTDMA_VP_WR_STA_ACK_INT_STA | W218X_RTDMA_VP_WR_STA_ACK_BUF0_STA | \
	W218X_RTDMA_VP_WR_STA_ACK_BUF1_STA | W218X_RTDMA_VP_WR_STA_ACK_BUF2_STA | \
	W218X_RTDMA_VP_WR_STA_ACK_BUF3_STA | W218X_RTDMA_VP_WR_STA_ACK_BUF_DONE)
#define ATI_IMAGE_ZOOM_ROUTE ((2U << W218X_DZ_CHANNEL_SELECT_UNK0_SHIFT) | \
	(1U << W218X_DZ_CHANNEL_SELECT_UNK2_SHIFT) | (1U << W218X_DZ_CHANNEL_SELECT_UNK4_SHIFT) | \
	(1U << W218X_DZ_CHANNEL_SELECT_UNK6_SHIFT))

enum ati_jpeg_table {
	ATI_JPEG_TABLE_LUMA,
	ATI_JPEG_TABLE_CHROMA,
};

struct ati_image_channel {
	uint32_t config;
	uint32_t y;
	uint32_t u;
	uint32_t v;
	uint32_t pitch;
	uint32_t width;
	uint32_t lines;
	uint32_t block_width;
	uint32_t block_lines;
};

struct ati_image_path {
	uint32_t control;
	uint32_t width;
	uint32_t lines;
	uint32_t image_type;
	uint32_t output_options;
	uint32_t zoom;
	uint32_t route;
	struct ati_image_channel source;
	struct ati_image_channel output;
};

void ati_image_path_reset(void);
void ati_image_jm_reset(void);
void ati_image_path_configure(const struct ati_image_path *path);
bool ati_image_path_run(uint32_t *elapsed_us);
uint32_t ati_image_get_count(void);
/* A copy of a planar 4:2:0 image, U and V follow Y in both places. */
struct ati_image_path ati_image_get_copy(uint32_t source, uint32_t output, uint32_t width, uint32_t lines);
/* Copies a small image from the start of the SRAM to one buffer number of the output channel. */
bool ati_image_finish_buffer(uint32_t buffer, uint32_t output);
void ati_image_load_flat_table(enum ati_jpeg_table table, uint32_t reciprocal);
uint32_t ati_image_get_hash(const uint32_t *words, uint32_t count);
void ati_image_fill(uint32_t address, uint32_t bytes, uint32_t value);
void ati_image_write_noise(uint32_t address, uint32_t *words, uint32_t count);
