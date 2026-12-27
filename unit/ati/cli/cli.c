#include <pmb887x.h>

#include "ati/common/ati.h"
#include "test.h"

#define CLI_PORT_COMMAND \
	((2U << W218X_CLI_PORT_CNTL_LCD_BUS_WIDTH_SHIFT) | (4U << W218X_CLI_PORT_CNTL_RGB_FORMAT_SHIFT))
#define CLI_TFT_PORT (W218X_TFT_CLI_CNTL_CHIP_SELECT_DCLK | W218X_TFT_CLI_CNTL_NATIVE_666)
#define CLI_COUNT_1_FLAGS \
	(W218X_CLI_COMMAND_LENGTH_UNK22 | W218X_CLI_COMMAND_LENGTH_UNK29 | W218X_CLI_COMMAND_LENGTH_UNK31)
/* Short transfers jitter by about 100 us in completion time, so the byte time comes from long transfers. */
#define CLI_SHORT_BYTES 4096U
#define CLI_LONG_BYTES 16384U
#define CLI_NS_PER_BYTE 245U
#define CLI_LONGEST_TIMEOUT_US 100000U

static uint32_t reset_port_cntl;
static uint32_t reset_tft_cli_cntl;

static void test_status_register(void) {
	test_category("GEN_INT_STATUS");
	ati_mm_write(W218X_GEN_INT_STATUS, UINT32_MAX);
	test_eq_u32("writing ones does not clear the PM4 idle level", W218X_GEN_INT_STATUS_PM4_IDLE_INT_STAT,
		ati_mm_read(W218X_GEN_INT_STATUS));
}

static void test_transfer_completion(void) {
	test_category("CLI transfer completion");
	for (uint32_t i = 0; i < 64; i++)
		ati_write32(ATI_SRAM_BASE + i * 4, 0x55AA0000 | i);
	ati_mm_write(W218X_CLI_CNTL, ati_mm_read(W218X_CLI_CNTL) | W218X_CLI_CNTL_EN_CLI);

	uint32_t us = 0;
	test_check("2 command bytes complete", ati_cli_execute(2, 0, &us));
	test_eq_u32("TRIGGER_CLI reads back as 0", 0, ati_mm_read(W218X_CLI_OFFSET) & W218X_CLI_OFFSET_TRIGGER_CLI);
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_CLI_ACTIVE_STAT);
	test_eq_u32("writing 1 clears CLI_ACTIVE", 0,
		ati_mm_read(W218X_GEN_INT_STATUS) & W218X_GEN_INT_STATUS_CLI_ACTIVE_STAT);
	test_check("2 command + 2 data bytes complete", ati_cli_execute(2, 2, &us));
	test_check("16 data bytes complete", ati_cli_execute(0, 16, &us));
}

static void test_reset(void) {
	test_category("CLI reset");
	uint32_t cli_cntl = ati_mm_read(W218X_CLI_CNTL);
	test_eq_u32("RESET_CLI is 1 after the chip reset", W218X_CLI_CNTL_RESET_CLI, cli_cntl & W218X_CLI_CNTL_RESET_CLI);
	uint32_t us = 0;
	ati_mm_write(W218X_CLI_CNTL, cli_cntl & ~W218X_CLI_CNTL_RESET_CLI);
	test_check("RESET_CLI = 0 holds the CLI: 2 command bytes never complete", !ati_cli_execute(2, 0, &us));
	ati_mm_write(W218X_CLI_CNTL, cli_cntl);
	test_check("RESET_CLI = 1 releases the CLI: 2 command bytes complete", ati_cli_execute(2, 0, &us));
}

static void test_transfer_time(void) {
	test_category("CLI transfer time");
	uint32_t short_us = 0;
	uint32_t long_us = 0;
	test_check("4096 data bytes complete", ati_cli_execute(0, CLI_SHORT_BYTES, &short_us));
	test_check("16384 data bytes complete", ati_cli_execute(0, CLI_LONG_BYTES, &long_us));
	uint32_t ns_per_byte = (long_us - short_us) * 1000 / (CLI_LONG_BYTES - CLI_SHORT_BYTES);
	uint32_t start_us = short_us - CLI_SHORT_BYTES * ns_per_byte / 1000;
	printf("# 4096 bytes: %lu us, 16384 bytes: %lu us, %lu ns per byte, %lu us start latency\n", short_us, long_us,
		ns_per_byte, start_us);
	test_check("a data byte takes 245 ns +- 15% at the reset clock",
		test_u32_in_interval(ns_per_byte, CLI_NS_PER_BYTE * 85 / 100, CLI_NS_PER_BYTE * 115 / 100));
}

