#include <pmb887x.h>

#include "ati/clock/clock-test.h"
#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "test.h"

#define PLL32_SETTLE_US 5000U
#define CRYSTAL_KHZ_MIN 28U
#define CRYSTAL_KHZ_MAX 36U
#define CCLK_PRESCALER 9U
#define LONG_WINDOW 240U
#define FRACTION_WINDOW 24U
#define FRACTION_BASE 8U
#define MODE_WINDOW 24U
#define PLL2_MULTIPLIER 8U
#define COUNT_TOLERANCE 1U
#define UNREACHABLE_MULTIPLIER 60U
#define VCO_WINDOW 8U
#define VCO_COUNT_NOISE 2U
#define VCO_RANGE_FIELDS (W218X_PLL_CNTL_PLL_PVG | W218X_PLL_CNTL_PLL_IOFFSET | W218X_PLL_CNTL_UNK16 | \
	W218X_PLL_CNTL_PLL_VCOFR)

struct divider {
	const char *name;
	uint32_t reg;
	uint32_t shift;
	uint32_t steps;
	uint32_t select;
};

struct pll32_setting {
	uint32_t reference_divider;
	uint32_t feedback_divider;
};

struct fraction {
	uint32_t numerator;
	uint32_t denominator;
};

static bool is_count_near(uint32_t expected, uint32_t actual) {
	return actual + COUNT_TOLERANCE >= expected && actual <= expected + COUNT_TOLERANCE;
}

static void test_dividers(void) {
	test_category("Dividers of the reference clock");
	static const struct divider DIVIDERS[] = {
		{ "SCLK_POST_DIV_SLOW divides SCLK by n + 1", W218X_SCLK_CNTL,
			W218X_SCLK_CNTL_SCLK_POST_DIV_SLOW_SHIFT, 16, W218X_CLK_TEST_CNTL_TESTCLK_SEL_SCLK },
		{ "VCLK_POST_DIV divides VCLK by n + 1", W218X_VCLK_CNTL,
			W218X_VCLK_CNTL_VCLK_POST_DIV_SHIFT, 16, W218X_CLK_TEST_CNTL_TESTCLK_SEL_VCLK },
		{ "POST_DIV divides the TFT-CLI clock by n + 1", W218X_TFT_CLI_CLK_CNTL,
			W218X_TFT_CLI_CLK_CNTL_POST_DIV_SHIFT, 16, W218X_CLK_TEST_CNTL_TESTCLK_SEL_TFT_CLI_CLK },
		{ "CCLK_POST_DIV divides CCLK by n + 1", W218X_CCLK_CNTL,
			W218X_CCLK_CNTL_CCLK_POST_DIV_SHIFT, 8, W218X_CLK_TEST_CNTL_TESTCLK_SEL_CCLK },
	};
	clock_test_set_window(LONG_WINDOW);
	for (uint32_t i = 0; i < ARRAY_SIZE(DIVIDERS); i++) {
		uint32_t errors = 0;
		for (uint32_t step = 0; step < DIVIDERS[i].steps; step++) {
			ati_mm_write(DIVIDERS[i].reg, step << DIVIDERS[i].shift);
			uint32_t count = clock_test_count(DIVIDERS[i].select);
			if (is_count_near(LONG_WINDOW / (step + 1), count))
				continue;
			printf("# divider field %lu: count %lu, expected %lu\n", step, count, LONG_WINDOW / (step + 1));
			errors++;
		}
		test_eq_u32(DIVIDERS[i].name, 0, errors);
		clock_test_check_count("the reference clock stays", LONG_WINDOW, COUNT_TOLERANCE,
			clock_test_count(W218X_CLK_TEST_CNTL_TESTCLK_SEL_REFERENCE));
		ati_mm_write(DIVIDERS[i].reg, 0);
	}
}

