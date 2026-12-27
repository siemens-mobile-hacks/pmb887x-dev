#include <pmb887x.h>
#include <lcd/PCF8882.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "ati/common/panel-stream.h"
#include "ati/layers/layers.h"
#include "lcd/lcd-controller.h"
#include "test.h"

#define COMMAND_BYTES 4U
#define RAMWR_COMMANDS (PCF8882_RAMWR * 0x01010101U)
#define DATA_WORDS 32U
#define DATA_BYTES (DATA_WORDS * 2U)
#define BUS_BYTES_MAX (DATA_WORDS * 3U)
#define CHANNELS 3U
#define COMPARED_PIXELS 16U
#define CHANNEL_MASK 0x3FU
#define PORT(width, format) \
	(((width) << W218X_CLI_PORT_CNTL_LCD_BUS_WIDTH_SHIFT) | ((format) << W218X_CLI_PORT_CNTL_RGB_FORMAT_SHIFT))
#define BUS_8_LINES 2U
#define BUS_16_LINES 3U
#define FORMAT_RGB565 1U
#define FORMAT_RGB666 4U
#define PORT_BYTES PORT(BUS_8_LINES, FORMAT_RGB565)
#define PORT_RGB666 PORT(BUS_8_LINES, FORMAT_RGB666)
#define PORT_WIDE PORT(BUS_16_LINES, FORMAT_RGB565)
#define REDBLUE W218X_CLI_PORT_CNTL_REDBLUE_SWAP
#define FLIP W218X_CLI_PORT_CNTL_COLOR_MSB_LSB_FLIP

struct transfer {
	const char *name;
	uint32_t port;
};

static bool is_wide_bus(uint32_t port) {
	return (port & W218X_CLI_PORT_CNTL_LCD_BUS_WIDTH) == (BUS_16_LINES << W218X_CLI_PORT_CNTL_LCD_BUS_WIDTH_SHIFT);
}

static uint16_t get_word(uint32_t index) {
	return (uint16_t) (((2 * index + 1) << 8) | (2 * index + 2));
}

static uint32_t reverse_bits(uint32_t value, uint32_t bits) {
	uint32_t reversed = 0;
	for (uint32_t i = 0; i < bits; i++)
		reversed |= ((value >> i) & 1U) << (bits - 1 - i);
	return reversed;
}

static uint32_t expand_channel(uint32_t value) {
	uint32_t channel = value & 0x1FU;
	return (channel << 1) | (channel >> 4);
}

/* The swaps work on a 32-bit memory word. */
static uint16_t get_swapped_word(uint32_t port, uint32_t index) {
	uint16_t word = get_word((port & W218X_CLI_PORT_CNTL_DATA_SWAP_MODE2) ? index ^ 1U : index);
	if (port & W218X_CLI_PORT_CNTL_DATA_SWAP_MODE1)
		return (uint16_t) ((word << 8) | (word >> 8));
	return word;
}

static uint32_t encode_word(uint32_t port, uint16_t word, uint8_t *bytes) {
	bool is_rgb666 = (port & W218X_CLI_PORT_CNTL_RGB_FORMAT) ==
		(FORMAT_RGB666 << W218X_CLI_PORT_CNTL_RGB_FORMAT_SHIFT);
	uint32_t red_bits = is_rgb666 ? 6 : 5;
	uint32_t red = is_rgb666 ? expand_channel(word >> 10) : word >> 11;
	uint32_t green = is_rgb666 ? expand_channel(word >> 5) : (word >> 5) & CHANNEL_MASK;
	uint32_t blue = is_rgb666 ? expand_channel(word) : word & 0x1FU;
	if (port & FLIP) {
		red = reverse_bits(red, red_bits);
		green = reverse_bits(green, 6);
		blue = reverse_bits(blue, red_bits);
	}
	uint32_t first = (port & REDBLUE) ? blue : red;
	uint32_t last = (port & REDBLUE) ? red : blue;
	if (is_rgb666) {
		bytes[0] = first;
		bytes[1] = green;
		bytes[2] = last;
		return 3;
	}
	uint32_t pixel = (first << 11) | (green << 5) | last;
	if (is_wide_bus(port)) {
		bytes[0] = pixel & 0xFFU;
		return 1;
	}
	bytes[0] = pixel >> 8;
	bytes[1] = pixel & 0xFFU;
	return 2;
}

static struct lcd_color get_sent_color(const void *context, uint32_t x, uint32_t _y __attribute__((unused))) {
	const struct transfer *transfer = context;
	uint8_t bytes[BUS_BYTES_MAX];
	uint32_t size = 0;
	if (transfer->port & W218X_CLI_PORT_CNTL_SOFTWARE_PACK_DATA) {
		for (uint32_t i = 0; i < COMMAND_BYTES; i++)
			bytes[size++] = PCF8882_RAMWR;
	}
	for (uint32_t i = 0; i < DATA_WORDS && size + CHANNELS <= sizeof(bytes); i++)
		size += encode_word(transfer->port, get_swapped_word(transfer->port, i), &bytes[size]);
	const uint8_t *pixel = &bytes[x * CHANNELS];
	return (struct lcd_color) {
		.red = (pixel[0] & CHANNEL_MASK) << 2,
		.green = (pixel[1] & CHANNEL_MASK) << 2,
		.blue = (pixel[2] & CHANNEL_MASK) << 2,
	};
}

