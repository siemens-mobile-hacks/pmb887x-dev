#include <pmb887x.h>

#ifdef BOARD_GIMMICK_TYPE_S1D13732

#include "s1d/common/s1d.h"
#include "s1d13732-board.h"
#include "s1d13732-host.h"

#ifdef BOARD_LCD0_PINS_CS_DISP_CS1
#define GPIO_PANEL_CS GPIO_DISP_CS1
#define GPIO_PANEL_CS_1V8 GPIO_CLKOUT0
#else
#define GPIO_PANEL_CS GPIO_DISPLAY_CS1
#define GPIO_PANEL_CS_1V8 GPIO_DISP_CS_18
#endif

#define RTC_INTERFACE_ENABLE 0xAAU
#define PLL_CTRL_VALUE 0x1027U
#define PLL_0_DETECT_VALUE 0x2840U
#define PLL_0_RUN_VALUE 0x1E48U
#define PLL_1_VALUE 0x0103U
#define PLL_2_STOP_VALUE (S1D13732_PLL_2_UNK8 | S1D13732_PLL_2_DISABLE)
#define PLL_LOCK_US 150000U
#define POWER_SAVE_EXIT_US 25000U
#define SD_IF_EN_VALUE (S1D13732_SD_IF_EN_PIN_EN | S1D13732_SD_IF_EN_UNK6)
#define BYPASS_CONFIG \
	(S1D13732_MISC_CFG_LCD_BYPASS_EN | \
	(S1D13732_BYPASS_MODE_LCD1_PARALLEL << S1D13732_MISC_CFG_LCD_BYPASS_MODE_SHIFT) | \
	S1D13732_MISC_CFG_BYPASS_INPUT_PUPD_CTRL | S1D13732_MISC_CFG_POWER_SAVE_MODE)

static void manual_output_init(uint32_t pin, bool level) {
	gpio_init_output(pin, GPIO_OS_NONE, GPIO_PS_MANUAL, level, GPIO_PPEN_PUSHPULL, GPIO_PDPU_NONE, GPIO_ENAQ_OFF);
}

void s1d13732_board_clock_enable(void) {
	CGU_CON2 |= CGU_CON2_CLK32K_EN;
}

void s1d13732_board_clock_disable(void) {
	CGU_CON2 &= ~CGU_CON2_CLK32K_EN;
}

void s1d13732_board_reset(void) {
	s1d13732_board_clock_enable();
	stopwatch_usleep_wd(255);
	gpio_set(GPIO_CIF_RESET, true);
	stopwatch_usleep_wd(15);
	gpio_set(GPIO_CIF_RESET, false);
	stopwatch_usleep_wd(255);
	gpio_set(GPIO_CIF_RESET, true);
}

void s1d_init(void) {
	SCU_RTCIF = RTC_INTERFACE_ENABLE;
	RTC_CLC = 1U << MOD_CLC_RMC_SHIFT;
	RTC_CTRL |= RTC_CTRL_PU32K | RTC_CTRL_CLK32KEN;
	stopwatch_usleep_wd(1000);

	GPIO_CLC = 1U << MOD_CLC_RMC_SHIFT;
#ifdef BOARD_SACC_PINS_CS_AAC_CS
	manual_output_init(GPIO_AAC_CS, true);
#endif
	manual_output_init(GPIO_CIF_RESET, false);
	manual_output_init(GPIO_CIF_RS, true);
	manual_output_init(GPIO_CIF_CS, true);
	manual_output_init(GPIO_PANEL_CS, true);
	manual_output_init(GPIO_CIF_CS_DISPLAY, false);
	manual_output_init(GPIO_PANEL_CS_1V8, true);
	manual_output_init(GPIO_DISPLAY_RESET, false);
	GPIO_PIN(GPIO_CLK32) = GPIO_PS_ALT | GPIO_OS_ALT1;

	s1d13732_host_init();
	s1d13732_board_reset();
	s1d13732_board_clock_disable();
	s1d13732_register_write(S1D13732_SD_IF_EN, SD_IF_EN_VALUE);
}