static void test_pll32(void) {
	test_category("PLL_32");
	static const struct pll32_setting SETTINGS[] = {
		{ 0, 255 }, { 0, 256 }, { 0, 400 }, { 0, 600 }, { 1, 313 }, { 2, 313 }, { 3, 340 },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(SETTINGS); i++) {
		uint32_t feedback = SETTINGS[i].feedback_divider;
		ati_mm_update(W218X_PLL_32_REF_FB_DIV, W218X_PLL_32_REF_FB_DIV_PLL_32_FB_DIV |
			W218X_PLL_32_REF_FB_DIV_PLL_32_FB_DIV_HI | W218X_PLL_32_REF_FB_DIV_PLL_32_REF_DIV,
			((feedback & 0xFF) << W218X_PLL_32_REF_FB_DIV_PLL_32_FB_DIV_SHIFT) |
				((feedback >> 8) << W218X_PLL_32_REF_FB_DIV_PLL_32_FB_DIV_HI_SHIFT) |
				(SETTINGS[i].reference_divider << W218X_PLL_32_REF_FB_DIV_PLL_32_REF_DIV_SHIFT));
		stopwatch_usleep_wd(PLL32_SETTLE_US);
		uint32_t expected_khz = ATI_BOARD_CRYSTAL_HZ * (feedback + 1) / (SETTINGS[i].reference_divider + 1) / 1000;
		char name[80];
		snprintf(name, sizeof(name), "PLL_32_REF_DIV %lu, PLL_32_FB_DIV %lu", SETTINGS[i].reference_divider, feedback);
		clock_test_check_rate(name, expected_khz, clock_test_measure_timer_khz());
	}
	ati_soft_reset();
	stopwatch_usleep_wd(PLL32_SETTLE_US);
}

static void test_pll32_control(void) {
	test_category("PLL_32 control");
	static const struct {
		const char *name;
		uint32_t reg;
		uint32_t changed_bits;
	} CASES[] = {
		{ "PLL_32_PWDN", W218X_PLL_32_CNTL, W218X_PLL_32_CNTL_PLL_32_PWDN },
		{ "PLL_32_RESET", W218X_PLL_32_CNTL, W218X_PLL_32_CNTL_PLL_32_RESET },
		{ "PLL_32_MODE", W218X_PLL_32_CNTL, W218X_PLL_32_CNTL_PLL_32_MODE },
		{ "PLL_32_REF_FB_DIV.UNK28", W218X_PLL_32_REF_FB_DIV, W218X_PLL_32_REF_FB_DIV_UNK28 },
	};
	const uint32_t running_khz = clock_test_measure_timer_khz();
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		uint32_t value = ati_mm_read(CASES[i].reg);
		ati_mm_write(CASES[i].reg, value ^ CASES[i].changed_bits);
		stopwatch_usleep_wd(PLL32_SETTLE_US);
		uint32_t crystal_khz = clock_test_measure_timer_khz();
		printf("# %s: timer %lu kHz\n", CASES[i].name, crystal_khz);
		test_check("the chip runs from the crystal",
			test_u32_in_interval(crystal_khz, CRYSTAL_KHZ_MIN, CRYSTAL_KHZ_MAX));
		ati_mm_write(CASES[i].reg, value);
		stopwatch_usleep_wd(PLL32_SETTLE_US);
		clock_test_check_rate("the PLL comes back", running_khz, clock_test_measure_timer_khz());
	}
}

static void test_pixel_clock(void) {
	test_category("Pixel clock and camera clock from PLL2");
	clock_test_start_pll2();
	clock_test_set_window(MODE_WINDOW);
	const uint32_t pll2 = MODE_WINDOW * PLL2_MULTIPLIER;
	for (uint32_t source = 0; source < 4; source++) {
		uint32_t source_count = source == W218X_PCLK_SCLK_CNTL_PCLK_SRC_SEL_PLL2 ? pll2 : MODE_WINDOW;
		for (uint32_t divider = 1; divider <= 4; divider++) {
			ati_mm_update(W218X_PCLK_SCLK_CNTL, W218X_PCLK_SCLK_CNTL_PCLK_SRC_SEL | W218X_PCLK_SCLK_CNTL_UNK10,
				(source << W218X_PCLK_SCLK_CNTL_PCLK_SRC_SEL_SHIFT) |
					((divider - 1) << W218X_PCLK_SCLK_CNTL_UNK10_SHIFT));
			char name[64];
			snprintf(name, sizeof(name), "PCLK_SRC_SEL %lu, divider %lu", source, divider);
			clock_test_check_count(name, source_count / divider, COUNT_TOLERANCE,
				clock_test_count(W218X_CLK_TEST_CNTL_TESTCLK_SEL_PCLK));
		}
	}
	for (uint32_t code = 0; code < 8; code++) {
		ati_mm_write(W218X_CCLK_CNTL, W218X_CCLK_CNTL_CCLK_SRC_SEL_PLL2 | (code << W218X_CCLK_CNTL_UNK5_SHIFT));
		char name[64];
		snprintf(name, sizeof(name), "CCLK_CNTL.UNK5 %lu", code);
		clock_test_check_count(name, (code & 1) ? pll2 / CCLK_PRESCALER : pll2, COUNT_TOLERANCE,
			clock_test_count(W218X_CLK_TEST_CNTL_TESTCLK_SEL_CCLK));
	}
	ati_mm_write(W218X_CCLK_CNTL, 0);
	ati_mm_update(W218X_CLK_TEST_CNTL, 0, W218X_CLK_TEST_CNTL_UNK28);
	test_eq_u32("CLK_TEST_CNTL.UNK28 stops the test counter", 0,
		clock_test_count(W218X_CLK_TEST_CNTL_TESTCLK_SEL_REFERENCE));
	ati_soft_reset();
}

