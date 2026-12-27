#include <pmb887x.h>

#include "ati/cli/timing.h"
#include "ati/common/ati.h"
#include "ati/common/panel-stream.h"
#include "ati/dsp/waveform.h"
#include "dif-v2/lcd-transport-ati.h"
#include "lcd/lcd-transport.h"
#include "test.h"

#define CLOCKS 160U
#define COMMAND_BYTES 4U
#define DATA_BYTES 8U
#define EVENT_CLOCKS 1500U
#define PORT_8_LINES ((2U << W218X_CLI_PORT_CNTL_LCD_BUS_WIDTH_SHIFT) | (1U << W218X_CLI_PORT_CNTL_RGB_FORMAT_SHIFT))
#define OWNER(control, data) (W218X_CLI_PAD_OWNER_ACTIVE | ((control) << W218X_CLI_PAD_OWNER_CTRL_PADS_SHIFT) | \
	((data) << W218X_CLI_PAD_OWNER_LCDD8_15_SHIFT))
#define DATA_PADS (0xFFU << ATI_LCD_PAD_LCDD8)
#define PAD_WRITE BIT(ATI_LCD_PAD_GS)
#define PAD_IMAGE BIT(ATI_LCD_PAD_LS)
#define PAD_CS_PORT BIT(ATI_LCD_PAD_DCLK)
#define PAD_CS_PLAIN BIT(ATI_LCD_PAD_LCDD17)
#define CONTROL_PADS (PAD_WRITE | PAD_IMAGE | PAD_CS_PORT | BIT(ATI_LCD_PAD_LCDD16) | BIT(ATI_LCD_PAD_GCLK))
#define REG_ACCESS_LOW_BIT (1U << W218X_CLI_ACCESS_CNTL_REG_ACCESS_SHIFT)
/* Measured intervals from the trigger and between the phases of a transfer, in clocks. */
#define START_CLOCKS 2U
#define CS_HOLD_MIN 3U
#define PHASE_GAP 8U
#define CS_LOW_AFTER_PHASE 1U
#define DATA_AFTER_PHASE 10U
#define IDLE_AFTER_CS 4U
#define SHORT_WRITE_HIGH 1U
#define LATE_CS_START 1U
#define LATE_CS_SETUP 2U
#define LATE_CS_DATA_SETUP 3U

struct waveform_case {
	const char *name;
	struct cli_timing timing;
	uint32_t port;
	uint32_t access_toggle;
	uint32_t owner;
};

const struct lcd_transport *lcd_transport = &lcd_transport_ati;

static const uint16_t DATA[DATA_BYTES / 2] = { 0x1842, 0x7EA5, 0x0FF0, 0xC35A };
static uint32_t measured[CLOCKS];
static uint32_t expected[CLOCKS];

static uint32_t get_data_byte(uint32_t port, uint32_t index) {
	uint32_t word = DATA[index / 2];
	if (port & W218X_CLI_PORT_CNTL_RGB565_TO_RGB444)
		word = ((word >> 4) & 0xF00U) | ((word >> 3) & 0xF0U) | ((word >> 1) & 0xFU);
	return (index & 1U) ? word & 0xFFU : word >> 8;
}

/* The core fetches the next word too late for a short WRITE_HIGH: one zero byte goes out and the last byte is lost. */
static uint32_t get_sent_byte(const struct waveform_case *test, uint32_t index) {
	if (test->timing.write_high > SHORT_WRITE_HIGH || index < sizeof(uint32_t))
		return get_data_byte(test->port, index);
	return index == sizeof(uint32_t) ? 0 : get_data_byte(test->port, index - 1);
}

static void set_level(uint32_t pads, uint32_t from, uint32_t to, bool is_high) {
	for (uint32_t clock = from; clock < MIN(to, CLOCKS); clock++)
		expected[clock] = is_high ? expected[clock] | pads : expected[clock] & ~pads;
}

static void set_data(uint32_t from, uint32_t to, uint32_t byte) {
	for (uint32_t clock = from; clock < MIN(to, CLOCKS); clock++)
		expected[clock] = (expected[clock] & ~DATA_PADS) | (byte << ATI_LCD_PAD_LCDD8);
}

/* A byte stays on the lines until the next one. Returns the clock at which the last write strobe ends. */
static uint32_t build_phase(const struct waveform_case *test, uint32_t start, uint32_t bytes, bool is_data) {
	uint32_t low = test->timing.write_low + 1;
	uint32_t period = low + test->timing.write_high + 1;
	for (uint32_t i = 0; i < bytes; i++) {
		uint32_t strobe = start + i * period;
		set_level(PAD_WRITE, strobe, strobe + low, false);
		if (test->timing.data_delay <= 1)
			set_data(strobe + test->timing.data_delay, CLOCKS, is_data ? get_sent_byte(test, i) : 0);
	}
	return start + (bytes - 1) * period + low;
}

