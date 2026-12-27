#include <gen/peripheral/gpu/W218X_SD.h>
#include <pmb887x.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "test.h"

#define SD_WINDOW 0x00202000U
#define SD_MOVED_WINDOW 0x00302000U
#define SD_WINDOW_OFFSET 0x2000U
#define SD_WINDOW_LAST 0x3FFFU
#define SD_CORE_SIZE 0x200U
#define SD_VERSION 4U
#define SD_INVALID_VALUE 0xE1E1C3C3U
#define SRAM_VALUE 0x5A5A1234U
#define SRAM_BEHIND_WINDOW (ATI_SRAM_BASE + SD_WINDOW_OFFSET)
#define EVENTS_MASKED 0xFFFFU
#define INFO2_ERRORS GENMASK(6, 0)
#define DETECT_AT_ONCE 0xFU
#define COMMAND_CLOCKS 56U
#define TIMEOUT_CLOCKS 704U
#define DIV_64 0x10U
#define DIV_512 0x80U
#define DIV_INVALID 0x03U
#define SLOW_SCLK_DIVIDER 16U
#define POLL_US 50U
/* Measured: the phase of the SD clock moves the end of a command by up to 8 clocks. */
#define PHASE_CLOCKS 8U
/* Measured: 129 to 295 ms, the delay drifts smoothly and does not follow a clock of the chip. */
#define DAT3_DETECT_MIN_US 100000U
#define DAT3_DETECT_MAX_US 1000000U
#define SETTLE_US 3000U
#define GIVE_UP_US 150000U
#define DAT0_LOW (W218X_MMREG_914_DAT0_PULL_DOWN0 | W218X_MMREG_914_DAT0_PULL_DOWN4)
#define PINS_LOW ( \
	DAT0_LOW | W218X_MMREG_914_DAT3_PULL_DOWN | W218X_MMREG_914_CMD_PULL_DOWN | W218X_MMREG_914_CD_WP_PULL_DOWN)
#define PINS_HIGH (W218X_MMREG_914_DAT0_PULL_UP | W218X_MMREG_914_CMD_PULL_UP)
#define CARD_EVENTS ( \
	W218X_SD_INFO1_CD_REMOVED | W218X_SD_INFO1_CD_INSERTED | \
	W218X_SD_INFO1_DAT3_REMOVED | W218X_SD_INFO1_DAT3_INSERTED)
#define PIN_LEVELS (W218X_SD_INFO1_CD | W218X_SD_INFO1_WP | W218X_SD_INFO1_DAT3)

enum sd_command {
	SD_GO_IDLE_STATE = 0,
	SD_ALL_SEND_CID = 2,
	SD_SEND_IF_COND = 8,
	SD_SEND_CSD = 9,
	SD_SEND_STATUS = 13,
	SD_READ_SINGLE_BLOCK = 17,
	SD_WRITE_BLOCK = 24,
	SD_APP_OP_COND = 41,
};

enum sd_command_type {
	SD_TYPE_COMMAND = 0,
	SD_TYPE_APPLICATION = 1,
};

enum sd_command_mode {
	SD_MODE_BY_INDEX = 0,
	SD_MODE_NO_RESPONSE = 3,
};

struct command_result {
	uint32_t elapsed_us;
	uint32_t info1;
	uint32_t errors;
	uint32_t timeout_details;
};

static uint32_t sd_read(uint32_t offset) {
	return ati_read(SD_WINDOW + offset);
}

static void sd_write(uint32_t offset, uint32_t value) {
	ati_write32(SD_WINDOW + offset, value);
}

static void clear_events(void) {
	sd_write(W218X_SD_INFO1, 0);
	sd_write(W218X_SD_INFO2, 0);
}

static void set_pins(uint32_t pulls) {
	ati_mm_write(W218X_MMREG_914, pulls);
	stopwatch_usleep_wd(SETTLE_US);
	clear_events();
}

static void reset_core(void) {
	ati_mm_update(W218X_RBBM_SOFT_RESET, 0, W218X_RBBM_SOFT_RESET_SOFT_RESET_SD);
	ati_mm_update(W218X_RBBM_SOFT_RESET, W218X_RBBM_SOFT_RESET_SOFT_RESET_SD, 0);
	sd_write(W218X_SD_SOFT_RST, W218X_SD_SOFT_RST_SDRST);
	sd_write(W218X_SD_OPTION, DETECT_AT_ONCE << W218X_SD_OPTION_DETECT_TIME_SHIFT);
	sd_write(W218X_SD_CLK_CTRL, W218X_SD_CLK_CTRL_SCLKEN);
}

