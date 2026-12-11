#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "fat.h"

bool elf_load(fat_file_t *file, uint32_t base, uint32_t limit, uint32_t *entry);