static uint32_t exchange_pads(uint32_t pads, uint32_t first, uint32_t second) {
	uint32_t others = pads & ~(first | second);
	return others | ((pads & first) ? second : 0) | ((pads & second) ? first : 0);
}

static void build_port_options(const struct waveform_case *test, uint32_t cs) {
	uint32_t inverted = 0;
	if (test->port & W218X_CLI_PORT_CNTL_COMMAND_IMAGE_PHASE_INVERT)
		inverted |= PAD_IMAGE;
	if (test->port & W218X_CLI_PORT_CNTL_CHIP_SELECT_INVERT)
		inverted |= cs;
	if (test->port & W218X_CLI_PORT_CNTL_WRITE_ENABLE_INVERT)
		inverted |= PAD_WRITE;
	for (uint32_t clock = 0; clock < CLOCKS; clock++) {
		expected[clock] ^= inverted;
		if (test->port & W218X_CLI_PORT_CNTL_SWAP_WE_WITH_CSB)
			expected[clock] = exchange_pads(expected[clock], PAD_WRITE, cs);
	}
	if (test->port & W218X_CLI_PORT_CNTL_LCDD16_LOW)
		set_level(BIT(ATI_LCD_PAD_LCDD16), 0, CLOCKS, false);
	if (test->access_toggle & REG_ACCESS_LOW_BIT)
		set_level(cs, 0, CLOCKS, true);
	if (test->access_toggle & W218X_CLI_ACCESS_CNTL_WRITE_STROBE_EN)
		set_level(PAD_WRITE, 0, CLOCKS, false);
	if (test->access_toggle & W218X_CLI_ACCESS_CNTL_REG_ACCESS4)
		set_level(PAD_WRITE, 0, CLOCKS, true);
}

static void build_waveform(const struct waveform_case *test) {
	const struct cli_timing *timing = &test->timing;
	uint32_t cs = test->owner ? PAD_CS_PLAIN : PAD_CS_PORT;
	uint32_t idle = PAD_WRITE | PAD_CS_PORT | PAD_CS_PLAIN | BIT(ATI_LCD_PAD_LCDD16);
	bool has_late_cs = (test->port & W218X_CLI_PORT_CNTL_LATE_CHIP_SELECT) != 0;
	bool is_gclk_high = test->owner || (test->access_toggle & REG_ACCESS_LOW_BIT);
	for (uint32_t clock = 0; clock < CLOCKS; clock++)
		expected[clock] = idle | (is_gclk_high ? BIT(ATI_LCD_PAD_GCLK) : 0);

	uint32_t cs_setup = timing->cs_setup + (has_late_cs ? LATE_CS_SETUP : 0);
	uint32_t commands_end = build_phase(test, START_CLOCKS + cs_setup, COMMAND_BYTES, false);
	uint32_t image_phase = commands_end + PHASE_GAP;
	uint32_t data_start = image_phase + DATA_AFTER_PHASE + cs_setup;
	uint32_t data_end = build_phase(test, data_start, DATA_BYTES, true);
	uint32_t cs_high = data_end + CS_HOLD_MIN + timing->cs_hold;
	uint32_t end = cs_high + IDLE_AFTER_CS + timing->cs_high;

	uint32_t commands_hold = CS_HOLD_MIN + (has_late_cs ? 0 : timing->cs_hold);
	uint32_t data_cs_low = image_phase + CS_LOW_AFTER_PHASE + MAX(timing->phase_setup, timing->cs_high);
	if (has_late_cs)
		data_cs_low = data_start - LATE_CS_DATA_SETUP - timing->cs_setup;
	set_level(cs, has_late_cs ? LATE_CS_START : 0, commands_end + commands_hold, false);
	set_level(cs, data_cs_low, cs_high, false);
	set_level(PAD_IMAGE, image_phase, end, true);
	set_data(end, CLOCKS, 0);
	build_port_options(test, cs);
}

