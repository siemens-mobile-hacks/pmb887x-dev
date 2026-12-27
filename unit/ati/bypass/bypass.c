#include <pmb887x.h>
#include <lcd/PCF8882.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "test.h"

#if defined(BOARD_SIEMENS_C81)
#define BYPASS_PIN GPIO_DIF_BYPASS
#define BYPASS_ATI_PIN W218X_CLIBYP_CLIBYP_SEC_PIN_AD2
#define PANEL_TYPE ATI_BOARD_PANEL_TYPE_2
#define PANEL_RDID2_VALUE 0x67U
#define PANEL_RDID3_VALUE 0x1DU
#else
#error No ATI bypass wiring for this board
#endif

#define LCDD8_15 (0xFFU << ATI_LCD_PAD_LCDD8)
#define PAD_SETTLE_US 1000U
#define GPIOS_PER_REGISTER 16U
#define SECONDARY_GPIO0 0x20U
#define PANEL_SLEEP_IN_US 150000U
#define PANEL_RESET_PULSE_US 1000000U
#define PANEL_RESET_RECOVERY_US 150000U

static uint32_t pad_level;

static void pad_set(enum ati_lcd_pad pad, bool high) {
	pad_level = high ? (pad_level | BIT(pad)) : (pad_level & ~BIT(pad));
	ati_mm_write(W218X_LCD_PAD_OUT, W218X_LCD_PAD_OUT_GPIO_ALL | pad_level);
}

static void panel_data_drive(bool output) {
	uint32_t enabled = ati_mm_read(W218X_LCDD_CNTL2);
	ati_mm_write(W218X_LCDD_CNTL2, output ? (enabled | LCDD8_15) : (enabled & ~LCDD8_15));
	ati_mm_write(W218X_LCD_PAD_IE, output ? 0 : LCDD8_15);
}

static void panel_write_command(uint8_t command) {
	panel_data_drive(true);
	pad_level = (pad_level & ~LCDD8_15) | ((uint32_t) command << ATI_LCD_PAD_LCDD8);
	pad_set(ATI_LCD_PAD_LS, false);
	pad_set(ATI_LCD_PAD_DCLK, false);
	pad_set(ATI_LCD_PAD_GS, false);
	pad_set(ATI_LCD_PAD_GS, true);
	pad_set(ATI_LCD_PAD_DCLK, true);
}

static uint8_t panel_read_data(void) {
	panel_data_drive(false);
	pad_set(ATI_LCD_PAD_LS, true);
	pad_set(ATI_LCD_PAD_DCLK, false);
	pad_set(ATI_LCD_PAD_GCLK, false);
	uint32_t input = ati_mm_read(W218X_LCD_PAD_IN);
	pad_set(ATI_LCD_PAD_GCLK, true);
	pad_set(ATI_LCD_PAD_DCLK, true);
	return input >> ATI_LCD_PAD_LCDD8;
}

/* Measured: once the panel has left sleep, a short low pulse on its reset pad leaves it ignoring reads; entering
 * sleep first and holding the pad low for a second always restores it. */
static void panel_reset(void) {
	panel_write_command(PCF8882_SLPIN);
	stopwatch_usleep_wd(PANEL_SLEEP_IN_US);
	pad_set(ATI_LCD_PAD_LCDD16, false);
	stopwatch_usleep_wd(PANEL_RESET_PULSE_US);
	pad_set(ATI_LCD_PAD_LCDD16, true);
	stopwatch_usleep_wd(PANEL_RESET_RECOVERY_US);
}

static void test_lcd_pads(void) {
	test_category("LCD pads as GPIO");
	enum ati_board_panel panel = ati_board_panel_detect();
	printf("# detected panel type %u\n", panel);
	if (panel != PANEL_TYPE) {
		test_skip("panel ID read", "this phone has another panel type");
		return;
	}
	pad_level = BIT(ATI_LCD_PAD_LCDD16) | BIT(ATI_LCD_PAD_DCLK) | BIT(ATI_LCD_PAD_LS) | BIT(ATI_LCD_PAD_GS) |
		BIT(ATI_LCD_PAD_GCLK);
	ati_mm_write(W218X_LCD_PAD_OUT, W218X_LCD_PAD_OUT_GPIO_ALL | pad_level);
	ati_mm_write(W218X_LCDD_CNTL2, BIT(ATI_LCD_PAD_LCDD16) | LCDD8_15);
	ati_mm_write(W218X_GENLCD_CNTL1, W218X_GENLCD_CNTL1_DCLK_OE | W218X_GENLCD_CNTL1_LS_OE | W218X_GENLCD_CNTL1_GS_OE);
	ati_mm_write(W218X_GENLCD_CNTL2, W218X_GENLCD_CNTL2_GCLK_OE);
	ati_mm_write(W218X_LCD_PAD_IE, 0);
	stopwatch_usleep_wd(PAD_SETTLE_US);
	test_eq_u32("an output pad reads 0 with its receiver disabled", 0,
		ati_mm_read(W218X_LCD_PAD_IN) & BIT(ATI_LCD_PAD_LS));
	panel_reset();
	panel_write_command(PCF8882_RDID2);
	test_eq_u32("bit-banged RDID2 through the LCD pads", PANEL_RDID2_VALUE, panel_read_data());
	panel_write_command(PCF8882_RDID3);
	test_eq_u32("bit-banged RDID3 through the LCD pads", PANEL_RDID3_VALUE, panel_read_data());
}

