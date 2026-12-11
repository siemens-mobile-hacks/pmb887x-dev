#pragma once

#include <stdbool.h>
#include <stdint.h>

bool loader_load_recovery(uint32_t base, uint32_t limit, uint32_t *entry);
