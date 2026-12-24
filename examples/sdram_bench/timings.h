#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum timing {
	TIMING_CL,
	TIMING_RCD,
	TIMING_RP,
	TIMING_RFC,
	TIMING_RAS,
	TIMING_COUNT,
};

struct timing_range {
	const char *name;
	uint32_t min;
	uint32_t max;
};

struct timings {
	uint32_t clocks[TIMING_COUNT];
};

enum refresh_mode {
	REFRESH_OFF,
	REFRESH_NORMAL,
	REFRESH_FREQUENT,
};

struct sdram {
	size_t bytes;
	size_t bank_bytes;
	size_t page_bytes;
	uint32_t geometry;
	uint32_t clock_sdrmcon;
	uint32_t hz;
};

extern const struct timing_range TIMING_RANGES[TIMING_COUNT];
extern const struct timings SLOWEST_TIMINGS;

bool sdram_read_geometry(struct sdram *sdram);
void sdram_set_refresh(const struct sdram *sdram, enum refresh_mode mode);
void sdram_set_timings(const struct sdram *sdram, const struct timings *timings);