static struct command_result execute_command(uint32_t command, uint32_t divider) {
	sd_write(W218X_SD_CLK_CTRL, W218X_SD_CLK_CTRL_SCLKEN | divider);
	clear_events();
	struct command_result result = { 0 };
	stopwatch_t started = stopwatch_get();
	sd_write(W218X_SD_CMD, command);
	do {
		result.elapsed_us = stopwatch_elapsed_us(started);
		result.info1 = sd_read(W218X_SD_INFO1);
	} while (!(result.info1 & W218X_SD_INFO1_RESPONSE_END) && result.elapsed_us < GIVE_UP_US);
	result.errors = sd_read(W218X_SD_INFO2) & INFO2_ERRORS;
	result.timeout_details = sd_read(W218X_SD_ERR_STS2);
	test_watchdog_serve();
	return result;
}

static uint32_t clocks_to_us(uint32_t clocks, uint32_t divider) {
	return clocks * divider * 1000 / ATI_BOARD_REFERENCE_KHZ;
}

static void check_duration(const char *name, uint32_t clocks, uint32_t divider, uint32_t actual_us) {
	uint32_t expected_us = clocks_to_us(clocks, divider);
	uint32_t tolerance_us = POLL_US + clocks_to_us(PHASE_CLOCKS, divider) + expected_us / 500;
	printf("# %s: %lu us, expected %lu +- %lu us\n", name, actual_us, expected_us, tolerance_us);
	test_check(name, actual_us + tolerance_us >= expected_us && actual_us <= expected_us + tolerance_us);
}

static void test_window(void) {
	test_category("Register window");
	test_eq_u32("the core is off after reset", W218X_SD_STATUS_SD_DISABLE,
		ati_mm_read(W218X_SD_STATUS) & W218X_SD_STATUS_SD_DISABLE);
	test_eq_u32("the window reads a constant while the core is off", SD_INVALID_VALUE, sd_read(W218X_SD_VERSION));
	ati_mm_update(W218X_SD_STATUS, W218X_SD_STATUS_SD_DISABLE, 0);
	test_eq_u32("the core answers at 0x202000", SD_VERSION, sd_read(W218X_SD_VERSION));
	test_eq_u32("an access inside the core reports no error", 0,
		ati_mm_read(W218X_SD_STATUS) & W218X_SD_STATUS_ERR_ADDR_OUT_OF_RANGE);
	test_eq_u32("the window past the core reads a constant", SD_INVALID_VALUE, sd_read(SD_CORE_SIZE));
	test_eq_u32("and sets ERR_ADDR_OUT_OF_RANGE", W218X_SD_STATUS_ERR_ADDR_OUT_OF_RANGE,
		ati_mm_read(W218X_SD_STATUS) & W218X_SD_STATUS_ERR_ADDR_OUT_OF_RANGE);

	ati_write32(SRAM_BEHIND_WINDOW, SRAM_VALUE);
	ati_mm_update(W218X_MC_EXT_BLK_CNTL, W218X_MC_EXT_BLK_CNTL_MEM_ENHIO_ENABLE, 0);
	test_eq_u32("a closed window shows the SRAM", SRAM_VALUE, sd_read(0));
	ati_mm_update(W218X_MC_EXT_BLK_CNTL, 0, W218X_MC_EXT_BLK_CNTL_MEM_ENHIO_ENABLE);

	uint32_t location = ati_mm_read(W218X_MC_ENHIO_MEM_LOCATION);
	uint32_t start = SD_MOVED_WINDOW - SD_WINDOW_OFFSET;
	uint32_t last = start + SD_WINDOW_LAST;
	ati_mm_write(W218X_MC_ENHIO_MEM_LOCATION, ((start >> 8) << W218X_MC_ENHIO_MEM_LOCATION_MC_ENHIO_MEM_START_SHIFT) |
		((last >> 8) << W218X_MC_ENHIO_MEM_LOCATION_MC_ENHIO_MEM_TOP_SHIFT));
	test_eq_u32("MC_ENHIO_MEM_LOCATION moves the window", SD_VERSION, ati_read(SD_MOVED_WINDOW + W218X_SD_VERSION));
	test_eq_u32("the old place shows the SRAM", SRAM_VALUE, sd_read(0));
	ati_mm_write(W218X_MC_ENHIO_MEM_LOCATION, location);
	test_eq_u32("the window is back", SD_VERSION, sd_read(W218X_SD_VERSION));
}

