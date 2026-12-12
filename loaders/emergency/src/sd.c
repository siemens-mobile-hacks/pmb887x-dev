#include "sd.h"
#include "sd-transport.h"

#include <pmb887x.h>
#include <string.h>

#define MCI_WRITE_GAP_US			10
#define MCI_COMMAND_WAIT_MS			100
#define MCI_DATA_TIMEOUT_CYCLES		0x00FFFFFF
#define MCI_MAX_TRANSFER_BLOCKS		31
#define MCI_IDENTIFICATION_HZ		400000
#define MCI_TRANSFER_HZ				25000000
#define SD_POWER_RAMP_MS			10
#define SD_INITIALIZATION_CLOCKS_MS	1
#define SD_CLOCK_SETTLE_MS			1
#define SD_FAST_CLOCK_ATTEMPTS		3
#define SD_READY_WAIT_MS			2000
#define SD_TRANSFER_WAIT_MS			2000
#define SD_CMD8_CHECK_PATTERN		0x1AA
#define SD_CMD8_ECHO_MASK			0xFFF
#define SD_OCR_VOLTAGE_WINDOW		0x00FF8000
#define SD_OCR_HCS					BIT(30)
#define SD_OCR_BUSY					BIT(31)
#define SD_R1_TRANSFER_ERRORS		GENMASK(31, 19)
#define SD_R1_OUT_OF_RANGE			BIT(31)
#define SD_R1_APP_CMD				BIT(5)
#define SD_R1_CURRENT_STATE			GENMASK(12, 9)
#define SD_R1_CURRENT_STATE_SHIFT	9
#define MMC_RCA						1

#define MCI_COMMAND_STATUS ( \
	MCI_STATUS_CMDCRCFAIL | \
	MCI_STATUS_CMDTIMEOUT | \
	MCI_STATUS_CMDRESPEND | \
	MCI_STATUS_CMDSENT \
)
#define MCI_COMMAND_CLEAR ( \
	MCI_CLEAR_CMDCRCFAILCLR | \
	MCI_CLEAR_CMDTIMEOUTCLR | \
	MCI_CLEAR_CMDRESPENDCLR | \
	MCI_CLEAR_CMDSENTCLR \
)
#define MCI_DATA_CLEAR ( \
	MCI_CLEAR_DATACRCFAILCLR | \
	MCI_CLEAR_DATATIMEOUTCLR | \
	MCI_CLEAR_TXUNDERRUNCLR | \
	MCI_CLEAR_RXOVERRUNCLR | \
	MCI_CLEAR_DATAENDCLR | \
	MCI_CLEAR_STARTBITERRCLR | \
	MCI_CLEAR_DATABLOCKENDCLR \
)

enum sd_command {
	SD_GO_IDLE_STATE = 0,
	MMC_SEND_OP_COND = 1,
	SD_ALL_SEND_CID = 2,
	SD_SEND_RELATIVE_ADDR = 3,
	SD_SELECT_CARD = 7,
	SD_SEND_CSD = 9,
	SD_SEND_IF_COND = 8,
	SD_STOP_TRANSMISSION = 12,
	SD_SEND_STATUS = 13,
	SD_SET_BLOCKLEN = 16,
	SD_READ_SINGLE_BLOCK = 17,
	SD_READ_MULTIPLE_BLOCK = 18,
	SD_WRITE_BLOCK = 24,
	SD_WRITE_MULTIPLE_BLOCK = 25,
	SD_APP_SEND_OP_COND = 41,
	SD_APP_CMD = 55,
};

enum sd_response {
	SD_RESPONSE_NONE = 0,
	SD_RESPONSE_SHORT = MCI_COMMAND_RESPONSE,
	SD_RESPONSE_LONG = MCI_COMMAND_RESPONSE | MCI_COMMAND_LONGRSP,
};

enum sd_card_state {
	SD_STATE_TRAN = 4,
};

static bool sd_is_high_capacity;
static bool sd_is_mmc;
static uint32_t sd_rca;
static uint32_t sd_csd_high;
static uint32_t sd_csd_low;

static uint32_t sd_fast_clock_select = CGU_CON3_MMCI_CLKSEL_OSC;
static uint32_t sd_fast_clock_hz = CPU_OSC_FREQ;
static uint32_t sd_module_clock_hz;
static uint32_t sd_bus_clock_hz;
static uint32_t sd_module_divider;

static const uint32_t SD_TRAN_SPEED_UNITS[] = { 100000, 1000000, 10000000, 100000000 };
static const uint8_t SD_TRAN_SPEED_TENTHS[] = { 0, 10, 12, 13, 15, 20, 25, 30, 35, 40, 45, 50, 55, 60, 70, 80 };

