#include "panel.h"

#include <lcd/JBT6K71.h>

#include "../dif.h"

#define JBT_WIDTH				240
#define JBT_REGISTER_SYNC		0x05FF
#define JBT_DISPLAY_STANDBY		0xC010
#define JBT_DISPLAY_ON			0xF7FE

struct jbt_register {
	uint16_t index;
	uint16_t value;
};

static const struct jbt_register JBT_INITIAL_STATE[] = {
	{ JBT6K71_OSCILLATION, 0x0001 },
	{ JBT6K71_DRIVER_OUTPUT_CONTROL, 0x0027 },
	{ JBT6K71_LCD_DRIVING_SIGNAL, 0x0200 },
	{ JBT6K71_ENTRY_MODE, 0x0120 },
	{ JBT6K71_DISPLAY_MODE_1, 0x4004 },
	{ JBT6K71_FR_FREQUENCY_ADJUSTMENT, 0x0011 },
	{ JBT6K71_LTPS_CONTROL_1, 0x0303 },
	{ JBT6K71_LTPS_CONTROL_2, 0x0102 },
	{ JBT6K71_AMPLIFIER_CAPABILITY, 0x0000 },
	{ JBT6K71_POWER_SUPPLY_CONTROL_1, 0x00F6 },
	{ JBT6K71_POWER_SUPPLY_CONTROL_2, 0x0007 },
	{ JBT6K71_POWER_SUPPLY_CONTROL_4, 0x0111 },
	{ JBT6K71_GRAY_SCALE_1, 0x0200 },
	{ JBT6K71_GRAY_SCALE_2, 0x0002 },
	{ JBT6K71_GRAY_SCALE_3, 0x0000 },
	{ JBT6K71_GRAY_SCALE_4, 0x0300 },
	{ JBT6K71_GRAY_SCALE_5, 0x0700 },
	{ JBT6K71_BLUE_OFFSET, 0x0070 },
	{ JBT6K71_SCREEN1_DRIVE_START, 0x0000 },
	{ JBT6K71_SCREEN1_DRIVE_END, 0x013F },
	{ JBT6K71_HORIZONTAL_RAM_START, 0x0000 },
	{ JBT6K71_HORIZONTAL_RAM_END, 0x00EF },
	{ JBT6K71_VERTICAL_RAM_START, 0x0000 },
	{ JBT6K71_VERTICAL_RAM_END, 0x013F },
	{ JBT6K71_RAM_ADDRESS_LOW, 0x00EF },
	{ JBT6K71_RAM_ADDRESS_HIGH, 0x0000 },
};

static void jbt_write_command(uint16_t index) {
	dif_write_command(index >> 8);
	dif_write_command(index);
}

static void jbt_write_register(uint16_t index, uint16_t value) {
	uint8_t data[] = { value >> 8, value };
	jbt_write_command(index);
	dif_write_data(data, sizeof(data));
}

static void jbt_reset(void) {
	dif_set_reset(false);
	stopwatch_msleep_wd(10);
	dif_set_reset(true);
	stopwatch_msleep_wd(120);
}

static void jbt_sync_parallel_interface(void) {
	uint32_t output = GPIO_PS_MANUAL | GPIO_DIR_OUT;
	GPIO_PIN(GPIO_DIF_CD) = output;
	GPIO_PIN(GPIO_DIF_RD) = output | GPIO_DATA_HIGH;

	static const uint8_t ZEROS[4] = { 0 };
	dif_write_data(ZEROS, sizeof(ZEROS));
	dif_wait_idle();

	GPIO_PIN(GPIO_DIF_CD) = output | GPIO_DATA_HIGH;
	GPIO_PIN(GPIO_DIF_RD) = output;
	GPIO_PIN(GPIO_DIF_CD) = GPIO_IS_ALT0 | GPIO_OS_ALT0 | GPIO_PS_ALT | GPIO_DATA_HIGH;
	GPIO_PIN(GPIO_DIF_RD) = GPIO_IS_ALT0 | GPIO_OS_ALT0 | GPIO_PS_ALT | GPIO_DATA_HIGH;
}

static void jbt_init(__attribute__((unused)) uint8_t _sub_variant) {
	for (uint32_t i = 0; i < 3; i++) {
		jbt_write_command(JBT6K71_OSCILLATION);
		stopwatch_msleep_wd(1);
	}
	jbt_write_register(JBT_REGISTER_SYNC, 0x0000);
	jbt_sync_parallel_interface();
	jbt_write_register(JBT6K71_MODE, 0x0005);
	stopwatch_msleep_wd(1);

	for (uint32_t i = 0; i < ARRAY_SIZE(JBT_INITIAL_STATE); i++)
		jbt_write_register(JBT_INITIAL_STATE[i].index, JBT_INITIAL_STATE[i].value);
	jbt_write_register(JBT6K71_DISPLAY_CONTROL, JBT_DISPLAY_STANDBY);
	stopwatch_msleep_wd(30);
	jbt_write_register(JBT6K71_AUTO_MANAGEMENT_CONTROL, 0x0001);
}

static void jbt_display_on(__attribute__((unused)) uint8_t _sub_variant) {
	jbt_write_register(JBT6K71_DISPLAY_CONTROL, JBT_DISPLAY_ON);
}

static void jbt_set_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
	uint16_t gram_x_end = JBT_WIDTH - 1 - x0;
	jbt_write_register(JBT6K71_HORIZONTAL_RAM_START, JBT_WIDTH - 1 - x1);
	jbt_write_register(JBT6K71_HORIZONTAL_RAM_END, gram_x_end);
	jbt_write_register(JBT6K71_VERTICAL_RAM_START, y0);
	jbt_write_register(JBT6K71_VERTICAL_RAM_END, y1);
	jbt_write_register(JBT6K71_RAM_ADDRESS_LOW, gram_x_end);
	jbt_write_register(JBT6K71_RAM_ADDRESS_HIGH, y0);
	jbt_write_command(JBT6K71_GRAM_DATA);
}

const lcd_panel_t PANEL_JBT6K71 = {
	.name = "JBT6K71",
	.width = JBT_WIDTH,
	.height = 320,
	.lcdtim1 = 0x00000400,
	.lcdtim2 = 0x02000400,
	.reset = jbt_reset,
	.init = jbt_init,
	.display_on = jbt_display_on,
	.set_window = jbt_set_window,
};
