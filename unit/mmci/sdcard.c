#include <pmb887x.h>
#include <string.h>

#include "dmac.h"
#include "test.h"

#ifndef TEST_MMC_CAPACITY
#define TEST_MMC_CAPACITY 0
#endif
#ifndef TEST_MMC_REGISTERS
#define TEST_MMC_REGISTERS 0
#endif
#ifndef TEST_WRITE
#define TEST_WRITE 0
#endif
#ifndef TEST_PROTECTION
#define TEST_PROTECTION 0
#endif
#ifndef TEST_FORCE_ERASE
#define TEST_FORCE_ERASE 0
#endif

#define MCI_WRITE_GAP_US 10
#define MCI_COMMAND_WAIT_MS 100
#define MCI_DATA_WAIT_MS 1000
#define MCI_IDENTIFICATION_CLKDIV 4
#define MCI_TRANSFER_CLKDIV 0
#define MCI_DATA_TIMEOUT_CYCLES 0x00FFFFFF
#define MCI_BUSY_TIMEOUT_CYCLES 500
#define MCI_FIFO_HALF_WORDS 8
#define MCI_DMA_CHANNEL 0
#define MCI_FIFO_WINDOW_BASE 0xF7304000
#define MCI_DMA_GUARD_WORDS 8
#define MCI_DMA_GUARD_PATTERN 0xDEADBEEF

#define SD_POWER_RAMP_MS 10
#define SD_INITIALIZATION_CLOCKS_MS 1
#define SD_READY_WAIT_MS 1000
#define SD_BLOCK_SIZE 512
#define SD_BLOCK_SIZE_LOG2 9
#define SD_MULTI_BLOCK_COUNT 2
#define SD_CMD8_CHECK_PATTERN 0x1AA
#define SD_CMD8_ECHO_MASK 0xFFF
#define SD_OCR_VOLTAGE_WINDOW 0x00FF8000
#define SD_OCR_HCS BIT(30)
#define SD_OCR_BUSY BIT(31)
#define SD_R1_APP_CMD BIT(5)
#define SD_R1_ILLEGAL_COMMAND BIT(22)
#define SD_R1_CSD_OVERWRITE BIT(16)
#define SD_R1_LOCK_UNLOCK_FAILED BIT(24)
#define SD_R1_CARD_IS_LOCKED BIT(25)
#define SD_R1_WP_VIOLATION BIT(26)
#define SD_CSD_SIZE_LOG2 4
#define SD_CSD_FLAGS_OFFSET 14
#define SD_CSD_TMP_WRITE_PROTECT BIT(4)
#define SD_CSD_WP_GRP_ENABLE_BIT 31
#define SD_WRITE_PROT_SIZE_LOG2 2
#define SD_LOCK_BLOCK_SIZE 32
#define SD_LOCK_BLOCK_SIZE_LOG2 5
#define SD_LOCK_HEADER_SIZE 2
#define SD_FORCE_ERASE_WAIT_MS 180000
#define ERASE_PATTERN 0x5A3C9600
#define SD_R1_CURRENT_STATE GENMASK(12, 9)
#define SD_R1_CURRENT_STATE_SHIFT 9
#define SD_RESPONSE_RESERVED_INDEX 0x3F
#define SD_MBR_SIGNATURE_OFFSET 510
#define MMC_RCA 1
#define MMC_SPEC_VERS_EXT_CSD 4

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
#define MCI_DATA_ERRORS ( \
	MCI_STATUS_DATACRCFAIL | \
	MCI_STATUS_DATATIMEOUT | \
	MCI_STATUS_TXUNDERRUN | \
	MCI_STATUS_RXOVERRUN | \
	MCI_STATUS_STARTBITERR \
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
	SD_APP_SET_BUS_WIDTH = 6,
	SD_SELECT_CARD = 7,
	SD_SEND_IF_COND = 8,
	MMC_SEND_EXT_CSD = 8,
	SD_SEND_CSD = 9,
	SD_STOP_TRANSMISSION = 12,
	SD_SEND_STATUS = 13,
	SD_SET_BLOCKLEN = 16,
	SD_READ_SINGLE_BLOCK = 17,
	SD_READ_MULTIPLE_BLOCK = 18,
	SD_WRITE_BLOCK = 24,
	SD_PROGRAM_CSD = 27,
	SD_SET_WRITE_PROT = 28,
	SD_CLR_WRITE_PROT = 29,
	SD_SEND_WRITE_PROT = 30,
	SD_APP_SEND_OP_COND = 41,
	SD_LOCK_UNLOCK = 42,
	SD_APP_CMD = 55,
};

enum sd_response {
	SD_RESPONSE_NONE = 0,
	SD_RESPONSE_SHORT = MCI_COMMAND_RESPONSE,
	SD_RESPONSE_LONG = MCI_COMMAND_RESPONSE | MCI_COMMAND_LONGRSP,
};

enum sd_bus_width {
	SD_BUS_WIDTH_1 = 0,
	SD_BUS_WIDTH_4 = 2,
};

enum sd_lock_mode {
	SD_LOCK_MODE_UNLOCK = 0,
	SD_LOCK_MODE_SET_PASSWORD = 1,
	SD_LOCK_MODE_CLEAR_PASSWORD = 2,
	SD_LOCK_MODE_LOCK = 4,
	SD_LOCK_MODE_FORCE_ERASE = 8,
};

enum sd_card_state {
	SD_STATE_STBY = 3,
	SD_STATE_TRAN = 4,
	SD_STATE_DATA = 5,
	SD_STATE_PRG = 7,
};

#if defined(PMB8876) && defined(GPIO_MMC_VCC_EN) && defined(GPIO_MMC_CD)
typedef struct sd_card_t sd_card_t;

struct sd_card_t {
	bool is_mmc;
	bool is_v2;
	bool is_high_capacity;
	uint32_t ocr;
	uint32_t rca;
	uint8_t cid[16];
	uint8_t csd[16];
};

typedef struct mci_block_read_t mci_block_read_t;

struct mci_block_read_t {
	uint32_t command_status;
	uint32_t r1;
	uint32_t data_status;
	size_t words;
};

static uint32_t fifo_block[SD_BLOCK_SIZE / 4];
static uint32_t second_block[SD_BLOCK_SIZE / 4];
static uint32_t window_block[SD_BLOCK_SIZE / 4];
static uint32_t dma_words[SD_MULTI_BLOCK_COUNT * SD_BLOCK_SIZE / 4 + MCI_DMA_GUARD_WORDS];

static uint8_t sd_crc7(const uint8_t *data, size_t size) {
	uint8_t crc = 0;
	for (size_t i = 0; i < size; i++) {
		for (int bit = 7; bit >= 0; bit--) {
			bool feedback = ((data[i] >> bit) & 1) ^ ((crc >> 6) & 1);
			crc = (crc << 1) & 0x7F;
			if (feedback)
				crc ^= 0x09;
		}
	}
	return crc;
}

static uint32_t sd_register_get_bits(const uint8_t *reg, uint32_t lsb, uint32_t width) {
	uint32_t value = 0;
	for (uint32_t bit = lsb + width; bit-- > lsb;) {
		uint32_t byte = 15 - (bit / 8);
		value = (value << 1) | ((reg[byte] >> (bit % 8)) & 1);
	}
	return value;
}

static uint64_t csd_get_byte_addressed_capacity(const uint8_t *csd) {
	uint32_t read_bl_len = sd_register_get_bits(csd, 80, 4);
	uint32_t c_size = sd_register_get_bits(csd, 62, 12);
	uint32_t c_size_mult = sd_register_get_bits(csd, 47, 3);
	return ((uint64_t) c_size + 1) << (c_size_mult + 2 + read_bl_len);
}

static uint64_t sd_csd_get_capacity(const uint8_t *csd) {
	uint32_t structure = sd_register_get_bits(csd, 126, 2);
	if (structure == 1) {
		uint32_t c_size = sd_register_get_bits(csd, 48, 22);
		return ((uint64_t) c_size + 1) * 512 * 1024;
	}
	return csd_get_byte_addressed_capacity(csd);
}

static void mci_set_clock(uint32_t clkdiv) {
	MCI_CLOCK = MCI_CLOCK_ENABLE | (clkdiv << MCI_CLOCK_CLKDIV_SHIFT);
	stopwatch_usleep_wd(MCI_WRITE_GAP_US);
}

static void mci_read_long_response(uint8_t *reg) {
	uint32_t words[4] = { MCI_RESPONSE0, MCI_RESPONSE1, MCI_RESPONSE2, MCI_RESPONSE3 };
	for (size_t i = 0; i < 16; i++)
		reg[i] = words[i / 4] >> (24 - ((i % 4) * 8));
}

