#include <pmb887x.h>

#include "ati/common/ati.h"
#include "ati/dsp/waveform.h"
#include "test.h"

#define PIXEL_CLOCKS 8U
#define LINE_PIXELS 20U
#define FRAME_LINES 4U
#define FRAME_CLOCKS (PIXEL_CLOCKS * LINE_PIXELS * FRAME_LINES)
#define NARROW_DCLK_CLOCKS 4U
#define NARROW_CHANNELS 3U
#define NARROW_PIXEL_CLOCKS (NARROW_DCLK_CLOCKS * NARROW_CHANNELS)
#define NARROW_FRAME_CLOCKS (NARROW_PIXEL_CLOCKS * LINE_PIXELS * FRAME_LINES)
#define NARROW_LINES 6U
#define NARROW_STARTS_MAX 20U
#define NARROW_LINES_MASK (BIT(NARROW_LINES) - 1)
#define PIXELS (ATI_SRAM_BASE + 0x10000U)
#define SPAN(start, end) ((start) | ((end) << W218X_CRTC_LS_LS_END_SHIFT))
#define SIGNAL_START 6U
#define SIGNAL_END 10U
#define ACTIVE_START 4U
#define ACTIVE_END 14U
#define ACTIVE_LINE_START 1U
#define ACTIVE_LINE_END 3U
#define SCAN_START 3U
#define SCAN_END 9U
#define FRAME_LINE 1U
/* Measured delays between the counters and the pads, in pixels. */
#define ACTIVE_DELAY 2U
#define FRAME_ADVANCE 2U
#define SETTLE_US 500U
#define FRAME_PIXELS (LINE_PIXELS * FRAME_LINES)
#define STATUS_GS_DELAY 4U
/* The status bits change 5 to 7 clocks after LINE. */
#define STATUS_SAMPLE_CLOCK 2U
#define PAD(signal) BIT(ATI_LCD_PAD_##signal)
#define LCD_DATA_PADS W218X_LCDD_CNTL2_LCDD_OE
#define LCD_TYPE_TFT_18_BITS 3U
/* The REV pad never follows CRTC_REV. */
#define WATCHED_PADS (PAD(DCLK) | PAD(SS) | PAD(LS) | PAD(GS) | PAD(GCLK) | PAD(GOE) | PAD(REV) | PAD(FRAME))

struct register_value {
	uint32_t address;
	uint32_t value;
};

static const struct register_value SETUP[] = {
	{ W218X_CRTC_TOTAL, SPAN(LINE_PIXELS - 1, FRAME_LINES - 1) },
	{ W218X_ACTIVE_H_DISP, SPAN(ACTIVE_START, ACTIVE_END) },
	{ W218X_ACTIVE_V_DISP, SPAN(ACTIVE_LINE_START, ACTIVE_LINE_END) },
	{ W218X_GRAPHIC_CNTL, W218X_GRAPHIC_CNTL_EN_CRTC | W218X_GRAPHIC_CNTL_UNK1 },
	{ W218X_CRTC_SS, W218X_CRTC_SS_SS_EN | SPAN(SCAN_START, SCAN_END) },
	{ W218X_CRTC_LS, W218X_CRTC_LS_LS_EN | SPAN(SIGNAL_START, SIGNAL_END) },
	{ W218X_CRTC_GCLK, W218X_CRTC_GCLK_GCLK_EN | SPAN(SIGNAL_START, SIGNAL_END) },
	{ W218X_CRTC_GOE, W218X_CRTC_GOE_GOE_EN | SPAN(SIGNAL_START, SIGNAL_END) },
	{ W218X_CRTC_GS, W218X_CRTC_GS_GS_EN | SPAN(SIGNAL_START, SIGNAL_END) },
	{ W218X_CRTC_VPOS_GS, SPAN(FRAME_LINE, FRAME_LINE) },
	{ W218X_CRTC_FRAME, W218X_CRTC_FRAME_CRTC_FRAME_EN | SPAN(SIGNAL_START, SIGNAL_END) },
	{ W218X_CRTC_FRAME_VPOS, FRAME_LINE },
	{ W218X_CRTC_REV, W218X_CRTC_REV_REV_EN | SIGNAL_START },
	{ W218X_CRTC_DCLK, 0 },
	{ W218X_LCD_FORMAT, 0 },
};

