#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define SDRAM_CACHED 0xB0000000
#define SDRAM_UNCACHED 0xC0000000

struct memory_errors {
	uint32_t count;
	uint32_t address;
	uint32_t expected;
	uint32_t actual;
};

struct memory_speed {
	uint32_t read_mbps;
	uint32_t write_mbps;
	uint32_t copy_mbps;
	uint32_t page_hit_ns;
	uint32_t page_miss_ns;
};

void memory_map_init(void);
void memory_test_patterns(size_t bytes, struct memory_errors *errors);
void memory_test_row_conflicts(size_t bytes, size_t bank_bytes, struct memory_errors *errors);
void memory_write_stripes(size_t bytes, size_t page_bytes, bool is_inverted);
void memory_verify_stripes(
	size_t bytes,
	size_t page_bytes,
	bool is_inverted,
	size_t first_word,
	struct memory_errors *errors
);
uint32_t memory_measure_read_mbps(void);
void memory_measure_speed(size_t page_bytes, struct memory_speed *speed);
