#pragma once

#include <stdbool.h>
#include <stdint.h>

bool lcd_init(uint8_t hwid);
const char *lcd_get_panel_name(void);
uint16_t lcd_get_width(void);
uint16_t lcd_get_height(void);
void lcd_write_rect(uint16_t x, uint16_t y, uint16_t width, uint16_t height, const uint16_t *pixels);
void lcd_fill_rect(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t color);
