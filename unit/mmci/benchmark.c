#include <pmb887x.h>
#include <string.h>

#include "dmac.h"
#include "test.h"

#ifndef BENCHMARK_WRITES
#define BENCHMARK_WRITES 0
#endif

#define MCI_CLC_RMC 4
#define MCI_IDENTIFICATION_CLKDIV 59
#define MCI_TRANSFER_CLKDIV 0
#define MCI_WRITE_GAP_US 1
#define MCI_COMMAND_WAIT_MS 100
#define MCI_DATA_WAIT_MS 2000
#define MCI_DATA_TIMEOUT_CYCLES 0x00FFFFFF
#define MCI_DMA_CHANNEL 0
#define MCI_FIFO_HALF_WORDS 8

#define CARD_POWER_RAMP_MS 10
#define CARD_INITIALIZATION_CLOCKS_MS 1
#define CARD_READY_WAIT_MS 1000
#define CARD_BLOCK_SIZE 512
#define CARD_BLOCK_SIZE_LOG2 9
#define CARD_BLOCK_WORDS (CARD_BLOCK_SIZE / 4)
#define CARD_MAX_BYTE_ADDRESSED_BLOCKS (1U << 22)
#define CARD_VOLTAGE_WINDOW 0x00FF8000
#define CARD_IF_COND 0x1AA
#define CARD_MMC_RCA 1
#define CARD_OCR_HIGH_CAPACITY BIT(30)
#define CARD_OCR_READY BIT(31)
#define CARD_STATUS_ERRORS 0xFDF90008
#define CARD_STATUS_READY_FOR_DATA BIT(8)
#define CARD_STATUS_STATE GENMASK(12, 9)
#define CARD_STATUS_STATE_TRANSFER (4 << 9)

#define ACCESS_SAMPLES 64
#define READ_BLOCKS 256
#define WRITE_BLOCKS 64
#define MAX_TRANSFER_BLOCKS 16
#define RANDOM_SEED 2463534242U

#define MCI_COMMAND_STATUS ( \
	MCI_STATUS_CMDCRCFAIL | \
	MCI_STATUS_CMDTIMEOUT | \
	MCI_STATUS_CMDRESPEND | \
	MCI_STATUS_CMDSENT \
)
#define MCI_DATA_ERRORS ( \
	MCI_STATUS_DATACRCFAIL | \
	MCI_STATUS_DATATIMEOUT | \
	MCI_STATUS_TXUNDERRUN | \
	MCI_STATUS_RXOVERRUN | \
	MCI_STATUS_STARTBITERR \
)
#define MCI_CLEAR_ALL ( \
	MCI_CLEAR_CMDCRCFAILCLR | \
	MCI_CLEAR_DATACRCFAILCLR | \
	MCI_CLEAR_CMDTIMEOUTCLR | \
	MCI_CLEAR_DATATIMEOUTCLR | \
	MCI_CLEAR_TXUNDERRUNCLR | \
	MCI_CLEAR_RXOVERRUNCLR | \
	MCI_CLEAR_CMDRESPENDCLR | \
	MCI_CLEAR_CMDSENTCLR | \
	MCI_CLEAR_DATAENDCLR | \
	MCI_CLEAR_STARTBITERRCLR | \
	MCI_CLEAR_DATABLOCKENDCLR \
)

enum card_command {
	CARD_GO_IDLE_STATE = 0,
	CARD_MMC_SEND_OP_COND = 1,
	CARD_ALL_SEND_CID = 2,
	CARD_RELATIVE_ADDR = 3,
	CARD_SELECT = 7,
	CARD_SEND_IF_COND = 8,
	CARD_SEND_CSD = 9,
	CARD_STOP_TRANSMISSION = 12,
	CARD_SEND_STATUS = 13,
	CARD_SET_BLOCKLEN = 16,
	CARD_READ_SINGLE_BLOCK = 17,
	CARD_READ_MULTIPLE_BLOCK = 18,
	CARD_WRITE_BLOCK = 24,
	CARD_WRITE_MULTIPLE_BLOCK = 25,
	CARD_SD_SEND_OP_COND = 41,
	CARD_APP_CMD = 55,
};

enum card_response {
	CARD_RESPONSE_NONE = 0,
	CARD_RESPONSE_SHORT = MCI_COMMAND_RESPONSE,
	CARD_RESPONSE_LONG = MCI_COMMAND_RESPONSE | MCI_COMMAND_LONGRSP,
};

