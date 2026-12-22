#include <pmb887x.h>

#include "s1d/common/s1d.h"
#include "s1d/s1d13732/common/s1d13732-board.h"
#include "s1d/s1d13732/common/s1d13732-host.h"
#include "s1d/s1d13732/common/s1d13732-rgb.h"
#include "test.h"

#define CLKI_HZ 32768U
#define HORIZONTAL_TOTAL 256U
#define VERTICAL_TOTAL 256U
#define SLOW_TOTAL 32U
#define PLL_CTRL_VALUE 0x1027U
#define PLL_1_VALUE 0x0103U
#define PLL_RUN_VALUE 0x1E48U
#define PLL_LOCK_US 150000U
#define POWER_SAVE_EXIT_US 5000U
#define IDLE_TIMEOUT_MS 100U
#define MEASURE_FRAMES 8
#define MEASURE_TIMEOUT_MS 1000U
#define TOLERANCE_DIVISOR 100U
#define TEST_REG S1D13732_TRANSP_OVERLAY_KEY_COLOR_RED_DATA

static bool is_vndp(void) {
	return (s1d13732_register_read(S1D13732_MISC_CFG) & S1D13732_MISC_CFG_VNDP_STATUS) != 0;
}

static bool wait_vndp_start(void) {
	stopwatch_t start = stopwatch_get();
	bool previous = is_vndp();

	while (stopwatch_elapsed_ms(start) < MEASURE_TIMEOUT_MS) {
		bool current = is_vndp();
		if (current && !previous)
			return true;
		previous = current;
		test_watchdog_serve();
	}
	return false;
}

static uint32_t measure_frame_ns(void) {
	test_watchdog_reset();
	if (!wait_vndp_start())
		return 0;
	stopwatch_t start = stopwatch_get();
	for (uint32_t i = 0; i < MEASURE_FRAMES; i++) {
		if (!wait_vndp_start())
			return 0;
	}
	return stopwatch_elapsed_ns(start) / MEASURE_FRAMES;
}

static void check_frame(const char *name, uint64_t clocks, uint32_t frequency_hz) {
	uint32_t expected = clocks * 1000000000ULL / frequency_hz;
	uint32_t actual = measure_frame_ns();
	uint32_t tolerance = expected / TOLERANCE_DIVISOR;

	printf("# frame: expected %lu ns, measured %lu ns\n", expected, actual);
	test_check(name, actual >= expected - tolerance && actual <= expected + tolerance);
}

static uint32_t pll_frequency(uint16_t pll_0) {
	uint32_t n = (pll_0 & S1D13732_PLL_0_N_COUNTER) >> S1D13732_PLL_0_N_COUNTER_SHIFT;
	uint32_t l = (pll_0 & S1D13732_PLL_0_L_COUNTER) >> S1D13732_PLL_0_L_COUNTER_SHIFT;
	return (n + 1) * (l + 1) * CLKI_HZ;
}

static bool is_memory_idle(void) {
	return (s1d13732_register_read(S1D13732_MISC_CFG) & S1D13732_MISC_CFG_MEM_POWER_SAVE_STATUS) != 0;
}

static void enter_power_save(void) {
	s1d13732_register_update(S1D13732_MISC_CFG, 0, S1D13732_MISC_CFG_POWER_SAVE_MODE);

	stopwatch_t start = stopwatch_get();
	while (!is_memory_idle() && stopwatch_elapsed_ms(start) < IDLE_TIMEOUT_MS)
		;
	test_check("memory controller is idle in power save", is_memory_idle());
}

static void configure_pll(uint16_t pll_0, uint32_t system_divider) {
	enter_power_save();
	s1d13732_register_write(S1D13732_PLL_2, S1D13732_PLL_2_DISABLE);
	s1d13732_register_write(S1D13732_PLL_CTRL, PLL_CTRL_VALUE);
	s1d13732_register_write(S1D13732_PLL_0, pll_0);
	s1d13732_register_write(S1D13732_PLL_1, PLL_1_VALUE);
	s1d13732_register_write(S1D13732_SYSTEM_CLK, system_divider - 1);
	s1d13732_register_write(S1D13732_PLL_2, 0);
	stopwatch_usleep_wd(PLL_LOCK_US);
	s1d13732_register_update(S1D13732_MISC_CFG, S1D13732_MISC_CFG_POWER_SAVE_MODE, 0);
	stopwatch_usleep_wd(POWER_SAVE_EXIT_US);
}

