#include <pmb887x.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "ati/dsp/waveform.h"
#include "test.h"

#define PIN_PS1 BIT(0)
#define PIN_REV BIT(1)
#define PIN_ECK BIT(2)
#define PIN_SERIAL_CLOCK BIT(4)
#define PIN_SERIAL_DATA BIT(5)
#define PIN_CLI_CS0 BIT(4)
#define PIN_CLI_CS1 BIT(5)
#define PIN_CLI_WRITE BIT(6)
#define PIN_CLI_DATA_PHASE BIT(7)
#define PIN_CV4 BIT(7)
#define PINS (PIN_PS1 | PIN_REV | PIN_ECK | PIN_SERIAL_CLOCK | PIN_SERIAL_DATA | PIN_CLI_WRITE | PIN_CV4)
#define FUNCTION_PANEL 0x5555U
#define FUNCTION_CLI 0xAAAAU
#define PANEL_OUTPUTS (W218X_GENLCD_CNTL3_PS1_OUT | W218X_GENLCD_CNTL3_REV_OUT | W218X_GENLCD_CNTL3_ECK_OUT | \
	W218X_GENLCD_CNTL3_CV4_OUT)
#define LINE_CLOCKS ATI_CRTC_H_TOTAL
#define FRAME_LINES ATI_CRTC_V_TOTAL
#define FRAME_CLOCKS (LINE_CLOCKS * FRAME_LINES)
#define FRAME_US (FRAME_CLOCKS / (ATI_BOARD_REFERENCE_KHZ / 1000U))
#define EDGES_MAX 2000U
#define REV_FRAMES 2U
#define PAD_FRAMES 6U
#define SERIAL_WORDS 3U
#define SERIAL_WORD_CLOCKS 17U
#define SERIAL_CLOCKS (SERIAL_WORDS * SERIAL_WORD_CLOCKS)
#define SERIAL_TIMEOUT_CLOCKS 40000U
#define EDGE_ERROR_CLOCKS 80U
#define WINDOW_START 100U
#define WINDOW_END 250U
#define SIGNAL_VSTART 10U
#define SIGNAL_VEND1 100U
#define SIGNAL_VEND2 200U
#define CLI_COMMAND_BYTES 2U
#define CLI_DATA_BYTES 4U
#define CLI_CLOCKS 200U
#define CLI_EVENT_CLOCKS 3000U
#define CLI_PORT_8_LINES ((2U << W218X_CLI_PORT_CNTL_LCD_BUS_WIDTH_SHIFT) | \
	(1U << W218X_CLI_PORT_CNTL_RGB_FORMAT_SHIFT))

struct serial_case {
	uint32_t value;
	uint16_t words[SERIAL_WORDS];
};

struct refresh_case {
	uint32_t refreshed;
	uint32_t skipped;
};

static const struct serial_case SERIAL_CASES[] = {
	{ 0, { 0x1000, 0x2000, 0x8000 } },
	{ 1U << W218X_MMREG_468_DATA1_SHIFT, { 0x1004, 0x2000, 0x8000 } },
	{ 1U << W218X_MMREG_468_DATA2_SHIFT, { 0x1000, 0x2004, 0x8000 } },
	{ (0x2A5U << W218X_MMREG_468_DATA1_SHIFT) | (0x13CU << W218X_MMREG_468_DATA2_SHIFT), { 0x1A94, 0x24F0, 0x8000 } },
	{ W218X_MMREG_468_DATA1 | W218X_MMREG_468_DATA2, { 0x1FFC, 0x2FFC, 0x8000 } },
};

static const struct refresh_case REFRESH_CASES[] = { { 1, 1 }, { 2, 1 }, { 1, 2 }, { 2, 2 } };
static const uint32_t ECK_LINES[] = { 1, 2, 4, 5, 8, 1, 1, 1 };

static struct waveform_edge edges[EDGES_MAX];
static uint32_t clocks[LINE_CLOCKS];

static uint32_t record_request(const struct waveform_request *request, uint32_t mask) {
	uint32_t count = 0;
	test_check_invariant("the DSP records the pins",
		waveform_record_edges(&DSP_CORES[0], request, mask, edges, EDGES_MAX, &count));
	test_watchdog_reset();
	return count;
}

static uint32_t record_edges(uint32_t watched, uint32_t mask, uint32_t frames) {
	const struct waveform_request request = {
		.watched = watched,
		.trigger = W218X_SCRATCH_REG0,
		.event_clocks = frames * FRAME_CLOCKS,
	};
	return record_request(&request, mask);
}