void sd_set_module_clock(uint32_t clock_select, uint32_t hz) {
	sd_fast_clock_select = clock_select;
	sd_fast_clock_hz = hz;
}

static void mci_select_module_clock(uint32_t clock_select, uint32_t hz) {
	CGU_CON3 = (CGU_CON3 & ~(CGU_CON3_MMCI_CLKSEL | CGU_CON3_MMCI_CLKDIV)) | clock_select | CGU_CON3_MMCI_CLKDIV_DIV1;
	sd_module_clock_hz = hz;
	sd_module_divider = hz / 4 > MCI_TRANSFER_HZ ? 5 : 4;
	MMCI_CLC = sd_module_divider << MOD_CLC_RMC_SHIFT;
	stopwatch_msleep_wd(SD_CLOCK_SETTLE_MS);
}

uint32_t sd_get_bus_clock(void) {
	return sd_bus_clock_hz;
}

enum sd_card_type sd_get_card_type(void) {
	if (sd_is_mmc)
		return SD_CARD_MMC;
	return sd_is_high_capacity ? SD_CARD_SDHC : SD_CARD_SDSC;
}

static uint32_t sd_decode_tran_speed(uint32_t tran_speed) {
	uint32_t unit = tran_speed & 0x7;
	if (unit >= ARRAY_SIZE(SD_TRAN_SPEED_UNITS))
		return MCI_TRANSFER_HZ;
	return SD_TRAN_SPEED_UNITS[unit] / 10 * SD_TRAN_SPEED_TENTHS[(tran_speed >> 3) & 0xF];
}

static void mci_set_clock(uint32_t max_hz) {
	uint32_t mclk = sd_module_clock_hz / sd_module_divider;
	if (mclk <= max_hz) {
		MCI_CLOCK = MCI_CLOCK_ENABLE | MCI_CLOCK_BYPASS;
		sd_bus_clock_hz = mclk;
	} else {
		uint32_t clkdiv = (mclk + 2 * max_hz - 1) / (2 * max_hz) - 1;
		MCI_CLOCK = MCI_CLOCK_ENABLE | (clkdiv << MCI_CLOCK_CLKDIV_SHIFT);
		sd_bus_clock_hz = mclk / (2 * (clkdiv + 1));
	}
	stopwatch_usleep_wd(MCI_WRITE_GAP_US);
}

static uint32_t mci_execute_command(enum sd_command command, uint32_t argument, enum sd_response response) {
	MCI_CLEAR = MCI_COMMAND_CLEAR;
	MCI_ARGUMENT = argument;
	MCI_COMMAND = command | response | MCI_COMMAND_ENABLE;

	stopwatch_t start = stopwatch_get();
	while ((MCI_STATUS & MCI_COMMAND_STATUS) == 0 && stopwatch_elapsed_ms(start) < MCI_COMMAND_WAIT_MS)
		wdt_serve();
	uint32_t status = MCI_STATUS & MCI_COMMAND_STATUS;

	MCI_COMMAND = 0;
	stopwatch_usleep_wd(MCI_WRITE_GAP_US);
	return status;
}

static bool sd_execute_short_command(enum sd_command command, uint32_t argument) {
	return mci_execute_command(command, argument, SD_RESPONSE_SHORT) == MCI_STATUS_CMDRESPEND;
}

static uint32_t sd_execute_app_command(enum sd_command command, uint32_t argument) {
	uint32_t status = mci_execute_command(SD_APP_CMD, 0, SD_RESPONSE_SHORT);
	if (status != MCI_STATUS_CMDRESPEND || (MCI_RESPONSE0 & SD_R1_APP_CMD) == 0)
		return status;
	return mci_execute_command(command, argument, SD_RESPONSE_SHORT);
}