static void test_resets(void) {
	test_category("Resets");
	uint32_t argument = 0x1234;
	sd_write(W218X_SD_ARG0, argument);
	ati_mm_update(W218X_SD_STATUS, 0, W218X_SD_STATUS_SD_DISABLE);
	ati_mm_update(W218X_SD_STATUS, W218X_SD_STATUS_SD_DISABLE, 0);
	test_eq_u32("SD_DISABLE keeps the registers", argument, sd_read(W218X_SD_ARG0));
	sd_write(W218X_SD_SOFT_RST, 0);
	sd_write(W218X_SD_SOFT_RST, W218X_SD_SOFT_RST_SDRST);
	test_eq_u32("SOFT_RST keeps the registers", argument, sd_read(W218X_SD_ARG0));
	ati_mm_update(W218X_RBBM_SOFT_RESET, 0, W218X_RBBM_SOFT_RESET_SOFT_RESET_SD);
	ati_mm_update(W218X_RBBM_SOFT_RESET, W218X_RBBM_SOFT_RESET_SOFT_RESET_SD, 0);
	test_eq_u32("SOFT_RESET_SD clears ARG0", 0, sd_read(W218X_SD_ARG0));
	test_eq_u32("PORTSEL after reset", 0x100, sd_read(W218X_SD_PORTSEL));
	test_eq_u32("INFO1_MASK after reset", 0x31D, sd_read(W218X_SD_INFO1_MASK));
	test_eq_u32("INFO2_MASK after reset", 0x837F, sd_read(W218X_SD_INFO2_MASK));
	test_eq_u32("CLK_CTRL after reset", 0x20, sd_read(W218X_SD_CLK_CTRL));
	test_eq_u32("SIZE after reset", 0x200, sd_read(W218X_SD_SIZE));
	test_eq_u32("OPTION after reset", 0x40EE, sd_read(W218X_SD_OPTION));
	test_eq_u32("ERR_STS1 after reset", 0x2000, sd_read(W218X_SD_ERR_STS1));
	test_eq_u32("SDIO_INFO1_MASK after reset", 0xC007, sd_read(W218X_SD_SDIO_INFO1_MASK));
	test_eq_u32("SOFT_RST after reset", 0, sd_read(W218X_SD_SOFT_RST));
}