static const struct register_value ALIGN_AND_RUN_MODES[] = {
	{ W218X_CRTC_SS, W218X_CRTC_SS_SS_ALIGN | W218X_CRTC_SS_SS_RUN_MODE },
	{ W218X_CRTC_LS, W218X_CRTC_LS_LS_ALIGN | W218X_CRTC_LS_LS_RUN_MODE },
	{ W218X_CRTC_GS, W218X_CRTC_GS_GS_ALIGN },
	{ W218X_CRTC_GCLK, W218X_CRTC_GCLK_GCLK_ALIGN },
	{ W218X_CRTC_GOE, W218X_CRTC_GOE_GOE_ALIGN },
	{ W218X_CRTC_FRAME, W218X_CRTC_FRAME_CRTC_FRAME_ALIGN },
	{ W218X_CRTC_REV, W218X_CRTC_REV_REV_ALIGN | W218X_CRTC_REV_REV_FREQ_NREF },
	{ W218X_CRTC_DCLK, W218X_CRTC_DCLK_DCLK_ALIGN | W218X_CRTC_DCLK_DCLK_RUN_MODE | W218X_CRTC_DCLK_DCLK_EN |
		SPAN(SIGNAL_START, SIGNAL_END) },
};

static const struct register_value FORMAT_OPTIONS[] = {
	{ W218X_LCD_FORMAT, W218X_LCD_FORMAT_SCAN_LR_EN | W218X_LCD_FORMAT_SCAN_UD_EN | W218X_LCD_FORMAT_POL_INV |
		W218X_LCD_FORMAT_RST_FM | W218X_LCD_FORMAT_YUV_TO_RGB },
};

static const struct register_value UNKNOWN_FIELDS[] = {
	{ W218X_MMREG_5C8, W218X_MMREG_5C8_UNK18 },
	{ W218X_MMREG_67C, W218X_MMREG_67C_UNK0 },
	{ W218X_MMREG_774, W218X_MMREG_774_UNK17 },
	{ W218X_MMREG_7B0, W218X_MMREG_7B0_UNK17 },
};

static const struct register_value CLOCK_POLARITY[] = {
	{ W218X_CRTC_DCLK, W218X_CRTC_DCLK_DCLK_POL },
};

static const struct register_value SCAN_START_SIGNAL[] = {
	{ W218X_LCD_FORMAT, W218X_LCD_FORMAT_HR_TFT },
};

static const uint16_t LINE_COLOURS[] = {
	0xF800, 0x07E0, 0x001F, 0x8410, 0xFFFF, 0x1234, 0x0001, 0x0020, 0x0800, 0xA5C3,
};

static uint32_t measured[MAX(FRAME_CLOCKS, NARROW_FRAME_CLOCKS)];

static void apply_setup(void) {
	for (uint32_t i = 0; i < ARRAY_SIZE(SETUP); i++)
		ati_mm_write(SETUP[i].address, SETUP[i].value);
}

static void update_display(void) {
	ati_mm_write(W218X_GRAPHIC_DB_BUF_CNTL, ATI_GRAPHIC_LATCH_UPDATE);
	stopwatch_usleep(SETTLE_US);
}

static bool is_between(uint32_t value, uint32_t start, uint32_t end) {
	return value >= start && value < end;
}