static void test_incomplete_transfers(void) {
	test_category("CLI transfers that never complete");
	uint32_t us = 0;
	test_check("an odd data count never completes", !ati_cli_execute(0, 3, &us));
	test_check("an odd command count never completes", !ati_cli_execute(1, 0, &us));
	test_check("an empty transfer never completes", !ati_cli_execute(0, 0, &us));
}

static bool cli_send_byte(uint32_t command_length) {
	ati_write32(ATI_CLI_BUFFER, 0);
	ati_mm_write(W218X_CLI_PORT_CNTL, CLI_PORT_COMMAND);
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_CLI_ACTIVE_STAT);
	ati_mm_write(W218X_CLI_COMMAND_LENGTH, command_length);
	ati_mm_write(W218X_CLI_DATA_LENGTH, 0);
	ati_mm_write(W218X_CLI_OFFSET, ATI_CLI_BUFFER | W218X_CLI_OFFSET_TRIGGER_CLI);
	return ati_cli_wait_complete(stopwatch_get());
}

static void cli_port_configure(void) {
	ati_mm_write(W218X_CLI_CNTL, W218X_CLI_CNTL_EN_CLI);
	ati_mm_write(W218X_CLI_CNTL, W218X_CLI_CNTL_EN_CLI | W218X_CLI_CNTL_RESET_CLI);
	ati_mm_write(W218X_TFT_CLI_CNTL, reset_tft_cli_cntl | CLI_TFT_PORT);
}

static void test_port_byte_time(void) {
	test_category("CLI byte time, LCD_BUS_WIDTH and RGB_FORMAT");
	static const struct cli_byte_time {
		uint32_t bus_width;
		uint32_t rgb_format;
		bool bit25;
		uint32_t ns_per_byte;
	} CASES[] = {
		{ 3, 0, true, 250 },
		{ 3, 0, false, 250 },
		{ 2, 0, true, 360 },
		{ 3, 4, true, 360 },
		{ 1, 0, true, 565 },
		{ 2, 4, false, 720 },
	};
	cli_port_configure();
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		uint32_t short_us = 0;
		uint32_t long_us = 0;
		uint32_t port = (CASES[i].bus_width << W218X_CLI_PORT_CNTL_LCD_BUS_WIDTH_SHIFT) |
			(CASES[i].rgb_format << W218X_CLI_PORT_CNTL_RGB_FORMAT_SHIFT) |
			(CASES[i].bit25 ? W218X_CLI_PORT_CNTL_UNK25 : 0);
		ati_mm_write(W218X_CLI_PORT_CNTL, port);
		bool done = ati_cli_execute(0, CLI_SHORT_BYTES, &short_us) && ati_cli_execute(0, CLI_LONG_BYTES, &long_us);
		uint32_t ns_per_byte = (long_us - short_us) * 1000 / (CLI_LONG_BYTES - CLI_SHORT_BYTES);
		printf("# LCD_BUS_WIDTH %lu, RGB_FORMAT %lu, bit 25 %u: %lu ns per byte, expected %lu\n", CASES[i].bus_width,
			CASES[i].rgb_format, CASES[i].bit25, ns_per_byte, CASES[i].ns_per_byte);
		test_check("byte time follows LCD_BUS_WIDTH and RGB_FORMAT; bit 25 has no effect (+- 10%)", done &&
			test_u32_in_interval(ns_per_byte, CASES[i].ns_per_byte * 90 / 100, CASES[i].ns_per_byte * 110 / 100));
	}
	ati_mm_write(W218X_CLI_PORT_CNTL, reset_port_cntl);
}

