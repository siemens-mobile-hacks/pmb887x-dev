#include <pmb887x.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "ati/common/cp.h"
#include "test.h"

#define CP_FRAME_TIMEOUT_US 60000U
#define FRAME_WINDOW_US 50000U
#define FRAME_ACTIVE_US \
	(ATI_BOARD_PANEL_H_TOTAL * ATI_BOARD_PANEL_HEIGHT * ATI_BOARD_PANEL_PCLK_DIVIDER * 1000U / ATI_BOARD_REFERENCE_KHZ)
/* A sample taken while the data pads change mixes the bits of two bytes. */
#define FRAME_MIXED_SAMPLES_MAX 5U
#define FRAME_CONTROL_PADS (BIT(ATI_LCD_PAD_DCLK) | BIT(ATI_LCD_PAD_LS) | BIT(ATI_LCD_PAD_GS))
#define SCAN_LINE_SAMPLES 200U
#define SCAN_LINE_SAMPLE_US 150U
#define SCAN_LINE_TOLERANCE 2U
#define EVENT_TIMEOUT_US 100000U
#define EVENT_FRAMES 8U
#define EVENT_ACTIVE_START 80U
#define EVENT_ACTIVE_END 256U
/* The line is read up to this many lines after the event. */
#define EVENT_READ_LINES 12U
#define SCAN_GATE_US 25000U
#define SCAN_MIDDLE_LINE 150U
#define DISPLAY_SETTLE_US 100000U
#define CLI_CLOCK_SWITCH_US 100000U
#define DISPLAY_CLOCKS_ENABLE (W218X_DISP_CLK_CNTL_CLK_EN | W218X_DISP_CLK_CNTL_UNK2 | W218X_DISP_CLK_CNTL_UNK16)
#define DISPLAY_CLOCKS_RUNNING \
	(W218X_DISP_CLK_CNTL_PCLK_RUNNING | W218X_DISP_CLK_CNTL_UNK5 | W218X_DISP_CLK_CNTL_SCLK_RUNNING | \
	W218X_DISP_CLK_CNTL_UNK7 | W218X_DISP_CLK_CNTL_UNK20 | W218X_DISP_CLK_CNTL_UNK21)
#define OVERLAY_LATCH_UPDATE (W218X_OV1_DB_BUF_CNTL_EN_DB_BUF | W218X_OV1_DB_BUF_CNTL_UPDATE_DB_BUF_DONE | \
	W218X_OV1_DB_BUF_CNTL_DB_BUF_CNTL_UPDATE)

static bool crtc_event_wait(uint32_t status_bit) {
	ati_mm_write(W218X_GEN_INT_STATUS, status_bit);
	stopwatch_t started = stopwatch_get();
	while ((ati_mm_read(W218X_GEN_INT_STATUS) & status_bit) == 0) {
		if (stopwatch_elapsed_us(started) > EVENT_TIMEOUT_US)
			return false;
		test_watchdog_serve();
	}
	return true;
}

static bool vblank_wait_frames(uint32_t count) {
	for (uint32_t i = 0; i < count; i++) {
		if (!crtc_event_wait(W218X_GEN_INT_STATUS_CRTC_VBLANK_STAT))
			return false;
	}
	return true;
}

static uint32_t frame_period_us(void) {
	if (!vblank_wait_frames(1))
		return 0;
	stopwatch_t started = stopwatch_get();
	uint32_t frames = 4;
	if (!vblank_wait_frames(frames))
		return 0;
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
	ati_mm_write(W218X_GRAPHIC_DB_BUF_CNTL, ATI_GRAPHIC_LATCH_UPDATE);
	test_eq_u32("display latch update is not pending", 0,
		ati_mm_read(W218X_GRAPHIC_DB_BUF_CNTL) & W218X_GRAPHIC_DB_BUF_CNTL_UPDATE_DB_BUF_DONE);
	ati_mm_write(W218X_OV1_DB_BUF_CNTL, W218X_OV1_DB_BUF_CNTL_UPDATE_DB_BUF_DONE);
	test_eq_u32("overlay UPDATE_DB_BUF_DONE does not stay set", 0,
		ati_mm_read(W218X_OV1_DB_BUF_CNTL) & W218X_OV1_DB_BUF_CNTL_UPDATE_DB_BUF_DONE);
	test_eq_u32("no CRTC status while stopped", 0,
		ati_mm_read(W218X_GEN_INT_STATUS) &
			(W218X_GEN_INT_STATUS_CRTC_VBLANK_STAT | W218X_GEN_INT_STATUS_CRTC_VLINE_STAT));
}