static uint32_t get_expected_pads(uint32_t clock, bool is_clock_inverted, bool has_scan_start) {
	uint32_t pixel = clock / PIXEL_CLOCKS % LINE_PIXELS;
	uint32_t line = clock / PIXEL_CLOCKS / LINE_PIXELS;
	bool is_clock_high = clock % PIXEL_CLOCKS < PIXEL_CLOCKS / 2;
	uint32_t pads = is_clock_high != is_clock_inverted ? PAD(DCLK) : 0;
	if (is_between(pixel, SIGNAL_START, SIGNAL_END))
		pads |= PAD(LS) | PAD(GCLK) | PAD(GOE) | (line == FRAME_LINE ? PAD(GS) : 0);
	if (line == FRAME_LINE && is_between(pixel, SIGNAL_START - FRAME_ADVANCE, SIGNAL_END - FRAME_ADVANCE))
		pads |= PAD(FRAME);
	bool is_active = is_between(line, ACTIVE_LINE_START, ACTIVE_LINE_END) &&
		is_between(pixel, ACTIVE_START + ACTIVE_DELAY, ACTIVE_END + ACTIVE_DELAY);
	if (has_scan_start ? is_between(pixel, SCAN_START, SCAN_END) : is_active)
		pads |= PAD(SS);
	return pads;
}

static uint32_t find_frame_start(void) {
	uint32_t frame_signal = (FRAME_LINE * LINE_PIXELS + SIGNAL_START - FRAME_ADVANCE) * PIXEL_CLOCKS;
	for (uint32_t clock = 0; clock < FRAME_CLOCKS; clock++) {
		uint32_t previous = measured[(clock + FRAME_CLOCKS - 1) % FRAME_CLOCKS];
		if ((measured[clock] & ~previous) & PAD(FRAME))
			return clock + FRAME_CLOCKS - frame_signal;
	}
	return 0;
}

static uint32_t find_first_line_start(void) {
	for (uint32_t clock = 0; clock < FRAME_CLOCKS; clock++) {
		uint32_t previous = measured[(clock + FRAME_CLOCKS - 1) % FRAME_CLOCKS];
		if ((measured[clock] & W218X_GEN_STATUS_LINE) == 0 && (previous & W218X_GEN_STATUS_LINE) != 0)
			return clock;
	}
	return 0;
}

static void check_pads(const char *name, bool is_clock_inverted, bool has_scan_start) {
	bool is_captured = waveform_capture_periodic(&DSP_CORES[0], W218X_LCD_PAD_IN, measured, FRAME_CLOCKS);
	uint32_t start = find_frame_start();
	uint32_t wrong_pads = 0;
	for (uint32_t clock = 0; clock < FRAME_CLOCKS; clock++) {
		uint32_t expected = get_expected_pads(clock, is_clock_inverted, has_scan_start);
		wrong_pads |= (measured[(start + clock) % FRAME_CLOCKS] ^ expected) & WATCHED_PADS;
	}
	if (!test_check(name, is_captured && wrong_pads == 0))
		printf("# wrong pads %08lX\n", wrong_pads);
}

static void check_options(
	const char *name,
	const struct register_value *options,
	uint32_t count,
	bool is_clock_inverted,
	bool has_scan_start
) {
	apply_setup();
	for (uint32_t i = 0; i < count; i++)
		ati_mm_update(options[i].address, 0, options[i].value);
	update_display();
	check_pads(name, is_clock_inverted, has_scan_start);
	for (uint32_t i = 0; i < count; i++)
		ati_mm_update(options[i].address, options[i].value, 0);
	test_watchdog_serve();
}

static bool is_inside(uint32_t position, uint32_t start, uint32_t end) {
	uint32_t offset = FRAME_PIXELS - start % FRAME_PIXELS;
	return (position + offset) % FRAME_PIXELS < (end + offset) % FRAME_PIXELS;
}

