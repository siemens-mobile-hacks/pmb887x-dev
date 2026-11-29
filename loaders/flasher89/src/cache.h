#pragma once

#include <stdint.h>

void cache_enable(void);
void cache_clean_range(const void *data, uint32_t size);