#if defined(PMB8876) && defined(GPIO_MMC_VCC_EN) && defined(GPIO_MMC_CD)
typedef struct card_t card_t;

struct card_t {
	bool is_mmc;
	bool is_sector_addressed;
	uint32_t rca;
	uint32_t blocks;
};

typedef struct write_timing_t write_timing_t;

struct write_timing_t {
	uint32_t data_end_us;
	uint32_t ready_us;
};

static uint32_t buffer[MAX_TRANSFER_BLOCKS * CARD_BLOCK_WORDS];
static uint32_t verify_buffer[MAX_TRANSFER_BLOCKS * CARD_BLOCK_WORDS];
static uint32_t samples_us[READ_BLOCKS];
static uint32_t ready_samples_us[WRITE_BLOCKS];
static const uint32_t TRANSFER_BLOCKS[] = { 1, 4, MAX_TRANSFER_BLOCKS };

static uint32_t card_execute_command(enum card_command command, uint32_t argument, enum card_response response) {
	MCI_CLEAR = MCI_CLEAR_ALL;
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

static uint32_t register_get_bits(const uint32_t *words, uint32_t lsb, uint32_t width) {
	uint32_t value = 0;
	for (uint32_t bit = lsb + width; bit-- > lsb;)
		value = (value << 1) | ((words[3 - (bit / 32)] >> (bit % 32)) & 1);
	return value;
}

static uint32_t csd_get_blocks(const uint32_t *csd, bool is_mmc) {
	if (!is_mmc && register_get_bits(csd, 126, 2) == 1)
		return (register_get_bits(csd, 48, 22) + 1) * 1024;

	uint32_t read_bl_len = register_get_bits(csd, 80, 4);
	uint32_t c_size = register_get_bits(csd, 62, 12);
	uint32_t c_size_mult = register_get_bits(csd, 47, 3);
	return (c_size + 1) << (c_size_mult + 2 + read_bl_len - CARD_BLOCK_SIZE_LOG2);
}

static void mci_configure_clock(void) {
	CGU_CON3 = (CGU_CON3 & ~(CGU_CON3_MMCI_CLKSEL | CGU_CON3_MMCI_CLKDIV)) |
		CGU_CON3_MMCI_CLKSEL_PHASE4 | CGU_CON3_MMCI_CLKDIV_DIV1;
	MMCI_CLC = MCI_CLC_RMC << MOD_CLC_RMC_SHIFT;
}

static uint32_t mci_set_clock(uint32_t clkdiv) {
	MCI_CLOCK = MCI_CLOCK_ENABLE | (clkdiv << MCI_CLOCK_CLKDIV_SHIFT);
	stopwatch_usleep_wd(MCI_WRITE_GAP_US);
	return cpu_get_phase_freq(4) / MCI_CLC_RMC / (2 * (clkdiv + 1));
}

static void card_power_on(void) {
	mci_configure_clock();
	MCI_MASK0 = 0;
	MCI_MASK1 = 0;
	MCI_COMMAND = 0;
	MCI_DATACTRL = 0;
	MCI_POWER = MCI_POWER_CTRL_POWER_OFF;
	gpio_init_output(GPIO_MMC_VCC_EN, GPIO_OS_NONE, GPIO_PS_MANUAL, false, GPIO_PPEN_PUSHPULL, GPIO_PDPU_NONE,
		GPIO_ENAQ_OFF);
	stopwatch_msleep_wd(CARD_POWER_RAMP_MS);

	GPIO_PIN(GPIO_MMCI_CLK) = GPIO_IS_ALT0 | GPIO_OS_ALT0 | GPIO_PS_ALT;
	GPIO_PIN(GPIO_MMCI_CMD) = GPIO_IS_ALT0 | GPIO_OS_ALT0 | GPIO_PS_ALT | GPIO_PDPU_PULLUP;
	GPIO_PIN(GPIO_MMCI_DAT0) = GPIO_IS_ALT0 | GPIO_OS_ALT0 | GPIO_PS_ALT | GPIO_PDPU_PULLUP;
	gpio_set(GPIO_MMC_VCC_EN, true);
	MCI_POWER = MCI_POWER_CTRL_POWER_UP;
	stopwatch_msleep_wd(CARD_POWER_RAMP_MS);
	MCI_POWER = MCI_POWER_CTRL_POWER_ON;
	stopwatch_usleep_wd(MCI_WRITE_GAP_US);
	mci_set_clock(MCI_IDENTIFICATION_CLKDIV);
	stopwatch_msleep_wd(CARD_INITIALIZATION_CLOCKS_MS);
}

static bool card_is_present(void) {
	gpio_init_input(GPIO_MMC_CD, GPIO_IS_NONE, GPIO_PS_MANUAL, GPIO_PDPU_NONE, GPIO_ENAQ_OFF);
	return !gpio_get(GPIO_MMC_CD);
}

static bool card_wait_operating(enum card_command command, uint32_t *ocr) {
	card_execute_command(CARD_GO_IDLE_STATE, 0, CARD_RESPONSE_NONE);
	if (command == CARD_SD_SEND_OP_COND)
		card_execute_command(CARD_SEND_IF_COND, CARD_IF_COND, CARD_RESPONSE_SHORT);

	stopwatch_t start = stopwatch_get();
	do {
		if (command == CARD_SD_SEND_OP_COND)
			card_execute_command(CARD_APP_CMD, 0, CARD_RESPONSE_SHORT);
		uint32_t status = card_execute_command(command, CARD_OCR_HIGH_CAPACITY | CARD_VOLTAGE_WINDOW,
			CARD_RESPONSE_SHORT);
		if (status == MCI_STATUS_CMDTIMEOUT)
			return false;
		*ocr = MCI_RESPONSE0;
	} while ((*ocr & CARD_OCR_READY) == 0 && stopwatch_elapsed_ms(start) < CARD_READY_WAIT_MS);
	return (*ocr & CARD_OCR_READY) != 0;
}

static bool card_identify(card_t *card) {
	uint32_t ocr = 0;
	if (!card_wait_operating(CARD_SD_SEND_OP_COND, &ocr)) {
		card->is_mmc = true;
		if (!card_wait_operating(CARD_MMC_SEND_OP_COND, &ocr))
			return false;
	}
	card->is_sector_addressed = (ocr & CARD_OCR_HIGH_CAPACITY) != 0;

	card_execute_command(CARD_ALL_SEND_CID, 0, CARD_RESPONSE_LONG);
	uint32_t new_rca = card->is_mmc ? CARD_MMC_RCA : 0;
	if (card_execute_command(CARD_RELATIVE_ADDR, new_rca << 16, CARD_RESPONSE_SHORT) != MCI_STATUS_CMDRESPEND)
		return false;
	card->rca = card->is_mmc ? new_rca : MCI_RESPONSE0 >> 16;

	if (card_execute_command(CARD_SEND_CSD, card->rca << 16, CARD_RESPONSE_LONG) != MCI_STATUS_CMDRESPEND)
		return false;
	uint32_t csd[4] = { MCI_RESPONSE0, MCI_RESPONSE1, MCI_RESPONSE2, MCI_RESPONSE3 };
	bool has_capacity_in_ext_csd = card->is_mmc && card->is_sector_addressed;
	card->blocks = has_capacity_in_ext_csd ? CARD_MAX_BYTE_ADDRESSED_BLOCKS : csd_get_blocks(csd, card->is_mmc);
	printf("# %s, %s addressed, OCR=%08lX, CSD=%08lX%08lX%08lX%08lX\n", card->is_mmc ? "MMC" : "SD",
		card->is_sector_addressed ? "sector" : "byte", ocr, csd[0], csd[1], csd[2], csd[3]);
	printf("# %lu KiB used for addressing\n", card->blocks / 2);

	uint32_t status = card_execute_command(CARD_SELECT, card->rca << 16, CARD_RESPONSE_SHORT);
	if (!card->is_sector_addressed)
		status = card_execute_command(CARD_SET_BLOCKLEN, CARD_BLOCK_SIZE, CARD_RESPONSE_SHORT);
	return status == MCI_STATUS_CMDRESPEND;
}

static uint32_t card_get_address(const card_t *card, uint32_t block) {
	return card->is_sector_addressed ? block : block * CARD_BLOCK_SIZE;
}

static bool card_wait_ready(const card_t *card) {
	stopwatch_t start = stopwatch_get();
	uint32_t errors = 0;
	do {
		if (card_execute_command(CARD_SEND_STATUS, card->rca << 16, CARD_RESPONSE_SHORT) != MCI_STATUS_CMDRESPEND)
			return false;
		uint32_t status = MCI_RESPONSE0;
		errors |= status & CARD_STATUS_ERRORS;
		bool is_ready = (status & CARD_STATUS_READY_FOR_DATA) != 0;
		if (is_ready && (status & CARD_STATUS_STATE) == CARD_STATUS_STATE_TRANSFER)
			return errors == 0;
	} while (stopwatch_elapsed_ms(start) < MCI_DATA_WAIT_MS);
	return false;
}

static void mci_start_dma(uint32_t source, uint32_t destination, uint32_t control, uint32_t config) {
	DMAC_CONFIG = 0;
	DMAC_CH_CONFIG(MCI_DMA_CHANNEL) = 0;
	DMAC_TC_CLEAR = BIT(MCI_DMA_CHANNEL);
	DMAC_ERR_CLEAR = BIT(MCI_DMA_CHANNEL);
	DMAC_CONFIG = DMAC_CONFIG_ENABLE;
	DMAC_SYNC = 0;
	DMAC_CH_SRC_ADDR(MCI_DMA_CHANNEL) = source;
	DMAC_CH_DST_ADDR(MCI_DMA_CHANNEL) = destination;
	DMAC_CH_LLI(MCI_DMA_CHANNEL) = 0;
	DMAC_CH_CONTROL(MCI_DMA_CHANNEL) = control | DMAC_CH_CONTROL_SB_SIZE_SZ_8 | DMAC_CH_CONTROL_DB_SIZE_SZ_8 |
		DMAC_CH_CONTROL_S_WIDTH_DWORD | DMAC_CH_CONTROL_D_WIDTH_DWORD | DMAC_CH_CONTROL_I;
	DMAC_CH_CONFIG(MCI_DMA_CHANNEL) = config | DMAC_CH_CONFIG_ENABLE;
}

static void mci_start_data(uint32_t blocks, uint32_t flags) {
	MCI_CLEAR = MCI_CLEAR_ALL;
	MCI_DATATIMER = MCI_DATA_TIMEOUT_CYCLES;
	MCI_DATALENGTH = blocks * CARD_BLOCK_SIZE;
	MCI_DATACTRL = MCI_DATACTRL_ENABLE | MCI_DATACTRL_MODE_BLOCK | flags |
		(CARD_BLOCK_SIZE_LOG2 << MCI_DATACTRL_BLOCKSIZE_SHIFT);
}

static bool mci_wait_data_end(void) {
	stopwatch_t start = stopwatch_get();
	while ((MCI_STATUS & (MCI_STATUS_DATAEND | MCI_DATA_ERRORS)) == 0 &&
		stopwatch_elapsed_ms(start) < MCI_DATA_WAIT_MS)
		test_watchdog_serve();
	return (MCI_STATUS & (MCI_STATUS_DATAEND | MCI_DATA_ERRORS)) == MCI_STATUS_DATAEND;
}

static bool mci_wait_dma_end(void) {
	stopwatch_t start = stopwatch_get();
	while ((DMAC_RAW_TC_STATUS & BIT(MCI_DMA_CHANNEL)) == 0 && stopwatch_elapsed_ms(start) < MCI_DATA_WAIT_MS)
		test_watchdog_serve();
	return (DMAC_RAW_TC_STATUS & BIT(MCI_DMA_CHANNEL)) != 0;
}

static void mci_stop_data(void) {
	MCI_DATACTRL = 0;
	DMAC_CH_CONFIG(MCI_DMA_CHANNEL) = 0;
	stopwatch_usleep_wd(MCI_WRITE_GAP_US);
}

static bool card_measure_access(const card_t *card, uint32_t block, uint32_t *access_us) {
	mci_start_data(1, MCI_DATACTRL_DIRECTION_READ);
	stopwatch_usleep_wd(MCI_WRITE_GAP_US);
	MCI_ARGUMENT = card_get_address(card, block);
	MCI_COMMAND = CARD_READ_SINGLE_BLOCK | CARD_RESPONSE_SHORT | MCI_COMMAND_ENABLE;
	while ((MCI_STATUS & MCI_COMMAND_STATUS) == 0);

	stopwatch_t start = stopwatch_get();
	while ((MCI_STATUS & (MCI_STATUS_RXDATAAVLBL | MCI_DATA_ERRORS)) == 0);
	stopwatch_t end = stopwatch_get();

	while ((MCI_STATUS & (MCI_STATUS_DATAEND | MCI_DATA_ERRORS)) == 0) {
		if ((MCI_STATUS & MCI_STATUS_RXFIFOHALFFULL) != 0) {
			for (size_t i = 0; i < MCI_FIFO_HALF_WORDS; i++)
				(void) MCI_FIFO(0);
		}
	}
	*access_us = (end - start) / NS_PER_US;
	bool is_complete = mci_wait_data_end();
	MCI_COMMAND = 0;
	mci_stop_data();
	return is_complete;
}

static bool card_read(const card_t *card, uint32_t block, uint32_t blocks, uint32_t *destination) {
	uint32_t control = (blocks * CARD_BLOCK_WORDS) | MCI_DMA_RX_AHB | DMAC_CH_CONTROL_D_AHB1 | DMAC_CH_CONTROL_DI;
	dmac_request_select(MCI_DMA_RX_REQUEST, MCI_DMA_RX_SELECT);
	mci_start_dma((uint32_t) &MCI_FIFO(0), (uint32_t) destination, control,
		(MCI_DMA_RX_REQUEST << DMAC_CH_CONFIG_SRC_PERIPH_SHIFT) | DMAC_CH_CONFIG_FLOW_CTRL_PER2MEM_PER);
	mci_start_data(blocks, MCI_DATACTRL_DIRECTION_READ | MCI_DATACTRL_DMAENABLE);
	stopwatch_usleep_wd(MCI_WRITE_GAP_US);

	enum card_command command = blocks > 1 ? CARD_READ_MULTIPLE_BLOCK : CARD_READ_SINGLE_BLOCK;
	uint32_t status = card_execute_command(command, card_get_address(card, block), CARD_RESPONSE_SHORT);
	bool is_complete = status == MCI_STATUS_CMDRESPEND && mci_wait_dma_end() && mci_wait_data_end();
	mci_stop_data();
	if (blocks > 1)
		card_execute_command(CARD_STOP_TRANSMISSION, 0, CARD_RESPONSE_SHORT);
	return is_complete;
}

static bool card_write(const card_t *card, uint32_t block, uint32_t blocks, write_timing_t *timing) {
	enum card_command command = blocks > 1 ? CARD_WRITE_MULTIPLE_BLOCK : CARD_WRITE_BLOCK;
	stopwatch_t start = stopwatch_get();
	uint32_t status = card_execute_command(command, card_get_address(card, block), CARD_RESPONSE_SHORT);
	if (status != MCI_STATUS_CMDRESPEND || (MCI_RESPONSE0 & CARD_STATUS_ERRORS) != 0)
		return false;

	uint32_t control = (blocks * CARD_BLOCK_WORDS) | DMAC_CH_CONTROL_S_AHB1 | MCI_DMA_TX_AHB | DMAC_CH_CONTROL_SI;
	dmac_request_select(MCI_DMA_TX_REQUEST, MCI_DMA_TX_SELECT);
	mci_start_dma((uint32_t) buffer, (uint32_t) &MCI_FIFO(0), control,
		(MCI_DMA_TX_REQUEST << DMAC_CH_CONFIG_DST_PERIPH_SHIFT) | DMAC_CH_CONFIG_FLOW_CTRL_MEM2PER_PER);
	mci_start_data(blocks, MCI_DATACTRL_DIRECTION_WRITE | MCI_DATACTRL_DMAENABLE);
	bool is_complete = mci_wait_data_end();
	timing->data_end_us = stopwatch_elapsed_us(start);

	mci_stop_data();
	if (blocks > 1)
		card_execute_command(CARD_STOP_TRANSMISSION, 0, CARD_RESPONSE_SHORT);
	bool is_ready = card_wait_ready(card);
	timing->ready_us = stopwatch_elapsed_us(start);
	return is_complete && is_ready;
}

static void samples_sort(uint32_t *samples, size_t count) {
	for (size_t i = 1; i < count; i++) {
		uint32_t sample = samples[i];
		size_t position = i;
		for (; position > 0 && samples[position - 1] > sample; position--)
			samples[position] = samples[position - 1];
		samples[position] = sample;
	}
}

static void samples_print(const char *name, uint32_t *samples, size_t count) {
	samples_sort(samples, count);
	printf("# %s, us: min=%lu median=%lu p90=%lu max=%lu (%u samples)\n", name, samples[0], samples[count / 2],
		samples[count * 9 / 10], samples[count - 1], (unsigned) count);
}

static uint64_t samples_sum(const uint32_t *samples, size_t count) {
	uint64_t sum = 0;
	for (size_t i = 0; i < count; i++)
		sum += samples[i];
	return sum;
}

static uint32_t get_kib_per_second(uint32_t blocks, uint64_t elapsed_us) {
	return elapsed_us == 0 ? 0 : (uint64_t) blocks * CARD_BLOCK_SIZE * 1000000 / 1024 / elapsed_us;
}

static uint32_t random_next(uint32_t *state) {
	*state ^= *state << 13;
	*state ^= *state >> 17;
	*state ^= *state << 5;
	return *state;
}

static void benchmark_access(const card_t *card, const char *name, bool is_random) {
	uint32_t random_state = RANDOM_SEED;
	uint32_t failures = 0;
	for (size_t i = 0; i < ACCESS_SAMPLES; i++) {
		uint32_t block = is_random ? random_next(&random_state) % card->blocks : i;
		failures += !card_measure_access(card, block, &samples_us[i]);
		test_watchdog_reset();
	}
	samples_print(name, samples_us, ACCESS_SAMPLES);
	test_eq_u32(name, 0, failures);
}

static void benchmark_read(const card_t *card, uint32_t blocks) {
	uint32_t commands = READ_BLOCKS / blocks;
	uint32_t failures = 0;
	for (uint32_t i = 0; i < commands; i++) {
		stopwatch_t start = stopwatch_get();
		failures += !card_read(card, i * blocks, blocks, buffer);
		samples_us[i] = stopwatch_elapsed_us(start);
		test_watchdog_reset();
	}

	char name[48];
	snprintf(name, sizeof(name), "read, %lu blocks per command", blocks);
	uint32_t speed = get_kib_per_second(READ_BLOCKS, samples_sum(samples_us, commands));
	samples_print(name, samples_us, commands);
	printf("# %s: %lu KiB/s\n", name, speed);
	test_eq_u32(name, 0, failures);
}

static void benchmark_write(const card_t *card, uint32_t blocks) {
	uint32_t commands = WRITE_BLOCKS / blocks;
	uint32_t first_block = card->blocks / 2;
	bool is_rewritten = true;
	for (uint32_t i = 0; i < commands && is_rewritten; i++) {
		uint32_t block = first_block + i * blocks;
		if (!card_read(card, block, blocks, buffer)) {
			test_check("the original blocks are readable, nothing is written", false);
			return;
		}

		write_timing_t timing = { 0 };
		bool is_written = card_write(card, block, blocks, &timing);
		bool is_verified = card_read(card, block, blocks, verify_buffer) &&
			memcmp(buffer, verify_buffer, blocks * CARD_BLOCK_SIZE) == 0;
		is_rewritten = is_written && is_verified;
		if (!is_rewritten)
			printf("# block %lu: written=%u verified=%u, writing stops\n", block, is_written, is_verified);
		samples_us[i] = timing.data_end_us;
		ready_samples_us[i] = timing.ready_us;
		test_watchdog_reset();
	}
	if (!test_check("the original blocks are written back", is_rewritten))
		return;

	char name[48];
	snprintf(name, sizeof(name), "write to DATAEND, %lu blocks per command", blocks);
	samples_print(name, samples_us, commands);
	snprintf(name, sizeof(name), "write to ready, %lu blocks per command", blocks);
	uint32_t speed = get_kib_per_second(WRITE_BLOCKS, samples_sum(ready_samples_us, commands));
	samples_print(name, ready_samples_us, commands);
	printf("# %s: %lu KiB/s\n", name, speed);
}

static void benchmark_card(void) {
	card_t card = { 0 };
	card_power_on();
	if (!test_check("card is identified", card_identify(&card)))
		return;
	printf("# card clock: %lu Hz, 1-bit bus\n", mci_set_clock(MCI_TRANSFER_CLKDIV));

	test_category("Read access time");
	benchmark_access(&card, "sequential access", false);
	benchmark_access(&card, "random access", true);

	test_category("Read speed");
	for (size_t i = 0; i < ARRAY_SIZE(TRANSFER_BLOCKS); i++)
		benchmark_read(&card, TRANSFER_BLOCKS[i]);

	if (BENCHMARK_WRITES) {
		test_category("Write speed");
		for (size_t i = 0; i < ARRAY_SIZE(TRANSFER_BLOCKS); i++)
			benchmark_write(&card, TRANSFER_BLOCKS[i]);
	}
}
#endif

int main(void) {
	test_start(BENCHMARK_WRITES ? "SD/MMC card write benchmark" : "SD/MMC card read benchmark");

#if defined(PMB8876) && defined(GPIO_MMC_VCC_EN) && defined(GPIO_MMC_CD)
	if (card_is_present()) {
		benchmark_card();
	} else {
		test_skip("SD/MMC card", "MMC_CD reports an empty slot");
	}
#else
	test_skip("SD/MMC card", "board without MMCI power and card-detect pins");
#endif
	return test_finish();
}