static void test_pll2_fraction(void) {
	test_category("PLL_FB_DIV_FRAC");
	static const struct fraction FRACTIONS[] = {
		{ 0, 1 }, { 1, 2 }, { 1, 3 }, { 1, 4 }, { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 4 },
	};
	clock_test_start_pll2();
	for (uint32_t code = 0; code < ARRAY_SIZE(FRACTIONS); code++) {
		ati_mm_update(W218X_PLL_REF_FB_DIV, W218X_PLL_REF_FB_DIV_PLL_REF_DIV | W218X_PLL_REF_FB_DIV_PLL_FB_DIV_INT |
			W218X_PLL_REF_FB_DIV_PLL_FB_DIV_FRAC,
			((FRACTION_BASE - 1) << W218X_PLL_REF_FB_DIV_PLL_FB_DIV_INT_SHIFT) |
				(code << W218X_PLL_REF_FB_DIV_PLL_FB_DIV_FRAC_SHIFT));
		clock_test_set_window(FRACTION_WINDOW);
		stopwatch_usleep_wd(PLL2_SETTLE_US);
		uint32_t expected = FRACTION_WINDOW * FRACTION_BASE +
			FRACTION_WINDOW * FRACTIONS[code].numerator / FRACTIONS[code].denominator;
		char name[80];
		snprintf(name, sizeof(name), "code %lu adds %lu/%lu to the multiplier", code, FRACTIONS[code].numerator,
			FRACTIONS[code].denominator);
		clock_test_check_count(name, expected, COUNT_TOLERANCE, clock_test_count(W218X_CLK_TEST_CNTL_TESTCLK_SEL_PLL2));
	}
}

static uint32_t count_pll2_with(uint32_t changed_bit) {
	ati_mm_write(W218X_PLL_CNTL, ati_mm_read(W218X_PLL_CNTL) ^ changed_bit);
	stopwatch_usleep_wd(PLL2_SETTLE_US);
	uint32_t count = clock_test_count(W218X_CLK_TEST_CNTL_TESTCLK_SEL_PLL2);
	ati_mm_write(W218X_PLL_CNTL, ati_mm_read(W218X_PLL_CNTL) ^ changed_bit);
	stopwatch_usleep_wd(PLL2_SETTLE_US);
	return count;
}

static void test_pll2_control(void) {
	test_category("PLL_CNTL");
	clock_test_start_pll2();
	clock_test_set_window(MODE_WINDOW);
	uint32_t locked = MODE_WINDOW * PLL2_MULTIPLIER;
	clock_test_check_count("PLL2 runs", locked, COUNT_TOLERANCE,
		clock_test_count(W218X_CLK_TEST_CNTL_TESTCLK_SEL_PLL2));
	test_eq_u32("PLL_PWDN stops PLL2", 0, count_pll2_with(W218X_PLL_CNTL_PLL_PWDN));
	test_eq_u32("PLL_RING_OFF stops PLL2", 0, count_pll2_with(W218X_PLL_CNTL_PLL_RING_OFF));
	clock_test_check_count("PLL_MODE passes the reference clock", MODE_WINDOW, COUNT_TOLERANCE,
		count_pll2_with(W218X_PLL_CNTL_PLL_MODE));
	clock_test_check_count("PLL2 locks again", locked, COUNT_TOLERANCE,
		clock_test_count(W218X_CLK_TEST_CNTL_TESTCLK_SEL_PLL2));
}

static bool is_pll2_locked_with(uint32_t changed_bit) {
	ati_mm_write(W218X_PLL_CNTL, ati_mm_read(W218X_PLL_CNTL) ^ changed_bit);
	stopwatch_usleep_wd(PLL2_SETTLE_US);
	bool is_locked = (ati_mm_read(W218X_CLK_TEST_CNTL) & W218X_CLK_TEST_CNTL_PLL_LOCKED) != 0;
	ati_mm_write(W218X_PLL_CNTL, ati_mm_read(W218X_PLL_CNTL) ^ changed_bit);
	stopwatch_usleep_wd(PLL2_SETTLE_US);
	return is_locked;
}