static bool host_interface_responds(void) {
	uint32_t timeouts = ati_read_timeouts;
	uint32_t chip_id = ati_mm_read(W218X_CHIP_ID);
	return ati_read_timeouts == timeouts && chip_id == ATI_CHIP_ID;
}

static void test_bypass_control(void) {
	test_category("CLI bypass control");
	uint32_t bypass_pin = BYPASS_ATI_PIN | W218X_CLIBYP_CLIBYP_PIN_SELECT;
	gpio_init_output(BYPASS_PIN, GPIO_OS_NONE, GPIO_PS_MANUAL, false, GPIO_PPEN_PUSHPULL, GPIO_PDPU_NONE,
		GPIO_ENAQ_OFF);
	gpio_set(BYPASS_PIN, true);
	test_check("the bypass pin has no effect while CLIBYP is disabled", host_interface_responds());
	gpio_set(BYPASS_PIN, false);

	ati_mm_update(W218X_HOST_IF_CNTL, 0, W218X_HOST_IF_CNTL_DIF_BYPASS_DISCONNECT);
	ati_mm_write(W218X_CLIBYP, W218X_CLIBYP_CLIBYP_ENABLE | W218X_CLIBYP_CLIBYP_PIN_POL | bypass_pin);
	ati_mm_write(W218X_SCRATCH_REG0, 0);
	test_check("active-high pin low: normal operation", host_interface_responds());
	gpio_set(BYPASS_PIN, true);
	test_check("active-high pin high: the host interface is disconnected", !host_interface_responds());
	ati_mm_write(W218X_SCRATCH_REG0, 0xCAFE);
	gpio_set(BYPASS_PIN, false);
	test_check("pin low reconnects the host interface", host_interface_responds());
	test_eq_u32("a write during bypass is lost", 0, ati_mm_read(W218X_SCRATCH_REG0));

	ati_mm_write(W218X_CLIBYP, W218X_CLIBYP_CLIBYP_ENABLE | bypass_pin);
	test_check("active-low pin low: the host interface is disconnected", !host_interface_responds());
	gpio_set(BYPASS_PIN, true);
	test_check("active-low pin high: normal operation", host_interface_responds());
	ati_mm_write(W218X_CLIBYP, 0);
	gpio_set(BYPASS_PIN, false);
}

static void drive_control_pin(uint32_t pin, bool level) {
	bool is_high_group = pin >= GPIOS_PER_REGISTER;
	uint32_t control = is_high_group ? W218X_GPIO_CNTL3 : W218X_GPIO_CNTL1;
	uint32_t data = is_high_group ? W218X_GPIO_DATA2 : W218X_GPIO_DATA;
	uint32_t bit = BIT(pin % GPIOS_PER_REGISTER);
	ati_mm_update(control, 0, bit << W218X_GPIO_CNTL1_GIO_SCHMEN_SHIFT);
	ati_mm_update(data, bit, (bit << W218X_GPIO_DATA_GIO_OE_SHIFT) | (level ? bit : 0));
	stopwatch_usleep(PAD_SETTLE_US);
}

static bool is_control_pin_obeyed(uint32_t pin, uint32_t select, bool level, bool is_active_high) {
	if (!ati_power_on())
		return false;
	drive_control_pin(pin, level);
	ati_mm_update(W218X_HOST_IF_CNTL, 0, W218X_HOST_IF_CNTL_DIF_BYPASS_DISCONNECT);
	ati_mm_write(W218X_CLIBYP,
		W218X_CLIBYP_CLIBYP_ENABLE | select | (is_active_high ? W218X_CLIBYP_CLIBYP_PIN_POL : 0));
	bool is_bypassed = level == is_active_high;
	return host_interface_responds() != is_bypassed;
}

static void test_control_pins(void) {
	test_category("Control pins that the chip drives itself");
	static const struct {
		const char *name;
		uint32_t pin;
		uint32_t select;
	} CASES[] = {
		{ "CLIBYP_PIN 1: GPIO2", 2, 1U << W218X_CLIBYP_CLIBYP_PIN_SHIFT },
		{ "CLIBYP_PIN 2: GPIO18", 18, 2U << W218X_CLIBYP_CLIBYP_PIN_SHIFT },
		{ "CLIBYP_PIN 3: GPIO19", 19, 3U << W218X_CLIBYP_CLIBYP_PIN_SHIFT },
		{ "CLIBYP_SEC_PIN 0x20 + 19: GPIO19", 19, W218X_CLIBYP_CLIBYP_PIN_SELECT |
			((SECONDARY_GPIO0 + 19) << W218X_CLIBYP_CLIBYP_SEC_PIN_SHIFT) },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		uint32_t wrong = 0;
		for (uint32_t levels = 0; levels < 4; levels++) {
			bool level = (levels & 1) != 0;
			bool is_active_high = (levels & 2) != 0;
			wrong += !is_control_pin_obeyed(CASES[i].pin, CASES[i].select, level, is_active_high);
			test_watchdog_serve();
		}
		test_eq_u32(CASES[i].name, 0, wrong);
	}
	test_check("a power-up ends the bypass", ati_power_on() && host_interface_responds());
}

int main(void) {
	test_start("ATI W218x LCD pads and bypass");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	test_lcd_pads();
	test_bypass_control();
	test_control_pins();
	return test_finish();
}
