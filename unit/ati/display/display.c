#include <pmb887x.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "ati/common/cp.h"
#include "test.h"

#define VBLANK_TIMEOUT_US 100000U
#define CP_FRAME_TIMEOUT_US 30000U
#define FRAME_TRANSFER_US 6000U
#define FRAME_WINDOW_US 15000U
#define FRAME_END_US 4750U
#define DISPLAY_SETTLE_US 30000U
#define CLI_CLOCK_SWITCH_US 10000U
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

static uint32_t pad_activity(uint32_t duration_us, uint32_t *last_change_us) {
	uint32_t previous = ati_mm_read(W218X_MMREG_490);
	uint32_t toggled = 0;
	stopwatch_t started = stopwatch_get();
	*last_change_us = 0;
	while (stopwatch_elapsed_us(started) < duration_us) {
		uint32_t pads = ati_mm_read(W218X_MMREG_490);
		if (pads != previous) {
			toggled |= pads ^ previous;
			*last_change_us = stopwatch_elapsed_us(started);
		}
		previous = pads;
	}
	return toggled;
}

static uint32_t frame_bus_bytes(uint32_t fill, uint8_t *bytes, uint32_t capacity) {
	for (uint32_t offset = 0; offset < ATI_BOARD_PANEL_WIDTH * ATI_BOARD_PANEL_HEIGHT * sizeof(uint16_t); offset += 4)
		ati_write32(ATI_SRAM_BASE + offset, fill);
	uint32_t count = 0;
	ati_mm_write(W218X_TFT_CLI_FRAME_START, W218X_TFT_CLI_FRAME_START_START);
	stopwatch_t started = stopwatch_get();
	while (stopwatch_elapsed_us(started) < FRAME_TRANSFER_US) {
		uint8_t value = ati_mm_read(W218X_MMREG_490) >> ATI_LCD_PAD_LCDD8;
		bool known = false;
		for (uint32_t i = 0; i < count; i++)
			known |= bytes[i] == value;
		if (!known && count < capacity)
			bytes[count++] = value;
	}
	return count;
}

static void check_frame_bus_bytes(const char *name, uint32_t fill, uint8_t data) {
	uint8_t bytes[4];
	uint32_t count = frame_bus_bytes(fill, bytes, ARRAY_SIZE(bytes));
	printf("# surface filled with %08lX: %lu bus values, first %02X\n", fill, count, bytes[0]);
	bool data_seen = false;
	bool other_seen = false;
	for (uint32_t i = 0; i < count; i++) {
		data_seen |= bytes[i] == data;
		other_seen |= bytes[i] != data && bytes[i] != 0xFF;
	}
	test_check(name, data_seen && !other_seen);
}

struct lcd_format_bytes {
	uint32_t format;
	uint32_t count;
	uint8_t bytes[3];
};

static bool frame_bus_bytes_are(const struct lcd_format_bytes *expected) {
	uint8_t bytes[6];
	uint32_t count = frame_bus_bytes(0x12341234, bytes, ARRAY_SIZE(bytes));
	uint32_t data_count = 0;
	bool all_expected = true;
	printf("# LCD_FORMAT %lu, surface 0x1234 pixels:", expected->format);
	for (uint32_t i = 0; i < count; i++) {
		printf(" %02X", bytes[i]);
		if (bytes[i] == 0xFF)
			continue;
		data_count++;
		bool known = false;
		for (uint32_t j = 0; j < expected->count; j++)
			known |= bytes[i] == expected->bytes[j];
		all_expected &= known;
	}
	printf("\n");
	return all_expected && data_count == expected->count;
}

static void test_lcd_format_bus_bytes(void) {
	static const struct lcd_format_bytes FORMATS[] = {
		{ 0, 1, { 0x50 } },
		{ 1, 1, { 0xA1 } },
		{ 2, 1, { 0x42 } },
		{ 3, 1, { 0x94 } },
		{ 4, 1, { 0x00 } },
		{ 5, 2, { 0x01, 0x00 } },
		{ 6, 1, { 0x00 } },
		{ 7, 3, { 0x94, 0x42, 0x29 } },
	};
	uint32_t lcd_format = ati_mm_read(W218X_LCD_FORMAT);
	for (uint32_t i = 0; i < ARRAY_SIZE(FORMATS); i++) {
		ati_mm_write(W218X_LCD_FORMAT, FORMATS[i].format << W218X_LCD_FORMAT_LCD_TYPE_SHIFT);
		ati_mm_write(W218X_GRAPHIC_DB_BUF_CNTL, GRAPHIC_LATCH_UPDATE);
		stopwatch_usleep_wd(DISPLAY_SETTLE_US);
		test_check("LCD_FORMAT selects the frame bytes on LCDD8-15 (measured set, order not sampled)",
			frame_bus_bytes_are(&FORMATS[i]));
	}
	ati_mm_write(W218X_LCD_FORMAT, lcd_format);
}

