#pragma once

#include <sieffs.h>

#include "flash-disk.h"

struct msc_disk ffs_disk_init(sieffs_layout_t layout, flash_program_t program, const char *label);
bool ffs_disk_read(uint32_t sector, uint32_t count, void *data);
bool ffs_disk_write(uint32_t sector, uint32_t count, const void *data);
extern uint32_t ffs_sector_count;