/* Firmware that flips video buffers waits for a line of this counter. */
static void test_scan_line(void) {
	uint32_t active_lines = ati_mm_read(W218X_ACTIVE_V_DISP);
	uint32_t active_start = (active_lines & W218X_ACTIVE_V_DISP_ACTIVE_V_START) >>
		W218X_ACTIVE_V_DISP_ACTIVE_V_START_SHIFT;
	uint32_t active_end = (active_lines & W218X_ACTIVE_V_DISP_ACTIVE_V_END) >> W218X_ACTIVE_V_DISP_ACTIVE_V_END_SHIFT;
	uint32_t wrong_steps = 0;
	uint32_t wrong_active = 0;
	uint32_t previous_line = 0;
	stopwatch_t previous_time = 0;
	for (uint32_t i = 0; i < SCAN_LINE_SAMPLES; i++) {
		stopwatch_t now = stopwatch_get();
		uint32_t status = ati_mm_read(W218X_GEN_STATUS);
		uint32_t line = status & W218X_GEN_STATUS_LINE;
		uint32_t step_us = stopwatch_elapsed_us(previous_time) - stopwatch_elapsed_us(now);
		uint32_t expected_step = step_us * ATI_BOARD_REFERENCE_KHZ / (ATI_CRTC_H_TOTAL * 1000);
		uint32_t step = (line + ATI_CRTC_V_TOTAL - previous_line) % ATI_CRTC_V_TOTAL;
		bool is_step_right = test_u32_in_interval(step + SCAN_LINE_TOLERANCE, expected_step,
			expected_step + SCAN_LINE_TOLERANCE * 2);
		if (i > 0 && (!is_step_right || line >= ATI_CRTC_V_TOTAL)) {
			if (wrong_steps++ == 0)
				printf("# line %lu after %lu, expected a step of %lu\n", line, previous_line, expected_step);
		}
		/* Measured: the bit is set one line later than the window and falls inside the line ACTIVE_V_END. */
		bool is_active = (status & W218X_GEN_STATUS_ACTIVE_V) != 0;
		wrong_active += line != active_end && is_active != (line > active_start && line < active_end);
		previous_line = line;
		previous_time = now;
		stopwatch_usleep_wd(SCAN_LINE_SAMPLE_US);
	}
	test_eq_u32("GEN_STATUS.LINE follows the scan through the whole frame", 0, wrong_steps);
	test_eq_u32("GEN_STATUS.ACTIVE_V follows ACTIVE_V_DISP one line later", 0, wrong_active);
}

static uint32_t scan_get_line(void) {
	return ati_mm_read(W218X_GEN_STATUS) & W218X_GEN_STATUS_LINE;
}

static bool scan_wait_line(uint32_t line) {
	stopwatch_t started = stopwatch_get();
	while (!test_u32_in_interval(scan_get_line(), line, line + EVENT_READ_LINES)) {
		if (stopwatch_elapsed_us(started) > EVENT_TIMEOUT_US)
			return false;
	}
	return true;
}

