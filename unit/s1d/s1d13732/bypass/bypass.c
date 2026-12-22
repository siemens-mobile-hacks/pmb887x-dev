#include <pmb887x.h>

#include "s1d/common/s1d.h"
#include "s1d/s1d13732/common/s1d13732-board.h"
#include "s1d/s1d13732/common/s1d13732-host.h"
#include "test.h"

#ifndef BOARD_GIMMICK_PINS_FPDAT0_DISP_CS1
#error The test samples FPDAT0 through a CPU pin
#endif

#define SLOW_BAUD_RATE 0x3FFU
#define WORD_BITS 16U
#define MAX_WORDS 3U
#define STREAM_16BPP S1D13732_COMMAND_BYPASS_STREAM
#define STREAM_18BPP_LOW 0x5000U
#define STREAM_18BPP_HIGH 0x9000U
#define SD_IF_EN_VALUE (S1D13732_SD_IF_EN_PIN_EN | S1D13732_SD_IF_EN_UNK6)

/* Returns the FPDAT0 level after each bit, the first bit in bit 15. Bit edges move by up to half a bit time. */
static uint16_t send_and_sample(uint16_t word) {
	uint32_t bit_time_ns = 2 * (SLOW_BAUD_RATE + 1) * 1000 / (cpu_get_sys_freq() / 1000000);
	uint16_t levels = 0;
	stopwatch_t start = stopwatch_get();

	DIF_TB = word;
	for (uint32_t bit = 0; bit < WORD_BITS; bit++) {
		while (stopwatch_elapsed_ns(start) < bit * bit_time_ns + bit_time_ns * 2 / 3)
			;
		levels = (levels << 1) | (gpio_get(GPIO_DISP_CS1) ? 1 : 0);
	}
	while ((DIF_CON & DIF_CON_BSY) != 0)
		;
	return levels;
}

static uint16_t sample_command(uint16_t command) {
	s1d13732_host_select(true);
	gpio_set(GPIO_CIF_RS, false);
	uint16_t levels = send_and_sample(command);
	gpio_set(GPIO_CIF_RS, true);
	s1d13732_host_select(false);
	return levels;
}

static void test_single_frames(void) {
	static const struct {
		const char *name;
		uint16_t command;
		uint16_t levels;
	} CASES[] = {
		{ "command byte 01h", S1D13732_COMMAND_BYPASS_COMMAND | 0x010, 0x000F },
		{ "command byte FEh", S1D13732_COMMAND_BYPASS_COMMAND | 0xFE0, 0x0000 },
		{ "data byte 01h", S1D13732_COMMAND_BYPASS_DATA | 0x010, 0x000F },
		{ "data byte FEh", S1D13732_COMMAND_BYPASS_DATA | 0xFE0, 0x0000 },
		{ "register write command", S1D13732_COMMAND_WRITE | 0xFFF, 0x0000 },
	};

	test_category("Single frames");
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++)
		test_eq_u32(CASES[i].name, CASES[i].levels, sample_command(CASES[i].command));
}