static void test_pins(void) {
	test_category("Card pins");
	uint32_t status_mask = W218X_SD_STATUS_WRITE_PROT_CARD_0 | W218X_SD_STATUS_CARD_DETECTED_TO_SDC0CD_PIN;
	reset_core();
	set_pins(PINS_HIGH);
	test_eq_u32("high pins in INFO1", W218X_SD_INFO1_DAT3, sd_read(W218X_SD_INFO1) & PIN_LEVELS);
	test_eq_u32("high DAT0 in INFO2", W218X_SD_INFO2_DAT0, sd_read(W218X_SD_INFO2) & W218X_SD_INFO2_DAT0);
	test_eq_u32("high pins in SD_STATUS", W218X_SD_STATUS_WRITE_PROT_CARD_0,
		ati_mm_read(W218X_SD_STATUS) & status_mask);

	ati_mm_write(W218X_MMREG_914, PINS_LOW);
	stopwatch_usleep_wd(SETTLE_US);
	test_eq_u32("falling pins are a card inserted at CD and removed at DAT3",
		W218X_SD_INFO1_CD_INSERTED | W218X_SD_INFO1_DAT3_REMOVED, sd_read(W218X_SD_INFO1) & CARD_EVENTS);
	test_eq_u32("low pins in INFO1", W218X_SD_INFO1_CD | W218X_SD_INFO1_WP, sd_read(W218X_SD_INFO1) & PIN_LEVELS);
	test_eq_u32("low DAT0 in INFO2", 0, sd_read(W218X_SD_INFO2) & W218X_SD_INFO2_DAT0);
	test_eq_u32("low pins in SD_STATUS", W218X_SD_STATUS_CARD_DETECTED_TO_SDC0CD_PIN,
		ati_mm_read(W218X_SD_STATUS) & status_mask);
	clear_events();
	test_eq_u32("writing 0 clears the events and keeps the levels", W218X_SD_INFO1_CD | W218X_SD_INFO1_WP,
		sd_read(W218X_SD_INFO1) & (CARD_EVENTS | PIN_LEVELS));

	ati_mm_write(W218X_MMREG_914, PINS_HIGH);
	stopwatch_usleep_wd(SETTLE_US);
	test_eq_u32("rising pins are a card removed at CD and inserted at DAT3",
		W218X_SD_INFO1_CD_REMOVED | W218X_SD_INFO1_DAT3_INSERTED, sd_read(W218X_SD_INFO1) & CARD_EVENTS);

	set_pins(PINS_HIGH);
	sd_write(W218X_SD_CLK_CTRL, 0);
	ati_mm_write(W218X_MMREG_914, PINS_LOW);
	stopwatch_usleep_wd(SETTLE_US);
	test_eq_u32("without SCLKEN DAT0 keeps its last level", W218X_SD_INFO2_DAT0,
		sd_read(W218X_SD_INFO2) & W218X_SD_INFO2_DAT0);
	sd_write(W218X_SD_CLK_CTRL, W218X_SD_CLK_CTRL_SCLKEN);
	test_eq_u32("with SCLKEN it follows the pin", 0, sd_read(W218X_SD_INFO2) & W218X_SD_INFO2_DAT0);

	set_pins(PINS_HIGH);
	ati_mm_update(W218X_SD_DEBUG, 0, W218X_SD_DEBUG_DIS_CDpin_DETECTION);
	ati_mm_write(W218X_MMREG_914, PINS_LOW);
	stopwatch_usleep_wd(SETTLE_US);
	test_eq_u32("DIS_CDpin_DETECTION hides the card from SD_STATUS", 0,
		ati_mm_read(W218X_SD_STATUS) & W218X_SD_STATUS_CARD_DETECTED_TO_SDC0CD_PIN);
	test_eq_u32("INFO1 still sees it", W218X_SD_INFO1_CD | W218X_SD_INFO1_CD_INSERTED,
		sd_read(W218X_SD_INFO1) & (W218X_SD_INFO1_CD | W218X_SD_INFO1_CD_INSERTED));
	ati_mm_update(W218X_SD_DEBUG, W218X_SD_DEBUG_DIS_CDpin_DETECTION, 0);
}

static uint32_t get_pin_levels(void) {
	uint32_t info1 = sd_read(W218X_SD_INFO1);
	uint32_t levels = (info1 & (W218X_SD_INFO1_CD | W218X_SD_INFO1_WP)) ^ (W218X_SD_INFO1_CD | W218X_SD_INFO1_WP);
	return levels | (info1 & W218X_SD_INFO1_DAT3);
}

static void test_pulls(void) {
	test_category("Pulls of the pins");
	static const struct {
		const char *name;
		uint32_t pulls;
		uint32_t pins;
		bool after_low;
		bool after_high;
	} CASES[] = {
		{ "CD_WP_PULL 0 pulls up", W218X_MMREG_914_CD_WP_PULL_UP, W218X_SD_INFO1_CD | W218X_SD_INFO1_WP, true, true },
		{ "CD_WP_PULL 1 keeps", W218X_MMREG_914_CD_WP_PULL_KEEP_1, W218X_SD_INFO1_CD | W218X_SD_INFO1_WP, false, true },
		{ "CD_WP_PULL 2 keeps", W218X_MMREG_914_CD_WP_PULL_KEEP_2, W218X_SD_INFO1_CD | W218X_SD_INFO1_WP, false, true },
		{ "CD_WP_PULL 3 pulls down", W218X_MMREG_914_CD_WP_PULL_DOWN, W218X_SD_INFO1_CD | W218X_SD_INFO1_WP,
			false, false },
		{ "DAT3 is pulled up", 0, W218X_SD_INFO1_DAT3, true, true },
		{ "DAT3_KEEP keeps", W218X_MMREG_914_DAT3_KEEP, W218X_SD_INFO1_DAT3, false, true },
		{ "DAT3_PULL_DOWN pulls down", W218X_MMREG_914_DAT3_PULL_DOWN, W218X_SD_INFO1_DAT3, false, false },
		{ "DAT3_PULL_DOWN wins over DAT3_KEEP", W218X_MMREG_914_DAT3_PULL_DOWN | W218X_MMREG_914_DAT3_KEEP,
			W218X_SD_INFO1_DAT3, false, false },
	};
	reset_core();
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		printf("# %s\n", CASES[i].name);
		set_pins(PINS_LOW);
		set_pins(CASES[i].pulls);
		test_eq_u32("after low pins", CASES[i].after_low ? CASES[i].pins : 0, get_pin_levels() & CASES[i].pins);
		set_pins(PINS_LOW);
		set_pins(PINS_HIGH);
		set_pins(CASES[i].pulls);
		test_eq_u32("after high pins", CASES[i].after_high ? CASES[i].pins : 0, get_pin_levels() & CASES[i].pins);
	}
}