static void pll_configure(uint16_t pll_0) {
	s1d13732_register_write(S1D13732_PLL_CTRL, PLL_CTRL_VALUE);
	s1d13732_register_write(S1D13732_PLL_0, pll_0);
	s1d13732_register_write(S1D13732_PLL_1, PLL_1_VALUE);
	s1d13732_register_write(S1D13732_SYSTEM_CLK, 0);
}

void s1d_start(void) {
	s1d13732_board_clock_enable();
	s1d13732_register_write(S1D13732_SD_IF_EN, SD_IF_EN_VALUE);
	s1d13732_register_write(S1D13732_MISC_CFG, BYPASS_CONFIG & ~S1D13732_MISC_CFG_LCD_BYPASS_EN);
	pll_configure(PLL_0_RUN_VALUE);
	s1d13732_register_write(S1D13732_PLL_2, 0);
	stopwatch_usleep_wd(PLL_LOCK_US);
	s1d13732_register_update(S1D13732_MISC_CFG, S1D13732_MISC_CFG_POWER_SAVE_MODE, 0);
	stopwatch_usleep_wd(POWER_SAVE_EXIT_US);
}

void s1d13732_board_panel_select(bool selected) {
	gpio_set(GPIO_PANEL_CS, !selected);
	gpio_set(GPIO_PANEL_CS_1V8, !selected);
}

void s1d13732_board_panel_reset(void) {
	gpio_set(GPIO_DISPLAY_RESET, true);
	stopwatch_usleep_wd(150);
	gpio_set(GPIO_DISPLAY_RESET, false);
	stopwatch_usleep_wd(150);
	gpio_set(GPIO_DISPLAY_RESET, true);
	stopwatch_usleep_wd(5000);
}

/* DISP_CS1 is also an FPDAT line of the chip, so the CPU must not drive it while the chip does. */
void s1d13732_board_release_fpdat(void) {
#ifdef BOARD_LCD0_PINS_CS_DISP_CS1
	gpio_init_input(GPIO_PANEL_CS, GPIO_IS_NONE, GPIO_PS_MANUAL, GPIO_PDPU_NONE, GPIO_ENAQ_OFF);
#endif
}

struct s1d13732_panel_detect_result s1d13732_board_panel_detect(void) {
	static const struct {
		uint16_t pattern;
		enum lcd_controller_type controller_type;
	} PROBES[] = {
		{ 0x00C0, LCD_CONTROLLER_SSD1286 },
		{ 0x00E0, LCD_CONTROLLER_LS020 },
		{ 0x00C1, LCD_CONTROLLER_PCF8882 },
	};
	struct s1d13732_panel_detect_result result = { 0 };

	gpio_set(GPIO_CIF_CS_DISPLAY, true);
	s1d13732_register_write(S1D13732_MISC_CFG, BYPASS_CONFIG);
	s1d13732_board_release_fpdat();

	s1d13732_board_clock_enable();
	pll_configure(PLL_0_DETECT_VALUE);
	s1d13732_register_write(S1D13732_PLL_2, 0);
	stopwatch_usleep_wd(POWER_SAVE_EXIT_US);

	uint16_t saved_config = s1d13732_register_read(S1D13732_MISC_CFG);
	s1d13732_register_write(S1D13732_MISC_CFG, 0);
	uint16_t saved_display_mode = s1d13732_register_read(S1D13732_DISP_MODE_1);
	s1d13732_register_write(S1D13732_DISP_MODE_1, 0);

	for (uint32_t i = 0; i < ARRAY_SIZE(PROBES); i++) {
		s1d13732_register_write(S1D13732_PANEL_DETECT, PROBES[i].pattern);
		stopwatch_usleep_wd(2000);
		result.sampled_patterns |= BIT(i);
		if (gpio_get(GPIO_PANEL_CS)) {
			result.high_patterns |= BIT(i);
			result.controller_type = PROBES[i].controller_type;
			break;
		}
	}

	s1d13732_register_write(S1D13732_PANEL_DETECT, 0);
	s1d13732_register_write(S1D13732_DISP_MODE_1, saved_display_mode);
	s1d13732_register_write(S1D13732_MISC_CFG, saved_config);
	s1d13732_register_write(S1D13732_PLL_2, PLL_2_STOP_VALUE);
	s1d13732_board_clock_disable();
	manual_output_init(GPIO_PANEL_CS, true);

	return result;
}

#endif