static uint32_t record_pins(uint32_t pins, uint32_t frames) {
	return record_edges(W218X_GPIO_CNTL2, pins, frames);
}

static uint32_t get_lines_after(uint32_t edge) {
	return (edges[edge + 1].clock - edges[edge].clock + LINE_CLOCKS / 2) / LINE_CLOCKS;
}

static uint32_t count_high_clocks(uint32_t pin) {
	if (!waveform_capture_periodic(&DSP_CORES[0], W218X_GPIO_CNTL2, clocks, LINE_CLOCKS))
		return UINT32_MAX;
	uint32_t high = 0;
	for (uint32_t i = 0; i < LINE_CLOCKS; i++)
		high += (clocks[i] & pin) != 0;
	test_watchdog_reset();
	return high;
}

static uint32_t get_window(uint32_t start, uint32_t end) {
	return (start << W218X_CRTC_PS1_ACTIVE_PS1_H_START_SHIFT) | (end << W218X_CRTC_PS1_ACTIVE_PS1_H_END_SHIFT);
}

static void test_ps1(void) {
	test_category("CRTC_PS1_ACTIVE on GPIO0");
	if (test_is_qemu()) {
		test_skip("width of the PS1 pulse", "requires the pad levels of every clock");
		return;
	}
	uint32_t window = get_window(WINDOW_START, WINDOW_END);
	uint32_t length = WINDOW_END - WINDOW_START;
	ati_mm_write(W218X_CRTC_PS1_ACTIVE, window);
	test_eq_u32("a disabled signal is low", 0, count_high_clocks(PIN_PS1));
	ati_mm_write(W218X_CRTC_PS1_ACTIVE, window | W218X_CRTC_PS1_ACTIVE_PS1_POL);
	test_eq_u32("PS1_POL makes it high", LINE_CLOCKS, count_high_clocks(PIN_PS1));
	ati_mm_write(W218X_CRTC_PS1_ACTIVE, window | W218X_CRTC_PS1_ACTIVE_PS1_EN);
	test_eq_u32("PS1_EN: high from START to END", length, count_high_clocks(PIN_PS1));
	ati_mm_write(W218X_CRTC_PS1_ACTIVE, window | W218X_CRTC_PS1_ACTIVE_PS1_EN | W218X_CRTC_PS1_ACTIVE_PS1_POL);
	test_eq_u32("PS1_POL inverts the pulse", LINE_CLOCKS - length, count_high_clocks(PIN_PS1));
	ati_mm_write(W218X_CRTC_PS1_ACTIVE, get_window(WINDOW_END, WINDOW_START) | W218X_CRTC_PS1_ACTIVE_PS1_EN);
	test_eq_u32("an END before START ends on the next line", LINE_CLOCKS - length, count_high_clocks(PIN_PS1));
	ati_mm_write(W218X_CRTC_PS1_ACTIVE, get_window(WINDOW_START, WINDOW_START) | W218X_CRTC_PS1_ACTIVE_PS1_EN);
	test_eq_u32("END = START gives no pulse", 0, count_high_clocks(PIN_PS1));

	ati_mm_write(W218X_CRTC_PS1_ACTIVE, window | W218X_CRTC_PS1_ACTIVE_PS1_EN);
	ati_mm_write(W218X_GPIO_FUNC1, 0);
	test_eq_u32("function 0 gives the pin back to the GPIO", 0, count_high_clocks(PIN_PS1));
	ati_mm_update(W218X_GENLCD_CNTL3, 0, W218X_GENLCD_CNTL3_PS1_OUT);
	test_eq_u32("PS1_OUT puts the signal on the pin in function 0", length, count_high_clocks(PIN_PS1));
	ati_mm_update(W218X_GENLCD_CNTL3, PANEL_OUTPUTS, 0);
	ati_mm_write(W218X_GPIO_FUNC1, FUNCTION_PANEL);
}

static uint32_t count_intervals(uint32_t count, uint32_t lines) {
	uint32_t found = 0;
	for (uint32_t i = 0; i + 1 < count; i++)
		found += get_lines_after(i) == lines;
	return found;
}