static uint32_t mci_execute_command(enum sd_command command, uint32_t argument, enum sd_response response) {
	MCI_CLEAR = MCI_COMMAND_CLEAR;
	MCI_ARGUMENT = argument;
	MCI_COMMAND = command | response | MCI_COMMAND_ENABLE;

	stopwatch_t start = stopwatch_get();
	while ((MCI_STATUS & MCI_COMMAND_STATUS) == 0 && stopwatch_elapsed_ms(start) < MCI_COMMAND_WAIT_MS)
		test_watchdog_serve();
	uint32_t status = MCI_STATUS & MCI_COMMAND_STATUS;

	MCI_COMMAND = 0;
	stopwatch_usleep_wd(MCI_WRITE_GAP_US);
	return status;
}

static uint32_t sd_execute_app_command(enum sd_command command, uint32_t argument, enum sd_response response) {
	uint32_t status = mci_execute_command(SD_APP_CMD, 0, SD_RESPONSE_SHORT);
	if (status != MCI_STATUS_CMDRESPEND || (MCI_RESPONSE0 & SD_R1_APP_CMD) == 0)
		return status;
	return mci_execute_command(command, argument, response);
}

static uint32_t sd_r1_get_state(uint32_t r1) {
	return (r1 & SD_R1_CURRENT_STATE) >> SD_R1_CURRENT_STATE_SHIFT;
}

static void sd_power_on(void) {
	MMCI_CLC = 1 << MOD_CLC_RMC_SHIFT;
	MCI_MASK0 = 0;
	MCI_MASK1 = 0;
	MCI_COMMAND = 0;
	MCI_DATACTRL = 0;
	MCI_POWER = MCI_POWER_CTRL_POWER_OFF;
	gpio_init_output(GPIO_MMC_VCC_EN, GPIO_OS_NONE, GPIO_PS_MANUAL, false, GPIO_PPEN_PUSHPULL, GPIO_PDPU_NONE,
		GPIO_ENAQ_OFF);
	/* A high CMD or DAT0 line keeps some cards powered without VCC. */
	static const uint32_t CARD_LINES[] = { GPIO_MMCI_CLK, GPIO_MMCI_CMD, GPIO_MMCI_DAT0 };
	for (size_t i = 0; i < ARRAY_SIZE(CARD_LINES); i++) {
		gpio_init_output(CARD_LINES[i], GPIO_OS_NONE, GPIO_PS_MANUAL, false, GPIO_PPEN_PUSHPULL, GPIO_PDPU_NONE,
			GPIO_ENAQ_OFF);
	}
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
	mci_set_clock(MCI_IDENTIFICATION_CLKDIV);
	stopwatch_msleep_wd(SD_INITIALIZATION_CLOCKS_MS);
}

static bool sd_is_card_present(void) {
	gpio_init_input(GPIO_MMC_CD, GPIO_IS_NONE, GPIO_PS_MANUAL, GPIO_PDPU_NONE, GPIO_ENAQ_OFF);
	return !gpio_get(GPIO_MMC_CD);
}

static bool test_card_identification(sd_card_t *card) {
	test_category("Card identification");

	uint32_t status = mci_execute_command(SD_GO_IDLE_STATE, 0, SD_RESPONSE_NONE);
	test_eq_u32("CMD0 completes as a command without response", MCI_STATUS_CMDSENT, status);

	status = mci_execute_command(SD_SEND_IF_COND, SD_CMD8_CHECK_PATTERN, SD_RESPONSE_SHORT);
	card->is_v2 = status == MCI_STATUS_CMDRESPEND;
	printf("# CMD8: %s, response=%08lX\n", card->is_v2 ? "SD 2.0 card" : "no response, SD 1.x card",
		MCI_RESPONSE0);
	if (card->is_v2) {
		test_eq_u32("CMD8 response carries index 8", SD_SEND_IF_COND, MCI_RESPCMD);
		test_eq_u32("CMD8 echoes the voltage and check pattern", SD_CMD8_CHECK_PATTERN,
			MCI_RESPONSE0 & SD_CMD8_ECHO_MASK);
	} else {
		test_eq_u32("CMD8 without a card answer times out", MCI_STATUS_CMDTIMEOUT, status);
	}

	uint32_t ocr_request = SD_OCR_VOLTAGE_WINDOW | (card->is_v2 ? SD_OCR_HCS : 0);
	stopwatch_t start = stopwatch_get();
	do {
		status = sd_execute_app_command(SD_APP_SEND_OP_COND, ocr_request, SD_RESPONSE_SHORT);
		card->ocr = MCI_RESPONSE0;
		test_watchdog_serve();
	} while (status == MCI_STATUS_CMDCRCFAIL && (card->ocr & SD_OCR_BUSY) == 0 &&
		stopwatch_elapsed_ms(start) < SD_READY_WAIT_MS);

	card->is_high_capacity = (card->ocr & SD_OCR_HCS) != 0;
	printf("# ACMD41: OCR=%08lX after %lu ms, %s\n", card->ocr, (uint32_t) stopwatch_elapsed_ms(start),
		card->is_high_capacity ? "high capacity" : "standard capacity");
	test_eq_u32("ACMD41 R3 without CRC sets CMDCRCFAIL", MCI_STATUS_CMDCRCFAIL, status);
	test_eq_u32("ACMD41 R3 reports reserved index 0x3F", SD_RESPONSE_RESERVED_INDEX, MCI_RESPCMD);
	if (!test_check("card leaves the busy state", (card->ocr & SD_OCR_BUSY) != 0))
		return false;

	status = mci_execute_command(SD_ALL_SEND_CID, 0, SD_RESPONSE_LONG);
	test_eq_u32("CMD2 long response passes the CRC check", MCI_STATUS_CMDRESPEND, status);
	test_eq_u32("CMD2 long response reports index 0x3F", SD_RESPONSE_RESERVED_INDEX, MCI_RESPCMD);
	test_eq_u32("RESPONSE3 bit 0 reads zero", 0, MCI_RESPONSE3 & 1);
	mci_read_long_response(card->cid);
	printf("# CID: MID=%02X OID=%c%c PNM=%c%c%c%c%c PRV=%u.%u PSN=%08lX\n",
		card->cid[0], card->cid[1], card->cid[2], card->cid[3], card->cid[4], card->cid[5], card->cid[6],
		card->cid[7], card->cid[8] >> 4, card->cid[8] & 0xF,
		sd_register_get_bits(card->cid, 24, 32));
	test_eq_u32("CID CRC7 matches its contents", sd_crc7(card->cid, 15), card->cid[15] >> 1);

	status = mci_execute_command(SD_SEND_RELATIVE_ADDR, 0, SD_RESPONSE_SHORT);
	test_eq_u32("CMD3 response passes the CRC check", MCI_STATUS_CMDRESPEND, status);
	test_eq_u32("CMD3 response carries index 3", SD_SEND_RELATIVE_ADDR, MCI_RESPCMD);
	card->rca = MCI_RESPONSE0 >> 16;
	printf("# RCA: %04lX\n", card->rca);
	return test_check("card publishes a nonzero RCA", card->rca != 0);
}

static bool test_card_selection(sd_card_t *card) {
	test_category("Card selection");

	uint32_t status = mci_execute_command(SD_SEND_CSD, card->rca << 16, SD_RESPONSE_LONG);
	test_eq_u32("CMD9 long response passes the CRC check", MCI_STATUS_CMDRESPEND, status);
	mci_read_long_response(card->csd);
	uint64_t capacity = sd_csd_get_capacity(card->csd);
	printf("# CSD: structure=%lu capacity=%lu MiB\n", sd_register_get_bits(card->csd, 126, 2),
		(uint32_t) (capacity >> 20));
	test_eq_u32("CSD CRC7 matches its contents", sd_crc7(card->csd, 15), card->csd[15] >> 1);

	status = mci_execute_command(SD_SELECT_CARD, card->rca << 16, SD_RESPONSE_SHORT);
	test_eq_u32("CMD7 response passes the CRC check", MCI_STATUS_CMDRESPEND, status);
	test_eq_u32("CMD7 is received in the stand-by state", SD_STATE_STBY, sd_r1_get_state(MCI_RESPONSE0));

	mci_set_clock(MCI_TRANSFER_CLKDIV);
	if (!card->is_high_capacity) {
		status = mci_execute_command(SD_SET_BLOCKLEN, SD_BLOCK_SIZE, SD_RESPONSE_SHORT);
		test_eq_u32("CMD16 sets the 512-byte block length", MCI_STATUS_CMDRESPEND, status);
	}
	return status == MCI_STATUS_CMDRESPEND;
}