static void test_crtc_events(void) {
	static const struct {
		const char *name;
		uint32_t status_bit;
		uint32_t int_cntl;
		uint32_t line;
	} EVENTS[] = {
		{ "VLINE follows VLINE_INT_POS 40", W218X_GEN_INT_STATUS_CRTC_VLINE_STAT, 40, 40 },
		{ "VLINE follows VLINE_INT_POS 200", W218X_GEN_INT_STATUS_CRTC_VLINE_STAT, 200, 200 },
		{ "VBLANK comes with ACTIVE_V_START", W218X_GEN_INT_STATUS_CRTC_VBLANK_STAT, 0, EVENT_ACTIVE_START },
		{ "VBLANK_INT_POL moves it to ACTIVE_V_END", W218X_GEN_INT_STATUS_CRTC_VBLANK_STAT,
			W218X_DISP_INT_CNTL_VBLANK_INT_POL, EVENT_ACTIVE_END },
	};
	test_category("Lines of the CRTC events");
	ati_crtc_start(W218X_GRAPHIC_CNTL_EN_CRTC | W218X_GRAPHIC_CNTL_UNK1);
	ati_mm_write(W218X_ACTIVE_V_DISP, (EVENT_ACTIVE_START << W218X_ACTIVE_V_DISP_ACTIVE_V_START_SHIFT) |
		(EVENT_ACTIVE_END << W218X_ACTIVE_V_DISP_ACTIVE_V_END_SHIFT));
	for (size_t i = 0; i < ARRAY_SIZE(EVENTS); i++) {
		ati_mm_write(W218X_DISP_INT_CNTL, EVENTS[i].int_cntl);
		uint32_t wrong_frames = 0;
		for (uint32_t frame = 0; frame < EVENT_FRAMES; frame++) {
			bool is_set = crtc_event_wait(EVENTS[i].status_bit);
			uint32_t line = scan_get_line();
			if (is_set && test_u32_in_interval(line, EVENTS[i].line, EVENTS[i].line + EVENT_READ_LINES))
				continue;
			printf("# event %d, line %lu, expected %lu\n", is_set, line, EVENTS[i].line);
			wrong_frames++;
		}
		test_eq_u32(EVENTS[i].name, 0, wrong_frames);
	}
	ati_mm_write(W218X_DISP_INT_CNTL, ATI_CRTC_V_TOTAL);
	test_check("no VLINE for a line after the frame", !crtc_event_wait(W218X_GEN_INT_STATUS_CRTC_VLINE_STAT));
	ati_mm_write(W218X_DISP_INT_CNTL, 0);
}

static void test_scan_clocks(void) {
	static const struct {
		const char *name;
		uint32_t enable;
		bool scan_goes_on;
	} CLOCKS[] = {
		{ "CLK_EN bit 0 gated: the scan continues from the line where it stopped",
			1U << W218X_DISP_CLK_CNTL_CLK_EN_SHIFT, false },
		{ "UNK2 gated: the scan goes on behind the frozen status", W218X_DISP_CLK_CNTL_UNK2, true },
	};
	const uint32_t EVENTS = W218X_GEN_INT_STATUS_CRTC_VBLANK_STAT | W218X_GEN_INT_STATUS_CRTC_VLINE_STAT;
	test_category("Scan with gated display clocks");
	ati_crtc_start(W218X_GRAPHIC_CNTL_EN_CRTC | W218X_GRAPHIC_CNTL_UNK1);
	uint32_t disp_clk_cntl = ati_mm_read(W218X_DISP_CLK_CNTL);
	uint32_t sclk_cntl = ati_mm_read(W218X_SCLK_CNTL);
	ati_mm_update(W218X_DISP_CLK_CNTL, 0, DISPLAY_CLOCKS_ENABLE);
	ati_mm_update(W218X_SCLK_CNTL, W218X_SCLK_CNTL_SCLK_FORCE_MUX, W218X_SCLK_CNTL_SCLK_FORCE_MUX_GATED);
	for (size_t i = 0; i < ARRAY_SIZE(CLOCKS); i++) {
		test_check("the scan runs", scan_wait_line(SCAN_MIDDLE_LINE));
		ati_mm_write(W218X_GEN_INT_STATUS, EVENTS);
		ati_mm_update(W218X_DISP_CLK_CNTL, CLOCKS[i].enable, 0);
		stopwatch_t started = stopwatch_get();
		uint32_t stopped_line = scan_get_line();
		stopwatch_usleep_wd(SCAN_GATE_US);
		uint32_t gated_line = scan_get_line();
		uint32_t gated_events = ati_mm_read(W218X_GEN_INT_STATUS) & EVENTS;
		ati_mm_update(W218X_DISP_CLK_CNTL, 0, CLOCKS[i].enable);
		uint32_t gated_us = stopwatch_elapsed_us(started);
		uint32_t line = scan_get_line();
		test_eq_u32("GEN_STATUS.LINE stands still", stopped_line, gated_line);
		test_eq_u32("no CRTC event is reported", 0, gated_events);

		uint32_t scanned = CLOCKS[i].scan_goes_on ? gated_us * ATI_BOARD_REFERENCE_KHZ / (ATI_CRTC_H_TOTAL * 1000) : 0;
		uint32_t expected = (stopped_line + scanned) % ATI_CRTC_V_TOTAL;
		uint32_t distance = (line + ATI_CRTC_V_TOTAL - expected) % ATI_CRTC_V_TOTAL;
		printf("# line %lu, %lu after %lu us, expected %lu\n", stopped_line, line, gated_us, expected);
		test_check(CLOCKS[i].name, distance <= EVENT_READ_LINES);
	}
	ati_mm_write(W218X_SCLK_CNTL, sclk_cntl);
	ati_mm_write(W218X_DISP_CLK_CNTL, disp_clk_cntl);
}

