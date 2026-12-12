#pragma once

#include <stdbool.h>
#include <stdint.h>

#include <common/flash/flash.h>

#include "fullflash.h"

#define REGION_NAME_MAX		16
#define REGION_MAX_COUNT	16
#define REGION_BOOTCORE_SIZE	0x40000

enum region_index {
	REGION_INDEX_FULL,
	REGION_INDEX_BOOTCORE,
};

typedef struct region_t region_t;

struct region_t {
	char name[REGION_NAME_MAX];
	uint32_t start;
	uint32_t size;
};

uint32_t regions_scan(const flash_chip_t *chip, const fullflash_reader_t *reader, region_t *regions);
const region_t *regions_find(const region_t *regions, uint32_t count, const region_t *wanted);
bool regions_is_same_layout(
	const region_t *first,
	uint32_t first_count,
	const region_t *second,
	uint32_t second_count
);
bool regions_is_region_image(const flash_chip_t *chip, const fullflash_reader_t *reader, const region_t *region);