static void test_dat3_detection(void) {
	test_category("Card detection at DAT3");
	uint32_t detected = W218X_SD_STATUS_CARD_DETECTED_TO_SDC0DAT3_PIN;
	ati_power_on();
	ati_mm_update(W218X_SD_STATUS, W218X_SD_STATUS_SD_DISABLE, 0);
	test_eq_u32("SD_STATUS_SPARE after power-up", BIT(W218X_SD_STATUS_SD_STATUS_SPARE_SHIFT),
		ati_mm_read(W218X_SD_STATUS) & W218X_SD_STATUS_SD_STATUS_SPARE);
	ati_mm_update(W218X_SD_STATUS, 0, W218X_SD_STATUS_CLR_W);
	ati_mm_update(W218X_SD_STATUS, W218X_SD_STATUS_CLR_W, 0);
	test_eq_u32("CLR_W clears it", 0, ati_mm_read(W218X_SD_STATUS) & W218X_SD_STATUS_SD_STATUS_SPARE);

	reset_core();
	set_pins(PINS_HIGH | W218X_MMREG_914_DAT3_PULL_DOWN);
	uint32_t elapsed_us;
	stopwatch_t started = stopwatch_get();
	ati_mm_write(W218X_MMREG_914, PINS_HIGH);
	do {
		elapsed_us = stopwatch_elapsed_us(started);
		test_watchdog_serve();
	} while (!(ati_mm_read(W218X_SD_STATUS) & detected) && elapsed_us < DAT3_DETECT_MAX_US);
	printf("# the card is detected after %lu us\n", elapsed_us);
	test_check("a high DAT3 is a card only after a long delay",
		test_u32_in_interval(elapsed_us, DAT3_DETECT_MIN_US, DAT3_DETECT_MAX_US - 1));
	stopwatch_usleep_wd(SETTLE_US);
	test_eq_u32("INFO1 reports the insertion and a low WP",
		W218X_SD_INFO1_DAT3 | W218X_SD_INFO1_DAT3_INSERTED | W218X_SD_INFO1_WP,
		sd_read(W218X_SD_INFO1) & (PIN_LEVELS | W218X_SD_INFO1_DAT3_INSERTED));
	test_eq_u32("SD_STATUS reports no write protection", detected,
		ati_mm_read(W218X_SD_STATUS) & (detected | W218X_SD_STATUS_WRITE_PROT_CARD_0));
	set_pins(PINS_HIGH | W218X_MMREG_914_CD_WP_PULL_DOWN);
	test_eq_u32("a card at the CD pin clears the DAT3 detection", W218X_SD_STATUS_CARD_DETECTED_TO_SDC0CD_PIN,
		ati_mm_read(W218X_SD_STATUS) & (detected | W218X_SD_STATUS_CARD_DETECTED_TO_SDC0CD_PIN));
}

static void test_debug(void) {
	test_category("SD_DEBUG");
	uint32_t status_mask = W218X_SD_STATUS_WRITE_PROT_CARD_0 | W218X_SD_STATUS_CARD_DETECTED_TO_SDC0CD_PIN;
	reset_core();
	set_pins(PINS_LOW);
	set_pins(PINS_HIGH);
	ati_mm_update(W218X_SD_DEBUG, 0, W218X_SD_DEBUG_DIS_CD_TO_CNTL_IO);
	stopwatch_usleep_wd(SETTLE_US);
	test_eq_u32("DIS_CD_TO_CNTL_IO: high pins", W218X_SD_STATUS_CARD_DETECTED_TO_SDC0CD_PIN,
		ati_mm_read(W218X_SD_STATUS) & status_mask);
	set_pins(PINS_LOW);
	test_eq_u32("DIS_CD_TO_CNTL_IO: low pins", 0, ati_mm_read(W218X_SD_STATUS) & status_mask);
	ati_mm_update(W218X_SD_DEBUG, W218X_SD_DEBUG_DIS_CD_TO_CNTL_IO, 0);

	reset_core();
	set_pins(PINS_HIGH);
	ati_mm_update(W218X_SD_DEBUG, 0, W218X_SD_DEBUG_BYPASS_CORE);
	test_eq_u32("BYPASS_CORE: a command never ends", 0,
		execute_command(SD_GO_IDLE_STATE, DIV_64).info1 & W218X_SD_INFO1_RESPONSE_END);
	ati_mm_update(W218X_SD_DEBUG, W218X_SD_DEBUG_BYPASS_CORE, 0);
	reset_core();
	test_eq_u32("without it the next command ends", W218X_SD_INFO1_RESPONSE_END,
		execute_command(SD_GO_IDLE_STATE, DIV_64).info1 & W218X_SD_INFO1_RESPONSE_END);
}

