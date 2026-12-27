#include <pmb887x.h>
#include <string.h>

#include "ati/2d/2d.h"
#include "test.h"

uint16_t image[ROWS][PITCH];
uint16_t expected[ROWS][PITCH];

void surface_write(uint32_t base, uint16_t (*pixels)[PITCH]) {
	for (uint32_t y = 0; y < ROWS; y++) {
		for (uint32_t x = 0; x < PITCH; x += 2)
			ati_write32(base + (y * PITCH + x) * 2, pixels[y][x] | ((uint32_t) pixels[y][x + 1] << 16));
	}
}

void surface_read(uint32_t base, uint16_t (*pixels)[PITCH]) {
	for (uint32_t y = 0; y < ROWS; y++) {
		for (uint32_t x = 0; x < PITCH; x += 2) {
			uint32_t value = ati_read(base + (y * PITCH + x) * 2);
			pixels[y][x] = value;
			pixels[y][x + 1] = value >> 16;
		}
	}
}

void gradient_source_write(uint16_t (*source)[PITCH]) {
	for (uint32_t y = 0; y < ROWS; y++) {
		for (uint32_t x = 0; x < PITCH; x++)
			source[y][x] = (y << 8) | x;
	}
	surface_write(SOURCE, source);
}

void surface_fill(uint32_t base, uint16_t value) {
	for (uint32_t y = 0; y < ROWS; y++) {
		for (uint32_t x = 0; x < PITCH; x++)
			expected[y][x] = value;
	}
	surface_write(base, expected);
}

void expect_rect(uint32_t x0, uint32_t y0, uint32_t width, uint32_t height, uint16_t value) {
	for (uint32_t y = y0; y < y0 + height; y++) {
		for (uint32_t x = x0; x < x0 + width; x++)
			expected[y][x] = value;
	}
}

bool surface_is_expected(void) {
	surface_read(SURFACE, image);
	return memcmp(image, expected, sizeof(image)) == 0;
}

bool surface_check(const char *name) {
	bool equal = surface_is_expected();
	if (!equal) {
		for (uint32_t y = 0; y < ROWS; y++) {
			printf("# row %lu:", y);
			for (uint32_t x = 0; x < PITCH; x++)
				printf(" %04X", image[y][x]);
			printf("\n");
		}
	}
	return test_check(name, equal);
}

bool engine_wait_idle(void) {
	return ati_engine_wait_idle(stopwatch_get(), TIMEOUT_US);
}

void pixels_write(uint32_t base, const uint16_t *pixels, uint32_t count) {
	for (uint32_t i = 0; i < count; i += 2)
		ati_write32(base + i * 2, pixels[i] | ((uint32_t) pixels[i + 1] << 16));
}