/* One host read of MMREG_490 takes about 200 us, which bounds the resolution. */
static uint32_t frame_data_end_us(void) {
	for (uint32_t offset = 0; offset < ATI_BOARD_PANEL_WIDTH * ATI_BOARD_PANEL_HEIGHT * sizeof(uint16_t); offset += 4)
		ati_write32(ATI_SRAM_BASE + offset, 0x12341234);
	uint32_t last_us = 0;
	ati_mm_write(W218X_TFT_CLI_FRAME_START, W218X_TFT_CLI_FRAME_START_START);
	stopwatch_t started = stopwatch_get();
	while (stopwatch_elapsed_us(started) < FRAME_WINDOW_US) {
		uint8_t data = ati_mm_read(W218X_MMREG_490) >> ATI_LCD_PAD_LCDD8;
		if (data != 0xFF)
			last_us = stopwatch_elapsed_us(started);
	}
	return last_us;
}

static void test_frame_time(void) {
	uint32_t end_us = frame_data_end_us();
	printf("# panel frame: data on the bus until %lu us after the trigger\n", end_us);
	test_check("a panel frame takes about 200 ns per pixel (+- 10%)",
		test_u32_in_interval(end_us, FRAME_END_US * 90 / 100, FRAME_END_US * 110 / 100));
}

static void test_tft_cli_frame(void) {
	test_category("TFT-CLI frame transfer");
	ati_board_tft_cli_configure();
	ati_cli_register_access(true);
	ati_mm_update(W218X_CLI_ACCESS_CNTL, W218X_CLI_ACCESS_CNTL_CLI1_ON_TFT_PORT, 0);
	ati_mm_update(W218X_TFT_CLI_CNTL, 0, W218X_TFT_CLI_CNTL_STREAM_EN);
	ati_cli_register_access(false);
	ati_mm_write(W218X_GRAPHIC_DB_BUF_CNTL, W218X_GRAPHIC_DB_BUF_CNTL_EN_DB_BUF);
	ati_mm_write(W218X_OV1_DB_BUF_CNTL, W218X_OV1_DB_BUF_CNTL_EN_DB_BUF);
	ati_cli_register_access(true);
	ati_mm_update(W218X_TFT_CLI_CNTL, W218X_TFT_CLI_CNTL_CLOCK_MODE, 0);
	ati_cli_register_access(false);
	stopwatch_usleep_wd(CLI_CLOCK_SWITCH_US);
	test_eq_u32("GEN_STATUS.CLI_CLK_SEL reports the CLI clock after the switch", W218X_GEN_STATUS_CLI_CLK_SEL,
		ati_mm_read(W218X_GEN_STATUS) & W218X_GEN_STATUS_CLI_CLK_SEL);
	ati_mm_update(W218X_DISP_CLK_CNTL, 0, (1U << W218X_DISP_CLK_CNTL_CLK_EN_SHIFT) | W218X_DISP_CLK_CNTL_UNK2);
	ati_mm_update(W218X_GRAPHIC_CNTL, 0,
		W218X_GRAPHIC_CNTL_EN_CRTC | W218X_GRAPHIC_CNTL_UNK1 | W218X_GRAPHIC_CNTL_EN_GRAPHIC);
	ati_mm_write(W218X_GRAPHIC_DB_BUF_CNTL, GRAPHIC_LATCH_UPDATE);
	stopwatch_usleep_wd(DISPLAY_SETTLE_US);
	ati_mm_write(W218X_MMREG_470, W218X_MMREG_470_LCD_PAD_IE);

	uint32_t last_change_us = 0;
	test_eq_u32("the LCD pads stay idle without a trigger", 0, pad_activity(20000, &last_change_us));
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_UNK21);
	ati_mm_write(W218X_TFT_CLI_FRAME_START, W218X_TFT_CLI_FRAME_START_START);
	uint32_t toggled = pad_activity(50000, &last_change_us);
	printf("# frame trigger: pads toggled %08lX, last change after %lu us\n", toggled, last_change_us);
	test_eq_u32("TFT_CLI_FRAME_START strobes the GS (CLI clock) pad", BIT(ATI_LCD_PAD_GS),
		toggled & BIT(ATI_LCD_PAD_GS));
	test_check("the strobes stop within 10 ms", last_change_us < 10000);
	test_eq_u32("DCLK stays static with CLI_PAD_OWNER = 0", 0, toggled & BIT(ATI_LCD_PAD_DCLK));
	test_eq_u32("TFT_CLI_FRAME_START reads back 0", 0, ati_mm_read(W218X_TFT_CLI_FRAME_START));
	test_eq_u32("no GEN_INT_STATUS bit 21 on revision 0x10", 0,
		ati_mm_read(W218X_GEN_INT_STATUS) & W218X_GEN_INT_STATUS_UNK21);

	ati_mm_write(W218X_CLI_PAD_OWNER, W218X_CLI_PAD_OWNER_ACTIVE);
	toggled = 0;
	for (uint32_t frame = 0; frame < 3; frame++) {
		ati_mm_write(W218X_TFT_CLI_FRAME_START, W218X_TFT_CLI_FRAME_START_START);
		toggled |= pad_activity(20000, &last_change_us);
	}
	printf("# frame trigger with CLI_PAD_OWNER.ACTIVE: pads toggled %08lX\n", toggled);
	test_eq_u32("CLI_PAD_OWNER.ACTIVE hands DCLK (the panel select) to the CLI port",
		BIT(ATI_LCD_PAD_DCLK), toggled & BIT(ATI_LCD_PAD_DCLK));
	check_frame_bus_bytes("surface 0x0000 pixels put 0x00 on LCDD8-15 between 0xFF idle", 0x00000000, 0x00);
	check_frame_bus_bytes("surface 0x1234 pixels put 0x94 on LCDD8-15", 0x12341234, 0x94);
	check_frame_bus_bytes("surface 0xA55A pixels put 0x5A on LCDD8-15", 0xA55AA55A, 0x5A);
	test_lcd_format_bus_bytes();
	test_frame_time();
	ati_mm_update(W218X_GRAPHIC_CNTL, W218X_GRAPHIC_CNTL_EN_CRTC, 0);
	stopwatch_usleep_wd(DISPLAY_SETTLE_US);
	ati_mm_write(W218X_TFT_CLI_FRAME_START, W218X_TFT_CLI_FRAME_START_START);
	uint32_t engine_off = pad_activity(20000, &last_change_us);
	printf("# frame trigger with GRAPHIC_CNTL.EN_CRTC clear: pads toggled %08lX\n", engine_off);
	test_eq_u32("with GRAPHIC_CNTL.EN_CRTC clear a frame trigger leaves GS idle", 0, engine_off & BIT(ATI_LCD_PAD_GS));
	ati_mm_update(W218X_GRAPHIC_CNTL, 0, W218X_GRAPHIC_CNTL_EN_CRTC);
	ati_mm_write(W218X_CLI_PAD_OWNER, 0);
}