static bool send(const struct lcd_controller *lcd, uint32_t port, uint32_t commands) {
	struct lcd_color black[COMPARED_PIXELS] = { 0 };
	bool is_ready = lcd->set_window(0, ATI_BOARD_PANEL_WIDTH - 1, 0, 0) && lcd->write_pixels(black, ARRAY_SIZE(black));
	ati_cli_cpu_mode_enter(0);
	ati_mm_write(W218X_CLI_PORT_CNTL, port);
	ati_cli_hold_pads(BIT(ATI_LCD_PAD_GCLK) | BIT(ATI_LCD_PAD_LCDD16));
	ati_write32(ATI_CLI_BUFFER, commands);
	for (uint32_t i = 0; i < DATA_WORDS; i += 2)
		ati_write32(ATI_CLI_BUFFER + COMMAND_BYTES + i * 2, get_word(i) | ((uint32_t) get_word(i + 1) << 16));
	bool is_sent = ati_cli_transfer(COMMAND_BYTES, DATA_BYTES);
	ati_cli_cpu_mode_leave();
	test_watchdog_reset();
	return is_ready && is_sent;
}

static uint32_t count_wrong_pixels(const struct lcd_controller *lcd, const struct transfer *transfer, uint32_t count) {
	const struct ati_panel_span span = { .count = count };
	return ati_panel_count_mismatches(lcd, &span, 1, get_sent_color, transfer);
}

static void test_data(const struct lcd_controller *lcd) {
	test_category("Data bytes on the panel bus");
	static const struct transfer TRANSFERS[] = {
		{ "words go high byte first", PORT_BYTES },
		{ "DATA_SWAP_MODE1 swaps the bytes of a halfword", PORT_BYTES | W218X_CLI_PORT_CNTL_DATA_SWAP_MODE1 },
		{ "DATA_SWAP_MODE2 swaps the halfwords", PORT_BYTES | W218X_CLI_PORT_CNTL_DATA_SWAP_MODE2 },
		{ "REDBLUE_SWAP exchanges the channels of RGB565", PORT_BYTES | REDBLUE },
		{ "COLOR_MSB_LSB_FLIP reverses the bits of a channel", PORT_BYTES | FLIP },
		{ "REDBLUE_SWAP and COLOR_MSB_LSB_FLIP", PORT_BYTES | REDBLUE | FLIP },
		{ "SOFTWARE_PACK_DATA takes the data from CLI_OFFSET", PORT_BYTES | W218X_CLI_PORT_CNTL_SOFTWARE_PACK_DATA },
		{ "RGB_FORMAT 4", PORT_RGB666 },
		{ "RGB_FORMAT 4 with DATA_SWAP_MODE1", PORT_RGB666 | W218X_CLI_PORT_CNTL_DATA_SWAP_MODE1 },
		{ "RGB_FORMAT 4 with DATA_SWAP_MODE2", PORT_RGB666 | W218X_CLI_PORT_CNTL_DATA_SWAP_MODE2 },
		{ "RGB_FORMAT 4 with REDBLUE_SWAP", PORT_RGB666 | REDBLUE },
		{ "RGB_FORMAT 4 with COLOR_MSB_LSB_FLIP", PORT_RGB666 | FLIP },
		{ "LCD_BUS_WIDTH 3 puts the low bytes on LCDD15:8", PORT_WIDE },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(TRANSFERS); i++) {
		const struct transfer *transfer = &TRANSFERS[i];
		uint32_t pixels = is_wide_bus(transfer->port) ? DATA_WORDS / CHANNELS : COMPARED_PIXELS;
		bool is_sent = send(lcd, transfer->port, RAMWR_COMMANDS);
		test_check(transfer->name, is_sent && count_wrong_pixels(lcd, transfer, pixels) == 0);
	}
}

/* The panel writes the data only when RAMWR is the last of the four command bytes. */
static void test_commands(const struct lcd_controller *lcd) {
	test_category("Command bytes on the panel bus");
	static const struct {
		const char *name;
		uint32_t port;
		uint32_t last_byte;
	} CASES[] = {
		{ "commands go in the memory order", PORT_BYTES, 3 },
		{ "COMMAND_SWAP_MODE1 swaps the bytes of a halfword", PORT_BYTES | W218X_CLI_PORT_CNTL_COMMAND_SWAP_MODE1, 2 },
		{ "COMMAND_SWAP_MODE2 swaps the halfwords", PORT_BYTES | W218X_CLI_PORT_CNTL_COMMAND_SWAP_MODE2, 1 },
	};
	static const struct transfer DATA = { .port = PORT_BYTES };
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		uint32_t written = 0;
		bool is_read = true;
		for (uint32_t byte = 0; byte < COMMAND_BYTES; byte++) {
			struct lcd_color first = { 0 };
			is_read &= send(lcd, CASES[i].port, PCF8882_RAMWR << (byte * 8)) && lcd->set_window(1, 1, 0, 0) &&
				lcd->read_pixels(&first, 1);
			if (first.red + first.green + first.blue != 0)
				written |= BIT(byte);
		}
		test_check("the pixels are read back", is_read);
		test_eq_u32(CASES[i].name, BIT(CASES[i].last_byte), written);
	}
	bool is_sent = send(lcd, PORT_BYTES, RAMWR_COMMANDS);
	test_check("the panel still takes the plain transfer", is_sent &&
		count_wrong_pixels(lcd, &DATA, COMPARED_PIXELS) == 0);
}

int main(void) {
	test_start("ATI W218x CLI byte order");
	const struct lcd_controller *lcd = ati_panel_open();
	if (lcd == NULL)
		return test_finish();
	test_data(lcd);
	test_commands(lcd);
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