static void test_crtc(void) {
	test_category("CRTC frame timing");
	ati_crtc_start(W218X_GRAPHIC_CNTL_EN_CRTC | W218X_GRAPHIC_CNTL_UNK1);
	check_period("320 x 330 total at PCLK = reference", ATI_CRTC_H_TOTAL * ATI_CRTC_V_TOTAL, 1);
	test_scan_line();

	test_check("the scan is far from the frame end", scan_wait_line(SCAN_MIDDLE_LINE));
	ati_mm_write(W218X_GRAPHIC_DB_BUF_CNTL, ATI_GRAPHIC_LATCH_UPDATE);
	test_eq_u32("display latch update is pending while the CRTC runs", W218X_GRAPHIC_DB_BUF_CNTL_UPDATE_DB_BUF_DONE,
		ati_mm_read(W218X_GRAPHIC_DB_BUF_CNTL) & W218X_GRAPHIC_DB_BUF_CNTL_UPDATE_DB_BUF_DONE);
	test_check("two vertical blanks follow", vblank_wait_frames(2));
	test_eq_u32("pending clears by the next frame", 0,
		ati_mm_read(W218X_GRAPHIC_DB_BUF_CNTL) & W218X_GRAPHIC_DB_BUF_CNTL_UPDATE_DB_BUF_DONE);

	test_check("the scan is far from the frame end", scan_wait_line(SCAN_MIDDLE_LINE));
	ati_mm_write(W218X_OV1_DB_BUF_CNTL, OVERLAY_LATCH_UPDATE);
	test_eq_u32("overlay latch update is pending while the CRTC runs", W218X_OV1_DB_BUF_CNTL_UPDATE_DB_BUF_DONE,
		ati_mm_read(W218X_OV1_DB_BUF_CNTL) & W218X_OV1_DB_BUF_CNTL_UPDATE_DB_BUF_DONE);
	test_check("two vertical blanks follow", vblank_wait_frames(2));
	test_eq_u32("overlay pending clears by the next frame", 0,
		ati_mm_read(W218X_OV1_DB_BUF_CNTL) & W218X_OV1_DB_BUF_CNTL_UPDATE_DB_BUF_DONE);
	ati_mm_write(W218X_OV1_DB_BUF_CNTL, 0);
	vblank_wait_frames(3);
	test_eq_u32("a write of 0 is a request too and stays pending without EN_DB_BUF",
		W218X_OV1_DB_BUF_CNTL_UPDATE_DB_BUF_DONE,
		ati_mm_read(W218X_OV1_DB_BUF_CNTL) & W218X_OV1_DB_BUF_CNTL_UPDATE_DB_BUF_DONE);

	uint32_t half_h_total = ATI_CRTC_H_TOTAL / 2;
	ati_mm_write(W218X_CRTC_TOTAL, ((half_h_total - 1) << W218X_CRTC_TOTAL_CRTC_H_TOTAL_SHIFT) |
		((ATI_CRTC_V_TOTAL - 1) << W218X_CRTC_TOTAL_CRTC_V_TOTAL_SHIFT));
	check_period("160 x 330 total halves the frame", half_h_total * ATI_CRTC_V_TOTAL, 1);
	ati_mm_update(W218X_PCLK_SCLK_CNTL, W218X_PCLK_SCLK_CNTL_PCLK_POST_DIV,
		1 << W218X_PCLK_SCLK_CNTL_PCLK_POST_DIV_SHIFT);
	check_period("PCLK divider field 1 divides by 2", half_h_total * ATI_CRTC_V_TOTAL, 2);
}