static mci_block_read_t mci_read_block_pio(
	enum sd_command command,
	uint32_t address,
	uint32_t *block,
	volatile uint32_t *source,
	size_t stride
) {
	MCI_CLEAR = MCI_DATA_CLEAR;
	MCI_DATATIMER = MCI_DATA_TIMEOUT_CYCLES;
	MCI_DATALENGTH = SD_BLOCK_SIZE;
	MCI_DATACTRL = MCI_DATACTRL_ENABLE | MCI_DATACTRL_DIRECTION_READ | MCI_DATACTRL_MODE_BLOCK |
		(SD_BLOCK_SIZE_LOG2 << MCI_DATACTRL_BLOCKSIZE_SHIFT);
	stopwatch_usleep_wd(MCI_WRITE_GAP_US);

	mci_block_read_t result = { 0 };
	result.command_status = mci_execute_command(command, address, SD_RESPONSE_SHORT);
	result.r1 = MCI_RESPONSE0;

	stopwatch_t start = stopwatch_get();
	while (result.words < SD_BLOCK_SIZE / 4) {
		uint32_t data_status = MCI_STATUS;
		if ((data_status & MCI_STATUS_RXFIFOHALFFULL) != 0) {
			for (size_t i = 0; i < MCI_FIFO_HALF_WORDS; i++) {
				block[result.words] = source[result.words * stride];
				result.words++;
			}
		} else if ((data_status & MCI_STATUS_RXDATAAVLBL) != 0) {
			block[result.words] = source[result.words * stride];
			result.words++;
		} else if ((data_status & MCI_DATA_ERRORS) != 0 || stopwatch_elapsed_ms(start) >= MCI_DATA_WAIT_MS) {
			break;
		}
	}
	while ((MCI_STATUS & (MCI_STATUS_DATAEND | MCI_DATA_ERRORS)) == 0 &&
		stopwatch_elapsed_ms(start) < MCI_DATA_WAIT_MS)
		test_watchdog_serve();
	result.data_status = MCI_STATUS;
	return result;
}

static void mmc_print_bytes(const uint8_t *data, size_t size) {
	for (size_t i = 0; i < size; i++)
		printf("%02X", data[i]);
	printf("\n");
}

static void test_mmc_registers(void) {
	mci_execute_command(SD_GO_IDLE_STATE, 0, SD_RESPONSE_NONE);
	stopwatch_t start = stopwatch_get();
	uint32_t status;
	do {
		status = mci_execute_command(MMC_SEND_OP_COND, SD_OCR_HCS | SD_OCR_VOLTAGE_WINDOW, SD_RESPONSE_SHORT);
		test_watchdog_serve();
	} while (!(MCI_RESPONSE0 & SD_OCR_BUSY) && stopwatch_elapsed_ms(start) < SD_READY_WAIT_MS);
	uint32_t ocr = MCI_RESPONSE0;
	printf("# OCR: %08lX after %lu ms\n", ocr, (uint32_t) stopwatch_elapsed_ms(start));
	if (!test_check("MMC answers CMD1 and reaches ready", status == MCI_STATUS_CMDCRCFAIL && (ocr & SD_OCR_BUSY)))
		return;

	uint8_t cid[16];
	status = mci_execute_command(SD_ALL_SEND_CID, 0, SD_RESPONSE_LONG);
	mci_read_long_response(cid);
	printf("# CID: ");
	mmc_print_bytes(cid, sizeof(cid));
	test_eq_u32("CMD2 returns the CID", MCI_STATUS_CMDRESPEND, status);

	status = mci_execute_command(SD_SEND_RELATIVE_ADDR, MMC_RCA << 16, SD_RESPONSE_SHORT);
	test_eq_u32("CMD3 assigns the RCA", MCI_STATUS_CMDRESPEND, status);

	uint8_t csd[16];
	status = mci_execute_command(SD_SEND_CSD, MMC_RCA << 16, SD_RESPONSE_LONG);
	mci_read_long_response(csd);
	printf("# CSD: ");
	mmc_print_bytes(csd, sizeof(csd));
	test_eq_u32("CMD9 returns the CSD", MCI_STATUS_CMDRESPEND, status);
	test_eq_u32("CSD CRC7 matches its contents", sd_crc7(csd, 15), csd[15] >> 1);
	uint64_t capacity = csd_get_byte_addressed_capacity(csd);
	printf("# CSD capacity: %lu KiB\n", (uint32_t) (capacity >> 10));

	status = mci_execute_command(SD_SELECT_CARD, MMC_RCA << 16, SD_RESPONSE_SHORT);
	if (!test_eq_u32("CMD7 selects the MMC", MCI_STATUS_CMDRESPEND, status))
		return;
	mci_execute_command(SD_SEND_STATUS, MMC_RCA << 16, SD_RESPONSE_SHORT);
	printf("# Card status: %08lX\n", MCI_RESPONSE0);

	bool is_sector_addressed = (ocr & SD_OCR_HCS) != 0;
	if (!is_sector_addressed)
		mci_execute_command(SD_SET_BLOCKLEN, SD_BLOCK_SIZE, SD_RESPONSE_SHORT);

	if (sd_register_get_bits(csd, 122, 4) >= MMC_SPEC_VERS_EXT_CSD) {
		mci_block_read_t read = mci_read_block_pio(MMC_SEND_EXT_CSD, 0, fifo_block, &MCI_FIFO(0), 0);
		MCI_DATACTRL = 0;
		test_eq_u32("CMD8 returns the whole EXT_CSD", SD_BLOCK_SIZE / 4, read.words);
		test_eq_u32("EXT_CSD transfers without data errors", MCI_STATUS_DATAEND,
			read.data_status & (MCI_STATUS_DATAEND | MCI_DATA_ERRORS));
		for (size_t offset = 0; offset < SD_BLOCK_SIZE; offset += 32) {
			printf("# EXT_CSD[%03u]: ", (unsigned) offset);
			mmc_print_bytes((const uint8_t *) fifo_block + offset, 32);
		}
	} else {
		printf("# EXT_CSD: absent before MMC 4.0\n");
	}
}

static void test_mmc_capacity(void) {
	mci_execute_command(SD_GO_IDLE_STATE, 0, SD_RESPONSE_NONE);
	stopwatch_t start = stopwatch_get();
	uint32_t status;
	do {
		status = mci_execute_command(MMC_SEND_OP_COND, SD_OCR_HCS | SD_OCR_VOLTAGE_WINDOW, SD_RESPONSE_SHORT);
		test_watchdog_serve();
	} while (!(MCI_RESPONSE0 & SD_OCR_BUSY) && stopwatch_elapsed_ms(start) < SD_READY_WAIT_MS);
	if (!test_check("MMC answers CMD1 and reaches ready", status == MCI_STATUS_CMDCRCFAIL && (MCI_RESPONSE0 & SD_OCR_BUSY)))
		return;
	if (MCI_RESPONSE0 & SD_OCR_HCS) {
		test_skip("CSD capacity", "sector-addressed MMC uses EXT_CSD");
		return;
	}

	status = mci_execute_command(SD_ALL_SEND_CID, 0, SD_RESPONSE_LONG);
	if (!test_check("CMD2 identifies the MMC", status == MCI_STATUS_CMDRESPEND))
		return;
	status = mci_execute_command(SD_SEND_RELATIVE_ADDR, 1 << 16, SD_RESPONSE_SHORT);
	if (!test_check("CMD3 assigns RCA 1", status == MCI_STATUS_CMDRESPEND))
		return;
	status = mci_execute_command(SD_SEND_CSD, 1 << 16, SD_RESPONSE_LONG);
	if (!test_check("CMD9 returns the MMC CSD", status == MCI_STATUS_CMDRESPEND))
		return;
	uint8_t csd[16];
	mci_read_long_response(csd);
	uint64_t capacity = csd_get_byte_addressed_capacity(csd);
	printf("# CSD capacity: %lu KiB\n", (uint32_t) (capacity >> 10));
	if (!test_check("CSD describes byte-addressable storage", capacity >= SD_BLOCK_SIZE && capacity <= (2ULL << 30)))
		return;

	status = mci_execute_command(SD_SELECT_CARD, 1 << 16, SD_RESPONSE_SHORT);
	if (!test_check("CMD7 selects the MMC", status == MCI_STATUS_CMDRESPEND))
		return;
	status = mci_execute_command(SD_SET_BLOCKLEN, SD_BLOCK_SIZE, SD_RESPONSE_SHORT);
	if (!test_check("CMD16 selects 512-byte blocks", status == MCI_STATUS_CMDRESPEND))
		return;

	uint32_t last_block = capacity - SD_BLOCK_SIZE;
	mci_block_read_t read = mci_read_block_pio(SD_READ_SINGLE_BLOCK, last_block, fifo_block, &MCI_FIFO(0), 0);
	test_eq_u32("the last block in the CSD transfers completely", SD_BLOCK_SIZE / 4, read.words);
	test_eq_u32("the last block completes without data errors", MCI_STATUS_DATAEND,
		read.data_status & (MCI_STATUS_DATAEND | MCI_DATA_ERRORS));
	MCI_DATACTRL = 0;
	status = mci_execute_command(SD_READ_SINGLE_BLOCK, capacity, SD_RESPONSE_SHORT);
	test_eq_u32("CMD17 responds at the capacity boundary", MCI_STATUS_CMDRESPEND, status);
	test_check("the first block beyond the CSD is out of range", MCI_RESPONSE0 & BIT(31));
}