static void test_streams(void) {
	static const struct {
		const char *name;
		uint16_t command;
		uint16_t words[MAX_WORDS];
		uint16_t levels[MAX_WORDS];
	} CASES[] = {
		{ "16 bpp: high byte after 8 bits", STREAM_16BPP, { 0x0100, 0, 0 }, { 0x00F0, 0, 0 } },
		{ "16 bpp: low byte after 16 bits", STREAM_16BPP, { 0x0001, 0, 0 }, { 0, 0xF000, 0 } },
		{ "16 bpp: other bits", STREAM_16BPP, { 0xFEFE, 0xFEFE, 0xFEFE }, { 0, 0, 0 } },
		{ "18 bpp: first component after 6 bits", STREAM_18BPP_LOW, { 0x0400, 0, 0 }, { 0x03C0, 0, 0 } },
		{ "18 bpp: second component after 12 bits", STREAM_18BPP_LOW, { 0x0010, 0, 0 }, { 0x000F, 0, 0 } },
		{ "18 bpp: third component crosses words", STREAM_18BPP_LOW, { 0, 0x4000, 0 }, { 0, 0x3C00, 0 } },
		{ "18 bpp: next pixel has no padding", STREAM_18BPP_LOW, { 0, 0x0104, 0 }, { 0, 0x00F3, 0xC000 } },
		{ "18 bpp: other bits", STREAM_18BPP_LOW, { 0xFBEF, 0xBEFB, 0xEFBE }, { 0, 0, 0 } },
		{ "18 bpp in the high bits", STREAM_18BPP_HIGH, { 0xFFFF, 0xFFFF, 0xFFFF }, { 0, 0, 0 } },
	};

	test_category("Pixel streams");
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		uint16_t levels[MAX_WORDS];

		sample_command(CASES[i].command);
		s1d13732_host_select(true);
		for (uint32_t word = 0; word < MAX_WORDS; word++)
			levels[word] = send_and_sample(CASES[i].words[word]);
		s1d13732_host_select(false);
		sample_command(CASES[i].command);
		test_eq_memory(CASES[i].name, CASES[i].levels, levels, sizeof(levels));
	}
}

static void test_output_select(void) {
	test_category("Serial output with the panel selected");
	s1d13732_register_write(S1D13732_SD_IF_EN, 0);
	gpio_set(GPIO_CIF_CS_DISPLAY, false);
	test_eq_u32("register read returns zero", 0, s1d13732_register_read(S1D13732_PRODUCT_INFO));
	s1d13732_register_write(S1D13732_SD_IF_EN, SD_IF_EN_VALUE);
	gpio_set(GPIO_CIF_CS_DISPLAY, true);
	test_eq_u32("register read works again", S1D13732_PRODUCT_ID, s1d13732_register_read(S1D13732_PRODUCT_INFO));
	test_eq_u32("register write was not blocked", SD_IF_EN_VALUE, s1d13732_register_read(S1D13732_SD_IF_EN));
}

static void test_register_access(void) {
	static const uint16_t COMMANDS[] = { STREAM_16BPP, STREAM_18BPP_LOW, STREAM_18BPP_HIGH };

	test_category("Register access after a stream");
	for (uint32_t i = 0; i < ARRAY_SIZE(COMMANDS); i++) {
		s1d13732_register_write(S1D13732_SD_IF_EN, 0);
		sample_command(COMMANDS[i]);
		s1d13732_host_select(true);
		s1d13732_host_send_data(S1D13732_SD_IF_EN);
		s1d13732_host_send_data(0xFFFF);
		s1d13732_host_select(false);
		test_eq_u32("pixels do not reach a register", 0, s1d13732_register_read(S1D13732_SD_IF_EN));
		s1d13732_register_write(S1D13732_SD_IF_EN, SD_IF_EN_VALUE);
		test_eq_u32("register write works", SD_IF_EN_VALUE, s1d13732_register_read(S1D13732_SD_IF_EN));
	}
}

int main(void) {
	test_start("S1D13732 panel bypass");
	s1d_init();
	s1d13732_board_release_fpdat();
	gpio_set(GPIO_CIF_CS_DISPLAY, true);
	s1d13732_register_write(
		S1D13732_MISC_CFG,
		S1D13732_MISC_CFG_POWER_SAVE_MODE | S1D13732_MISC_CFG_BYPASS_INPUT_PUPD_CTRL |
		(S1D13732_BYPASS_MODE_LCD1_PARALLEL << S1D13732_MISC_CFG_LCD_BYPASS_MODE_SHIFT) |
		S1D13732_MISC_CFG_LCD_BYPASS_EN
	);

	DIF_BR = SLOW_BAUD_RATE;
	test_single_frames();
	test_streams();
	s1d13732_host_init();
	test_output_select();
	test_register_access();
	return test_finish();
}