static uint32_t get_expected_scan_status(uint32_t position, uint32_t active_line_end) {
	uint32_t line = position / LINE_PIXELS;
	uint32_t pixel = position % LINE_PIXELS;
	bool is_active_line = is_between(line, ACTIVE_LINE_START + 1, active_line_end + 1);
	bool is_signal_line = line == FRAME_LINE + 1;
	uint32_t status = line << W218X_GEN_STATUS_LINE_SHIFT;
	if (is_active_line)
		status |= W218X_GEN_STATUS_ACTIVE_V;
	if (is_active_line && is_between(pixel, ACTIVE_START + 1, ACTIVE_END + 1))
		status |= W218X_GEN_STATUS_ACTIVE_H;
	if (is_signal_line && is_between(pixel, SIGNAL_START + 1, SIGNAL_END + 1))
		status |= W218X_GEN_STATUS_FRAME;
	if (is_signal_line && is_between(pixel, SIGNAL_START + STATUS_GS_DELAY, SIGNAL_END + STATUS_GS_DELAY))
		status |= W218X_GEN_STATUS_GS;
	if (is_inside(position, active_line_end * LINE_PIXELS + 1, (active_line_end + 1) * LINE_PIXELS + 1))
		status |= W218X_GEN_STATUS_LAST_ACTIVE_LINE;
	if (is_inside(position, (active_line_end + 2) * LINE_PIXELS, ACTIVE_LINE_START * LINE_PIXELS + 1))
		status |= W218X_GEN_STATUS_VBLANK;
	return status;
}

static void test_scan_status(void) {
	test_category("GEN_STATUS at every pixel");
	uint32_t bits = W218X_GEN_STATUS_LINE | W218X_GEN_STATUS_ACTIVE_V | W218X_GEN_STATUS_ACTIVE_H |
		W218X_GEN_STATUS_FRAME | W218X_GEN_STATUS_GS | W218X_GEN_STATUS_LAST_ACTIVE_LINE | W218X_GEN_STATUS_VBLANK;
	for (uint32_t end = ACTIVE_LINE_START + 1; end <= ACTIVE_LINE_END; end++) {
		apply_setup();
		ati_mm_write(W218X_ACTIVE_V_DISP, SPAN(ACTIVE_LINE_START, end));
		update_display();
		bool is_captured = waveform_capture_periodic(&DSP_CORES[0], W218X_GEN_STATUS, measured, FRAME_CLOCKS);
		uint32_t start = find_first_line_start();
		uint32_t wrong_bits = 0;
		for (uint32_t position = 0; position < FRAME_PIXELS; position++) {
			uint32_t clock = start + position * PIXEL_CLOCKS + STATUS_SAMPLE_CLOCK;
			wrong_bits |= (measured[clock % FRAME_CLOCKS] & bits) ^ get_expected_scan_status(position, end);
		}
		printf("# active lines %u to %lu\n", ACTIVE_LINE_START, end - 1);
		test_check("GEN_STATUS is captured", is_captured);
		test_eq_u32("it follows the scan at every pixel", 0, wrong_bits);
	}
}

static void start_graphic_window(void) {
	apply_setup();
	uint32_t line_words = ARRAY_SIZE(LINE_COLOURS) / 2;
	for (uint32_t line = 0; line < ACTIVE_LINE_END - ACTIVE_LINE_START; line++) {
		for (uint32_t word = 0; word < line_words; word++) {
			ati_write32(PIXELS + (line * line_words + word) * sizeof(uint32_t),
				LINE_COLOURS[word * 2] | ((uint32_t) LINE_COLOURS[word * 2 + 1] << 16));
		}
	}
	ati_mm_write(W218X_GRAPHIC_OFFSET, PIXELS);
	ati_mm_write(W218X_GRAPHIC_PITCH, sizeof(LINE_COLOURS));
	ati_mm_write(W218X_GRAPHIC_H_DISP, SPAN(ACTIVE_START, ACTIVE_END));
	ati_mm_write(W218X_GRAPHIC_V_DISP, SPAN(ACTIVE_LINE_START, ACTIVE_LINE_END));
	ati_mm_write(W218X_GRAPHIC_CNTL, W218X_GRAPHIC_CNTL_EN_CRTC | W218X_GRAPHIC_CNTL_UNK1 |
		W218X_GRAPHIC_CNTL_EN_GRAPHIC | W218X_GRAPHIC_CNTL_FORMAT_RGB565 |
		(line_words << W218X_GRAPHIC_CNTL_LINE_WORDS_SHIFT));
	ati_mm_write(W218X_LCD_FORMAT, LCD_TYPE_TFT_18_BITS);
	update_display();
}

