#pragma once

#include <pmb887x.h>

extern const uint32_t s1d_memory_size;

void s1d_init(void);
void s1d_start(void);

/* Addresses and sizes are in bytes and even, buffers are aligned to 16 bits. */
void s1d_memory_write(uint32_t address, const void *data, uint32_t size);
void s1d_memory_read(uint32_t address, void *data, uint32_t size);