static void test_block_read(void) {
	test_category("Single block read");

	mci_block_read_t read = mci_read_block_pio(SD_READ_SINGLE_BLOCK, 0, fifo_block, &MCI_FIFO(0), 0);

	test_eq_u32("CMD17 response passes the CRC check", MCI_STATUS_CMDRESPEND, read.command_status);
	test_eq_u32("CMD17 is received in the transfer state", SD_STATE_TRAN, sd_r1_get_state(read.r1));
	printf("# CMD17 data: %lu words, DATACNT=%lu FIFOCNT=%lu\n", (uint32_t) read.words, MCI_DATACNT, MCI_FIFOCNT);
	test_eq_u32("block data completes without errors", MCI_STATUS_DATAEND | MCI_STATUS_DATABLOCKEND,
		read.data_status & (MCI_STATUS_DATAEND | MCI_STATUS_DATABLOCKEND | MCI_DATA_ERRORS));
	test_eq_u32("FIFO delivers the whole block", ARRAY_SIZE(fifo_block), read.words);
	test_eq_u32("receive FIFO is empty after the block", 0, read.data_status & MCI_STATUS_RXDATAAVLBL);
	test_eq_u32("DATACNT reaches zero", 0, MCI_DATACNT);
	test_eq_u32("FIFOCNT reaches zero", 0, MCI_FIFOCNT);

	const uint8_t *bytes = (const uint8_t *) fifo_block;
	printf("# block 0 head:");
	for (size_t i = 0; i < 16; i++)
		printf(" %02X", bytes[i]);
	printf("\n");
	uint32_t signature = (bytes[SD_MBR_SIGNATURE_OFFSET] << 8) | bytes[SD_MBR_SIGNATURE_OFFSET + 1];
	test_eq_u32("block 0 ends with the 0x55AA boot signature", 0x55AA, signature);
}

static void test_window_block_read(void) {
	test_category("Single block read through the FIFO window");

	volatile uint32_t *window = (volatile uint32_t *) MCI_FIFO_WINDOW_BASE;
	mci_block_read_t read = mci_read_block_pio(SD_READ_SINGLE_BLOCK, 0, window_block, window, 1);

	test_eq_u32("CMD17 response passes the CRC check", MCI_STATUS_CMDRESPEND, read.command_status);
	printf("# window data: %lu words, DATACNT=%lu FIFOCNT=%lu STATUS=%08lX\n", (uint32_t) read.words, MCI_DATACNT,
		MCI_FIFOCNT, read.data_status);
	test_eq_u32("block data completes without errors", MCI_STATUS_DATAEND | MCI_STATUS_DATABLOCKEND,
		read.data_status & (MCI_STATUS_DATAEND | MCI_STATUS_DATABLOCKEND | MCI_DATA_ERRORS));
	test_eq_u32("window delivers the whole block", ARRAY_SIZE(window_block), read.words);
	test_eq_u32("FIFOCNT reaches zero", 0, MCI_FIFOCNT);
	test_eq_memory("window block matches the FIFO read", fifo_block, window_block, sizeof(window_block));
}

static void mci_start_dma_read(uint32_t source, uint32_t source_increment, size_t blocks) {
	for (size_t i = 0; i < ARRAY_SIZE(dma_words); i++)
		dma_words[i] = MCI_DMA_GUARD_PATTERN;

	DMAC_CONFIG = 0;
	DMAC_CH_CONFIG(MCI_DMA_CHANNEL) = 0;
	DMAC_TC_CLEAR = BIT(MCI_DMA_CHANNEL);
	DMAC_ERR_CLEAR = BIT(MCI_DMA_CHANNEL);
	DMAC_CONFIG = DMAC_CONFIG_ENABLE;
	DMAC_SYNC = 0;
	dmac_request_select(MCI_DMA_RX_REQUEST, MCI_DMA_RX_SELECT);

	DMAC_CH_SRC_ADDR(MCI_DMA_CHANNEL) = source;
	DMAC_CH_DST_ADDR(MCI_DMA_CHANNEL) = (uint32_t) dma_words;
	DMAC_CH_LLI(MCI_DMA_CHANNEL) = 0;
	DMAC_CH_CONTROL(MCI_DMA_CHANNEL) = (
		(blocks * SD_BLOCK_SIZE / 4) | DMAC_CH_CONTROL_SB_SIZE_SZ_8 | DMAC_CH_CONTROL_DB_SIZE_SZ_8 |
		DMAC_CH_CONTROL_S_WIDTH_DWORD | DMAC_CH_CONTROL_D_WIDTH_DWORD |
		MCI_DMA_RX_AHB | DMAC_CH_CONTROL_D_AHB1 | source_increment | DMAC_CH_CONTROL_DI | DMAC_CH_CONTROL_I
	);
	DMAC_CH_CONFIG(MCI_DMA_CHANNEL) = (
		(MCI_DMA_RX_REQUEST << DMAC_CH_CONFIG_SRC_PERIPH_SHIFT) | DMAC_CH_CONFIG_FLOW_CTRL_PER2MEM_PER |
		DMAC_CH_CONFIG_ENABLE
	);

	MCI_CLEAR = MCI_DATA_CLEAR;
	MCI_DATATIMER = MCI_DATA_TIMEOUT_CYCLES;
	MCI_DATALENGTH = blocks * SD_BLOCK_SIZE;
	MCI_DATACTRL = MCI_DATACTRL_ENABLE | MCI_DATACTRL_DIRECTION_READ | MCI_DATACTRL_MODE_BLOCK |
		MCI_DATACTRL_DMAENABLE | (SD_BLOCK_SIZE_LOG2 << MCI_DATACTRL_BLOCKSIZE_SHIFT);
	stopwatch_usleep_wd(MCI_WRITE_GAP_US);
}

static uint32_t mci_wait_dma_read(void) {
	stopwatch_t start = stopwatch_get();
	while ((DMAC_RAW_TC_STATUS & BIT(MCI_DMA_CHANNEL)) == 0 && stopwatch_elapsed_ms(start) < MCI_DATA_WAIT_MS)
		test_watchdog_serve();
	while ((MCI_STATUS & (MCI_STATUS_DATAEND | MCI_DATA_ERRORS)) == 0 &&
		stopwatch_elapsed_ms(start) < MCI_DATA_WAIT_MS)
		test_watchdog_serve();
	return MCI_STATUS;
}

static void test_dma_block_read(const char *category, uint32_t source, uint32_t source_increment) {
	test_category(category);

	mci_start_dma_read(source, source_increment, 1);
	uint32_t status = mci_execute_command(SD_READ_SINGLE_BLOCK, 0, SD_RESPONSE_SHORT);
	uint32_t data_status = mci_wait_dma_read();

	test_eq_u32("CMD17 response passes the CRC check", MCI_STATUS_CMDRESPEND, status);
	test_check("last request completes the DMA channel", (DMAC_RAW_TC_STATUS & BIT(MCI_DMA_CHANNEL)) != 0);
	printf("# DMA stopped at SRC=%08lX DST=%08lX, buffer at %08lX\n", DMAC_CH_SRC_ADDR(MCI_DMA_CHANNEL),
		DMAC_CH_DST_ADDR(MCI_DMA_CHANNEL), (uint32_t) dma_words);
	test_check("DMA stops after the block", dma_words[ARRAY_SIZE(fifo_block)] == MCI_DMA_GUARD_PATTERN);
	test_eq_u32("block data completes without errors", MCI_STATUS_DATAEND | MCI_STATUS_DATABLOCKEND,
		data_status & (MCI_STATUS_DATAEND | MCI_STATUS_DATABLOCKEND | MCI_DATA_ERRORS));
	test_eq_u32("DMA leaves the receive FIFO empty", 0, data_status & MCI_STATUS_RXDATAAVLBL);
	test_eq_u32("FIFOCNT reaches zero", 0, MCI_FIFOCNT);
	test_eq_memory("DMA block matches the FIFO read", fifo_block, dma_words, sizeof(fifo_block));
}

