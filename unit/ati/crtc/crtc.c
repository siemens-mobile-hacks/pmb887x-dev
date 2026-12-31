#include <pmb887x.h>

#include "ati/common/ati.h"
#include "test.h"

#define LINES 8U
#define LINE_PIXELS 100U
#define LINE_US 156U
#define PIXEL_DIVIDER 16U
#define FRAMES_US (3 * LINES * LINE_US)
#define ACTIVE_LEFT 10U
#define ACTIVE_RIGHT 80U
#define ACTIVE_TOP 1U
#define ACTIVE_BOTTOM 6U
#define ACCESS_SAMPLES 1000U
#define SAMPLES 8000U
#define TOLERANCE_PERCENT 8U
#define SPAN(start, end) ((start) | ((end) << W218X_CRTC_LS_LS_END_SHIFT))
#define DISPLAY_CLOCKS (W218X_DISP_CLK_CNTL_CLK_EN | W218X_DISP_CLK_CNTL_UNK2)

enum shape {
	SHAPE_CLOCK,
	SHAPE_GATED_CLOCK,
	SHAPE_ACTIVE_AREA,
	SHAPE_EVERY_LINE,
	SHAPE_ONE_LINE,
	SHAPE_ACROSS_LINES,
};

struct signal {
	const char *name;
	uint32_t pad;
	enum shape shape;
	uint32_t offset;
	uint32_t options;
	uint32_t vertical_offset;
	uint32_t panel_format;
	uint32_t start;
	uint32_t end;
	uint32_t top;
	uint32_t bottom;
	bool is_inverted;
};

static uint32_t noise = 1;
static uint32_t pad_delay_pixels;

/* A signal whose end comes before its start is high outside of the span. */
static bool is_in_span(uint32_t position, uint32_t start, uint32_t end) {
	if (start <= end)
		return position >= start && position < end;
	return position >= start || position < end;
}

static bool is_in_active_area(uint32_t x, uint32_t y) {
	return is_in_span(x, ACTIVE_LEFT, ACTIVE_RIGHT) && is_in_span(y, ACTIVE_TOP, ACTIVE_BOTTOM);
}

static uint32_t get_level_percent(const struct signal *signal, uint32_t x, uint32_t y) {
	uint32_t scan = y * LINE_PIXELS + x;
	switch (signal->shape) {
		case SHAPE_CLOCK:
			return 50;
		case SHAPE_GATED_CLOCK:
		case SHAPE_ACTIVE_AREA:
			return is_in_active_area(x, y) ? 100 : 0;
		case SHAPE_EVERY_LINE:
			return is_in_span(x, signal->start, signal->end) ? 100 : 0;
		case SHAPE_ONE_LINE:
		case SHAPE_ACROSS_LINES: {
			uint32_t last_line = signal->shape == SHAPE_ONE_LINE ? signal->top : signal->bottom;
			uint32_t start = signal->top * LINE_PIXELS + signal->start;
			return is_in_span(scan, start, last_line * LINE_PIXELS + signal->end) ? 100 : 0;
		}
	}
	return 0;
}

static uint32_t get_line_percent(const struct signal *signal, uint32_t status_line) {
	uint32_t first = (status_line + LINES - 1) * LINE_PIXELS + pad_delay_pixels;
	uint32_t sum = 0;
	for (uint32_t i = 0; i < LINE_PIXELS; i++) {
		uint32_t scan = (first + i) % (LINES * LINE_PIXELS);
		uint32_t percent = get_level_percent(signal, scan % LINE_PIXELS, scan / LINE_PIXELS);
		sum += signal->is_inverted ? 100 - percent : percent;
	}
	return sum / LINE_PIXELS;
}

/* The pads are read one register access after GEN_STATUS. */
static void measure_pad_delay(void) {
	stopwatch_t started = stopwatch_get();
	for (uint32_t i = 0; i < ACCESS_SAMPLES; i++)
		ati_mm_read(W218X_LCD_PAD_IN);
	uint32_t elapsed_us = stopwatch_elapsed_us(started);
	pad_delay_pixels = elapsed_us * LINE_PIXELS / (ACCESS_SAMPLES * LINE_US);
	printf("# %lu us for %u reads, %lu pixels\n", elapsed_us, ACCESS_SAMPLES, pad_delay_pixels);
}

