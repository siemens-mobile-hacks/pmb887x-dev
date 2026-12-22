#include <pmb887x.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "test.h"

#define VBLANK_TIMEOUT_US 100000U
#define GRAPHIC_LATCH_UPDATE (W218X_GRAPHIC_DB_BUF_CNTL_EN_DB_BUF | W218X_GRAPHIC_DB_BUF_CNTL_DB_BUF_CNTL_UPDATE)
#define OVERLAY_LATCH_UPDATE (W218X_OV1_DB_BUF_CNTL_EN_DB_BUF | W218X_OV1_DB_BUF_CNTL_UPDATE_DB_BUF_DONE | \
	W218X_OV1_DB_BUF_CNTL_DB_BUF_CNTL_UPDATE)

static bool wait_vblank(uint32_t timeout_us) {
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_CRTC_VBLANK_STAT);
	stopwatch_t started = stopwatch_get();
	while ((ati_mm_read(W218X_GEN_INT_STATUS) & W218X_GEN_INT_STATUS_CRTC_VBLANK_STAT) == 0) {
		if (stopwatch_elapsed_us(started) > timeout_us)
			return false;
		test_watchdog_serve();
	}
	return true;
}

static uint32_t frame_period_us(void) {
	if (!wait_vblank(VBLANK_TIMEOUT_US))
		return 0;
	stopwatch_t started = stopwatch_get();
	uint32_t frames = 4;
	for (uint32_t i = 0; i < frames; i++) {
		if (!wait_vblank(VBLANK_TIMEOUT_US))
			return 0;
	}
	return stopwatch_elapsed_us(started) / frames;
}

static void check_period(const char *name, uint32_t total_pixels, uint32_t pclk_divider) {
	uint32_t expected_us = (uint64_t) total_pixels * pclk_divider * 1000 / ATI_BOARD_REFERENCE_KHZ;
	uint32_t actual_us = frame_period_us();
	printf("# %s: frame period %lu us, expected %lu us\n", name, actual_us, expected_us);
	test_check(name, test_u32_in_interval(actual_us, expected_us * 97 / 100, expected_us * 103 / 100));
}

static void test_latch_without_crtc(void) {
	test_category("Latch with the CRTC stopped");
	ati_mm_write(W218X_GRAPHIC_DB_BUF_CNTL, GRAPHIC_LATCH_UPDATE);
	test_eq_u32("display latch update is not pending", 0,
		ati_mm_read(W218X_GRAPHIC_DB_BUF_CNTL) & W218X_GRAPHIC_DB_BUF_CNTL_UPDATE_DB_BUF_DONE);
	ati_mm_write(W218X_OV1_DB_BUF_CNTL, W218X_OV1_DB_BUF_CNTL_UPDATE_DB_BUF_DONE);
	test_eq_u32("overlay UPDATE_DB_BUF_DONE does not stay set", 0,
		ati_mm_read(W218X_OV1_DB_BUF_CNTL) & W218X_OV1_DB_BUF_CNTL_UPDATE_DB_BUF_DONE);
	test_eq_u32("no CRTC status while stopped", 0,
		ati_mm_read(W218X_GEN_INT_STATUS) &
			(W218X_GEN_INT_STATUS_CRTC_VBLANK_STAT | W218X_GEN_INT_STATUS_CRTC_VLINE_STAT));
}

static void test_crtc(void) {
	test_category("CRTC frame timing");
	ati_crtc_start(W218X_GRAPHIC_CNTL_EN_CRTC | W218X_GRAPHIC_CNTL_UNK1);
	check_period("320 x 330 total at PCLK = reference", ATI_CRTC_H_TOTAL * ATI_CRTC_V_TOTAL, 1);

	ati_mm_write(W218X_GRAPHIC_DB_BUF_CNTL, GRAPHIC_LATCH_UPDATE);
	test_eq_u32("display latch update is pending while the CRTC runs", W218X_GRAPHIC_DB_BUF_CNTL_UPDATE_DB_BUF_DONE,
		ati_mm_read(W218X_GRAPHIC_DB_BUF_CNTL) & W218X_GRAPHIC_DB_BUF_CNTL_UPDATE_DB_BUF_DONE);
	test_check("two vertical blanks follow", wait_vblank(VBLANK_TIMEOUT_US) && wait_vblank(VBLANK_TIMEOUT_US));
	test_eq_u32("pending clears by the next frame", 0,
		ati_mm_read(W218X_GRAPHIC_DB_BUF_CNTL) & W218X_GRAPHIC_DB_BUF_CNTL_UPDATE_DB_BUF_DONE);

	ati_mm_write(W218X_OV1_DB_BUF_CNTL, OVERLAY_LATCH_UPDATE);
	test_eq_u32("overlay latch update is pending while the CRTC runs", W218X_OV1_DB_BUF_CNTL_UPDATE_DB_BUF_DONE,
		ati_mm_read(W218X_OV1_DB_BUF_CNTL) & W218X_OV1_DB_BUF_CNTL_UPDATE_DB_BUF_DONE);
	test_check("two vertical blanks follow", wait_vblank(VBLANK_TIMEOUT_US) && wait_vblank(VBLANK_TIMEOUT_US));
	test_eq_u32("overlay pending clears by the next frame", 0,
		ati_mm_read(W218X_OV1_DB_BUF_CNTL) & W218X_OV1_DB_BUF_CNTL_UPDATE_DB_BUF_DONE);
	ati_mm_write(W218X_OV1_DB_BUF_CNTL, W218X_OV1_DB_BUF_CNTL_UPDATE_DB_BUF_DONE);
	for (uint32_t frame = 0; frame < 3; frame++)
		wait_vblank(VBLANK_TIMEOUT_US);
	test_eq_u32("without EN_DB_BUF the overlay request stays pending across frames",
		W218X_OV1_DB_BUF_CNTL_UPDATE_DB_BUF_DONE,
		ati_mm_read(W218X_OV1_DB_BUF_CNTL) & W218X_OV1_DB_BUF_CNTL_UPDATE_DB_BUF_DONE);

	uint32_t half_h_total = ATI_CRTC_H_TOTAL / 2;
	ati_mm_write(W218X_CRTC_TOTAL, ((half_h_total - 1) << W218X_CRTC_TOTAL_CRTC_H_TOTAL_SHIFT) |
		((ATI_CRTC_V_TOTAL - 1) << W218X_CRTC_TOTAL_CRTC_V_TOTAL_SHIFT));
	check_period("160 x 330 total halves the frame", half_h_total * ATI_CRTC_V_TOTAL, 1);
	ati_mm_update(W218X_PCLK_SCLK_CNTL, W218X_PCLK_SCLK_CNTL_PCLK_POST_DIV | W218X_PCLK_SCLK_CNTL_EREG_SCLK_TRACKS_E2_CLK,
		1 << W218X_PCLK_SCLK_CNTL_PCLK_POST_DIV_SHIFT);
	check_period("PCLK divider field 1 divides by 2", half_h_total * ATI_CRTC_V_TOTAL, 2);
}

int main(void) {
	test_start("ATI W218x display engine");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	test_latch_without_crtc();
	test_crtc();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