static void test_rev(void) {
	test_category("CRTC_REV on GPIO1");
	uint32_t position = WINDOW_START << W218X_CRTC_REV_REV_POS_SHIFT;
	ati_mm_write(W218X_CRTC_REV, position);
	test_eq_u32("a disabled signal does not change", 0, record_pins(PIN_REV, 1));
	ati_mm_write(W218X_CRTC_REV, position | W218X_CRTC_REV_REV_EN | (3U << W218X_CRTC_REV_REV_FREQ_NREF_SHIFT));
	uint32_t count = record_pins(PIN_REV, REV_FRAMES);
	uint32_t expected = REV_FRAMES * (FRAME_LINES - 1);
	test_check("REV_EN: it changes in every line but one of a frame",
		test_u32_in_interval(count, expected - 1, expected + 1));
	test_check("REV_FREQ_NREF has no effect", count_intervals(count, 1) + count_intervals(count, 2) == count - 1);
}

static bool receive_words(uint32_t value, uint16_t *words) {
	ati_mm_write(W218X_MMREG_468, value);
	const struct waveform_request request = {
		.watched = W218X_GPIO_CNTL2,
		.trigger = W218X_MMREG_468,
		.trigger_value = value | W218X_MMREG_468_START,
		.event_clocks = SERIAL_TIMEOUT_CLOCKS,
	};
	uint32_t count = record_request(&request, PIN_SERIAL_CLOCK | PIN_SERIAL_DATA);
	uint32_t received = 0;
	uint32_t last_clock = 0;
	uint32_t pins = 0;
	bool is_paced = true;
	for (uint32_t i = 0; i < count; i++) {
		uint32_t rising = edges[i].value & ~pins;
		pins = edges[i].value;
		if ((rising & PIN_SERIAL_CLOCK) == 0)
			continue;
		uint32_t bit = received % SERIAL_WORD_CLOCKS;
		if (bit != 0) {
			is_paced = is_paced && test_u32_in_interval(edges[i].clock - last_clock, LINE_CLOCKS - EDGE_ERROR_CLOCKS,
				LINE_CLOCKS + EDGE_ERROR_CLOCKS);
		}
		if (bit != SERIAL_WORD_CLOCKS - 1 && received < SERIAL_CLOCKS) {
			uint16_t *word = &words[received / SERIAL_WORD_CLOCKS];
			*word = (uint16_t) ((*word << 1) | ((pins & PIN_SERIAL_DATA) != 0));
		}
		last_clock = edges[i].clock;
		received++;
	}
	return is_paced && received == SERIAL_CLOCKS;
}

static void test_serial(void) {
	test_category("MMREG_468: serial port on GPIO4 and GPIO5");
	for (uint32_t i = 0; i < ARRAY_SIZE(SERIAL_CASES); i++) {
		const struct serial_case *test = &SERIAL_CASES[i];
		uint16_t words[SERIAL_WORDS] = { 0 };
		printf("# value 0x%06lX\n", test->value);
		test_check("three words of 17 clocks, one clock per line", receive_words(test->value, words));
		test_eq_u32("first word", test->words[0], words[0]);
		test_eq_u32("second word", test->words[1], words[1]);
		test_eq_u32("third word", test->words[2], words[2]);
	}
	uint16_t words[SERIAL_WORDS] = { 0 };
	ati_mm_write(W218X_GPIO_FUNC1, 0);
	test_check("function 0 keeps the port off the pins", !receive_words(0, words));
	test_check("OUTPUT_EN puts it on the pins in function 0", receive_words(W218X_MMREG_468_OUTPUT_EN, words));
	ati_mm_write(W218X_GPIO_FUNC1, FUNCTION_PANEL);
	ati_mm_write(W218X_MMREG_468, 0);
	ati_mm_update(W218X_GRAPHIC_CNTL, W218X_GRAPHIC_CNTL_EN_CRTC, 0);
	test_check("a stopped CRTC sends nothing", !receive_words(0, words));
	test_eq_u32("and no edge comes out", 0, edges[0].clock);
	ati_mm_update(W218X_GRAPHIC_CNTL, 0, W218X_GRAPHIC_CNTL_EN_CRTC);
}

static void set_refresh(const struct refresh_case *test) {
	ati_mm_write(W218X_REFRESH_CNTL, W218X_REFRESH_CNTL_REF_CNTL |
		((test->refreshed - 1) << W218X_REFRESH_CNTL_REF_FRAME_SHIFT) |
		((test->skipped - 1) << W218X_REFRESH_CNTL_NREF_FRAME_SHIFT));
}

static uint32_t find_longest_interval(uint32_t count) {
	uint32_t longest = 0;
	for (uint32_t i = 0; i + 1 < count; i++)
		longest = MAX(longest, get_lines_after(i));
	return longest;
}