static uint32_t get_channel(uint16_t colour, uint32_t channel) {
	uint32_t red = colour >> 11;
	uint32_t green = (colour >> 5) & 0x3F;
	uint32_t blue = colour & 0x1F;
	const uint32_t channels[NARROW_CHANNELS] = { (red << 1) | (red >> 4), green, (blue << 1) | (blue >> 4) };
	return channels[channel];
}

static uint32_t count_wrong_channels(uint32_t line_start, uint32_t first_pad) {
	uint32_t lines = (NARROW_LINES_MASK << first_pad) & ~PAD(LCDD16);
	uint32_t wrong = 0;
	for (uint32_t i = 0; i < ARRAY_SIZE(LINE_COLOURS) * NARROW_CHANNELS; i++) {
		uint32_t clock = line_start + i * NARROW_DCLK_CLOCKS + NARROW_DCLK_CLOCKS / 2;
		uint32_t expected = get_channel(LINE_COLOURS[i / NARROW_CHANNELS], i % NARROW_CHANNELS) << first_pad;
		wrong += (measured[clock % NARROW_FRAME_CLOCKS] & LCD_DATA_PADS & ~PAD(LCDD16)) != (expected & lines);
	}
	return wrong;
}

static uint32_t count_narrow_lines(uint32_t first_pad, uint32_t *wrong_channels) {
	uint32_t lines = 0;
	*wrong_channels = 0;
	for (uint32_t clock = 0; clock < NARROW_FRAME_CLOCKS; clock++) {
		uint32_t previous = measured[(clock + NARROW_FRAME_CLOCKS - 1) % NARROW_FRAME_CLOCKS];
		if ((measured[clock] & ~previous) & PAD(SS)) {
			lines++;
			*wrong_channels += count_wrong_channels(clock, first_pad);
		}
	}
	return lines;
}

/* In one of the three phases of its divider the CRTC runs with the undivided clock: measured 39 of 120 starts. */
static bool start_narrow_interface(uint32_t select, uint32_t first_pad, uint32_t *wrong_channels) {
	for (uint32_t start = 0; start < NARROW_STARTS_MAX; start++) {
		ati_mm_write(W218X_RGB6_CNTL, 0);
		stopwatch_usleep(SETTLE_US);
		ati_mm_write(W218X_RGB6_CNTL, W218X_RGB6_CNTL_RGB6_EN | select);
		stopwatch_usleep(SETTLE_US);
		test_watchdog_serve();
		if (!waveform_capture_periodic(&DSP_CORES[0], W218X_LCD_PAD_IN, measured, NARROW_FRAME_CLOCKS))
			return false;
		if (count_narrow_lines(first_pad, wrong_channels) == ACTIVE_LINE_END - ACTIVE_LINE_START)
			return true;
	}
	return false;
}

