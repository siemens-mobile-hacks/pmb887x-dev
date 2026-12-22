#pragma once

#include <pmb887x.h>

#define JPEG_QUANT_TABLES 2U
#define JPEG_QUANT_TABLE_SIZE 64U
#define JPEG_HUFFMAN_TABLES 2U
#define JPEG_HUFFMAN_COUNTS 16U
#define JPEG_DC_HUFFMAN_VALUES 12U
#define JPEG_AC_HUFFMAN_VALUES 162U

enum jpeg_marker {
	JPEG_MARKER_SOF0 = 0xFFC0,
	JPEG_MARKER_DHT = 0xFFC4,
	JPEG_MARKER_SOI = 0xFFD8,
	JPEG_MARKER_EOI = 0xFFD9,
	JPEG_MARKER_SOS = 0xFFDA,
	JPEG_MARKER_DQT = 0xFFDB,
	JPEG_MARKER_DRI = 0xFFDD,
};

struct jpeg_huffman_tables {
	uint8_t dc_counts[JPEG_HUFFMAN_COUNTS];
	uint8_t dc_values[JPEG_DC_HUFFMAN_VALUES];
	uint8_t ac_counts[JPEG_HUFFMAN_COUNTS];
	uint8_t ac_values[JPEG_AC_HUFFMAN_VALUES];
};

struct jpeg_file {
	uint16_t width;
	uint16_t height;
	uint8_t luma_sampling;
	uint8_t restart_interval;
	const uint8_t *marker;
	uint32_t marker_size;
	const uint8_t *scan;
	uint32_t scan_size;
};

extern const uint8_t JPEG_QUANT[JPEG_QUANT_TABLES][JPEG_QUANT_TABLE_SIZE];
extern const uint8_t JPEG_ZIGZAG[JPEG_QUANT_TABLE_SIZE];
extern const struct jpeg_huffman_tables JPEG_HUFFMAN[JPEG_HUFFMAN_TABLES];

uint32_t jpeg_file_build(uint8_t *output, const struct jpeg_file *file);