static uint32_t get_level_of_longest_interval(uint32_t count) {
	uint32_t longest = find_longest_interval(count);
	for (uint32_t i = 0; i + 1 < count; i++) {
		if (get_lines_after(i) == longest)
			return edges[i].value;
	}
	return UINT32_MAX;
}

static void check_cv4(const struct refresh_case *test) {
	uint32_t cycle = (test->refreshed + test->skipped) * FRAME_LINES;
	uint32_t count = record_pins(PIN_CV4, 3 * (test->refreshed + test->skipped));
	uint32_t first = count > 0 && edges[0].value != 0 ? 0 : 1;
	if (!test_check("CV4 rises at least twice", count >= first + 4))
		return;
	uint32_t high[2] = { get_lines_after(first), get_lines_after(first + 2) };
	uint32_t base = (test->refreshed - 1) * FRAME_LINES - SIGNAL_VSTART;
	test_eq_u32("CV4: high up to VEND1 in one cycle", base + SIGNAL_VEND1, MIN(high[0], high[1]));
	test_eq_u32("CV4: and up to VEND2 in the next one", base + SIGNAL_VEND2, MAX(high[0], high[1]));
	test_eq_u32("CV4: one pulse per cycle", cycle, high[0] + get_lines_after(first + 1));
}

static void test_refresh(void) {
	test_category("REFRESH_CNTL: partial refresh");
	ati_mm_write(W218X_CRTC_CV4_START, SIGNAL_VSTART | W218X_CRTC_CV4_START_CV4_EN);
	ati_mm_write(W218X_CRTC_CV4_END, (SIGNAL_VEND1 << W218X_CRTC_CV4_END_CV4_VEND1_SHIFT) |
		(SIGNAL_VEND2 << W218X_CRTC_CV4_END_CV4_VEND2_SHIFT));
	ati_mm_write(W218X_CRTC_CV4_HPOS, get_window(WINDOW_START, WINDOW_START));
	ati_mm_write(W218X_CRTC_PSK, SIGNAL_VSTART | (SIGNAL_VEND1 << W218X_CRTC_PSK_PSK_VEND_SHIFT) |
		W218X_CRTC_PSK_PSK_EN);
	ati_mm_write(W218X_CRTC_ECK, W218X_CRTC_ECK_ECK_EN);
	test_eq_u32("without REF_CNTL ECK and CV4 stand still", 0, record_pins(PIN_ECK | PIN_CV4, 2));
	ati_mm_update(W218X_CRTC_PSK, 0, W218X_CRTC_PSK_PSK_POL);
	test_check("PSK_POL starts ECK", record_pins(PIN_ECK, 2) >= 2 * FRAME_LINES - 1);
	ati_mm_update(W218X_CRTC_PSK, W218X_CRTC_PSK_PSK_POL, 0);
	for (uint32_t i = 0; i < ARRAY_SIZE(REFRESH_CASES); i++) {
		const struct refresh_case *test = &REFRESH_CASES[i];
		uint32_t cycle_frames = test->refreshed + test->skipped;
		printf("# %lu refreshed and %lu skipped frames\n", test->refreshed, test->skipped);
		set_refresh(test);
		stopwatch_usleep_wd(2 * cycle_frames * FRAME_US);
		check_cv4(test);
		uint32_t stopped = (test->refreshed - 1) * FRAME_LINES + SIGNAL_VEND1 - SIGNAL_VSTART + 1;
		test_eq_u32("ECK stops from PSK_VSTART to PSK_VEND of the refreshed frames", stopped,
			find_longest_interval(record_pins(PIN_ECK, cycle_frames + test->refreshed)));
	}
}

