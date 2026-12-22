#include <pmb887x.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"

#if defined(BOARD_SIEMENS_C81)
#include <pmic/D1094XX.h>

#define RTC_INTERFACE_ENABLE 0xAAU
#define ATI_POWER_OFF_US 300000U
#define ATI_SUPPLY_SETTLE_US 40000U
#define PANEL_DETECT_SETTLE_US 20000U

static const uint32_t DATA_PINS[] = {
	GPIO_CIF_D0,
	GPIO_CIF_D1,
	GPIO_CIF_D2,
	GPIO_CIF_D3,
	GPIO_CIF_D4,
	GPIO_CIF_D5,
	GPIO_CIF_D6,
	GPIO_CIF_D7,
	GPIO_DIF_D0,
	GPIO_DIF_D1,
	GPIO_DIF_D2,
	GPIO_DIF_D3,
	GPIO_DIF_D4,
	GPIO_DIF_D5,
	GPIO_DIF_D6,
	GPIO_DIF_D7,
};

static const uint32_t CONTROL_PINS[] = {
	GPIO_DIF_CD,
	GPIO_DIF_CS1,
	GPIO_DIF_CS2,
	GPIO_DIF_WR,
	GPIO_DIF_RD,
};

static void manual_output_init(uint32_t pin, bool level) {
	gpio_init_output(pin, GPIO_OS_NONE, GPIO_PS_MANUAL, level, GPIO_PPEN_PUSHPULL, GPIO_PDPU_NONE, GPIO_ENAQ_OFF);
}

/* The MMICIF setup of the C81 firmware; most MMICIF fields have no description yet. */
static void mmicif_configure(void) {
	MMICIF_CLC = (MMICIF_CLC & 0xFF0000C2U) | 0x00010100U;
	MMICIF_CONFIG = (MMICIF_CONFIG & ~0x3U) | 0x1U;
	MMICIF_UNK2C = 0x02000000U;
	MMICIF_UNK44 = (MMICIF_UNK44 & ~0x3D0U) | 0x40U;
	MMICIF_TRANSFER_CONFIG = 0x0400090AU;
	MMICIF_UNK4C = 0;
	MMICIF_UNK50 = 0x1F1F1F00U;
	MMICIF_UNK54 = 0x09000200U;
	MMICIF_IRQSC = 0xFFU;
	MMICIF_IRQSM = 0xFFU;
	MMICIF_UNK80 = 0;
	MMICIF_UNK44 = (MMICIF_UNK44 & ~0x3C0U) | 0x140U;
}

static void rtc_oscillator_enable(void) {
	SCU_RTCIF = RTC_INTERFACE_ENABLE;
	RTC_CLC = 1U << MOD_CLC_RMC_SHIFT;
	RTC_CTRL = RTC_CTRL_PU32K | RTC_CTRL_CLK32KEN;
}

static void host_pins_select(void) {
	for (uint32_t i = 0; i < ARRAY_SIZE(DATA_PINS); i++)
		GPIO_PIN(DATA_PINS[i]) = GPIO_IS_ALT2 | GPIO_OS_ALT2 | GPIO_PS_ALT;
	for (uint32_t i = 0; i < ARRAY_SIZE(CONTROL_PINS); i++)
		GPIO_PIN(CONTROL_PINS[i]) = GPIO_OS_ALT2 | GPIO_PS_ALT;
	GPIO_PIN(GPIO_CIF_PCLK) = GPIO_IS_ALT2 | GPIO_PS_ALT | GPIO_PDPU_PULLUP | GPIO_ENAQ_ON;
}

void ati_board_power_up(void) {
	GPIO_CLC = 1U << MOD_CLC_RMC_SHIFT;
	mmicif_configure();
	i2c_init();
	rtc_oscillator_enable();
	GPIO_PIN(GPIO_CLK32) = GPIO_OS_ALT1 | GPIO_PS_ALT;
	CGU_CON2 |= CGU_CON2_CLK32K_EN;
	manual_output_init(GPIO_MM_EN, false);
	manual_output_init(GPIO_CLKOUT2, false);
	manual_output_init(GPIO_DIF_BYPASS, false);
	manual_output_init(GPIO_CIF_PD, false);
	for (uint32_t i = 0; i < ARRAY_SIZE(DATA_PINS); i++)
		gpio_init_input(DATA_PINS[i], GPIO_IS_NONE, GPIO_PS_MANUAL, GPIO_PDPU_PULLDOWN, GPIO_ENAQ_ON);
	for (uint32_t i = 0; i < ARRAY_SIZE(CONTROL_PINS); i++)
		manual_output_init(CONTROL_PINS[i], true);
	gpio_init_input(GPIO_CIF_PCLK, GPIO_IS_NONE, GPIO_PS_MANUAL, GPIO_PDPU_PULLDOWN, GPIO_ENAQ_ON);
	gpio_init_input(GPIO_CIF_VSYNC, GPIO_IS_NONE, GPIO_PS_MANUAL, GPIO_PDPU_PULLDOWN, GPIO_ENAQ_ON);

	i2c_smbus_write_byte(D1094XX_I2C_ADDR, D1094XX_CHARGE_CONTROL, D1094XX_CHARGE_CONTROL_CHARGE_EN);
	stopwatch_usleep_wd(ATI_POWER_OFF_US);
	gpio_set(GPIO_MM_EN, true);
	stopwatch_usleep_wd(ATI_SUPPLY_SETTLE_US);
	gpio_set(GPIO_CLKOUT2, true);
	stopwatch_usleep_wd(ATI_SUPPLY_SETTLE_US);
	host_pins_select();
}

static bool panel_detect_dclk_level(bool ls_high) {
	uint32_t levels = W218X_MMREG_48C_LCD_PAD_GPIO_ALL | BIT(ATI_LCD_PAD_GCLK) | (ls_high ? BIT(ATI_LCD_PAD_LS) : 0);
	ati_mm_write(W218X_MMREG_48C, levels);
	stopwatch_usleep_wd(PANEL_DETECT_SETTLE_US);
	return (ati_mm_read(W218X_MMREG_490) & BIT(ATI_LCD_PAD_DCLK)) != 0;
}

enum ati_board_panel ati_board_panel_detect(void) {
	ati_mm_write(W218X_LCDD_CNTL1, 0);
	ati_mm_write(W218X_LCDD_CNTL2, 0);
	ati_mm_write(W218X_GENLCD_CNTL1, W218X_GENLCD_CNTL1_LS_OE);
	ati_mm_write(W218X_MMREG_470, BIT(ATI_LCD_PAD_INPUT_DCLK));
	bool low_cd = panel_detect_dclk_level(false);
	bool high_cd = panel_detect_dclk_level(true);
	printf("# panel detection: DCLK pad %d with LS low, %d with LS high\n", low_cd, high_cd);
	if (low_cd && high_cd)
		return ATI_BOARD_PANEL_TYPE_0;
	if (high_cd)
		return ATI_BOARD_PANEL_TYPE_1;
	return low_cd ? ATI_BOARD_PANEL_INVALID : ATI_BOARD_PANEL_TYPE_2;
}

void ati_board_camera_power_set(bool enabled) {
	gpio_set(GPIO_CIF_PD, enabled);
}

#endif