static void test_narrow_interface(void) {
	test_category("RGB6_CNTL: one colour channel per DCLK on six lines");
	ati_mm_write(W218X_LCDD_CNTL2, W218X_LCDD_CNTL2_LCDD_OE);
	ati_mm_update(W218X_PCLK_SCLK_CNTL, W218X_PCLK_SCLK_CNTL_PCLK_POST_DIV | W218X_PCLK_SCLK_CNTL_UNK10,
		((NARROW_DCLK_CLOCKS - 1) << W218X_PCLK_SCLK_CNTL_PCLK_POST_DIV_SHIFT) |
		((NARROW_CHANNELS - 1) << W218X_PCLK_SCLK_CNTL_UNK10_SHIFT));
	start_graphic_window();
	static const struct {
		const char *name;
		uint32_t select;
		uint32_t first_pad;
	} CASES[] = {
		{ "LCDD5:0", W218X_RGB6_CNTL_RGB6_IO_SELECT_LCDD_5_0, 0 },
		{ "LCDD11:6", W218X_RGB6_CNTL_RGB6_IO_SELECT_LCDD_11_6, NARROW_LINES },
		{ "LCDD17:12 without LCDD16, the panel reset", W218X_RGB6_CNTL_RGB6_IO_SELECT_LCDD_17_12, NARROW_LINES * 2 },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		uint32_t wrong_channels = 0;
		bool is_started = start_narrow_interface(CASES[i].select, CASES[i].first_pad, &wrong_channels);
		if (!test_check(CASES[i].name, is_started && wrong_channels == 0))
			printf("# started %u, %lu wrong channels\n", is_started, wrong_channels);
	}
	ati_mm_write(W218X_RGB6_CNTL, 0);
}

int main(void) {
	test_start("ATI W218x CRTC waveform");
	if (test_is_qemu()) {
		test_skip("CRTC waveform", "requires the pad levels of every clock");
		return test_finish();
	}
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	ati_mm_write(W218X_LCD_PAD_GPIO, 0);
	ati_mm_update(W218X_GENLCD_CNTL1, 0, W218X_GENLCD_CNTL1_DCLK_OE | W218X_GENLCD_CNTL1_SS_OE |
		W218X_GENLCD_CNTL1_LS_OE | W218X_GENLCD_CNTL1_GS_OE | W218X_GENLCD_CNTL1_GOE_OE |
		W218X_GENLCD_CNTL1_REV_OE | W218X_GENLCD_CNTL1_FRAME_OE);
	ati_mm_update(W218X_GENLCD_CNTL2, 0, W218X_GENLCD_CNTL2_GCLK_OE);
	ati_mm_write(W218X_LCD_PAD_IE, W218X_LCD_PAD_IE_PADS);
	ati_mm_update(W218X_PCLK_SCLK_CNTL, W218X_PCLK_SCLK_CNTL_PCLK_POST_DIV,
		(PIXEL_CLOCKS - 1) << W218X_PCLK_SCLK_CNTL_PCLK_POST_DIV_SHIFT);
	ati_mm_update(W218X_DISP_CLK_CNTL, 0, W218X_DISP_CLK_CNTL_CLK_EN | W218X_DISP_CLK_CNTL_UNK2);
	if (test_check("the DSP samples the pads", waveform_open(&DSP_CORES[0]))) {
		check_options("every signal at its exact clock", NULL, 0, false, false);
		check_options("DCLK_POL inverts DCLK", CLOCK_POLARITY, ARRAY_SIZE(CLOCK_POLARITY), true, false);
		check_options("HR_TFT shows SS_START and SS_END without a delay", SCAN_START_SIGNAL,
			ARRAY_SIZE(SCAN_START_SIGNAL), false, true);
		check_options("ALIGN and RUN_MODE fields change nothing", ALIGN_AND_RUN_MODES,
			ARRAY_SIZE(ALIGN_AND_RUN_MODES), false, false);
		check_options("the scan and polarity options of LCD_FORMAT change nothing", FORMAT_OPTIONS,
			ARRAY_SIZE(FORMAT_OPTIONS), false, false);
		check_options("the MMREG fields next to the display registers change nothing", UNKNOWN_FIELDS,
			ARRAY_SIZE(UNKNOWN_FIELDS), false, false);
		test_scan_status();
		test_narrow_interface();
	}
	dsp_reset_assert(&DSP_CORES[0]);
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