static void wait_random_pixel(void) {
	noise = (noise * 1103515245U) + 12345U;
	uint32_t delay_us = (noise >> 16) % LINE_US;
	stopwatch_t started = stopwatch_get();
	while (stopwatch_elapsed_us(started) < delay_us)
		continue;
}

static void measure(uint32_t pad, uint32_t *percents) {
	uint32_t total[LINES] = { 0 };
	uint32_t high[LINES] = { 0 };
	for (uint32_t i = 0; i < SAMPLES; i++) {
		wait_random_pixel();
		test_watchdog_serve();
		uint32_t line = (ati_mm_read(W218X_GEN_STATUS) & W218X_GEN_STATUS_LINE) % LINES;
		total[line]++;
		if (ati_mm_read(W218X_LCD_PAD_IN) & BIT(pad))
			high[line]++;
	}
	for (uint32_t line = 0; line < LINES; line++)
		percents[line] = total[line] ? high[line] * 100 / total[line] : UINT32_MAX;
	test_watchdog_reset();
}

static bool is_near(uint32_t value, uint32_t expected) {
	return value <= expected + TOLERANCE_PERCENT && value + TOLERANCE_PERCENT >= expected;
}

/* The share of the high level of a gated clock depends on the panel type: 36 % to 49 % of the active area. */
static bool is_line_expected(const struct signal *signal, uint32_t line, uint32_t percent) {
	uint32_t expected = get_line_percent(signal, line);
	if (signal->shape != SHAPE_GATED_CLOCK)
		return is_near(percent, expected);
	return test_u32_in_interval(percent + TOLERANCE_PERCENT, expected / 4, expected + 2 * TOLERANCE_PERCENT);
}

static void check_signal(const struct signal *signal) {
	ati_mm_write(W218X_LCD_FORMAT, signal->panel_format);
	if (signal->vertical_offset)
		ati_mm_write(signal->vertical_offset, SPAN(signal->top, signal->bottom));
	if (signal->offset)
		ati_mm_write(signal->offset, signal->options | SPAN(signal->start, signal->end));
	stopwatch_usleep_wd(FRAMES_US);
	uint32_t percents[LINES];
	measure(signal->pad, percents);
	bool is_expected = true;
	for (uint32_t line = 0; line < LINES; line++) {
		if (is_line_expected(signal, line, percents[line]))
			continue;
		is_expected = false;
		printf("# line %lu: high for %lu%%, expected %lu%%\n", line, percents[line], get_line_percent(signal, line));
	}
	test_check(signal->name, is_expected);
	if (signal->offset)
		ati_mm_write(signal->offset, 0);
}

static void test_clock(void) {
	test_category("DCLK pad");
	static const struct signal SIGNALS[] = {
		{ .name = "runs without a break for the panel type 0", .pad = ATI_LCD_PAD_DCLK, .shape = SHAPE_CLOCK },
		{ .name = "runs without a break for the panel type 3", .pad = ATI_LCD_PAD_DCLK, .shape = SHAPE_CLOCK,
			.panel_format = 3 },
		{ .name = "ignores CRTC_DCLK there", .pad = ATI_LCD_PAD_DCLK, .shape = SHAPE_CLOCK, .offset = W218X_CRTC_DCLK,
			.options = W218X_CRTC_DCLK_DCLK_EN, .start = 20, .end = 60 },
		{ .name = "runs only in the active area for the panel type 4", .pad = ATI_LCD_PAD_DCLK,
			.shape = SHAPE_GATED_CLOCK, .panel_format = 4 },
		{ .name = "runs only in the active area for the panel type 8", .pad = ATI_LCD_PAD_DCLK,
			.shape = SHAPE_GATED_CLOCK, .panel_format = 8 },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(SIGNALS); i++)
		check_signal(&SIGNALS[i]);
}

