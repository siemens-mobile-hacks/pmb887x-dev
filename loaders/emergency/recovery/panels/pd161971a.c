#include "panel.h"

#include "../dif.h"
#include "dcs.h"

static void pd161971a_reset(void) {
	for (uint32_t i = 0; i < 2; i++) {
		dif_set_reset(false);
		panel_sleep_ticks(10);
		dif_set_reset(true);
		panel_sleep_ticks(10);
	}
}

static void pd161971a_init(__attribute__((unused)) uint8_t _sub_variant) {
	dif_write_command(DCS_SLPOUT);
	panel_sleep_ticks(2);
	dcs_write_rgbset();
	dcs_write_byte(DCS_COLMOD, DCS_COLMOD_RGB565);
	dcs_write_byte(DCS_MADCTL, 0);
	panel_sleep_ticks(2);
}

static void pd161971a_display_on(__attribute__((unused)) uint8_t _sub_variant) {
	dif_write_command(DCS_DISPON);
}

const lcd_panel_t PANEL_PD161971A = {
	.name = "EPSON PD161971A",
	.width = 240,
	.height = 320,
	.lcdtim1 = 0x00010400,
	.lcdtim2 = 0x03010400,
	.reset = pd161971a_reset,
	.init = pd161971a_init,
	.display_on = pd161971a_display_on,
	.set_window = dcs_set_window,
};