static uint32_t pad_activity(uint32_t duration_us, uint32_t *last_change_us) {
	uint32_t previous = ati_mm_read(W218X_LCD_PAD_IN);
	uint32_t toggled = 0;
	stopwatch_t started = stopwatch_get();
	*last_change_us = 0;
	while (stopwatch_elapsed_us(started) < duration_us) {
		uint32_t pads = ati_mm_read(W218X_LCD_PAD_IN);
		if (pads != previous) {
			toggled |= pads ^ previous;
			*last_change_us = stopwatch_elapsed_us(started);
		}
		previous = pads;
	}
	return toggled;
}

struct frame_bytes_case {
	uint32_t lcd_type;
	uint16_t pixel;
	uint8_t bytes[3];
};

static bool frame_bytes_contain(const struct frame_bytes_case *expected, uint8_t value) {
	for (uint32_t i = 0; i < ARRAY_SIZE(expected->bytes); i++) {
		if (expected->bytes[i] == value)
			return true;
	}
	return false;
}

/* The pads are sampled about every 200 us, so the check covers the set of the bus bytes and not their order. */
static bool frame_sends_bytes(const struct frame_bytes_case *expected) {
	for (uint32_t offset = 0; offset < ATI_BOARD_PANEL_WIDTH * ATI_BOARD_PANEL_HEIGHT * sizeof(uint16_t); offset += 4)
		ati_write32(ATI_SRAM_BASE + offset, expected->pixel * 0x10001U);
	uint32_t seen = 0;
	uint32_t unexpected = 0;
	ati_mm_write(W218X_TFT_CLI_FRAME_START, W218X_TFT_CLI_FRAME_START_START);
	stopwatch_t started = stopwatch_get();
	while (stopwatch_elapsed_us(started) < FRAME_WINDOW_US) {
		uint8_t value = ati_mm_read(W218X_LCD_PAD_IN) >> ATI_LCD_PAD_LCDD8;
		if (value != 0 && !frame_bytes_contain(expected, value))
			unexpected++;
		for (uint32_t i = 0; i < ARRAY_SIZE(expected->bytes); i++)
			seen |= value == expected->bytes[i] ? BIT(i) : 0;
	}
	printf("# LCD_TYPE %lu, pixel %04X: bytes seen %lX, unexpected samples %lu\n", expected->lcd_type, expected->pixel,
		seen, unexpected);
	return seen == BIT(ARRAY_SIZE(expected->bytes)) - 1 && unexpected <= FRAME_MIXED_SAMPLES_MAX;
}