static void test_active_area(void) {
	test_category("SS pad");
	static const struct signal SIGNALS[] = {
		{ .name = "shows the active area", .pad = ATI_LCD_PAD_SS, .shape = SHAPE_ACTIVE_AREA },
		{ .name = "ignores SS_START and SS_END", .pad = ATI_LCD_PAD_SS, .shape = SHAPE_ACTIVE_AREA,
			.offset = W218X_CRTC_SS, .options = W218X_CRTC_SS_SS_EN, .start = 20, .end = 60 },
		{ .name = "SS_POL inverts it without SS_EN", .pad = ATI_LCD_PAD_SS, .shape = SHAPE_ACTIVE_AREA,
			.offset = W218X_CRTC_SS, .options = W218X_CRTC_SS_SS_POL, .is_inverted = true },
		{ .name = "HR_TFT gives SS_START to SS_END on every line", .pad = ATI_LCD_PAD_SS, .shape = SHAPE_EVERY_LINE,
			.offset = W218X_CRTC_SS, .options = W218X_CRTC_SS_SS_EN, .panel_format = W218X_LCD_FORMAT_HR_TFT,
			.start = 20, .end = 60 },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(SIGNALS); i++)
		check_signal(&SIGNALS[i]);
}

static void test_line_signals(void) {
	test_category("Signals of every line");
	static const struct signal SIGNALS[] = {
		{ .name = "LS", .pad = ATI_LCD_PAD_LS, .offset = W218X_CRTC_LS, .options = W218X_CRTC_LS_LS_EN, .start = 20,
			.end = 60 },
		{ .name = "LS with LS_POL", .pad = ATI_LCD_PAD_LS, .offset = W218X_CRTC_LS,
			.options = W218X_CRTC_LS_LS_EN | W218X_CRTC_LS_LS_POL, .start = 20, .end = 60, .is_inverted = true },
		{ .name = "LS_ALIGN and LS_RUN_MODE keep it", .pad = ATI_LCD_PAD_LS, .offset = W218X_CRTC_LS,
			.options = W218X_CRTC_LS_LS_EN | W218X_CRTC_LS_LS_ALIGN | W218X_CRTC_LS_LS_RUN_MODE,
			.start = 20, .end = 60 },
		{ .name = "LS that ends on the next line", .pad = ATI_LCD_PAD_LS, .offset = W218X_CRTC_LS,
			.options = W218X_CRTC_LS_LS_EN, .start = 60, .end = 20 },
		{ .name = "LS with equal ends stays low", .pad = ATI_LCD_PAD_LS, .offset = W218X_CRTC_LS,
			.options = W218X_CRTC_LS_LS_EN, .start = 20, .end = 20 },
		{ .name = "GCLK", .pad = ATI_LCD_PAD_GCLK, .offset = W218X_CRTC_GCLK,
			.options = W218X_CRTC_GCLK_GCLK_EN, .start = 5, .end = 35 },
		{ .name = "GCLK with GCLK_POL", .pad = ATI_LCD_PAD_GCLK, .offset = W218X_CRTC_GCLK,
			.options = W218X_CRTC_GCLK_GCLK_EN | W218X_CRTC_GCLK_GCLK_POL, .start = 5, .end = 35, .is_inverted = true },
		{ .name = "GOE", .pad = ATI_LCD_PAD_GOE, .offset = W218X_CRTC_GOE,
			.options = W218X_CRTC_GOE_GOE_EN, .start = 20, .end = 60 },
		{ .name = "GOE with GOE_POL", .pad = ATI_LCD_PAD_GOE, .offset = W218X_CRTC_GOE,
			.options = W218X_CRTC_GOE_GOE_EN | W218X_CRTC_GOE_GOE_POL, .start = 20, .end = 60, .is_inverted = true },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(SIGNALS); i++) {
		struct signal signal = SIGNALS[i];
		signal.shape = SHAPE_EVERY_LINE;
		check_signal(&signal);
	}
}

