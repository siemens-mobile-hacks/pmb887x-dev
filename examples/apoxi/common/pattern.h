#pragma once

#include <stddef.h>
#include <stdint.h>

uintptr_t find_flash_pattern(const char *text, uintptr_t address, size_t max_size_bytes);