static void test_frame_bytes(void) {
	static const struct frame_bytes_case CASES[] = {
		{ 3, 0x9E37, { 0x27, 0x31, 0x2F } },
		{ 3, 0xA55A, { 0x29, 0x2A, 0x35 } },
		{ 2, 0x9E37, { 0x13, 0x18, 0x17 } },
		{ 1, 0x9E37, { 0x09, 0x0C, 0x0B } },
		{ 0, 0x9E37, { 0x04, 0x06, 0x05 } },
	};
	uint32_t lcd_format = ati_mm_read(W218X_LCD_FORMAT);
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		ati_mm_write(W218X_LCD_FORMAT, CASES[i].lcd_type << W218X_LCD_FORMAT_LCD_TYPE_SHIFT);
		ati_mm_write(W218X_GRAPHIC_DB_BUF_CNTL, ATI_GRAPHIC_LATCH_UPDATE);
		stopwatch_usleep_wd(DISPLAY_SETTLE_US);
		test_check("a pixel goes out as a red, green and blue byte with 3 + LCD_TYPE bits",
			frame_sends_bytes(&CASES[i]));
	}
	ati_mm_write(W218X_LCD_FORMAT, lcd_format);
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
	ati_mm_write(W218X_GRAPHIC_DB_BUF_CNTL, ATI_GRAPHIC_LATCH_UPDATE);
	stopwatch_usleep_wd(DISPLAY_SETTLE_US);
	ati_mm_write(W218X_LCD_PAD_IE, W218X_LCD_PAD_IE_PADS);

	uint32_t last_change_us = 0;
	test_eq_u32("the LCD pads stay idle without a trigger", 0, pad_activity(20000, &last_change_us));
	uint32_t idle = ati_mm_read(W218X_LCD_PAD_IN);
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_TFT_CLI_FRAME_STAT);
	stopwatch_t started = stopwatch_get();
	ati_mm_write(W218X_TFT_CLI_FRAME_START, W218X_TFT_CLI_FRAME_START_START);
	uint32_t during = ati_mm_read(W218X_LCD_PAD_IN);
	test_eq_u32("TFT_CLI_FRAME_STAT is clear while a frame runs", 0,
		ati_mm_read(W218X_GEN_INT_STATUS) & W218X_GEN_INT_STATUS_TFT_CLI_FRAME_STAT);
	uint32_t sampling_us = stopwatch_elapsed_us(started);
	uint32_t toggled = pad_activity(FRAME_WINDOW_US, &last_change_us);
	last_change_us += sampling_us;
	printf("# frame trigger: pads idle %08lX, first sample %08lX, toggled %08lX\n", idle, during, toggled);
	printf("# frame: last pad change after %lu us, expected %u us\n", last_change_us, FRAME_ACTIVE_US);
	test_eq_u32("a frame moves the select (DCLK), data (LS) and strobe (GS) pads", FRAME_CONTROL_PADS,
		toggled & FRAME_CONTROL_PADS);
	test_eq_u32("DCLK is low and LS is high during a frame", BIT(ATI_LCD_PAD_LS),
		during & (BIT(ATI_LCD_PAD_DCLK) | BIT(ATI_LCD_PAD_LS)));
	test_eq_u32("DCLK is high and LS is low after a frame", BIT(ATI_LCD_PAD_DCLK),
		ati_mm_read(W218X_LCD_PAD_IN) & (BIT(ATI_LCD_PAD_DCLK) | BIT(ATI_LCD_PAD_LS)));
	test_check("a frame lasts the active lines at the pixel clock (+- 5%)",
		test_u32_in_interval(last_change_us, FRAME_ACTIVE_US * 95 / 100, FRAME_ACTIVE_US * 105 / 100));
	test_eq_u32("TFT_CLI_FRAME_START reads back 0", 0, ati_mm_read(W218X_TFT_CLI_FRAME_START));
	test_eq_u32("the end of a frame sets TFT_CLI_FRAME_STAT", W218X_GEN_INT_STATUS_TFT_CLI_FRAME_STAT,
		ati_mm_read(W218X_GEN_INT_STATUS) & W218X_GEN_INT_STATUS_TFT_CLI_FRAME_STAT);

	test_frame_bytes();
	ati_mm_update(W218X_GRAPHIC_CNTL, W218X_GRAPHIC_CNTL_EN_CRTC, 0);
	stopwatch_usleep_wd(DISPLAY_SETTLE_US);
	ati_mm_write(W218X_TFT_CLI_FRAME_START, W218X_TFT_CLI_FRAME_START_START);
	uint32_t engine_off = pad_activity(20000, &last_change_us);
	printf("# frame trigger with GRAPHIC_CNTL.EN_CRTC clear: pads toggled %08lX\n", engine_off);
	test_eq_u32("with GRAPHIC_CNTL.EN_CRTC clear a frame trigger leaves GS idle", 0, engine_off & BIT(ATI_LCD_PAD_GS));
	ati_mm_update(W218X_GRAPHIC_CNTL, 0, W218X_GRAPHIC_CNTL_EN_CRTC);
	stopwatch_usleep_wd(DISPLAY_SETTLE_US);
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
	ati_mm_write(W218X_GRAPHIC_DB_BUF_CNTL, ATI_GRAPHIC_LATCH_UPDATE);
	test_check("WAIT_UNTIL.WAIT_DB_BUF_UPDATE with a pending display latch stalls until a frame applies it",
		wait_until_released_by_frame(W218X_WAIT_UNTIL_WAIT_DB_BUF_UPDATE));
	test_check("WAIT_UNTIL.WAIT_DB_BUF_UPDATE without a pending latch is not released by frames",
		!wait_until_released_by_frame(W218X_WAIT_UNTIL_WAIT_DB_BUF_UPDATE));
}

