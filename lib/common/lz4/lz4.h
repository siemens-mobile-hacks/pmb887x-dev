#pragma once

#include <stdbool.h>
#include <stdint.h>

#define LZ4_POSITION_COUNT	0x2000

bool lz4_decompress(const void *input, uint32_t input_size, void *output, uint32_t output_size);
uint32_t lz4_compress(
	uint16_t positions[LZ4_POSITION_COUNT],
	const uint8_t *input,
	uint32_t input_size,
	uint8_t *output,
	uint32_t output_capacity
);
