#include <pmb887x.h>

#include "ati/common/2d-engine.h"
#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "test.h"

#define FILL_SURFACE 0x110000U
#define FILL_PITCH 256U
#define FILL_WIDTH 256U
#define FILL_HEIGHT 1024U
#define SCISSOR_MAX 0x1FFFU
#define PWM3_PERIOD 0x100U
#define PWM3_DUTY 8U
#define GPIO18_PIN 2U

#define PWM_WINDOW_US 50000U
#define SLEEP_US 30000UL
#define WAKE_SETTLE_US 3000U
#define ENGINE_TIMEOUT_US 500000U

#if defined(BOARD_SIEMENS_C81)
/* ATI GPIO18 (EXT_FL_TRIG) also reaches the CPU pin DIF_VD. */
#define PWM3_CPU_PIN GPIO_DIF_VD
#else
#error No CPU pin sees ATI GPIO18 on this board
#endif

static uint32_t pwm3_edges(uint32_t us) {
	uint32_t edges = 0;
	bool last = gpio_get(PWM3_CPU_PIN);
	stopwatch_t started = stopwatch_get();
	while (stopwatch_elapsed_us(started) < us) {
		bool level = gpio_get(PWM3_CPU_PIN);
		if (level != last)
			edges++;
		last = level;
	}
	return edges;
}

/* ati_set_power_state (a03b9e98), modes 3 (standby) and 6 (standby with PLL_32 off). */
static void suspend_enter(bool pll32_off) {
	ati_mm_update(W218X_MC_DEBUG, 0, W218X_MC_DEBUG_UNK0);
	ati_mm_update(W218X_SCLK_CNTL, W218X_SCLK_CNTL_SCLK_POST_DIV_SLOW | W218X_SCLK_CNTL_UNK14, 0);
	if (pll32_off)
		ati_mm_update(W218X_PLL_32_CNTL, W218X_PLL_32_CNTL_PLL_32_PM_EN, 0);
	uint32_t pll32_flag = pll32_off ? W218X_PWRMGT_CNTL_2_UNK10 : 0;
	ati_mm_update(W218X_PWRMGT_CNTL_2,
		W218X_PWRMGT_CNTL_2_SCLK_SEL_IGNORE_PWM | W218X_PWRMGT_CNTL_2_UNK9 | W218X_PWRMGT_CNTL_2_UNK10 |
			W218X_PWRMGT_CNTL_2_UNK12 | W218X_PWRMGT_CNTL_2_UNK15,
		W218X_PWRMGT_CNTL_2_PCLK_SEL_IGNORE_PWM | W218X_PWRMGT_CNTL_2_PWM_WAKEUP_COND_EXT | pll32_flag);
	ati_mm_update(W218X_PLL_CNTL, 0, W218X_PLL_CNTL_PLL_PWDN);
	ati_mm_update(W218X_PWRMGT_CNTL,
		W218X_PWRMGT_CNTL_PWM_ENABLE | W218X_PWRMGT_CNTL_CG_DEBUG_PWM | W218X_PWRMGT_CNTL_PWM_MODE_REQ |
			W218X_PWRMGT_CNTL_PWM_FAST_NOML_HW_EN | W218X_PWRMGT_CNTL_PWM_NOML_FAST_HW_EN,
		(3 << W218X_PWRMGT_CNTL_PWM_MODE_REQ_SHIFT) | (pll32_off ? W218X_PWRMGT_CNTL_CG_DEBUG_PWM : 0));
}

/* The firmware wakes the chip with an index write plus a data read, ati_index_read8 (a03fbf6c), and a dummy MM
 * write. */
static void suspend_leave(void) {
	ati_select(W218X_CFG_REG_BASE, W218X_HOST_INDEX_BAM_DWORD);
	(void) MMIO8(ATI_BOARD_DATA_WINDOW);
	ati_mm_write(W218X_CHIP_ID, 0);
	stopwatch_usleep_wd(WAKE_SETTLE_US);
	ati_mm_update(W218X_PWRMGT_CNTL,
		W218X_PWRMGT_CNTL_PWM_ENABLE | W218X_PWRMGT_CNTL_CG_DEBUG_PWM | W218X_PWRMGT_CNTL_PWM_MODE_REQ,
		1 << W218X_PWRMGT_CNTL_PWM_MODE_REQ_SHIFT);
	ati_mm_update(W218X_MC_DEBUG, W218X_MC_DEBUG_UNK0, 0);
	ati_mm_update(W218X_PLL_CNTL, W218X_PLL_CNTL_PLL_PWDN, 0);
}