static void sd_power_on(void) {
	mci_select_module_clock(CGU_CON3_MMCI_CLKSEL_OSC, CPU_OSC_FREQ);
	MCI_MASK0 = 0;
	MCI_MASK1 = 0;
	MCI_COMMAND = 0;
	MCI_DATACTRL = 0;
	MCI_POWER = MCI_POWER_CTRL_POWER_OFF;
	gpio_init_output(GPIO_MMC_VCC_EN, GPIO_OS_NONE, GPIO_PS_MANUAL, false, GPIO_PPEN_PUSHPULL, GPIO_PDPU_NONE,
		GPIO_ENAQ_OFF);
	stopwatch_msleep_wd(SD_POWER_RAMP_MS);

	GPIO_PIN(GPIO_MMCI_CLK) = GPIO_IS_ALT0 | GPIO_OS_ALT0 | GPIO_PS_ALT;
	/* Without these pull-ups block reads fail with DATACRCFAIL on the phone. */
	GPIO_PIN(GPIO_MMCI_CMD) = GPIO_IS_ALT0 | GPIO_OS_ALT0 | GPIO_PS_ALT | GPIO_PDPU_PULLUP;
	GPIO_PIN(GPIO_MMCI_DAT0) = GPIO_IS_ALT0 | GPIO_OS_ALT0 | GPIO_PS_ALT | GPIO_PDPU_PULLUP;
	gpio_set(GPIO_MMC_VCC_EN, true);
	MCI_POWER = MCI_POWER_CTRL_POWER_UP;
	stopwatch_msleep_wd(SD_POWER_RAMP_MS);
	MCI_POWER = MCI_POWER_CTRL_POWER_ON;
	stopwatch_usleep_wd(MCI_WRITE_GAP_US);

	mci_set_clock(MCI_IDENTIFICATION_HZ);
	stopwatch_msleep_wd(SD_INITIALIZATION_CLOCKS_MS);
}

void sd_power_off(void) {
	sd_csd_high = 0;
	sd_csd_low = 0;
	if ((MMCI_CLC & MOD_CLC_RMC) != 0)
		MCI_POWER = MCI_POWER_CTRL_POWER_OFF;
	gpio_set(GPIO_MMC_VCC_EN, false);
}

static enum sd_status sd_wait_ready(enum sd_command command, uint32_t ocr_request, uint32_t *ocr) {
	uint32_t status;
	stopwatch_t start = stopwatch_get();
	do {
		if (command == SD_APP_SEND_OP_COND) {
			status = sd_execute_app_command(command, ocr_request);
		} else {
			status = mci_execute_command(command, ocr_request, SD_RESPONSE_SHORT);
		}
		*ocr = MCI_RESPONSE0;
	} while (status == MCI_STATUS_CMDCRCFAIL && (*ocr & SD_OCR_BUSY) == 0 &&
		stopwatch_elapsed_ms(start) < SD_READY_WAIT_MS);

	if (status == MCI_STATUS_CMDTIMEOUT)
		return SD_STATUS_NO_CARD;
	if (status != MCI_STATUS_CMDCRCFAIL || (*ocr & SD_OCR_BUSY) == 0)
		return SD_STATUS_UNSUPPORTED;
	return SD_STATUS_OK;
}

static enum sd_status sd_identify_sd(void) {
	uint32_t status = mci_execute_command(SD_SEND_IF_COND, SD_CMD8_CHECK_PATTERN, SD_RESPONSE_SHORT);
	bool is_v2 = status == MCI_STATUS_CMDRESPEND;
	if (is_v2 && (MCI_RESPONSE0 & SD_CMD8_ECHO_MASK) != SD_CMD8_CHECK_PATTERN)
		return SD_STATUS_UNSUPPORTED;

	uint32_t ocr;
	enum sd_status result = sd_wait_ready(SD_APP_SEND_OP_COND, SD_OCR_VOLTAGE_WINDOW | (is_v2 ? SD_OCR_HCS : 0), &ocr);
	sd_is_high_capacity = (ocr & SD_OCR_HCS) != 0;
	return result;
}

static enum sd_status sd_identify_mmc(void) {
	mci_execute_command(SD_GO_IDLE_STATE, 0, SD_RESPONSE_NONE);
	uint32_t ocr;
	enum sd_status result = sd_wait_ready(MMC_SEND_OP_COND, SD_OCR_VOLTAGE_WINDOW | SD_OCR_HCS, &ocr);
	sd_is_high_capacity = (ocr & SD_OCR_HCS) != 0;
	return result;
}

uint32_t sd_get_sector_count(void) {
	uint32_t high = sd_csd_high;
	uint32_t low = sd_csd_low;
	if (!high && !low)
		return 0;
	if (sd_is_high_capacity) {
		if (sd_is_mmc)
			return 0;
		uint32_t size = ((high & 0x3F) << 16) | (low >> 16);
		return (size + 1) << 10;
	}
	uint32_t size = ((high & 0x3FF) << 2) | (low >> 30);
	uint32_t multiplier = (low >> 15) & 7;
	uint32_t length = (high >> 16) & 15;
	if (length < SD_BLOCK_SIZE_LOG2 || length > 11)
		return 0;
	return (size + 1) << (multiplier + 2 + length - SD_BLOCK_SIZE_LOG2);
}