static void test_refresh_signals(void) {
	test_category("Partial refresh: ECK, PS1 and REV");
	static const struct refresh_case HALF = { 1, 1 };
	set_refresh(&HALF);
	for (uint32_t i = 0; i < ARRAY_SIZE(ECK_LINES); i++) {
		ati_mm_write(W218X_CRTC_ECK, W218X_CRTC_ECK_ECK_EN | (i << W218X_CRTC_ECK_ECK_FREQ1_SHIFT));
		uint32_t count = record_pins(PIN_ECK, 2);
		uint32_t steady = count_intervals(count, ECK_LINES[i]);
		printf("# ECK_FREQ1 %lu: %lu of %lu intervals are %lu lines\n", i, steady, count, ECK_LINES[i]);
		test_check("ECK_FREQ1 sets the lines between two changes", steady > 0 && steady + 4 >= count);
	}
	ati_mm_write(W218X_CRTC_ECK, W218X_CRTC_ECK_ECK_EN);
	ati_mm_update(W218X_CRTC_PSK, 0, W218X_CRTC_PSK_PSK_POL);
	test_eq_u32("PSK_POL: ECK runs only from PSK_VSTART to PSK_VEND",
		2 * FRAME_LINES - (SIGNAL_VEND1 - SIGNAL_VSTART) + 1,
		find_longest_interval(record_pins(PIN_ECK, 2 * (HALF.refreshed + HALF.skipped))));
	ati_mm_update(W218X_CRTC_PSK, W218X_CRTC_PSK_PSK_POL, 0);
	ati_mm_update(W218X_CRTC_CV4_START, 0, W218X_CRTC_CV4_START_CV4_POL);
	test_eq_u32("CV4_POL: CV4 is high for the longer part of a cycle", PIN_CV4,
		get_level_of_longest_interval(record_pins(PIN_CV4, 6)));
	ati_mm_update(W218X_CRTC_CV4_START, W218X_CRTC_CV4_START_CV4_POL, 0);
	test_eq_u32("without CV4_POL it is low", 0, get_level_of_longest_interval(record_pins(PIN_CV4, 6)));
	ati_mm_write(W218X_CRTC_ECK, 0);
	test_eq_u32("ECK_EN = 0 stops ECK", 0, record_pins(PIN_ECK, 2));
	ati_mm_write(W218X_CRTC_ECK, W218X_CRTC_ECK_ECK_EN);
	ati_mm_write(W218X_CRTC_PSK, 0);
	test_eq_u32("PSK_EN = 0 stops ECK", 0, record_pins(PIN_ECK, 2));

	ati_mm_write(W218X_CRTC_PS1_ACTIVE, get_window(WINDOW_START, WINDOW_END) | W218X_CRTC_PS1_ACTIVE_PS1_EN);
	uint32_t silent = find_longest_interval(record_pins(PIN_PS1, 3));
	printf("# no PS1 pulse for %lu lines\n", silent);
	test_check("PS1 has no pulses in the skipped frame", test_u32_in_interval(silent, FRAME_LINES, FRAME_LINES + 1));
	for (uint32_t i = 0; i < 6; i++) {
		ati_mm_write(W218X_CRTC_REV, W218X_CRTC_REV_REV_EN | (i << W218X_CRTC_REV_REV_FREQ_NREF_SHIFT));
		uint32_t slow = count_intervals(record_pins(PIN_REV, 2), i + 1);
		printf("# REV_FREQ_NREF %lu: %lu intervals of %lu lines\n", i, slow, i + 1);
		test_check("REV changes every REV_FREQ_NREF + 1 lines of a skipped frame", slow + 3 >= FRAME_LINES / (i + 1));
	}
	ati_mm_write(W218X_REFRESH_CNTL, 0);
}

static void test_refresh_pads(void) {
	test_category("Partial refresh: LCD pads");
	static const struct refresh_case ONE_OF_THREE = { 1, 2 };
	uint32_t window = get_window(WINDOW_START, WINDOW_END);
	ati_mm_write(W218X_LCD_PAD_GPIO, 0);
	ati_mm_update(W218X_GENLCD_CNTL1, 0, W218X_GENLCD_CNTL1_GS_OE | W218X_GENLCD_CNTL1_FRAME_OE);
	ati_mm_write(W218X_LCD_PAD_IE, W218X_LCD_PAD_IE_PADS);
	ati_mm_write(W218X_CRTC_GS, window | W218X_CRTC_GS_GS_EN);
	ati_mm_write(W218X_CRTC_VPOS_GS, 0);
	ati_mm_write(W218X_CRTC_FRAME, window | W218X_CRTC_FRAME_CRTC_FRAME_EN);
	ati_mm_write(W218X_CRTC_FRAME_VPOS, 0);
	uint32_t scan_start = BIT(ATI_LCD_PAD_GS);
	uint32_t frame = BIT(ATI_LCD_PAD_FRAME);
	test_eq_u32("normal refresh: one GS pulse in every frame", 2 * PAD_FRAMES,
		record_edges(W218X_LCD_PAD_IN, scan_start, PAD_FRAMES));
	set_refresh(&ONE_OF_THREE);
	stopwatch_usleep_wd(PAD_FRAMES * FRAME_US);
	test_eq_u32("partial refresh: GS only in the refreshed frame", 2 * PAD_FRAMES / 3,
		record_edges(W218X_LCD_PAD_IN, scan_start, PAD_FRAMES));
	test_eq_u32("FRAME in every frame", 2 * PAD_FRAMES, record_edges(W218X_LCD_PAD_IN, frame, PAD_FRAMES));
	ati_mm_write(W218X_REFRESH_CNTL, 0);
}