static void test_multi_block_read(sd_card_t *card) {
	test_category("Multiple block read with commands during the transfer");

	uint32_t second_address = card->is_high_capacity ? 1 : SD_BLOCK_SIZE;
	mci_block_read_t read = mci_read_block_pio(SD_READ_SINGLE_BLOCK, second_address, second_block, &MCI_FIFO(0), 0);
	test_eq_u32("block 1 reads through the FIFO", MCI_STATUS_DATAEND | MCI_STATUS_DATABLOCKEND,
		read.data_status & (MCI_STATUS_DATAEND | MCI_STATUS_DATABLOCKEND | MCI_DATA_ERRORS));

	mci_start_dma_read((uint32_t) &MCI_FIFO(0), 0, SD_MULTI_BLOCK_COUNT);
	uint32_t read_status = mci_execute_command(SD_READ_MULTIPLE_BLOCK, 0, SD_RESPONSE_SHORT);
	uint32_t other_rca = card->rca == 1 ? 2 : 1;
	uint32_t other_card_status = mci_execute_command(SD_SEND_STATUS, other_rca << 16, SD_RESPONSE_SHORT);
	uint32_t illegal_status = mci_execute_command(SD_READ_SINGLE_BLOCK, 0, SD_RESPONSE_SHORT);
	uint32_t poll_status = mci_execute_command(SD_SEND_STATUS, card->rca << 16, SD_RESPONSE_SHORT);
	uint32_t poll_r1 = MCI_RESPONSE0;
	uint32_t data_status = mci_wait_dma_read();
	uint32_t stop_status = mci_execute_command(SD_STOP_TRANSMISSION, 0, SD_RESPONSE_SHORT);

	test_eq_u32("CMD18 response passes the CRC check", MCI_STATUS_CMDRESPEND, read_status);
	test_eq_u32("CMD13 for another RCA gets no response", MCI_STATUS_CMDTIMEOUT, other_card_status);
	test_eq_u32("CMD17 during the transfer gets no response", MCI_STATUS_CMDTIMEOUT, illegal_status);
	test_eq_u32("CMD13 response passes the CRC check", MCI_STATUS_CMDRESPEND, poll_status);
	test_eq_u32("CMD13 during the transfer reports the data state", SD_STATE_DATA, sd_r1_get_state(poll_r1));
	test_eq_u32("CMD13 reports the illegal CMD17", SD_R1_ILLEGAL_COMMAND, poll_r1 & SD_R1_ILLEGAL_COMMAND);
	test_eq_u32("both blocks complete without errors", MCI_STATUS_DATAEND | MCI_STATUS_DATABLOCKEND,
		data_status & (MCI_STATUS_DATAEND | MCI_STATUS_DATABLOCKEND | MCI_DATA_ERRORS));
	test_eq_memory("first DMA block matches block 0", fifo_block, dma_words, sizeof(fifo_block));
	test_eq_memory("second DMA block matches block 1", second_block, &dma_words[ARRAY_SIZE(fifo_block)],
		sizeof(second_block));
	test_eq_u32("CMD12 response passes the CRC check", MCI_STATUS_CMDRESPEND, stop_status);
}

static bool sd_set_bus_width(const sd_card_t *card, enum sd_bus_width width) {
	mci_execute_command(SD_APP_CMD, card->rca << 16, SD_RESPONSE_SHORT);
	return mci_execute_command(SD_APP_SET_BUS_WIDTH, width, SD_RESPONSE_SHORT) == MCI_STATUS_CMDRESPEND;
}

static uint32_t sd_get_status(const sd_card_t *card) {
	mci_execute_command(SD_SEND_STATUS, card->rca << 16, SD_RESPONSE_SHORT);
	return MCI_RESPONSE0;
}

static uint32_t sd_wait_programming(const sd_card_t *card, uint32_t timeout_ms, uint32_t *r1) {
	uint32_t errors = 0;
	stopwatch_t start = stopwatch_get();
	do {
		*r1 = sd_get_status(card);
		errors |= *r1;
		test_watchdog_serve();
	} while (sd_r1_get_state(*r1) != SD_STATE_TRAN && stopwatch_elapsed_ms(start) < timeout_ms);
	return errors;
}

static uint32_t sd_wait_transfer_state(const sd_card_t *card) {
	uint32_t r1;
	sd_wait_programming(card, MCI_DATA_WAIT_MS, &r1);
	return sd_r1_get_state(r1);
}

static void test_read_error(const sd_card_t *card, const char *check, uint32_t expected) {
	mci_block_read_t read = mci_read_block_pio(SD_READ_SINGLE_BLOCK, 0, second_block, &MCI_FIFO(0), 0);
	MCI_DATACTRL = 0;
	test_eq_u32(check, expected, read.data_status & (MCI_STATUS_DATAEND | MCI_DATA_ERRORS));
	test_eq_u32("the card returns to the transfer state", SD_STATE_TRAN, sd_wait_transfer_state(card));
}

static void test_narrow_read(void) {
	mci_block_read_t read = mci_read_block_pio(SD_READ_SINGLE_BLOCK, 0, second_block, &MCI_FIFO(0), 0);
	MCI_DATACTRL = 0;
	test_eq_u32("the block is readable again with matching widths", MCI_STATUS_DATAEND,
		read.data_status & (MCI_STATUS_DATAEND | MCI_DATA_ERRORS));
	test_eq_memory("the block is unchanged", fifo_block, second_block, sizeof(fifo_block));
}

static void test_bus_width_mismatch(const sd_card_t *card) {
	test_category("Bus width mismatch");
	GPIO_PIN(GPIO_MMCI_DAT2) = GPIO_IS_ALT0 | GPIO_OS_ALT0 | GPIO_PS_ALT | GPIO_PDPU_PULLUP;
	GPIO_PIN(GPIO_MMCI_DAT3) = GPIO_IS_ALT0 | GPIO_OS_ALT0 | GPIO_PS_ALT | GPIO_PDPU_PULLUP;

	MCI_CLOCK |= MCI_CLOCK_WIDEBUS;
	stopwatch_usleep_wd(MCI_WRITE_GAP_US);
	test_read_error(card, "a wide host reports STARTBITERR for a 1-bit card", MCI_STATUS_STARTBITERR);
	mci_set_clock(MCI_TRANSFER_CLKDIV);
	test_narrow_read();

	if (!test_check("ACMD6 selects the 4-bit bus", sd_set_bus_width(card, SD_BUS_WIDTH_4)))
		return;
	test_read_error(card, "a 1-bit host reports DATACRCFAIL for a 4-bit card", MCI_STATUS_DATACRCFAIL);
	test_check("ACMD6 selects the 1-bit bus", sd_set_bus_width(card, SD_BUS_WIDTH_1));
	test_narrow_read();
}

static uint32_t mci_wait_data_status(uint32_t expected) {
	stopwatch_t start = stopwatch_get();
	while ((MCI_STATUS & expected) == 0 && stopwatch_elapsed_ms(start) < MCI_DATA_WAIT_MS)
		test_watchdog_serve();
	return MCI_STATUS;
}

static size_t mci_send_block(const uint32_t *block, uint32_t size_log2, uint32_t timeout_cycles) {
	MCI_CLEAR = MCI_DATA_CLEAR;
	MCI_DATATIMER = timeout_cycles;
	MCI_DATALENGTH = 1 << size_log2;
	MCI_DATACTRL = MCI_DATACTRL_ENABLE | MCI_DATACTRL_DIRECTION_WRITE | MCI_DATACTRL_MODE_BLOCK |
		(size_log2 << MCI_DATACTRL_BLOCKSIZE_SHIFT);
	size_t block_words = ((1 << size_log2) + 3) / 4;
	size_t words = 0;
	while (words < block_words) {
		uint32_t data_status = MCI_STATUS;
		if ((data_status & MCI_DATA_ERRORS) != 0)
			break;
		if ((data_status & MCI_STATUS_TXFIFOFULL) == 0)
			MCI_FIFO(0) = block[words++];
	}
	return words;
}

static bool sd_start_block_write(uint32_t address, uint32_t timeout_cycles) {
	mci_block_read_t read = mci_read_block_pio(SD_READ_SINGLE_BLOCK, address, fifo_block, &MCI_FIFO(0), 0);
	MCI_DATACTRL = 0;
	bool is_read = read.words == ARRAY_SIZE(fifo_block) && (read.data_status & MCI_DATA_ERRORS) == 0;
	if (!test_check("the original block is readable", is_read))
		return false;
	uint32_t status = mci_execute_command(SD_WRITE_BLOCK, address, SD_RESPONSE_SHORT);
	if (!test_eq_u32("CMD24 response passes the CRC check", MCI_STATUS_CMDRESPEND, status))
		return false;

	size_t words = mci_send_block(fifo_block, SD_BLOCK_SIZE_LOG2, timeout_cycles);
	return test_eq_u32("FIFO accepts the whole block", ARRAY_SIZE(fifo_block), words);
}