static void test_single_byte_transfers(void) {
	test_category("CLI single-byte transfers");
	cli_port_configure();
	test_check("count 1 with bits 22, 29 and 31 sends one byte", cli_send_byte(CLI_COUNT_1_FLAGS | 1));
	test_check("count 1 with bit 22 completes", cli_send_byte(W218X_CLI_COMMAND_LENGTH_UNK22 | 1));
	test_check("count 1 with bit 31 completes", cli_send_byte(W218X_CLI_COMMAND_LENGTH_UNK31 | 1));
	test_check("count 1 with bit 29 completes", cli_send_byte(W218X_CLI_COMMAND_LENGTH_UNK29 | 1));
	uint32_t reset_port_us = 0;
	uint32_t plain_us = 0;
	uint32_t data_bit_us = 0;
	uint32_t command_bit_us = 0;
	ati_mm_write(W218X_CLI_CNTL, W218X_CLI_CNTL_EN_CLI);
	ati_mm_write(W218X_TFT_CLI_CNTL, reset_tft_cli_cntl);
	ati_mm_write(W218X_CLI_PORT_CNTL, reset_port_cntl);
	ati_mm_write(W218X_CLI_CNTL, W218X_CLI_CNTL_EN_CLI | W218X_CLI_CNTL_RESET_CLI);
	test_check("4096 data bytes complete with the reset port setting",
		ati_cli_execute(0, CLI_SHORT_BYTES, &reset_port_us));
	ati_mm_write(W218X_CLI_PORT_CNTL, CLI_PORT_COMMAND);
	test_check("4096 data bytes complete with LCD_BUS_WIDTH 2 and RGB_FORMAT 4",
		ati_cli_execute(0, CLI_SHORT_BYTES, &plain_us));
	test_check("4096 data bytes with DATA_LENGTH bit 22 complete",
		ati_cli_execute(0, W218X_CLI_DATA_LENGTH_UNK22 | CLI_SHORT_BYTES, &data_bit_us));
	test_check("4096 data bytes with COMMAND_LENGTH bit 22 complete",
		ati_cli_execute(W218X_CLI_COMMAND_LENGTH_UNK22, CLI_SHORT_BYTES, &command_bit_us));
	printf("# 4096 data bytes: %lu us reset port, %lu us with LCD_BUS_WIDTH 2 and RGB_FORMAT 4, "
		"%lu us with DATA_LENGTH bit 22, %lu us with COMMAND_LENGTH bit 22\n",
		reset_port_us, plain_us, data_bit_us, command_bit_us);
	test_check("LCD_BUS_WIDTH 2 and RGB_FORMAT 4 make the transfer at least 2.5 times slower",
		plain_us * 2 > reset_port_us * 5);
	test_check("bit 22 does not change the byte time (+- 5%)",
		test_u32_in_interval(data_bit_us, plain_us * 95 / 100, plain_us * 105 / 100) &&
			test_u32_in_interval(command_bit_us, plain_us * 95 / 100, plain_us * 105 / 100));
	cli_port_configure();
	test_check("an odd data count never completes, even with DATA_LENGTH bit 22",
		!ati_cli_execute(0, W218X_CLI_DATA_LENGTH_UNK22 | (CLI_SHORT_BYTES + 1), &plain_us));
}

static uint32_t measure_transfer(uint32_t bytes) {
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_CLI_ACTIVE_STAT);
	stopwatch_t started = stopwatch_get();
	ati_cli_start(0, bytes);
	while ((ati_mm_read(W218X_GEN_INT_STATUS) & W218X_GEN_INT_STATUS_CLI_ACTIVE_STAT) == 0) {
		if (stopwatch_elapsed_us(started) > CLI_LONGEST_TIMEOUT_US)
			return 0;
		test_watchdog_serve();
	}
	return stopwatch_elapsed_us(started);
}

static void test_longest_transfer(void) {
	test_category("Longest CLI transfer");
	uint32_t longest = W218X_CLI_DATA_LENGTH_DATA_LENGTH - 1;
	uint32_t expected_us = longest / 1000 * CLI_NS_PER_BYTE;
	uint32_t longest_us = measure_transfer(longest);
	uint32_t wrapped_us = measure_transfer(longest + 4);
	printf("# %lu bytes: %lu us, %lu bytes: %lu us\n", longest, longest_us, longest + 4, wrapped_us);
	test_check("0x3FFFE bytes take their whole time (+- 5%)",
		test_u32_in_interval(longest_us, expected_us * 95 / 100, expected_us * 105 / 100));
	test_check("0x40002 bytes are sent as 2", wrapped_us != 0 && wrapped_us < CLI_SHORT_BYTES * CLI_NS_PER_BYTE / 1000);
}

static void test_camera_trigger(void) {
	test_category("VIP_TRIGGER");
	uint32_t port = ati_mm_read(W218X_CLI_PORT_CNTL);
	uint32_t us = 0;
	ati_mm_write(W218X_CLI_PORT_CNTL, port | W218X_CLI_PORT_CNTL_VIP_TRIGGER);
	test_check("a transfer started with TRIGGER_CLI does not complete", !ati_cli_execute(0, 16, &us));
	ati_mm_write(W218X_CLI_PORT_CNTL, port);
	test_check("without the bit the next one does", ati_cli_execute(0, 16, &us));
}

int main(void) {
	test_start("ATI W218x CLI port");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	reset_port_cntl = ati_mm_read(W218X_CLI_PORT_CNTL);
	reset_tft_cli_cntl = ati_mm_read(W218X_TFT_CLI_CNTL);
	test_status_register();
	test_transfer_completion();
	test_reset();
	test_transfer_time();
	test_longest_transfer();
	test_camera_trigger();
	test_incomplete_transfers();
	test_port_byte_time();
	test_single_byte_transfers();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