static void test_frame_signals(void) {
	test_category("Signals of a frame");
	static const struct signal SIGNALS[] = {
		{ .name = "GS from its first line to its last line", .pad = ATI_LCD_PAD_GS, .shape = SHAPE_ACROSS_LINES,
			.offset = W218X_CRTC_GS, .options = W218X_CRTC_GS_GS_EN, .vertical_offset = W218X_CRTC_VPOS_GS, .start = 20,
			.end = 60, .top = 2, .bottom = 4 },
		{ .name = "GS with GS_POL", .pad = ATI_LCD_PAD_GS, .shape = SHAPE_ACROSS_LINES, .offset = W218X_CRTC_GS,
			.options = W218X_CRTC_GS_GS_EN | W218X_CRTC_GS_GS_POL, .vertical_offset = W218X_CRTC_VPOS_GS, .start = 20,
			.end = 60, .top = 2, .bottom = 4, .is_inverted = true },
		{ .name = "GS that ends in the next frame", .pad = ATI_LCD_PAD_GS, .shape = SHAPE_ACROSS_LINES,
			.offset = W218X_CRTC_GS, .options = W218X_CRTC_GS_GS_EN, .vertical_offset = W218X_CRTC_VPOS_GS, .start = 20,
			.end = 60, .top = 4, .bottom = 2 },
		{ .name = "FRAME on one line", .pad = ATI_LCD_PAD_FRAME, .shape = SHAPE_ONE_LINE, .offset = W218X_CRTC_FRAME,
			.options = W218X_CRTC_FRAME_CRTC_FRAME_EN, .vertical_offset = W218X_CRTC_FRAME_VPOS, .start = 20, .end = 60,
			.top = 3 },
		{ .name = "FRAME that ends in the next frame", .pad = ATI_LCD_PAD_FRAME, .shape = SHAPE_ONE_LINE,
			.offset = W218X_CRTC_FRAME, .options = W218X_CRTC_FRAME_CRTC_FRAME_EN,
			.vertical_offset = W218X_CRTC_FRAME_VPOS, .start = 60, .end = 20, .top = 3 },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(SIGNALS); i++)
		check_signal(&SIGNALS[i]);
}

/* The panel stays in reset, so it does not take the strobes for commands. */
static void configure_pads(void) {
	ati_mm_write(W218X_LCD_PAD_OUT, 0);
	ati_mm_write(W218X_LCD_PAD_GPIO, BIT(ATI_LCD_PAD_LCDD16));
	ati_mm_write(W218X_LCDD_CNTL2, BIT(ATI_LCD_PAD_LCDD16));
	ati_mm_update(W218X_GENLCD_CNTL1, 0, W218X_GENLCD_CNTL1_DCLK_OE | W218X_GENLCD_CNTL1_SS_OE |
		W218X_GENLCD_CNTL1_LS_OE | W218X_GENLCD_CNTL1_GS_OE | W218X_GENLCD_CNTL1_GOE_OE | W218X_GENLCD_CNTL1_FRAME_OE);
	ati_mm_update(W218X_GENLCD_CNTL2, 0, W218X_GENLCD_CNTL2_GCLK_OE);
	ati_mm_write(W218X_LCD_PAD_IE, W218X_LCD_PAD_IE_PADS);
}

static void start_scan(void) {
	ati_mm_write(W218X_CRTC_TOTAL, ((LINE_PIXELS - 1) << W218X_CRTC_TOTAL_CRTC_H_TOTAL_SHIFT) |
		((LINES - 1) << W218X_CRTC_TOTAL_CRTC_V_TOTAL_SHIFT));
	ati_mm_write(W218X_ACTIVE_H_DISP, SPAN(ACTIVE_LEFT, ACTIVE_RIGHT));
	ati_mm_write(W218X_ACTIVE_V_DISP, SPAN(ACTIVE_TOP, ACTIVE_BOTTOM));
	ati_mm_update(W218X_PCLK_SCLK_CNTL, W218X_PCLK_SCLK_CNTL_PCLK_POST_DIV,
		(PIXEL_DIVIDER - 1) << W218X_PCLK_SCLK_CNTL_PCLK_POST_DIV_SHIFT);
	ati_mm_update(W218X_DISP_CLK_CNTL, 0, DISPLAY_CLOCKS);
	ati_mm_write(W218X_GRAPHIC_CNTL, W218X_GRAPHIC_CNTL_EN_CRTC | W218X_GRAPHIC_CNTL_UNK1);
	ati_mm_write(W218X_GRAPHIC_DB_BUF_CNTL,
		W218X_GRAPHIC_DB_BUF_CNTL_EN_DB_BUF | W218X_GRAPHIC_DB_BUF_CNTL_DB_BUF_CNTL_UPDATE);
}

int main(void) {
	test_start("ATI W218x CRTC signals");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	configure_pads();
	start_scan();
	measure_pad_delay();
	test_clock();
	test_active_area();
	test_line_signals();
	test_frame_signals();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
