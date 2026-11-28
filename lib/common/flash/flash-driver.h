#pragma once

#include "flash.h"

#define FLASH_READ_QUERY	0x98

struct flash_driver_t {
	uint32_t otp_offset;
	uint32_t otp_size;
	uint32_t cfi_dump_words;
	void (*chip_init)(flash_chip_t *chip);
	void (*dump_cfi)(const flash_chip_t *chip, uint16_t *words);
	void (*space_enter)(const flash_chip_t *chip, enum flash_space space);
	void (*space_leave)(const flash_chip_t *chip, enum flash_space space);
	bool (*block_unlock)(const flash_chip_t *chip, uint32_t address);
	flash_result_t (*block_erase)(const flash_chip_t *chip, uint32_t address);
	flash_result_t (*buffer_program)(const flash_chip_t *chip, uint32_t address, const uint8_t *data, uint32_t size);
};

extern const flash_driver_t flash_intel_driver;
extern const flash_driver_t flash_amd_driver;
extern flash_host_t flash_host;

static inline uint16_t flash_read_word(uint32_t address) {
	return *(volatile uint16_t *) address;
}

static inline void flash_write_word(uint32_t address, uint16_t value) {
	*(volatile uint16_t *) address = value;
}