static void test_lock_status(void) {
	test_category("PLL_LOCKED and PLL_32_LOCKED");
	ati_soft_reset();
	uint32_t status = ati_mm_read(W218X_CLK_TEST_CNTL);
	test_eq_u32("PLL_32 is locked and PLL2 is not after a reset", W218X_CLK_TEST_CNTL_PLL_32_LOCKED,
		status & (W218X_CLK_TEST_CNTL_PLL_LOCKED | W218X_CLK_TEST_CNTL_PLL_32_LOCKED));
	clock_test_start_pll2();
	test_check("PLL_LOCKED is set while PLL2 runs", is_pll2_locked_with(0));
	test_check("PLL_RESET clears it", !is_pll2_locked_with(W218X_PLL_CNTL_PLL_RESET));
	test_check("PLL_PWDN clears it", !is_pll2_locked_with(W218X_PLL_CNTL_PLL_PWDN));
	test_check("PLL_REFCLK_SEL 1 leaves it set", is_pll2_locked_with(W218X_PLL_CNTL_PLL_REFCLK_SEL));
}

static uint32_t count_vco_ceiling(uint32_t range) {
	ati_mm_update(W218X_PLL_CNTL, VCO_RANGE_FIELDS, range);
	stopwatch_usleep_wd(PLL2_SETTLE_US);
	return clock_test_count(W218X_CLK_TEST_CNTL_TESTCLK_SEL_PLL2);
}

static void start_unreachable_pll2(void) {
	clock_test_start_pll2();
	ati_mm_update(W218X_PLL_REF_FB_DIV, W218X_PLL_REF_FB_DIV_PLL_REF_DIV | W218X_PLL_REF_FB_DIV_PLL_FB_DIV_INT,
		(UNREACHABLE_MULTIPLIER - 1) << W218X_PLL_REF_FB_DIV_PLL_FB_DIV_INT_SHIFT);
	ati_mm_update(W218X_PLL_CNTL, VCO_RANGE_FIELDS, 0);
	stopwatch_usleep_wd(PLL2_SETTLE_US);
	clock_test_set_window(VCO_WINDOW);
}

static void test_vco_range(void) {
	test_category("Highest VCO frequency");
	if (test_is_qemu()) {
		test_skip("fields that move the highest VCO frequency", "requires the analog limits of the VCO");
		return;
	}
	start_unreachable_pll2();
	uint32_t base = count_vco_ceiling(0);
	uint32_t shifted = count_vco_ceiling(W218X_PLL_CNTL_PLL_IOFFSET);
	printf("# PLL_IOFFSET 3: count %lu, %lu without it\n", shifted, base);
	test_check("PLL_IOFFSET raises it", shifted > base + 2 * VCO_COUNT_NOISE);
	uint32_t previous = base;
	for (uint32_t gain = 1; gain < 7; gain++) {
		uint32_t count = count_vco_ceiling(gain << W218X_PLL_CNTL_PLL_PVG_SHIFT);
		printf("# PLL_PVG %lu: count %lu, %lu before\n", gain, count, previous);
		test_check("PLL_PVG raises it", count > previous);
		previous = count;
	}
	uint32_t highest = count_vco_ceiling(W218X_PLL_CNTL_PLL_PVG);
	printf("# PLL_PVG 7: count %lu, %lu before\n", highest, previous);
	test_check("PLL_PVG 7 does not lower it", highest + VCO_COUNT_NOISE >= previous);
	uint32_t boosted = count_vco_ceiling(W218X_PLL_CNTL_UNK16);
	printf("# UNK16: count %lu, %lu without it\n", boosted, base);
	test_check("PLL_CNTL.UNK16 more than doubles it", boosted > base * 2);
	uint32_t lowered = count_vco_ceiling(W218X_PLL_CNTL_PLL_VCOFR);
	printf("# PLL_VCOFR: count %lu, %lu without it\n", lowered, base);
	test_check("PLL_VCOFR lowers it to about 70 %", test_u32_in_interval(lowered, base * 60 / 100, base * 80 / 100));
	ati_soft_reset();
}

static void test_unlocked_vco(void) {
	test_category("PLL2 at a frequency that it cannot reach");
	start_unreachable_pll2();
	test_eq_u32("PLL_REFCLK_SEL 1 leaves PLL2 without a reference", 0, count_pll2_with(W218X_PLL_CNTL_PLL_REFCLK_SEL));
	uint32_t free_running = count_pll2_with(W218X_PLL_CNTL_PLL_RESET);
	printf("# PLL_RESET: count %lu\n", free_running);
	test_check("the VCO runs on during PLL_RESET", free_running > 0);
	ati_soft_reset();
}

int main(void) {
	test_start("ATI clock dividers");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	test_dividers();
	test_pll32();
	test_pll32_control();
	test_pixel_clock();
	test_pll2_fraction();
	test_pll2_control();
	test_lock_status();
	test_vco_range();
	test_unlocked_vco();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