static bool capture(const struct waveform_case *test) {
	uint32_t access = ati_mm_read(W218X_CLI_ACCESS_CNTL);
	uint32_t plain_access = test->owner ? access & ~W218X_CLI_ACCESS_CNTL_CLI1_ON_TFT_PORT : access;
	uint32_t tft_port = ati_mm_read(W218X_TFT_CLI_CNTL);
	uint32_t data_outputs = ati_mm_read(W218X_LCDD_CNTL2);
	if (test->owner) {
		ati_mm_write(W218X_TFT_CLI_CNTL, tft_port & ~W218X_TFT_CLI_CNTL_CHIP_SELECT);
		ati_mm_write(W218X_LCDD_CNTL2, data_outputs | PAD_CS_PLAIN);
	}
	ati_mm_write(W218X_CLI_ACCESS_CNTL, plain_access ^ test->access_toggle);
	ati_mm_write(W218X_CLI_PAD_OWNER, test->owner);
	ati_mm_write(W218X_CLI_PORT_CNTL, test->port);
	ati_mm_write(W218X_CLI_SIGNAL_ADJUST, cli_timing_encode(&test->timing));
	ati_mm_write(W218X_CLI_COMMAND_LENGTH, COMMAND_BYTES);
	ati_mm_write(W218X_CLI_DATA_LENGTH, DATA_BYTES);
	ati_mm_write(W218X_CLI_DATA_OFFSET, ATI_CLI_BUFFER + COMMAND_BYTES);
	const struct waveform_request request = {
		.watched = W218X_LCD_PAD_IN,
		.trigger = W218X_CLI_OFFSET,
		.trigger_value = ATI_CLI_BUFFER | W218X_CLI_OFFSET_TRIGGER_CLI,
		.event_clocks = EVENT_CLOCKS,
	};
	bool is_captured = waveform_capture(&DSP_CORES[0], &request, measured, CLOCKS);
	ati_mm_write(W218X_CLI_ACCESS_CNTL, access);
	ati_mm_write(W218X_CLI_PAD_OWNER, 0);
	ati_mm_write(W218X_TFT_CLI_CNTL, tft_port);
	ati_mm_write(W218X_LCDD_CNTL2, data_outputs);
	test_watchdog_serve();
	return is_captured;
}

/* The LCDD17 pad is an output only while the plain port shows its chip select there. */
static uint32_t get_watched_pads(const struct waveform_case *test) {
	return DATA_PADS | CONTROL_PADS | (test->owner ? PAD_CS_PLAIN : 0);
}

static void print_changes(const char *name, const uint32_t *values, uint32_t watched) {
	printf("# %s", name);
	for (uint32_t clock = 0; clock < CLOCKS; clock++) {
		uint32_t pads = values[clock] & watched;
		if (clock == 0 || pads != (values[clock - 1] & watched))
			printf(" %lu:%06lX", clock, pads);
	}
	printf("\n");
}

static uint32_t count_wrong_clocks(uint32_t watched) {
	uint32_t wrong = 0;
	for (uint32_t clock = 0; clock < CLOCKS; clock++)
		wrong += ((measured[clock] ^ expected[clock]) & watched) != 0;
	return wrong;
}

static void check_waveform(const struct waveform_case *test) {
	build_waveform(test);
	uint32_t watched = get_watched_pads(test);
	bool is_expected = capture(test) && count_wrong_clocks(watched) == 0;
	test_check(test->name, is_expected);
	if (is_expected)
		return;
	print_changes("expected", expected, watched);
	print_changes("measured", measured, watched);
}

static void test_timing(void) {
	test_category("CLI_SIGNAL_ADJUST");
	static const struct {
		const char *name;
		struct cli_timing timing;
	} CASES[] = {
		{ "the default timing", CLI_TIMING_DEFAULT },
		{ "PHASE_SETUP 0", { 0, 0, 1, 1, 1, 2, 0 } },
		{ "PHASE_SETUP 3 delays the chip select of the data", { 3, 1, 1, 1, 1, 2, 0 } },
		{ "CS_HIGH 0", { 1, 0, 1, 1, 1, 2, 0 } },
		{ "CS_HIGH 3 keeps the chip select high longer", { 1, 3, 1, 1, 1, 2, 0 } },
		{ "CS_SETUP 0 starts the strobe together with the chip select", { 1, 1, 0, 1, 1, 2, 0 } },
		{ "CS_SETUP 3", { 1, 1, 3, 1, 1, 2, 0 } },
		{ "CS_HOLD 0", { 1, 1, 1, 0, 1, 2, 0 } },
		{ "CS_HOLD 3", { 1, 1, 1, 3, 1, 2, 0 } },
		{ "WRITE_LOW 0 is one clock", { 1, 1, 1, 1, 0, 2, 0 } },
		{ "WRITE_LOW 5", { 1, 1, 1, 1, 5, 2, 0 } },
		{ "WRITE_HIGH 1 is too short, a zero follows the first four data bytes", { 1, 1, 1, 1, 1, 1, 0 } },
		{ "WRITE_HIGH 3", { 1, 1, 1, 1, 1, 3, 0 } },
		{ "WRITE_HIGH 6", { 1, 1, 1, 1, 1, 6, 0 } },
		{ "DATA_DELAY 1 changes the data one clock after the strobe", { 1, 1, 1, 1, 1, 2, 1 } },
		{ "DATA_DELAY 2 keeps the data low", { 1, 1, 1, 1, 1, 2, 2 } },
		{ "DATA_DELAY 7 keeps the data low", { 1, 1, 1, 1, 1, 2, 7 } },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		const struct waveform_case test = { .name = CASES[i].name, .timing = CASES[i].timing, .port = PORT_8_LINES };
		check_waveform(&test);
	}
}

