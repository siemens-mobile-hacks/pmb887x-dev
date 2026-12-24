#pragma once

#include <pmb887x.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* The firmware of all phones uses this value for burst reads. */
#define FLASH_BURST_BUSCON ( \
	EBU_BUSCON_WRITE | EBU_BUSCON_AGEN_BURST_FLASH_0 | EBU_BUSCON_WAIT_SYNC | EBU_BUSCON_PORTW_16BIT | \
	EBU_BUSCON_BCGEN_CONTROL | EBU_BUSCON_DLOAD | (3 << EBU_BUSCON_CTYPE_SHIFT) | EBU_BUSCON_AALIGN \
)
#define FLASH_RCR_LATENCY_SHIFT 11

enum flash_family {
	FLASH_FAMILY_L18,
	FLASH_FAMILY_M18,
};

struct flash_chip {
	uint32_t manufacturer;
	uint32_t device;
	enum flash_family family;
	size_t bytes;
};

struct flash_settings {
	uint32_t ebu_con;
	uint32_t buscon;
	uint32_t busap;
	uint32_t bfcon;
	uint16_t rcr;
};

struct flash_errors {
	uint32_t count;
	uint32_t address;
};

/* Times of cache line fills and of uncached word loads without the cost of the loop. */
struct flash_speed {
	uint32_t next_line_ns;
	uint32_t far_line_ns;
	uint32_t far_word_ns;
	uint32_t next_code_line_ns;
	uint32_t far_code_line_ns;
};

extern const struct flash_settings FLASH_SLOWEST_SETTINGS;

void flash_map_init(void);
bool flash_detect(struct flash_chip *chip);
void flash_set_settings(const struct flash_settings *settings);
bool flash_read_reference(const struct flash_chip *chip);
void flash_test(const struct flash_chip *chip, struct flash_errors *errors);
void flash_measure_speed(const struct flash_chip *chip, struct flash_speed *speed);