static bool sd_assign_address(void) {
	if (mci_execute_command(SD_ALL_SEND_CID, 0, SD_RESPONSE_LONG) != MCI_STATUS_CMDRESPEND)
		return false;
	if (sd_is_mmc) {
		sd_rca = MMC_RCA;
		return sd_execute_short_command(SD_SEND_RELATIVE_ADDR, sd_rca << 16);
	}
	if (!sd_execute_short_command(SD_SEND_RELATIVE_ADDR, 0))
		return false;
	sd_rca = MCI_RESPONSE0 >> 16;
	return true;
}

static bool sd_read_transfer(uint32_t block, uint32_t count, uint32_t *words);

static bool sd_is_probe_block_read(uint32_t *expected) {
	static uint32_t probe[SD_BLOCK_SIZE / 4];
	return sd_read_transfer(0, 1, probe) && memcmp(probe, expected, sizeof(probe)) == 0;
}

static void sd_select_fast_clock(uint32_t max_hz) {
	static uint32_t reference[SD_BLOCK_SIZE / 4];
	if (!sd_read_transfer(0, 1, reference))
		return;

	mci_select_module_clock(sd_fast_clock_select, sd_fast_clock_hz);
	for (uint32_t attempt = 0, hz = max_hz; attempt < SD_FAST_CLOCK_ATTEMPTS; attempt++, hz /= 2) {
		mci_set_clock(hz);
		if (sd_is_probe_block_read(reference))
			return;
	}
	mci_select_module_clock(CGU_CON3_MMCI_CLKSEL_OSC, CPU_OSC_FREQ);
	mci_set_clock(max_hz);
}

static enum sd_status sd_identify(void) {
	mci_execute_command(SD_GO_IDLE_STATE, 0, SD_RESPONSE_NONE);

	sd_is_mmc = false;
	enum sd_status status = sd_identify_sd();
	if (status == SD_STATUS_NO_CARD) {
		sd_is_mmc = true;
		MCI_POWER |= MCI_POWER_OPENDRAIN;
		status = sd_identify_mmc();
	}
	if (status != SD_STATUS_OK)
		return status;

	bool is_addressed = sd_assign_address();
	MCI_POWER &= ~MCI_POWER_OPENDRAIN;
	if (!is_addressed || mci_execute_command(SD_SEND_CSD, sd_rca << 16, SD_RESPONSE_LONG) != MCI_STATUS_CMDRESPEND)
		return SD_STATUS_IO_ERROR;
	sd_csd_high = MCI_RESPONSE1;
	sd_csd_low = MCI_RESPONSE2;
	uint32_t card_max_hz = sd_decode_tran_speed(MCI_RESPONSE0 & 0xFF);
	if (!sd_execute_short_command(SD_SELECT_CARD, sd_rca << 16))
		return SD_STATUS_IO_ERROR;

	uint32_t transfer_hz = MIN(card_max_hz != 0 ? card_max_hz : MCI_TRANSFER_HZ, MCI_TRANSFER_HZ);
	mci_set_clock(transfer_hz);
	if (!sd_is_high_capacity && !sd_execute_short_command(SD_SET_BLOCKLEN, SD_BLOCK_SIZE))
		return SD_STATUS_IO_ERROR;
	if (sd_fast_clock_select != CGU_CON3_MMCI_CLKSEL_OSC)
		sd_select_fast_clock(transfer_hz);
	return SD_STATUS_OK;
}

enum sd_status sd_init(void) {
	sd_power_on();
	enum sd_status status = sd_identify();
	if (status != SD_STATUS_OK)
		sd_power_off();
	return status;
}

static bool sd_finish_transfer(enum sd_command command, uint32_t end_block, bool moved) {
	stopwatch_t start = stopwatch_get();
	while ((MCI_STATUS & (MCI_STATUS_DATAEND | MCI_DATA_ERRORS)) == 0 && stopwatch_elapsed_ms(start) < MCI_DATA_WAIT_MS)
		wdt_serve();
	bool complete = moved && (MCI_STATUS & (MCI_STATUS_DATAEND | MCI_DATA_ERRORS)) == MCI_STATUS_DATAEND;
	MCI_DATACTRL = 0;
	stopwatch_usleep_wd(MCI_WRITE_GAP_US);

	uint32_t errors = SD_R1_TRANSFER_ERRORS;
	/* SD Physical Layer 3.01, section 4.3.3 allows CMD18 to overrun the final sector before CMD12. */
	if (command == SD_READ_MULTIPLE_BLOCK && !sd_is_mmc && end_block == sd_get_sector_count())
		errors &= ~SD_R1_OUT_OF_RANGE;
	if (command == SD_READ_MULTIPLE_BLOCK || command == SD_WRITE_MULTIPLE_BLOCK) {
		if (!sd_execute_short_command(SD_STOP_TRANSMISSION, 0) || (MCI_RESPONSE0 & errors))
			complete = false;
	}

	start = stopwatch_get();
	do {
		if (!sd_execute_short_command(SD_SEND_STATUS, sd_rca << 16))
			continue;
		uint32_t status = MCI_RESPONSE0;
		if (status & errors)
			complete = false;
		if (((status & SD_R1_CURRENT_STATE) >> SD_R1_CURRENT_STATE_SHIFT) == SD_STATE_TRAN)
			return complete;
	} while (stopwatch_elapsed_ms(start) < SD_TRANSFER_WAIT_MS);
	return false;
}