static void test_written_block(const sd_card_t *card, uint32_t address) {
	test_eq_u32("card returns to the transfer state", SD_STATE_TRAN, sd_wait_transfer_state(card));
	MCI_DATACTRL = 0;
	mci_read_block_pio(SD_READ_SINGLE_BLOCK, address, second_block, &MCI_FIFO(0), 0);
	MCI_DATACTRL = 0;
	test_eq_memory("the written block reads back", fifo_block, second_block, sizeof(fifo_block));
}

static void test_write_data_end(const sd_card_t *card, uint32_t address) {
	test_category("Data end while the card programs");
	if (!sd_start_block_write(address, MCI_DATA_TIMEOUT_CYCLES))
		return;

	uint32_t end_status = mci_wait_data_status(MCI_STATUS_DATAEND | MCI_DATA_ERRORS);
	mci_execute_command(SD_SEND_STATUS, card->rca << 16, SD_RESPONSE_SHORT);
	uint32_t end_r1 = MCI_RESPONSE0;
	sd_wait_transfer_state(card);
	uint32_t ready_status = MCI_STATUS;

	printf("# STATUS=%08lX R1=%08lX at DATAEND, STATUS=%08lX when ready\n", end_status, end_r1, ready_status);
	test_eq_u32("the block ends without errors", MCI_STATUS_DATAEND | MCI_STATUS_DATABLOCKEND,
		end_status & (MCI_STATUS_DATAEND | MCI_STATUS_DATABLOCKEND | MCI_DATA_ERRORS));
	test_eq_u32("DATAEND comes while the card programs", SD_STATE_PRG, sd_r1_get_state(end_r1));
	test_eq_u32("data path stays active while the card is busy", MCI_STATUS_TXACTIVE,
		end_status & MCI_STATUS_TXACTIVE);
	test_eq_u32("data path stops without errors when the card is ready", 0,
		ready_status & (MCI_STATUS_TXACTIVE | MCI_DATA_ERRORS));
	test_written_block(card, address);
}

static void test_write_busy_timeout(const sd_card_t *card, uint32_t address) {
	test_category("Data timeout while the card programs");
	if (!sd_start_block_write(address, MCI_BUSY_TIMEOUT_CYCLES))
		return;

	uint32_t status = mci_wait_data_status(MCI_STATUS_DATATIMEOUT);
	mci_execute_command(SD_SEND_STATUS, card->rca << 16, SD_RESPONSE_SHORT);
	uint32_t r1 = MCI_RESPONSE0;

	printf("# STATUS=%08lX R1=%08lX at the timeout\n", status, r1);
	test_eq_u32("DATATIMEOUT follows DATAEND", MCI_STATUS_DATATIMEOUT | MCI_STATUS_DATAEND | MCI_STATUS_DATABLOCKEND,
		status & (MCI_STATUS_DATAEND | MCI_STATUS_DATABLOCKEND | MCI_DATA_ERRORS));
	test_eq_u32("the timeout comes while the card programs", SD_STATE_PRG, sd_r1_get_state(r1));
	test_eq_u32("the timeout stops the data path", 0, status & MCI_STATUS_TXACTIVE);
	test_written_block(card, address);
}

static void test_block_write(const sd_card_t *card) {
	uint32_t block = sd_csd_get_capacity(card->csd) / SD_BLOCK_SIZE / 2;
	uint32_t address = card->is_high_capacity ? block : block * SD_BLOCK_SIZE;
	test_write_data_end(card, address);
	test_write_busy_timeout(card, address);
}

static bool sd_send_register(enum sd_command command, const void *data, uint32_t size_log2) {
	uint32_t block[SD_LOCK_BLOCK_SIZE / 4] = { 0 };
	memcpy(block, data, 1 << size_log2);
	uint32_t status = mci_execute_command(command, 0, SD_RESPONSE_SHORT);
	if (!test_eq_u32("the card accepts the register write", MCI_STATUS_CMDRESPEND, status))
		return false;

	mci_send_block(block, size_log2, MCI_DATA_TIMEOUT_CYCLES);
	uint32_t data_status = mci_wait_data_status(MCI_STATUS_DATAEND | MCI_DATA_ERRORS);
	test_eq_u32("the register block is sent", MCI_STATUS_DATAEND, data_status & (MCI_STATUS_DATAEND | MCI_DATA_ERRORS));
	return true;
}

static uint32_t sd_write_register(
	const sd_card_t *card,
	enum sd_command command,
	const void *data,
	uint32_t size_log2
) {
	if (!sd_send_register(command, data, size_log2))
		return SD_R1_ILLEGAL_COMMAND;

	uint32_t r1;
	uint32_t errors = sd_wait_programming(card, MCI_DATA_WAIT_MS, &r1);
	MCI_DATACTRL = 0;
	test_eq_u32("the card programs the register", SD_STATE_TRAN, sd_r1_get_state(r1));
	return (errors & ~SD_R1_CARD_IS_LOCKED) | (r1 & SD_R1_CARD_IS_LOCKED);
}

static void sd_read_csd(const sd_card_t *card, uint8_t *csd) {
	mci_execute_command(SD_SELECT_CARD, 0, SD_RESPONSE_NONE);
	mci_execute_command(SD_SEND_CSD, card->rca << 16, SD_RESPONSE_LONG);
	mci_read_long_response(csd);
	mci_execute_command(SD_SELECT_CARD, card->rca << 16, SD_RESPONSE_SHORT);
}

static uint32_t sd_program_csd_flags(const sd_card_t *card, uint8_t flags) {
	uint8_t csd[16];
	memcpy(csd, card->csd, sizeof(csd));
	csd[SD_CSD_FLAGS_OFFSET] = flags;
	csd[15] = (sd_crc7(csd, 15) << 1) | 1;
	return sd_write_register(card, SD_PROGRAM_CSD, csd, SD_CSD_SIZE_LOG2) & SD_R1_CSD_OVERWRITE;
}

static void test_write_is_rejected(const sd_card_t *card, uint32_t address) {
	if (!sd_start_block_write(address, MCI_DATA_TIMEOUT_CYCLES))
		return;

	uint32_t r1;
	uint32_t errors = sd_wait_programming(card, MCI_DATA_WAIT_MS, &r1);
	MCI_DATACTRL = 0;
	test_eq_u32("the card reports WP_VIOLATION after CMD24", SD_R1_WP_VIOLATION, errors & SD_R1_WP_VIOLATION);
	test_eq_u32("the card discards the block and returns to transfer", SD_STATE_TRAN, sd_r1_get_state(r1));
}

static void test_csd_write_protection(const sd_card_t *card, uint32_t address) {
	test_category("Temporary write protection in the CSD");

	uint8_t original_flags = card->csd[SD_CSD_FLAGS_OFFSET] & ~SD_CSD_TMP_WRITE_PROTECT;
	uint32_t errors = sd_program_csd_flags(card, original_flags | SD_CSD_TMP_WRITE_PROTECT);
	test_eq_u32("CMD27 sets TMP_WRITE_PROTECT", 0, errors);

	uint8_t csd[16];
	sd_read_csd(card, csd);
	test_eq_u32("CMD9 returns the new flags", original_flags | SD_CSD_TMP_WRITE_PROTECT, csd[SD_CSD_FLAGS_OFFSET]);
	test_eq_u32("CMD9 returns a CSD with a valid CRC7", sd_crc7(csd, 15), csd[15] >> 1);
	test_write_is_rejected(card, address);

	test_eq_u32("CMD27 restores the flags", 0, sd_program_csd_flags(card, original_flags));
	uint8_t unprotected_csd[16];
	sd_read_csd(card, unprotected_csd);
	test_eq_u32("CMD9 returns the restored flags", original_flags, unprotected_csd[SD_CSD_FLAGS_OFFSET]);

	memcpy(csd, unprotected_csd, sizeof(csd));
	csd[0] ^= 1;
	csd[15] = (sd_crc7(csd, 15) << 1) | 1;
	errors = sd_write_register(card, SD_PROGRAM_CSD, csd, SD_CSD_SIZE_LOG2) & SD_R1_CSD_OVERWRITE;
	test_eq_u32("CMD27 with another read-only part reports CSD_OVERWRITE", SD_R1_CSD_OVERWRITE, errors);
	sd_read_csd(card, csd);
	test_eq_memory("the rejected CSD is not stored", unprotected_csd, csd, sizeof(csd));
}

