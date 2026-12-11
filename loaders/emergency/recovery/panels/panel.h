#pragma once

#include <pmb887x.h>
#include <stdint.h>

#define PANEL_TICK_US	4615

typedef struct lcd_panel_t lcd_panel_t;

struct lcd_panel_t {
	const char *name;
	uint16_t width;
	uint16_t height;
	uint32_t lcdtim1;
	uint32_t lcdtim2;
	void (*reset)(void);
	void (*init)(uint8_t sub_variant);
	void (*display_on)(uint8_t sub_variant);
	void (*set_window)(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);
};

extern const lcd_panel_t PANEL_JBT6K71;
extern const lcd_panel_t PANEL_L2F50333T;
extern const lcd_panel_t PANEL_L5F30007T;
extern const lcd_panel_t PANEL_PD161971A;

static inline void panel_sleep_ticks(uint32_t ticks) {
	stopwatch_usleep_wd(ticks * PANEL_TICK_US);
}
