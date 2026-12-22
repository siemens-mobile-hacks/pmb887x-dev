#include <pmb887x.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "lcd/lcd-controller.h"

#if defined(BOARD_SIEMENS_C81)
#include <pmic/D1094XX.h>

#define RTC_INTERFACE_ENABLE 0xAAU
#define ATI_TIMING_SET 1U
#define ATI_POWER_OFF_US 300000U
#define ATI_SUPPLY_SETTLE_US 40000U
#define PANEL_DETECT_SETTLE_US 20000U
#define CLI_RESET_US 100U
#define DISPLAY_SETTLE_US 30000U
#define PANEL_H_TOTAL 142U
#define PANEL_V_TOTAL 202U
#define PANEL_LS_START 0xCBU
#define PANEL_LS_END 0x105U
#define PANEL_GS_VPOS_START 0xBEU
#define PANEL_GS_VPOS_END 0xC0U
#define PANEL_SS_END 0xB0U
#define PANEL_HCOUNT_DEFAULT 0x83U
#define PANEL_VCOUNT_DEFAULT 0xB0U
#define PANEL_LCD_TYPE 3U
#define PANEL_DATA_PULL_DOWN 0xFFU
#define PANEL_DATA_DRIVE 3U
#define PANEL_DATA_OUTPUTS (0x1FFU << ATI_LCD_PAD_LCDD8)
#define PANEL_SIGNAL_ADJUST_UNK8 1U

const uint32_t ati_board_data_window = MMICIF_MMAP_BASE;
const uint32_t ati_board_index_window = MMICIF_MMAP_BASE + BIT(17);
const uint32_t ati_board_lcd_bypass_route =
	W218X_CLIBYP_CLIBYP_CLI_PORT_SELECT | W218X_CLIBYP_CLIBYP_DATA_BYTE_SWAP | W218X_CLIBYP_CLIBYP_SEC_PIN_AD2;
const enum ati_lcd_pad ati_board_panel_select_pad = ATI_LCD_PAD_DCLK;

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

/* The MMICIF setup of the C81 firmware; the edge positions and TCON bits have no description yet. */
static void mmicif_configure(void) {
	MMICIF_CLC = (MMICIF_CLC & 0xFF0000C2U) | 0x00010100U;
	MMICIF_CONFIG = (MMICIF_CONFIG & ~MMICIF_CONFIG_MODE) | (1U << MMICIF_CONFIG_MODE_SHIFT);
	MMICIF_TXADDR = MMICIF_MMAP_BASE - MMICIF_BASE;
	MMICIF_TCON(ATI_TIMING_SET) = (MMICIF_TCON(ATI_TIMING_SET) & ~0x3D0U) | 0x40U;
	MMICIF_TIMA(ATI_TIMING_SET) = (10U << MMICIF_TIMA_CYCLE_SHIFT) | (9U << MMICIF_TIMA_POS1_SHIFT) |
		(4U << MMICIF_TIMA_POS3_SHIFT);
	MMICIF_TIMB(ATI_TIMING_SET) = 0;
	MMICIF_TIMC(ATI_TIMING_SET) = (31U << MMICIF_TIMC_POS1_SHIFT) | (31U << MMICIF_TIMC_POS2_SHIFT) |
		(31U << MMICIF_TIMC_POS3_SHIFT);
	MMICIF_TIMD(ATI_TIMING_SET) = (2U << MMICIF_TIMD_POS1_SHIFT) | (9U << MMICIF_TIMD_POS3_SHIFT);
	MMICIF_ICR = 0xFFU;
	MMICIF_IMSC = 0xFFU;
	MMICIF_DMAE = 0;
	MMICIF_TCON(ATI_TIMING_SET) = (MMICIF_TCON(ATI_TIMING_SET) & ~0x3C0U) | 0x140U;
}

static void rtc_oscillator_enable(void) {
	SCU_RTCIF = RTC_INTERFACE_ENABLE;
	RTC_CLC = 1U << MOD_CLC_RMC_SHIFT;
	RTC_CTRL = RTC_CTRL_PU32K | RTC_CTRL_CLK32KEN;
}

