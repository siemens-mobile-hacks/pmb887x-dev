#pragma once

#include <common/flash/flash.h>

#include "msc.h"
#include "regions.h"

typedef flash_result_t (*flash_program_t)(const flash_block_t *block, const uint8_t *data);

struct flash_writer {
	flash_program_t program;
	uint8_t data[FLASH_MAX_BLOCK_SIZE];
};

struct flash_disk_config {
	const char *label;
	const region_t *regions;
	uint32_t region_count;
	struct flash_writer *writer;
	bool write_bootcore;
};

struct msc_disk flash_disk_init(const struct flash_disk_config *config);