static void test_port(void) {
	test_category("CLI_PORT_CNTL");
	static const struct {
		const char *name;
		uint32_t option;
	} CASES[] = {
		{ "SWAP_WE_WITH_CSB", W218X_CLI_PORT_CNTL_SWAP_WE_WITH_CSB },
		{ "COMMAND_IMAGE_PHASE_INVERT", W218X_CLI_PORT_CNTL_COMMAND_IMAGE_PHASE_INVERT },
		{ "CHIP_SELECT_INVERT", W218X_CLI_PORT_CNTL_CHIP_SELECT_INVERT },
		{ "WRITE_ENABLE_INVERT", W218X_CLI_PORT_CNTL_WRITE_ENABLE_INVERT },
		{ "RGB565_TO_RGB444 sends the high four bits of every channel", W218X_CLI_PORT_CNTL_RGB565_TO_RGB444 },
		{ "LATE_CHIP_SELECT waits for the data", W218X_CLI_PORT_CNTL_LATE_CHIP_SELECT },
		{ "LCDD16_LOW", W218X_CLI_PORT_CNTL_LCDD16_LOW },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		const struct waveform_case test = {
			.name = CASES[i].name,
			.timing = CLI_TIMING_DEFAULT,
			.port = PORT_8_LINES | CASES[i].option,
		};
		check_waveform(&test);
	}
}

static void test_access(void) {
	test_category("CLI_ACCESS_CNTL and CLI_PAD_OWNER");
	static const struct waveform_case CASES[] = {
		{ .name = "the low bit of REG_ACCESS keeps GCLK and the chip select high", .timing = CLI_TIMING_DEFAULT,
			.port = PORT_8_LINES, .access_toggle = REG_ACCESS_LOW_BIT },
		{ .name = "without WRITE_STROBE_EN the write line stays low", .timing = CLI_TIMING_DEFAULT,
			.port = PORT_8_LINES, .access_toggle = W218X_CLI_ACCESS_CNTL_WRITE_STROBE_EN },
		{ .name = "REG_ACCESS4 keeps the write line high", .timing = CLI_TIMING_DEFAULT,
			.port = PORT_8_LINES, .access_toggle = W218X_CLI_ACCESS_CNTL_REG_ACCESS4 },
		{ .name = "the pad owner codes 2 and 3 show CLI1 without the TFT port", .timing = CLI_TIMING_DEFAULT,
			.port = PORT_8_LINES, .owner = OWNER(2U, 3U) },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++)
		check_waveform(&CASES[i]);
}

static void test_port_off(void) {
	const struct waveform_case test = {
		.timing = CLI_TIMING_DEFAULT,
		.port = PORT_8_LINES,
		.access_toggle = W218X_CLI_ACCESS_CNTL_TFT_PORT_OFF,
	};
	bool is_captured = capture(&test);
	uint32_t changes = 0;
	for (uint32_t clock = 1; clock < CLOCKS; clock++)
		changes |= (measured[clock] ^ measured[0]) & get_watched_pads(&test);
	test_check("TFT_PORT_OFF keeps every line of the TFT port still", is_captured && changes == 0);
}

int main(void) {
	test_start("ATI W218x CLI waveform");
	if (test_is_qemu()) {
		test_skip("CLI waveform", "requires the pad levels of every clock");
		return test_finish();
	}
	lcd_transport->init();
	ati_cli_cpu_mode_enter(0);
	ati_mm_update(W218X_GENLCD_CNTL1, 0, W218X_GENLCD_CNTL1_DCLK_OE | W218X_GENLCD_CNTL1_LS_OE |
		W218X_GENLCD_CNTL1_GS_OE);
	ati_mm_update(W218X_GENLCD_CNTL2, 0, W218X_GENLCD_CNTL2_GCLK_OE);
	ati_mm_write(W218X_LCD_PAD_IE, W218X_LCD_PAD_IE_PADS);
	ati_write32(ATI_CLI_BUFFER, 0);
	for (uint32_t i = 0; i < ARRAY_SIZE(DATA); i += 2)
		ati_write32(ATI_CLI_BUFFER + COMMAND_BYTES + i * 2, DATA[i] | ((uint32_t) DATA[i + 1] << 16));
	if (test_check("the DSP samples the pads", waveform_open(&DSP_CORES[0]))) {
		test_timing();
		test_port();
		test_access();
		test_port_off();
	}
	dsp_reset_assert(&DSP_CORES[0]);
	ati_cli_cpu_mode_leave();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