void ati_board_host_pins_select(void) {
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
	ati_board_host_pins_select();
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

static void panel_timing_configure(void) {
	ati_mm_write(W218X_CRTC_TOTAL, ((PANEL_H_TOTAL - 1) << W218X_CRTC_TOTAL_CRTC_H_TOTAL_SHIFT) |
		((PANEL_V_TOTAL - 1) << W218X_CRTC_TOTAL_CRTC_V_TOTAL_SHIFT));
	ati_mm_write(W218X_ACTIVE_H_DISP, ATI_BOARD_PANEL_WIDTH << W218X_ACTIVE_H_DISP_ACTIVE_H_END_SHIFT);
	ati_mm_write(W218X_ACTIVE_V_DISP, ATI_BOARD_PANEL_HEIGHT << W218X_ACTIVE_V_DISP_ACTIVE_V_END_SHIFT);
	ati_mm_write(W218X_GRAPHIC_H_DISP, ATI_BOARD_PANEL_WIDTH << W218X_GRAPHIC_H_DISP_GRAPHIC_H_END_SHIFT);
	ati_mm_write(W218X_GRAPHIC_V_DISP, ATI_BOARD_PANEL_HEIGHT << W218X_GRAPHIC_V_DISP_GRAPHIC_V_END_SHIFT);
	ati_mm_write(W218X_CRTC_SS, W218X_CRTC_SS_SS_EN | (PANEL_SS_END << W218X_CRTC_SS_SS_END_SHIFT));
	ati_mm_write(W218X_CRTC_LS, W218X_CRTC_LS_LS_EN | W218X_CRTC_LS_LS_POL |
		(PANEL_LS_END << W218X_CRTC_LS_LS_END_SHIFT) | (PANEL_LS_START << W218X_CRTC_LS_LS_START_SHIFT));
	ati_mm_write(W218X_CRTC_GS, W218X_CRTC_GS_GS_EN | W218X_CRTC_GS_GS_POL);
	ati_mm_write(W218X_CRTC_VPOS_GS, (PANEL_GS_VPOS_END << W218X_CRTC_VPOS_GS_GS_VPOS_END_SHIFT) |
		(PANEL_GS_VPOS_START << W218X_CRTC_VPOS_GS_GS_VPOS_START_SHIFT));
	ati_mm_write(W218X_CRTC_DCLK, W218X_CRTC_DCLK_DCLK_EN | W218X_CRTC_DCLK_DCLK_POL);
	ati_mm_write(W218X_CRTC_DEFAULT_COUNT, (PANEL_VCOUNT_DEFAULT << W218X_CRTC_DEFAULT_COUNT_CRTC_VCOUNT_DEF_SHIFT) |
		(PANEL_HCOUNT_DEFAULT << W218X_CRTC_DEFAULT_COUNT_CRTC_HCOUNT_DEF_SHIFT));
	ati_mm_write(W218X_LCD_FORMAT, PANEL_LCD_TYPE << W218X_LCD_FORMAT_LCD_TYPE_SHIFT);
}

void ati_board_tft_cli_configure(void) {
	ati_mm_update(W218X_CLI_CNTL, W218X_CLI_CNTL_RESET_CLI, W218X_CLI_CNTL_EN_CLI);
	stopwatch_usleep_wd(CLI_RESET_US);
	ati_mm_update(W218X_CLI_CNTL, 0, W218X_CLI_CNTL_RESET_CLI | W218X_CLI_CNTL_EN_CLI);
	ati_mm_write(W218X_LCDD_CNTL1, (PANEL_DATA_PULL_DOWN << W218X_LCDD_CNTL1_LCDD_PD_SHIFT) |
		W218X_LCDD_CNTL1_LCDD_SRP | W218X_LCDD_CNTL1_LCDD_SRN |
		(PANEL_DATA_DRIVE << W218X_LCDD_CNTL1_LCDD_SP_SHIFT) | (PANEL_DATA_DRIVE << W218X_LCDD_CNTL1_LCDD_SN_SHIFT));
	ati_mm_write(W218X_LCDD_CNTL2, PANEL_DATA_OUTPUTS);
	ati_mm_update(W218X_GENLCD_CNTL1, 0,
		W218X_GENLCD_CNTL1_DCLK_OE | W218X_GENLCD_CNTL1_LS_OE | W218X_GENLCD_CNTL1_GS_OE);
	ati_cli_register_access(true);
	ati_mm_update(W218X_TFT_CLI_CNTL,
		W218X_TFT_CLI_CNTL_STREAM_EN | W218X_TFT_CLI_CNTL_CLOCK_MODE | W218X_TFT_CLI_CNTL_CHIP_SELECT |
			W218X_TFT_CLI_CNTL_NATIVE_666,
		W218X_TFT_CLI_CNTL_CHIP_SELECT_DCLK | W218X_TFT_CLI_CNTL_NATIVE_666);
	ati_cli_register_access(false);
	ati_mm_write(W218X_TFT_CLI_PORT_CNTL, (3U << W218X_TFT_CLI_PORT_CNTL_LCD_BUS_WIDTH_SHIFT) |
		(4U << W218X_TFT_CLI_PORT_CNTL_RGB_FORMAT_SHIFT));
	ati_mm_update(W218X_TFT_CLI_SIGNAL_ADJUST, W218X_TFT_CLI_SIGNAL_ADJUST_UNK8,
		PANEL_SIGNAL_ADJUST_UNK8 << W218X_TFT_CLI_SIGNAL_ADJUST_UNK8_SHIFT);
	panel_timing_configure();
	ati_mm_write(W218X_GRAPHIC_OFFSET, ATI_SRAM_BASE);
	ati_mm_write(W218X_GRAPHIC_PITCH, ATI_BOARD_PANEL_WIDTH * sizeof(uint16_t));
	ati_mm_write(W218X_GRAPHIC_CNTL, W218X_GRAPHIC_CNTL_EN_CRTC | W218X_GRAPHIC_CNTL_FORMAT_RGB565 |
		((ATI_BOARD_PANEL_WIDTH * sizeof(uint16_t) / sizeof(uint32_t)) << W218X_GRAPHIC_CNTL_LINE_WORDS_SHIFT));
	ati_mm_write(W218X_GRAPHIC_DB_BUF_CNTL,
		W218X_GRAPHIC_DB_BUF_CNTL_EN_DB_BUF | W218X_GRAPHIC_DB_BUF_CNTL_DB_BUF_CNTL_UPDATE);
	stopwatch_usleep_wd(DISPLAY_SETTLE_US);
}

void ati_board_camera_power_set(bool enabled) {
	gpio_set(GPIO_CIF_PD, enabled);
}

/* Measured: with DIF raising its chip select after every byte the panel loses window parameters, so the panel
 * select stays low for the whole bypass session. */
void ati_board_lcd_bypass_set(bool enabled) {
	if (enabled) {
		gpio_set(GPIO_DIF_BYPASS, true);
		manual_output_init(GPIO_DIF_CS1, false);
	} else {
		gpio_set(GPIO_DIF_CS1, true);
		gpio_set(GPIO_DIF_BYPASS, false);
		ati_board_host_pins_select();
	}
}

const struct lcd_controller *ati_board_lcd_controller(enum ati_board_panel panel) {
	return panel == ATI_BOARD_PANEL_TYPE_2 ? &lcd_controller_pcf8882 : NULL;
}

#endif
