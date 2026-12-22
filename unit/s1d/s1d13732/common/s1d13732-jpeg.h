#pragma once

#include <pmb887x.h>

#define S1D13732_JPEG_FIFO_ADDRESS 0x60000U
#define S1D13732_JPEG_FIFO_ENTRY_SIZE 4U

struct s1d13732_jpeg_frame {
	uint16_t mode;
	uint16_t width;
	uint16_t height;
	uint8_t restart_interval;
};

bool s1d13732_jpeg_wait_register(uint16_t reg, uint16_t mask, uint16_t value);
void s1d13732_jpeg_write_bytes(uint16_t reg, const uint8_t *data, uint32_t count);
void s1d13732_jpeg_codec_start(void);
void s1d13732_jpeg_fifo_configure(uint32_t size, uint16_t threshold);
void s1d13732_jpeg_encoder_configure(const struct s1d13732_jpeg_frame *frame);
void s1d13732_jpeg_encoder_load_quant(const uint8_t *table_0, const uint8_t *table_1);
bool s1d13732_jpeg_encoder_start(uint32_t fifo_size, uint32_t size_limit);
uint32_t s1d13732_jpeg_encoder_get_size(void);
