#pragma once

#include <stdbool.h>
#include <stdint.h>

#include <nor-block.h>

#define FLASH_MAX_BLOCK_SIZE	0x40000

enum flash_space {
	FLASH_SPACE_MAIN,
	FLASH_SPACE_EFA,
	FLASH_SPACE_OTP,
};

typedef struct flash_window_t flash_window_t;
typedef struct flash_block_t flash_block_t;

struct flash_window_t {
	nor_die_t *die;
	uint32_t die_offset;
	uint32_t address;
	uint32_t size;
	uint8_t cs;
	uint8_t region_count;
	nor_region_t regions[NOR_MAX_REGIONS];
};

struct flash_block_t {
	nor_die_t *die;
	nor_block_t nor;
	uint32_t address;
};

void flash_mount(void);
uint32_t flash_get_window_count(void);
const flash_window_t *flash_get_window(uint32_t index);
const flash_window_t *flash_find_window(uint32_t address);
bool flash_is_range_valid(enum flash_space space, uint32_t address, uint32_t size);
nor_result_t flash_read(enum flash_space space, uint32_t address, void *data, uint32_t size);
bool flash_get_block(enum flash_space space, uint32_t address, flash_block_t *block);
nor_result_t flash_block_write(const flash_block_t *block, const uint8_t *data);