static uint32_t measure_insertion(uint32_t detect_time) {
	sd_write(W218X_SD_OPTION, DETECT_AT_ONCE << W218X_SD_OPTION_DETECT_TIME_SHIFT);
	set_pins(PINS_HIGH);
	sd_write(W218X_SD_OPTION, detect_time << W218X_SD_OPTION_DETECT_TIME_SHIFT);
	uint32_t elapsed_us;
	stopwatch_t started = stopwatch_get();
	ati_mm_write(W218X_MMREG_914, PINS_LOW);
	do {
		elapsed_us = stopwatch_elapsed_us(started);
	} while (!(sd_read(W218X_SD_INFO1) & W218X_SD_INFO1_CD_INSERTED) && elapsed_us < GIVE_UP_US);
	test_watchdog_serve();
	return elapsed_us;
}

static void test_detect_time(void) {
	test_category("Card detection time");
	reset_core();
	check_duration("DETECT_TIME 5 is 2^15 clocks", BIT(15), 1, measure_insertion(5));
	check_duration("DETECT_TIME 8 is 2^18 clocks", BIT(18), 1, measure_insertion(8));
	check_duration("DETECT_TIME 15 is at once", 0, 1, measure_insertion(DETECT_AT_ONCE));
}

static void test_clock(void) {
	test_category("Core clock");
	reset_core();
	set_pins(PINS_HIGH);
	check_duration("timeout with DIV 0x10 is SCLK / 64", TIMEOUT_CLOCKS, 64,
		execute_command(SD_SEND_STATUS, DIV_64).elapsed_us);
	check_duration("timeout with DIV 0x80 is SCLK / 512", TIMEOUT_CLOCKS, 512,
		execute_command(SD_SEND_STATUS, DIV_512).elapsed_us);
	check_duration("CMD0 ends without waiting for a response", COMMAND_CLOCKS, 512,
		execute_command(SD_GO_IDLE_STATE, DIV_512).elapsed_us);

	uint32_t sclk = ati_mm_read(W218X_SCLK_CNTL);
	uint32_t status = ati_mm_read(W218X_SD_STATUS);
	ati_mm_write(W218X_SCLK_CNTL, (sclk & ~W218X_SCLK_CNTL_SCLK_POST_DIV_SLOW) |
		((SLOW_SCLK_DIVIDER - 1) << W218X_SCLK_CNTL_SCLK_POST_DIV_SLOW_SHIFT));
	check_duration("the core clock follows SCLK, DIV 0 is SCLK / 2",
		TIMEOUT_CLOCKS, SLOW_SCLK_DIVIDER * 2, execute_command(SD_SEND_STATUS, 0).elapsed_us);
	ati_mm_write(W218X_SD_STATUS, status | W218X_SD_STATUS_EN_DIV3_SDCLK);
	check_duration("EN_DIV3_SDCLK is SCLK / 3 with any DIV",
		TIMEOUT_CLOCKS, SLOW_SCLK_DIVIDER * 3, execute_command(SD_SEND_STATUS, DIV_512).elapsed_us);
	ati_mm_write(W218X_SD_STATUS, status | W218X_SD_STATUS_EN_DIV1_SDCLK);
	check_duration("EN_DIV1_SDCLK is SCLK with any DIV",
		TIMEOUT_CLOCKS, SLOW_SCLK_DIVIDER, execute_command(SD_SEND_STATUS, DIV_512).elapsed_us);
	ati_mm_write(W218X_SD_STATUS, status | W218X_SD_STATUS_EN_DIV1_SDCLK | W218X_SD_STATUS_EN_DIV3_SDCLK);
	check_duration("EN_DIV1_SDCLK wins over EN_DIV3_SDCLK",
		TIMEOUT_CLOCKS, SLOW_SCLK_DIVIDER, execute_command(SD_SEND_STATUS, DIV_512).elapsed_us);
	ati_mm_write(W218X_SD_STATUS, status);
	ati_mm_write(W218X_SCLK_CNTL, sclk);
}