static bool wait_until_released_by_frame(uint32_t condition) {
	cp_ring_put(cp_type0(W218X_WAIT_UNTIL, 1));
	cp_ring_put(condition);
	cp_ring_put(cp_type0(W218X_SCRATCH_REG0, 1));
	cp_ring_put(0x1234);
	if (cp_ring_commit(CP_FRAME_TIMEOUT_US)) {
		printf("# WAIT_UNTIL %08lX did not stall\n", condition);
		return false;
	}
	uint32_t frames = 0;
	bool released = false;
	while (!released && frames < 5) {
		ati_mm_write(W218X_TFT_CLI_FRAME_START, W218X_TFT_CLI_FRAME_START_START);
		frames++;
		released = cp_ring_commit(CP_FRAME_TIMEOUT_US);
	}
	printf("# WAIT_UNTIL %08lX stalled, released: %d after %lu triggered frames\n", condition, released, frames);
	return released;
}

static void test_wait_for_frame(void) {
	test_category("WAIT_UNTIL on TFT-CLI frames");
	if (!cp_microcode_is_present()) {
		test_skip("WAIT_UNTIL on TFT-CLI frames", "the board firmware has no CP microcode at the known address");
		return;
	}
	cp_load_microcode();
	cp_ring_init();
	test_check("WAIT_UNTIL.WAIT_VSYNC stalls until a triggered frame ends",
		wait_until_released_by_frame(W218X_WAIT_UNTIL_WAIT_VSYNC));
	ati_mm_write(W218X_GRAPHIC_DB_BUF_CNTL, GRAPHIC_LATCH_UPDATE);
	test_check("WAIT_UNTIL.WAIT_DB_BUF_UPDATE with a pending display latch stalls until a frame applies it",
		wait_until_released_by_frame(W218X_WAIT_UNTIL_WAIT_DB_BUF_UPDATE));
	test_check("WAIT_UNTIL.WAIT_DB_BUF_UPDATE without a pending latch is not released by frames",
		!wait_until_released_by_frame(W218X_WAIT_UNTIL_WAIT_DB_BUF_UPDATE));
}

int main(void) {
	test_start("ATI W218x display engine");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	test_latch_without_crtc();
	test_crtc();
	test_tft_cli_frame();
	test_wait_for_frame();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