static void test_pll(void) {
	static const uint16_t SETTINGS[] = { 0x2840, 0x0E48, 0x1C48, PLL_RUN_VALUE };

	test_category("PLL output");
	for (uint32_t i = 0; i < ARRAY_SIZE(SETTINGS); i++) {
		configure_pll(SETTINGS[i], 1);
		printf("# PLL setting %04X, %lu Hz\n", SETTINGS[i], pll_frequency(SETTINGS[i]));
		check_frame("frame follows the PLL", HORIZONTAL_TOTAL * VERTICAL_TOTAL * 2, pll_frequency(SETTINGS[i]));
	}
}

static void test_dividers(void) {
	uint32_t pll = pll_frequency(PLL_RUN_VALUE);

	test_category("Dividers");
	s1d13732_rgb_start(HORIZONTAL_TOTAL, VERTICAL_TOTAL, 10);
	check_frame("pixel clock divider", HORIZONTAL_TOTAL * VERTICAL_TOTAL * 10, pll);
	s1d13732_rgb_start(HORIZONTAL_TOTAL * 2, VERTICAL_TOTAL, 2);
	check_frame("horizontal total", HORIZONTAL_TOTAL * 2 * VERTICAL_TOTAL * 2, pll);
	s1d13732_rgb_start(HORIZONTAL_TOTAL, VERTICAL_TOTAL * 2, 2);
	check_frame("vertical total", HORIZONTAL_TOTAL * VERTICAL_TOTAL * 2 * 2, pll);
	s1d13732_rgb_start(HORIZONTAL_TOTAL, VERTICAL_TOTAL, 2);
	configure_pll(PLL_RUN_VALUE, 4);
	check_frame("system clock divider", HORIZONTAL_TOTAL * VERTICAL_TOTAL * 2 * 4, pll);
	configure_pll(PLL_RUN_VALUE, 1);
}

static void test_power_save(void) {
	test_category("Power save");
	s1d13732_register_write(TEST_REG, 0x55);
	enter_power_save();
	s1d13732_register_write(TEST_REG, 0x66);

	s1d13732_register_write(S1D13732_PLL_2, S1D13732_PLL_2_DISABLE);
	s1d13732_board_clock_disable();
	stopwatch_usleep_wd(1000);
	test_eq_u32(
		"product information needs no clock",
		S1D13732_PRODUCT_ID,
		s1d13732_register_read(S1D13732_PRODUCT_INFO)
	);
	test_eq_u32("PLL setting needs no clock", PLL_RUN_VALUE, s1d13732_register_read(S1D13732_PLL_0));

	s1d13732_board_clock_enable();
	configure_pll(PLL_RUN_VALUE, 1);
	test_eq_u32("register is kept and the write is lost", 0x55, s1d13732_register_read(TEST_REG));
	check_frame("panel output resumes", HORIZONTAL_TOTAL * VERTICAL_TOTAL * 2, pll_frequency(PLL_RUN_VALUE));
}

static void test_input_clock(void) {
	test_category("Input clock without the PLL");
	s1d13732_rgb_start(SLOW_TOTAL, SLOW_TOTAL, 2);
	enter_power_save();
	s1d13732_register_write(S1D13732_PLL_2, S1D13732_PLL_2_DISABLE);
	s1d13732_register_update(S1D13732_MISC_CFG, S1D13732_MISC_CFG_POWER_SAVE_MODE, 0);
	check_frame("frame follows CLKI", SLOW_TOTAL * SLOW_TOTAL * 2, CLKI_HZ);
}

int main(void) {
	test_start("S1D13732 clocks");
	s1d_init();
	s1d13732_board_release_fpdat();
	s1d_start();
	s1d13732_rgb_start(HORIZONTAL_TOTAL, VERTICAL_TOTAL, 2);
	test_pll();
	test_dividers();
	test_power_save();
	test_input_clock();
	return test_finish();
}