static void test_commands(void) {
	test_category("Commands without a card");
	static const struct {
		const char *name;
		uint32_t index;
		enum sd_command_type type;
		enum sd_command_mode mode;
		uint32_t ends;
		uint32_t errors_high;
		uint32_t errors_low;
	} CASES[] = {
		{ "CMD0", SD_GO_IDLE_STATE, SD_TYPE_COMMAND, SD_MODE_BY_INDEX, W218X_SD_INFO1_RESPONSE_END, 0, 0 },
		{ "CMD13 without a response", SD_SEND_STATUS, SD_TYPE_COMMAND, SD_MODE_NO_RESPONSE,
			W218X_SD_INFO1_RESPONSE_END, 0, 0 },
		{ "CMD2", SD_ALL_SEND_CID, SD_TYPE_COMMAND, SD_MODE_BY_INDEX, W218X_SD_INFO1_RESPONSE_END,
			W218X_SD_INFO2_ERR_RESPONSE_TIMEOUT, W218X_SD_INFO2_ERR_END },
		{ "CMD8", SD_SEND_IF_COND, SD_TYPE_COMMAND, SD_MODE_BY_INDEX, W218X_SD_INFO1_RESPONSE_END,
			W218X_SD_INFO2_ERR_RESPONSE_TIMEOUT, W218X_SD_INFO2_ERR_INDEX | W218X_SD_INFO2_ERR_END },
		{ "CMD9", SD_SEND_CSD, SD_TYPE_COMMAND, SD_MODE_BY_INDEX, W218X_SD_INFO1_RESPONSE_END,
			W218X_SD_INFO2_ERR_RESPONSE_TIMEOUT, W218X_SD_INFO2_ERR_END },
		{ "ACMD41", SD_APP_OP_COND, SD_TYPE_APPLICATION, SD_MODE_BY_INDEX, W218X_SD_INFO1_RESPONSE_END,
			W218X_SD_INFO2_ERR_RESPONSE_TIMEOUT, W218X_SD_INFO2_ERR_END },
		{ "CMD17", SD_READ_SINGLE_BLOCK, SD_TYPE_COMMAND, SD_MODE_BY_INDEX,
			W218X_SD_INFO1_RESPONSE_END | W218X_SD_INFO1_ACCESS_END,
			W218X_SD_INFO2_ERR_RESPONSE_TIMEOUT, W218X_SD_INFO2_ERR_INDEX | W218X_SD_INFO2_ERR_END },
		{ "CMD24", SD_WRITE_BLOCK, SD_TYPE_COMMAND, SD_MODE_BY_INDEX,
			W218X_SD_INFO1_RESPONSE_END | W218X_SD_INFO1_ACCESS_END,
			W218X_SD_INFO2_ERR_RESPONSE_TIMEOUT, W218X_SD_INFO2_ERR_INDEX | W218X_SD_INFO2_ERR_END },
	};
	reset_core();
	for (uint32_t low = 0; low < 2; low++) {
		set_pins(low ? PINS_LOW : PINS_HIGH);
		printf("# CMD and DAT are held %s\n", low ? "low" : "high");
		for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
			uint32_t errors = low ? CASES[i].errors_low : CASES[i].errors_high;
			struct command_result result = execute_command(CASES[i].index |
				(CASES[i].type << W218X_SD_CMD_TYPE_SHIFT) | (CASES[i].mode << W218X_SD_CMD_MODE_SHIFT), DIV_64);
			printf("# %s\n", CASES[i].name);
			test_eq_u32("  ends", CASES[i].ends,
				result.info1 & (W218X_SD_INFO1_RESPONSE_END | W218X_SD_INFO1_ACCESS_END));
			test_eq_u32("  errors", errors, result.errors);
			uint32_t details = (errors & W218X_SD_INFO2_ERR_RESPONSE_TIMEOUT) ? W218X_SD_ERR_STS2_RESPONSE : 0;
			test_eq_u32("  response timeout in ERR_STS2", details, result.timeout_details);
		}
	}
}