static uint32_t sd_read_group_protection(uint32_t address) {
	MCI_CLEAR = MCI_DATA_CLEAR;
	MCI_DATATIMER = MCI_DATA_TIMEOUT_CYCLES;
	MCI_DATALENGTH = 1 << SD_WRITE_PROT_SIZE_LOG2;
	MCI_DATACTRL = MCI_DATACTRL_ENABLE | MCI_DATACTRL_DIRECTION_READ | MCI_DATACTRL_MODE_BLOCK |
		(SD_WRITE_PROT_SIZE_LOG2 << MCI_DATACTRL_BLOCKSIZE_SHIFT);
	stopwatch_usleep_wd(MCI_WRITE_GAP_US);
	uint32_t status = mci_execute_command(SD_SEND_WRITE_PROT, address, SD_RESPONSE_SHORT);
	test_eq_u32("CMD30 response passes the CRC check", MCI_STATUS_CMDRESPEND, status);
	uint32_t data_status = mci_wait_data_status(MCI_STATUS_DATAEND | MCI_DATA_ERRORS);
	test_eq_u32("CMD30 sends 32 bits", MCI_STATUS_DATAEND, data_status & (MCI_STATUS_DATAEND | MCI_DATA_ERRORS));
	uint32_t protection = __builtin_bswap32(MCI_FIFO(0));
	MCI_DATACTRL = 0;
	return protection;
}

static void test_group_write_protection(const sd_card_t *card, uint32_t address) {
	test_category("Write protection of a group");
	if (sd_register_get_bits(card->csd, SD_CSD_WP_GRP_ENABLE_BIT, 1) == 0) {
		uint32_t status = mci_execute_command(SD_SEND_WRITE_PROT, address, SD_RESPONSE_SHORT);
		test_eq_u32("CMD30 is illegal without protection groups", MCI_STATUS_CMDTIMEOUT, status);
		sd_get_status(card);
		return;
	}

	uint32_t original = sd_read_group_protection(address);
	printf("# protected groups: %08lX\n", original);
	if (!test_eq_u32("the group is writable before the test", 0, original & 1))
		return;

	mci_execute_command(SD_SET_WRITE_PROT, address, SD_RESPONSE_SHORT);
	test_eq_u32("CMD28 completes", SD_STATE_TRAN, sd_wait_transfer_state(card));
	test_eq_u32("bit 0 shows the addressed group", original | 1, sd_read_group_protection(address));
	test_write_is_rejected(card, address);
	mci_execute_command(SD_CLR_WRITE_PROT, address, SD_RESPONSE_SHORT);
	test_eq_u32("CMD29 completes", SD_STATE_TRAN, sd_wait_transfer_state(card));
	test_eq_u32("the group is writable again", original, sd_read_group_protection(address));
}

static uint32_t sd_execute_lock(const sd_card_t *card, enum sd_lock_mode mode, const char *password) {
	uint8_t block[SD_LOCK_BLOCK_SIZE] = { mode, strlen(password) };
	memcpy(block + SD_LOCK_HEADER_SIZE, password, strlen(password));
	mci_execute_command(SD_SET_BLOCKLEN, SD_LOCK_BLOCK_SIZE, SD_RESPONSE_SHORT);
	uint32_t r1 = sd_write_register(card, SD_LOCK_UNLOCK, block, SD_LOCK_BLOCK_SIZE_LOG2);
	mci_execute_command(SD_SET_BLOCKLEN, SD_BLOCK_SIZE, SD_RESPONSE_SHORT);
	return r1 & (SD_R1_LOCK_UNLOCK_FAILED | SD_R1_CARD_IS_LOCKED);
}

static bool mmc_select(sd_card_t *card) {
	mci_execute_command(SD_GO_IDLE_STATE, 0, SD_RESPONSE_NONE);
	stopwatch_t start = stopwatch_get();
	do {
		mci_execute_command(MMC_SEND_OP_COND, SD_OCR_VOLTAGE_WINDOW, SD_RESPONSE_SHORT);
		card->ocr = MCI_RESPONSE0;
		test_watchdog_serve();
	} while ((card->ocr & SD_OCR_BUSY) == 0 && stopwatch_elapsed_ms(start) < SD_READY_WAIT_MS);

	card->rca = MMC_RCA;
	mci_execute_command(SD_ALL_SEND_CID, 0, SD_RESPONSE_LONG);
	mci_execute_command(SD_SEND_RELATIVE_ADDR, card->rca << 16, SD_RESPONSE_SHORT);
	mci_execute_command(SD_SEND_CSD, card->rca << 16, SD_RESPONSE_LONG);
	mci_read_long_response(card->csd);
	uint32_t status = mci_execute_command(SD_SELECT_CARD, card->rca << 16, SD_RESPONSE_SHORT);
	return test_eq_u32("CMD7 selects the MMC", MCI_STATUS_CMDRESPEND, status);
}

static bool sd_is_mmc(void) {
	mci_execute_command(SD_GO_IDLE_STATE, 0, SD_RESPONSE_NONE);
	uint32_t status = sd_execute_app_command(SD_APP_SEND_OP_COND, SD_OCR_VOLTAGE_WINDOW, SD_RESPONSE_SHORT);
	return status != MCI_STATUS_CMDCRCFAIL;
}

static bool sd_card_select(sd_card_t *card) {
	if (card->is_mmc)
		return mmc_select(card);
	return test_card_identification(card) && test_card_selection(card);
}

static void test_locked_card(const sd_card_t *card) {
	uint32_t status = mci_execute_command(SD_READ_SINGLE_BLOCK, 0, SD_RESPONSE_SHORT);
	uint32_t r1 = sd_get_status(card);
	printf("# CMD17 on the locked card: STATUS=%08lX, next R1=%08lX\n", status, r1);
	test_eq_u32("the locked card does not answer CMD17", MCI_STATUS_CMDTIMEOUT, status);
	test_eq_u32("the next status reports only an illegal command on a locked card",
		SD_R1_ILLEGAL_COMMAND | SD_R1_CARD_IS_LOCKED,
		r1 & (SD_R1_ILLEGAL_COMMAND | SD_R1_CARD_IS_LOCKED | SD_R1_LOCK_UNLOCK_FAILED));
}

static void test_password(sd_card_t *card) {
	static const char OLD_PASSWORD[] = "pmb887x";
	static const char NEW_PASSWORD[] = "test";
	static const char BOTH_PASSWORDS[] = "pmb887xtest";
	static const char WRONG_PASSWORD[] = "wrong";
	const uint32_t FAILED = SD_R1_LOCK_UNLOCK_FAILED;
	const uint32_t LOCKED = SD_R1_CARD_IS_LOCKED;

	test_category("Password");
	test_eq_u32("locking without a password fails", FAILED, sd_execute_lock(card, SD_LOCK_MODE_LOCK, OLD_PASSWORD));
	test_eq_u32("setting a password leaves the card unlocked", 0,
		sd_execute_lock(card, SD_LOCK_MODE_SET_PASSWORD, OLD_PASSWORD));
	test_eq_u32("a wrong password does not lock", FAILED, sd_execute_lock(card, SD_LOCK_MODE_LOCK, WRONG_PASSWORD));
	test_eq_u32("unlocking an unlocked card fails", FAILED, sd_execute_lock(card, SD_LOCK_MODE_UNLOCK, OLD_PASSWORD));
	test_eq_u32("the password locks the card", LOCKED, sd_execute_lock(card, SD_LOCK_MODE_LOCK, OLD_PASSWORD));
	test_locked_card(card);
	test_eq_u32("a wrong password does not unlock", FAILED | LOCKED,
		sd_execute_lock(card, SD_LOCK_MODE_UNLOCK, WRONG_PASSWORD));
	test_eq_u32("the password unlocks the card", 0, sd_execute_lock(card, SD_LOCK_MODE_UNLOCK, OLD_PASSWORD));
	test_eq_u32("the old and new passwords together replace it", 0,
		sd_execute_lock(card, SD_LOCK_MODE_SET_PASSWORD, BOTH_PASSWORDS));

	test_category("Password after a power cycle");
	sd_power_on();
	if (!sd_card_select(card))
		return;
	test_eq_u32("the card is locked after power on", LOCKED, sd_get_status(card) & LOCKED);
	test_eq_u32("the replaced password is not accepted", FAILED | LOCKED,
		sd_execute_lock(card, SD_LOCK_MODE_UNLOCK, OLD_PASSWORD));
	test_eq_u32("clearing the password unlocks the card", 0,
		sd_execute_lock(card, SD_LOCK_MODE_CLEAR_PASSWORD, NEW_PASSWORD));
	test_eq_u32("a cleared password does not lock", FAILED, sd_execute_lock(card, SD_LOCK_MODE_LOCK, NEW_PASSWORD));
}

