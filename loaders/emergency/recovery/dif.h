#pragma once

#include <stdbool.h>
#include <stdint.h>

void dif_configure_pins(void);
void dif_configure(uint32_t lcdtim1, uint32_t lcdtim2);
void dif_set_reset(bool high);
void dif_wait_idle(void);
void dif_write_command(uint8_t command);
void dif_write_data(const uint8_t *data, uint32_t size);
void dif_write_pixels(const uint16_t *pixels, uint32_t count);
void dif_fill_pixels(uint16_t color, uint32_t count);