static void check_cli(const char *name, uint32_t control, uint32_t chip_select, uint32_t other_select) {
	ati_mm_update(W218X_CLI_CNTL, W218X_CLI_CNTL_CSB_CNTL, control | W218X_CLI_CNTL_EN_CLI);
	const struct waveform_request request = {
		.watched = W218X_GPIO_CNTL2,
		.trigger = W218X_CLI_OFFSET,
		.trigger_value = ATI_CLI_BUFFER | W218X_CLI_OFFSET_TRIGGER_CLI,
		.event_clocks = CLI_EVENT_CLOCKS,
	};
	static uint32_t pins[CLI_CLOCKS];
	printf("# %s\n", name);
	if (!test_check("the transfer is captured", waveform_capture(&DSP_CORES[0], &request, pins, CLI_CLOCKS)))
		return;
	uint32_t strobes[2] = { 0, 0 };
	uint32_t wrong_selects = 0;
	for (uint32_t i = 1; i < CLI_CLOCKS; i++) {
		if ((~pins[i] & pins[i - 1] & PIN_CLI_WRITE) == 0)
			continue;
		strobes[(pins[i] & PIN_CLI_DATA_PHASE) != 0]++;
		wrong_selects += (pins[i] & (chip_select | other_select)) != other_select;
	}
	test_eq_u32("GPIO7 is low for the command strobes of GPIO6", CLI_COMMAND_BYTES, strobes[0]);
	test_eq_u32("GPIO7 is high for the data strobes", CLI_DATA_BYTES, strobes[1]);
	test_eq_u32("only the selected chip select is low", 0, wrong_selects);
	test_eq_u32("the chip select is high after the transfer", chip_select, pins[CLI_CLOCKS - 1] & chip_select);
}

static void test_cli(void) {
	test_category("CLI signals on GPIO4-7");
	if (test_is_qemu()) {
		test_skip("CLI strobes and chip selects", "requires the pad levels of every clock");
		return;
	}
	ati_mm_write(W218X_GPIO_FUNC1, FUNCTION_CLI);
	ati_mm_write(W218X_CLI_PORT_CNTL, CLI_PORT_8_LINES);
	ati_mm_write(W218X_CLI_COMMAND_LENGTH, CLI_COMMAND_BYTES);
	ati_mm_write(W218X_CLI_DATA_LENGTH, CLI_DATA_BYTES);
	ati_mm_write(W218X_CLI_DATA_OFFSET, ATI_CLI_BUFFER + CLI_COMMAND_BYTES * 2);
	check_cli("CSB_CNTL 0: chip select on GPIO4", 0, PIN_CLI_CS0, PIN_CLI_CS1);
	check_cli("CSB_CNTL 1: chip select on GPIO5", W218X_CLI_CNTL_CSB_CNTL, PIN_CLI_CS1, PIN_CLI_CS0);
	ati_mm_write(W218X_GPIO_FUNC1, FUNCTION_PANEL);
}

int main(void) {
	test_start("ATI panel signals on GPIO pins");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	if (!test_check("the DSP monitor starts", waveform_open(&DSP_CORES[0])))
		return test_finish();
	ati_mm_write(W218X_GPIO_CNTL1, PINS << W218X_GPIO_CNTL1_GIO_SCHMEN_SHIFT);
	ati_mm_write(W218X_GPIO_DATA, PINS << W218X_GPIO_DATA_GIO_OE_SHIFT);
	ati_mm_write(W218X_GPIO_FUNC1, FUNCTION_PANEL);
	test_cli();
	ati_crtc_start(W218X_GRAPHIC_CNTL_EN_CRTC | W218X_GRAPHIC_CNTL_UNK1);
	test_ps1();
	test_rev();
	test_serial();
	test_refresh();
	test_refresh_signals();
	test_refresh_pads();
	test_check("no read timed out", ati_read_timeouts == 0);
	ati_soft_reset();
	return test_finish();
}
