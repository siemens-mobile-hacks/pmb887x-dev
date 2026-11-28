#pragma once

#include <stdint.h>

#define CRC32_INITIAL_VALUE	0xFFFFFFFF

void crc32_init(void);
uint32_t crc32_update(uint32_t crc, const void *data, uint32_t size);