struct display_clock {
	const char *name;
	uint32_t enable;
	uint32_t running;
};

static const struct display_clock DISPLAY_CLOCKS[] = {
	{ "gated: CLK_EN bit 0 drives PCLK_RUNNING", 1U << W218X_DISP_CLK_CNTL_CLK_EN_SHIFT,
		W218X_DISP_CLK_CNTL_PCLK_RUNNING },
	{ "gated: CLK_EN bit 1 drives UNK5", 2U << W218X_DISP_CLK_CNTL_CLK_EN_SHIFT, W218X_DISP_CLK_CNTL_UNK5 },
	{ "gated: UNK2 drives UNK21", W218X_DISP_CLK_CNTL_UNK2, W218X_DISP_CLK_CNTL_UNK21 },
	{ "gated: UNK16 bit 0 drives SCLK_RUNNING", 1U << W218X_DISP_CLK_CNTL_UNK16_SHIFT,
		W218X_DISP_CLK_CNTL_SCLK_RUNNING },
	{ "gated: UNK16 bit 1 drives UNK7", 2U << W218X_DISP_CLK_CNTL_UNK16_SHIFT, W218X_DISP_CLK_CNTL_UNK7 },
	{ "gated: UNK16 bit 2 drives UNK20", 4U << W218X_DISP_CLK_CNTL_UNK16_SHIFT, W218X_DISP_CLK_CNTL_UNK20 },
};

static uint32_t display_clock_status(uint32_t enable) {
	ati_mm_update(W218X_DISP_CLK_CNTL, DISPLAY_CLOCKS_ENABLE, enable);
	return ati_mm_read(W218X_DISP_CLK_CNTL) & DISPLAY_CLOCKS_RUNNING;
}

static void test_display_clock_status(void) {
	test_category("Display clock status");
	ati_mm_update(W218X_GRAPHIC_CNTL,
		W218X_GRAPHIC_CNTL_EN_CRTC | W218X_GRAPHIC_CNTL_UNK1 | W218X_GRAPHIC_CNTL_EN_GRAPHIC, 0);
	ati_mm_update(W218X_CLI_CNTL, W218X_CLI_CNTL_EN_CLI, 0);
	ati_mm_update(W218X_SCLK_CNTL, W218X_SCLK_CNTL_SCLK_FORCE_MUX, 0);
	test_eq_u32("free-running: disabled clocks report running", DISPLAY_CLOCKS_RUNNING, display_clock_status(0));
	ati_mm_update(W218X_SCLK_CNTL, W218X_SCLK_CNTL_SCLK_FORCE_MUX, W218X_SCLK_CNTL_SCLK_FORCE_MUX_GATED);
	test_eq_u32("gated: disabled clocks report stopped", 0, display_clock_status(0));
	for (uint32_t i = 0; i < ARRAY_SIZE(DISPLAY_CLOCKS); i++)
		test_eq_u32(DISPLAY_CLOCKS[i].name, DISPLAY_CLOCKS[i].running, display_clock_status(DISPLAY_CLOCKS[i].enable));
	ati_mm_update(W218X_CLI_CNTL, 0, W218X_CLI_CNTL_EN_CLI);
	test_eq_u32("gated: CLI_CNTL.EN_CLI keeps UNK20 running", W218X_DISP_CLK_CNTL_UNK20, display_clock_status(0));
}

int main(void) {
	test_start("ATI W218x display engine");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	test_latch_without_crtc();
	test_crtc_events();
	test_scan_clocks();
	test_crtc();
	test_tft_cli_frame();
	test_wait_for_frame();
	test_display_clock_status();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
