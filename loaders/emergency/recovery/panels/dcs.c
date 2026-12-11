#include "dcs.h"

#include "../dif.h"

#define DCS_RGBSET_SIZE		128

void dcs_write(uint8_t command, const uint8_t *data, uint32_t size) {
	dif_write_command(command);
	dif_write_data(data, size);
}

void dcs_write_byte(uint8_t command, uint8_t value) {
	dcs_write(command, &value, 1);
}

void dcs_write_rgbset(void) {
	uint8_t table[DCS_RGBSET_SIZE];
	for (uint32_t i = 0; i < 32; i++) {
		uint8_t level = i == 31 ? 0x3F : i * 2;
		table[i] = level;
		table[96 + i] = level;
	}
	for (uint32_t i = 0; i < 64; i++)
		table[32 + i] = i;
	dcs_write(DCS_RGBSET, table, sizeof(table));
}

void dcs_set_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
	uint8_t columns[] = { x0 >> 8, x0, x1 >> 8, x1 };
	uint8_t rows[] = { y0 >> 8, y0, y1 >> 8, y1 };
	dcs_write(DCS_CASET, columns, sizeof(columns));
	dcs_write(DCS_RASET, rows, sizeof(rows));
	dif_write_command(DCS_RAMWR);
}