static bool sd_clear_test_password(const sd_card_t *card) {
	static const char *const PASSWORDS[] = { "pmb887x", "test", "pmb887xtest" };
	for (size_t i = 0; i < ARRAY_SIZE(PASSWORDS) && (sd_get_status(card) & SD_R1_CARD_IS_LOCKED) != 0; i++)
		sd_execute_lock(card, SD_LOCK_MODE_CLEAR_PASSWORD, PASSWORDS[i]);
	return test_eq_u32("the card is unlocked before the test", 0, sd_get_status(card) & SD_R1_CARD_IS_LOCKED);
}

static void test_protection(sd_card_t *card) {
	card->is_mmc = sd_is_mmc();
	printf("# card type: %s\n", card->is_mmc ? "MMC" : "SD");
	if (!sd_card_select(card) || !sd_clear_test_password(card))
		return;

	uint32_t block = sd_csd_get_capacity(card->csd) / SD_BLOCK_SIZE / 2;
	uint32_t address = card->is_high_capacity ? block : block * SD_BLOCK_SIZE;
	test_csd_write_protection(card, address);
	test_group_write_protection(card, address);
	test_password(card);

	test_category("Write without protection");
	if (sd_start_block_write(address, MCI_DATA_TIMEOUT_CYCLES))
		test_written_block(card, address);
}

static bool test_pattern_write(const sd_card_t *card, uint32_t address) {
	for (size_t i = 0; i < ARRAY_SIZE(fifo_block); i++)
		fifo_block[i] = ERASE_PATTERN + i;
	uint32_t status = mci_execute_command(SD_WRITE_BLOCK, address, SD_RESPONSE_SHORT);
	if (!test_eq_u32("CMD24 response passes the CRC check", MCI_STATUS_CMDRESPEND, status))
		return false;
	mci_send_block(fifo_block, SD_BLOCK_SIZE_LOG2, MCI_DATA_TIMEOUT_CYCLES);
	test_written_block(card, address);
	return true;
}

static void test_erased_block(uint32_t address) {
	mci_block_read_t read = mci_read_block_pio(SD_READ_SINGLE_BLOCK, address, second_block, &MCI_FIFO(0), 0);
	MCI_DATACTRL = 0;
	test_eq_u32("the erased block is readable", ARRAY_SIZE(second_block), read.words);
	printf("# erased word: %08lX\n", second_block[0]);
	test_check("erased bits read all zeros or all ones", second_block[0] == 0 || second_block[0] == 0xFFFFFFFF);
	size_t same_words = 0;
	while (same_words < ARRAY_SIZE(second_block) && second_block[same_words] == second_block[0])
		same_words++;
	test_eq_u32("the whole block is erased", ARRAY_SIZE(second_block), same_words);
}

static bool test_locked_card_erase(const sd_card_t *card) {
	const uint8_t mode = SD_LOCK_MODE_FORCE_ERASE;

	mci_execute_command(SD_SET_BLOCKLEN, sizeof(mode), SD_RESPONSE_SHORT);
	stopwatch_t start = stopwatch_get();
	if (!sd_send_register(SD_LOCK_UNLOCK, &mode, 0))
		return false;
	uint32_t first_r1 = sd_get_status(card);
	uint32_t r1;
	uint32_t errors = first_r1 | sd_wait_programming(card, SD_FORCE_ERASE_WAIT_MS, &r1);
	MCI_DATACTRL = 0;
	printf("# force erase: %lu ms, first R1=%08lX, last R1=%08lX\n", (uint32_t) stopwatch_elapsed_ms(start),
		first_r1, r1);
	mci_execute_command(SD_SET_BLOCKLEN, SD_BLOCK_SIZE, SD_RESPONSE_SHORT);

	test_eq_u32("the card stays locked while it erases", SD_R1_CARD_IS_LOCKED, first_r1 & SD_R1_CARD_IS_LOCKED);
	test_eq_u32("the card accepts the force erase", 0, errors & SD_R1_LOCK_UNLOCK_FAILED);
	test_eq_u32("the erase finishes", SD_STATE_TRAN, sd_r1_get_state(r1));
	return test_eq_u32("the erase unlocks the card", 0, sd_get_status(card) & SD_R1_CARD_IS_LOCKED);
}

static bool test_password_erase(const sd_card_t *card) {
	static const char PASSWORD[] = "pmb887x";

	test_eq_u32("the password is set", 0, sd_execute_lock(card, SD_LOCK_MODE_SET_PASSWORD, PASSWORD));
	test_eq_u32("the password locks the card", SD_R1_CARD_IS_LOCKED,
		sd_execute_lock(card, SD_LOCK_MODE_LOCK, PASSWORD));
	if (!test_locked_card_erase(card))
		return false;
	return test_eq_u32("the password is cleared", SD_R1_LOCK_UNLOCK_FAILED,
		sd_execute_lock(card, SD_LOCK_MODE_LOCK, PASSWORD));
}

static void test_protected_card_erase(const sd_card_t *card, uint32_t address) {
	bool has_groups = sd_register_get_bits(card->csd, SD_CSD_WP_GRP_ENABLE_BIT, 1) != 0;
	if (has_groups) {
		mci_execute_command(SD_SET_WRITE_PROT, address, SD_RESPONSE_SHORT);
		test_eq_u32("CMD28 completes", SD_STATE_TRAN, sd_wait_transfer_state(card));
		test_eq_u32("the group is protected", 1, sd_read_group_protection(address) & 1);
	}
	uint8_t flags = card->csd[SD_CSD_FLAGS_OFFSET] & ~SD_CSD_TMP_WRITE_PROTECT;
	test_eq_u32("CMD27 sets TMP_WRITE_PROTECT", 0, sd_program_csd_flags(card, flags | SD_CSD_TMP_WRITE_PROTECT));

	if (!test_password_erase(card))
		return;

	uint8_t csd[16];
	sd_read_csd(card, csd);
	test_eq_u32("TMP_WRITE_PROTECT is cleared", flags, csd[SD_CSD_FLAGS_OFFSET]);
	if (has_groups)
		test_eq_u32("the group protection is cleared", 0, sd_read_group_protection(address) & 1);
	test_pattern_write(card, address);
}

static void test_force_erase(sd_card_t *card) {
	card->is_mmc = sd_is_mmc();
	printf("# card type: %s\n", card->is_mmc ? "MMC" : "SD");
	if (!sd_card_select(card))
		return;
	if ((sd_get_status(card) & SD_R1_CARD_IS_LOCKED) != 0) {
		test_category("Force erase of a card locked before the test");
		if (!test_locked_card_erase(card))
			return;
	}

	uint32_t blocks = sd_csd_get_capacity(card->csd) / SD_BLOCK_SIZE;
	uint32_t address = card->is_high_capacity ? blocks / 2 : blocks / 2 * SD_BLOCK_SIZE;
	uint32_t last_address = card->is_high_capacity ? blocks - 1 : (blocks - 1) * SD_BLOCK_SIZE;
	printf("# %lu blocks\n", blocks);

	test_category("Force erase of a locked card");
	if (!test_pattern_write(card, address) || !test_pattern_write(card, last_address))
		return;
	if (!test_password_erase(card))
		return;
	test_erased_block(address);
	test_erased_block(last_address);

	test_category("Force erase of a locked and write-protected card");
	test_protected_card_erase(card, address);
}
#endif

int main(void) {
	test_start(TEST_MMC_CAPACITY ? "MMC CSD capacity" : "MMCI SD card test");

#if defined(PMB8876) && defined(GPIO_MMC_VCC_EN) && defined(GPIO_MMC_CD)
	if (sd_is_card_present()) {
		sd_card_t card = { 0 };
		sd_power_on();
		if (TEST_MMC_REGISTERS) {
			test_mmc_registers();
		} else if (TEST_MMC_CAPACITY) {
			test_mmc_capacity();
		} else if (TEST_PROTECTION) {
			test_protection(&card);
		} else if (TEST_FORCE_ERASE) {
			test_force_erase(&card);
		} else if (!test_card_identification(&card) || !test_card_selection(&card)) {
			printf("# the card is not usable\n");
		} else if (TEST_WRITE) {
			test_block_write(&card);
		} else {
			test_block_read();
			test_dma_block_read("Single block read through DMA", (uint32_t) &MCI_FIFO(0), 0);
			test_multi_block_read(&card);
			test_window_block_read();
			test_dma_block_read("Single block read through the FIFO window by DMA", MCI_FIFO_WINDOW_BASE,
				DMAC_CH_CONTROL_SI);
			test_bus_width_mismatch(&card);
		}
	} else {
		test_skip("SD card", "MMC_CD reports an empty slot");
	}
#else
	test_skip("SD card", "board without MMCI power and card-detect pins");
#endif
	return test_finish();
}
