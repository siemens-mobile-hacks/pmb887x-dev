#pragma once

#include <stdbool.h>
#include <stdint.h>

#define FLASH_MAX_CHIPS			3
#define FLASH_MAX_REGIONS		8
#define FLASH_MAX_BLOCK_SIZE	0x40000

#define FLASH_MAX_CFI_DUMP_WORDS	384

enum flash_space {
	FLASH_SPACE_MAIN,
	FLASH_SPACE_EFA,
	FLASH_SPACE_OTP,
};

enum flash_command_set {
	FLASH_COMMAND_SET_INTEL_EXTENDED = 0x0001,
	FLASH_COMMAND_SET_AMD = 0x0002,
	FLASH_COMMAND_SET_INTEL = 0x0003,
	FLASH_COMMAND_SET_INTEL_M18 = 0x0200,
};

enum flash_status {
	FLASH_STATUS_DONE,
	FLASH_STATUS_FAILED,
	FLASH_STATUS_TIMEOUT,
	FLASH_STATUS_MISMATCH,
	FLASH_STATUS_PROTECTED,
	FLASH_STATUS_NOT_BLANK,
};

typedef struct flash_host_t flash_host_t;
typedef struct flash_driver_t flash_driver_t;
typedef struct flash_region_t flash_region_t;
typedef struct flash_die_t flash_die_t;
typedef struct flash_chip_t flash_chip_t;
typedef struct flash_block_t flash_block_t;
typedef struct flash_result_t flash_result_t;

struct flash_host_t {
	uint32_t (*get_time_ms)(void);
	void (*idle)(void);
};

struct flash_region_t {
	uint32_t block_count;
	uint32_t block_size;
};

struct flash_die_t {
	uint32_t size_log2;
	uint32_t region_count;
	flash_region_t regions[FLASH_MAX_REGIONS];
};

struct flash_chip_t {
	const flash_driver_t *driver;
	uint32_t address;
	uint32_t size;
	uint8_t cs;
	uint8_t region_count;
	uint16_t command_set;
	uint16_t vid;
	uint16_t pid[3];
	uint32_t write_buffer_size;
	uint32_t program_timeout_ms;
	uint32_t erase_timeout_ms;
	uint32_t efa_size;
	uint32_t efa_block_size;
	bool has_dyb;
	flash_region_t regions[FLASH_MAX_REGIONS];
};

struct flash_block_t {
	const flash_chip_t *chip;
	enum flash_space space;
	uint32_t address;
	uint32_t size;
};

struct flash_result_t {
	enum flash_status status;
	uint32_t device_status;
	uint32_t address;
};

void flash_init(flash_host_t host);
bool flash_chip_probe(flash_chip_t *chip, flash_die_t *die);
bool flash_chip_is_same_die(const flash_chip_t *first, const flash_chip_t *second);
void flash_chip_set_window_regions(flash_chip_t *chip, const flash_die_t *die, uint32_t die_offset);
const flash_chip_t *flash_add_chip(const flash_chip_t *chip);
uint32_t flash_get_chip_count(void);
const flash_chip_t *flash_get_chip(uint32_t index);
uint32_t flash_get_space_size(const flash_chip_t *chip, enum flash_space space);
bool flash_is_range_valid(enum flash_space space, uint32_t address, uint32_t size);
void flash_read(enum flash_space space, uint32_t address, uint8_t *buffer, uint32_t size);
uint32_t flash_dump_cfi(uint32_t address, uint16_t words[FLASH_MAX_CFI_DUMP_WORDS]);
bool flash_get_block(enum flash_space space, uint32_t address, flash_block_t *block);
flash_result_t flash_block_write(const flash_block_t *block, const uint8_t *data);