static bool sd_read_transfer(uint32_t block, uint32_t count, uint32_t *words) {
	uint32_t total_words = count * SD_BLOCK_SIZE / 4;
	uint32_t address = sd_is_high_capacity ? block : block * SD_BLOCK_SIZE;
	enum sd_command command = count == 1 ? SD_READ_SINGLE_BLOCK : SD_READ_MULTIPLE_BLOCK;

	MCI_CLEAR = MCI_DATA_CLEAR;
	MCI_DATATIMER = MCI_DATA_TIMEOUT_CYCLES;
	MCI_DATALENGTH = count * SD_BLOCK_SIZE;
	uint32_t transport_control = sd_transport_start(words, total_words, false);
	MCI_DATACTRL = MCI_DATACTRL_ENABLE | MCI_DATACTRL_DIRECTION_READ | MCI_DATACTRL_MODE_BLOCK |
		(SD_BLOCK_SIZE_LOG2 << MCI_DATACTRL_BLOCKSIZE_SHIFT) | transport_control;
	stopwatch_usleep_wd(MCI_WRITE_GAP_US);

	if (!sd_execute_short_command(command, address) || (MCI_RESPONSE0 & SD_R1_TRANSFER_ERRORS)) {
		sd_transport_abort();
		stopwatch_usleep_wd(MCI_WRITE_GAP_US);
		return false;
	}
	bool is_moved = sd_transport_move(words, total_words, false);
	return sd_finish_transfer(command, block + count, is_moved);
}

static bool sd_write_transfer(uint32_t block, uint32_t count, const uint32_t *words) {
	uint32_t total_words = count * SD_BLOCK_SIZE / 4;
	uint32_t address = sd_is_high_capacity ? block : block * SD_BLOCK_SIZE;
	enum sd_command command = count == 1 ? SD_WRITE_BLOCK : SD_WRITE_MULTIPLE_BLOCK;

	MCI_CLEAR = MCI_DATA_CLEAR;
	MCI_DATATIMER = MCI_DATA_TIMEOUT_CYCLES;
	MCI_DATALENGTH = count * SD_BLOCK_SIZE;
	if (!sd_execute_short_command(command, address) || (MCI_RESPONSE0 & SD_R1_TRANSFER_ERRORS))
		return false;
	uint32_t transport_control = sd_transport_start((uint32_t *) words, total_words, true);
	MCI_DATACTRL = MCI_DATACTRL_ENABLE | MCI_DATACTRL_MODE_BLOCK | (SD_BLOCK_SIZE_LOG2 << MCI_DATACTRL_BLOCKSIZE_SHIFT) |
		transport_control;

	bool is_moved = sd_transport_move((uint32_t *) words, total_words, true);
	return sd_finish_transfer(command, block + count, is_moved);
}

bool sd_write_blocks(uint32_t block, uint32_t count, const void *buffer) {
	const uint32_t *words = buffer;

	while (count > 0) {
		uint32_t chunk = MIN(count, MCI_MAX_TRANSFER_BLOCKS);
		if (!sd_write_transfer(block, chunk, words))
			return false;
		block += chunk;
		count -= chunk;
		words += chunk * SD_BLOCK_SIZE / 4;
	}
	return true;
}

bool sd_read_blocks(uint32_t block, uint32_t count, void *buffer) {
	uint32_t *words = buffer;

	while (count > 0) {
		uint32_t chunk = MIN(count, MCI_MAX_TRANSFER_BLOCKS);
		if (!sd_read_transfer(block, chunk, words))
			return false;
		block += chunk;
		count -= chunk;
		words += chunk * SD_BLOCK_SIZE / 4;
	}
	return true;
}
