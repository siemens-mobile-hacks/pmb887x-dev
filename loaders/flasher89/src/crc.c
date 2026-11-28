#include "crc.h"

#define CRC32_POLYNOMIAL	0xEDB88320

static uint32_t crc32_table[256];

void crc32_init(void) {
	for (uint32_t index = 0; index < 256; index++) {
		uint32_t crc = index;
		for (uint32_t bit = 0; bit < 8; bit++)
			crc = (crc & 1) != 0 ? (crc >> 1) ^ CRC32_POLYNOMIAL : crc >> 1;
		crc32_table[index] = crc;
	}
}

uint32_t crc32_update(uint32_t crc, const void *data, uint32_t size) {
	const uint8_t *bytes = data;

	for (uint32_t i = 0; i < size; i++)
		crc = crc32_table[(crc ^ bytes[i]) & 0xFF] ^ (crc >> 8);
	return crc;
}