static void fill_start(void) {
	ati_mm_write(W218X_DEFAULT_SC_BOTTOM_RIGHT, (SCISSOR_MAX << W218X_DEFAULT_SC_BOTTOM_RIGHT_DEFAULT_SC_RIGHT_SHIFT) |
		(SCISSOR_MAX << W218X_DEFAULT_SC_BOTTOM_RIGHT_DEFAULT_SC_BOTTOM_SHIFT));
	ati_mm_write(W218X_DP_DATATYPE, W218X_DP_DATATYPE_DP_DST_DATATYPE_BPP16_565 |
		W218X_DP_DATATYPE_DP_BRUSH_DATATYPE_NONE);
	ati_mm_write(W218X_DST_OFFSET, FILL_SURFACE);
	ati_mm_write(W218X_DST_PITCH, FILL_PITCH);
	ati_mm_write(W218X_DP_GUI_MASTER_CNTL, GMC_SOLID_FILL_16BPP);
	ati_mm_write(W218X_DP_BRUSH_FRGD_CLR, 0x5555);
	ati_mm_write(W218X_DP_MIX, DP_MIX_PATCOPY);
	ati_mm_write(W218X_DST_X_Y, 0);
	ati_mm_write(W218X_DST_WIDTH_HEIGHT, (FILL_WIDTH << W218X_DST_WIDTH_HEIGHT_DST_WIDTH_B0_SHIFT) |
		(FILL_HEIGHT << W218X_DST_WIDTH_HEIGHT_DST_HEIGHT_SHIFT));
}

static void test_suspend(bool pll32_off) {
	test_category(pll32_off ? "Firmware standby with PLL_32 off (mode 6)" : "Firmware standby (mode 3)");
	uint32_t awake_edges = pwm3_edges(PWM_WINDOW_US);
	suspend_enter(pll32_off);
	uint32_t standby_edges = pwm3_edges(PWM_WINDOW_US);
	suspend_leave();
	printf("# PWM3 on GPIO18: %lu edges in 50 ms awake, %lu in standby\n", awake_edges, standby_edges);
	test_check("PWM keeps running in standby", awake_edges > 100 &&
		test_u32_in_interval(standby_edges, awake_edges - 2, awake_edges + 2));
	test_eq_u32("the chip answers after the dummy-write wake", ATI_CHIP_ID, ati_mm_read(W218X_CHIP_ID));

	stopwatch_t started = stopwatch_get();
	fill_start();
	bool awake_idle = ati_engine_wait_idle(started, ENGINE_TIMEOUT_US);
	uint32_t awake_us = stopwatch_elapsed_us(started);
	started = stopwatch_get();
	fill_start();
	suspend_enter(pll32_off);
	stopwatch_usleep_wd(SLEEP_US);
	suspend_leave();
	bool standby_idle = ati_engine_wait_idle(started, ENGINE_TIMEOUT_US);
	uint32_t standby_us = stopwatch_elapsed_us(started);
	printf("# 256 x 1024 fill: %lu us awake; idle %lu us after a start followed by %lu us of standby\n", awake_us,
		standby_us, SLEEP_US);
	test_check("the 2D engine keeps running in standby: the fill does not wait for the wake",
		awake_idle && standby_idle && standby_us < SLEEP_US + WAKE_SETTLE_US + awake_us / 2);
}

int main(void) {
	test_start("ATI power modes");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	gpio_init_input(PWM3_CPU_PIN, GPIO_IS_NONE, GPIO_PS_MANUAL, GPIO_PDPU_NONE, GPIO_ENAQ_OFF);
	ati_mm_write(W218X_GPIO_DATA2, BIT(GPIO18_PIN) << W218X_GPIO_DATA2_GIO2_OE_SHIFT);
	ati_mm_update(W218X_CLI_CNTL, 0, W218X_CLI_CNTL_EN_CLI);
	ati_mm_update(W218X_MMREG_450, W218X_MMREG_450_GPIO18_FUNC, W218X_MMREG_450_GPIO18_FUNC_PWM);
	ati_mm_write(W218X_PWM_CNTL3, W218X_PWM_CNTL3_EN_PWM | (PWM3_DUTY << W218X_PWM_CNTL3_PWM_DUTY_CNTL_SHIFT) |
		(PWM3_PERIOD << W218X_PWM_CNTL3_PWM_REF_DIV_SHIFT));
	test_suspend(false);
	test_suspend(true);
	return test_finish();
}