static void test_busy(void) {
	test_category("Busy core");
	reset_core();
	set_pins(PINS_HIGH);
	sd_write(W218X_SD_CLK_CTRL, W218X_SD_CLK_CTRL_SCLKEN | DIV_512);
	clear_events();
	sd_write(W218X_SD_CMD, SD_SEND_STATUS);
	test_eq_u32("BUSY is set while a command runs", W218X_SD_INFO2_BUSY,
		sd_read(W218X_SD_INFO2) & (W218X_SD_INFO2_BUSY | W218X_SD_INFO2_ILLEGAL));
	sd_write(W218X_SD_CMD, SD_SEND_STATUS);
	test_eq_u32("a second command sets ILLEGAL", W218X_SD_INFO2_BUSY | W218X_SD_INFO2_ILLEGAL,
		sd_read(W218X_SD_INFO2) & (W218X_SD_INFO2_BUSY | W218X_SD_INFO2_ILLEGAL));
	stopwatch_usleep_wd(clocks_to_us(TIMEOUT_CLOCKS, 512) + SETTLE_US);
	test_eq_u32("the first command ends", W218X_SD_INFO1_RESPONSE_END,
		sd_read(W218X_SD_INFO1) & W218X_SD_INFO1_RESPONSE_END);
	test_eq_u32("BUSY is clear", 0, sd_read(W218X_SD_INFO2) & W218X_SD_INFO2_BUSY);
	clear_events();
	test_eq_u32("writing 0 clears ILLEGAL", 0, sd_read(W218X_SD_INFO2) & W218X_SD_INFO2_ILLEGAL);
	test_eq_u32("a command never ends with two DIV bits set", 0,
		execute_command(SD_GO_IDLE_STATE, DIV_INVALID).info1 & W218X_SD_INFO1_RESPONSE_END);
}

static uint32_t get_interrupt(void) {
	return ati_mm_read(W218X_GEN_INT_STATUS) & W218X_GEN_INT_STATUS_SD_INT;
}

static void acknowledge_interrupt(void) {
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_SD_INT);
}

static void test_interrupt(void) {
	test_category("Interrupt");
	reset_core();
	set_pins(PINS_HIGH);
	sd_write(W218X_SD_INFO1_MASK, EVENTS_MASKED);
	sd_write(W218X_SD_INFO2_MASK, EVENTS_MASKED);
	acknowledge_interrupt();
	execute_command(SD_GO_IDLE_STATE, DIV_64);
	test_eq_u32("a masked event sets no SD_INT", 0, get_interrupt());
	sd_write(W218X_SD_INFO1_MASK, EVENTS_MASKED & ~W218X_SD_INFO1_RESPONSE_END);
	test_eq_u32("unmasking a pending event sets SD_INT", W218X_GEN_INT_STATUS_SD_INT, get_interrupt());
	acknowledge_interrupt();
	test_eq_u32("SD_INT stays while the event is pending", W218X_GEN_INT_STATUS_SD_INT, get_interrupt());
	clear_events();
	test_eq_u32("SD_INT stays after the event is cleared", W218X_GEN_INT_STATUS_SD_INT, get_interrupt());
	acknowledge_interrupt();
	test_eq_u32("then it is acknowledged", 0, get_interrupt());

	sd_write(W218X_SD_INFO1_MASK, EVENTS_MASKED);
	sd_write(W218X_SD_INFO2_MASK, EVENTS_MASKED & ~W218X_SD_INFO2_ERR_RESPONSE_TIMEOUT);
	execute_command(SD_SEND_STATUS, DIV_64);
	test_eq_u32("a response timeout sets SD_INT", W218X_GEN_INT_STATUS_SD_INT, get_interrupt());
	clear_events();
	acknowledge_interrupt();

	sd_write(W218X_SD_INFO2_MASK, EVENTS_MASKED);
	sd_write(W218X_SD_INFO1_MASK, EVENTS_MASKED & ~W218X_SD_INFO1_CD_INSERTED);
	test_eq_u32("no event is left", 0, get_interrupt());
	ati_mm_write(W218X_MMREG_914, PINS_LOW);
	stopwatch_usleep_wd(SETTLE_US);
	test_eq_u32("a card at the CD pin sets SD_INT", W218X_GEN_INT_STATUS_SD_INT, get_interrupt());
}

int main(void) {
	test_start("ATI SD core");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	test_window();
	test_resets();
	test_pins();
	test_detect_time();
	test_clock();
	test_commands();
	test_busy();
	test_interrupt();
	test_pulls();
	test_debug();
	test_dat3_detection();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
