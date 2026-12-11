#pragma once

#include <stdint.h>

enum dcs_command {
	DCS_SLPOUT = 0x11,
	DCS_GAMSET = 0x26,
	DCS_DISPON = 0x29,
	DCS_CASET = 0x2A,
	DCS_RASET = 0x2B,
	DCS_RAMWR = 0x2C,
	DCS_RGBSET = 0x2D,
	DCS_TEON = 0x35,
	DCS_MADCTL = 0x36,
	DCS_COLMOD = 0x3A,
};

enum dcs_colmod {
	DCS_COLMOD_RGB565 = 0x05,
};

void dcs_write(uint8_t command, const uint8_t *data, uint32_t size);
void dcs_write_byte(uint8_t command, uint8_t value);
void dcs_write_rgbset(void);
void dcs_set_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);
