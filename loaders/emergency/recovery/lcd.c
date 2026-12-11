#include "lcd.h"

#include <pmb887x.h>

#include "board.h"
#include "dif.h"
#include "panels/panel.h"

#define LCD_PROBE_TICKS		4

static const lcd_panel_t *lcd_panel;
static uint8_t lcd_sub_variant;

static bool lcd_probe_follows(uint32_t driven_gpio) {
	gpio_set(driven_gpio, false);
	panel_sleep_ticks(LCD_PROBE_TICKS);
	bool low = !gpio_get(GPIO_DIF_CS1);
	gpio_set(driven_gpio, true);
	panel_sleep_ticks(LCD_PROBE_TICKS);
	bool high = gpio_get(GPIO_DIF_CS1);
	return low && high;
}

static const lcd_panel_t *lcd_detect(uint8_t hwid, uint8_t *sub_variant) {
	uint32_t output_low = GPIO_PS_MANUAL | GPIO_DIR_OUT;
	uint32_t input = GPIO_PS_MANUAL | GPIO_DIR_IN;

	GPIO_PIN(GPIO_DIF_CS1) = input;
	GPIO_PIN(GPIO_DIF_CD) = output_low;
	GPIO_PIN(GPIO_DIF_D0) = GPIO_IS_ALT0 | GPIO_OS_ALT0 | GPIO_PS_ALT;
	GPIO_PIN(GPIO_DIF_D1) = GPIO_IS_ALT0 | GPIO_OS_ALT0 | GPIO_PS_ALT | GPIO_PDPU_PULLDOWN;
	bool follows_cd = lcd_probe_follows(GPIO_DIF_CD);

	GPIO_PIN(GPIO_DIF_CD) = input;
	GPIO_PIN(GPIO_DIF_D0) = output_low;
	bool follows_d0 = lcd_probe_follows(GPIO_DIF_D0);

	GPIO_PIN(GPIO_DIF_D0) = GPIO_IS_ALT0 | GPIO_OS_ALT0 | GPIO_PS_ALT;
	GPIO_PIN(GPIO_DIF_D1) = output_low;
	bool follows_d1 = lcd_probe_follows(GPIO_DIF_D1);

	dif_configure_pins();

	uint32_t straps = (follows_cd ? 4 : 0) | (follows_d0 ? 2 : 0) | (follows_d1 ? 1 : 0);
	static const uint8_t STRAP_SUB_VARIANTS[8] = { 1, 0, 2, 3, 3, 2, 1, 0 };
	*sub_variant = STRAP_SUB_VARIANTS[straps];
	if (follows_cd)
		return hwid == BOARD_HWID_EL71 ? &PANEL_L5F30007T : &PANEL_PD161971A;
	if (follows_d0 && follows_d1)
		return &PANEL_PD161971A;
	return &PANEL_JBT6K71;
}

bool lcd_init(uint8_t hwid) {
	if (hwid != BOARD_HWID_S68 && hwid != BOARD_HWID_EL71 && hwid != BOARD_HWID_E71)
		return false;

	GPIO_CLC = 1 << MOD_CLC_RMC_SHIFT;
	lcd_sub_variant = 0;
	if (hwid == BOARD_HWID_S68) {
		dif_configure_pins();
		lcd_panel = &PANEL_L2F50333T;
	} else {
		lcd_panel = lcd_detect(hwid, &lcd_sub_variant);
	}

	dif_configure(lcd_panel->lcdtim1, lcd_panel->lcdtim2);
	lcd_panel->reset();
	lcd_panel->init(lcd_sub_variant);
	lcd_fill_rect(0, 0, lcd_panel->width, lcd_panel->height, 0);
	lcd_panel->display_on(lcd_sub_variant);
	return true;
}

const char *lcd_get_panel_name(void) {
	return lcd_panel->name;
}

uint16_t lcd_get_width(void) {
	return lcd_panel->width;
}

uint16_t lcd_get_height(void) {
	return lcd_panel->height;
}

void lcd_write_rect(uint16_t x, uint16_t y, uint16_t width, uint16_t height, const uint16_t *pixels) {
	lcd_panel->set_window(x, y, x + width - 1, y + height - 1);
	dif_write_pixels(pixels, (uint32_t) width * height);
}

void lcd_fill_rect(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t color) {
	lcd_panel->set_window(x, y, x + width - 1, y + height - 1);
	dif_fill_pixels(color, (uint32_t) width * height);
}
