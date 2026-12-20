#pragma once

#include <stdbool.h>
#include <stdint.h>

#define CIF_FRAME_WIDTH		320
#define CIF_FRAME_HEIGHT	240
#define CIF_FRAME_SIZE		(CIF_FRAME_WIDTH * CIF_FRAME_HEIGHT * 3 / 2)
#define CIF_FRAME_GUARD		64

struct cif_window {
	uint32_t x;
	uint32_t y;
	uint32_t width;
	uint32_t height;
};

void cif_clock_enable(void);
void cif_enable(void);
void cif_configure_mbl420(const struct cif_window *window);
bool cif_capture_single(uint8_t *buffer, uint32_t *status);
bool cif_measure_frame_interval(uint8_t *buffer, uint32_t frames, uint32_t *shortest_us, uint32_t *longest_us);

uint32_t cif_frame_count_written(const uint8_t *buffer);
bool cif_frame_guard_is_intact(const uint8_t *buffer);
void cif_frame_upload(const char *name, const uint8_t *buffer);
