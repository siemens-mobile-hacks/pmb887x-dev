#include <pmb887x.h>
#include <string.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "dmac.h"
#include "test.h"

#define CHANNEL 2U
#define TIMING_SET 1U
#define REQUEST_TIMEOUT_US 1000U
#define DMA_TIMEOUT_US 20000U
#define SETTLE_US 100U
#define WORDS_MAX 256U
#define SEQUENCE_WORDS_MAX 16U
#define UNTOUCHED 0xA5A5A5A5U
#define TARGET (ATI_SRAM_BASE + 0x2000U)
#define BUS_CYCLES_PER_WORD 2U
#define CYCLE_TOLERANCE 256U
#define DMA_REQUESTS (MMICIF_DMAE_LSREQ | MMICIF_DMAE_SREQ | MMICIF_DMAE_LBREQ | MMICIF_DMAE_BREQ)

enum direction {
	DIRECTION_TX,
	DIRECTION_RX,
};

enum port_mode {
	PORT_FIXED,
	PORT_INCREMENT,
};

struct request_sequence {
	uint32_t burst_words;
	uint32_t words;
	char requests[SEQUENCE_WORDS_MAX + 1];
};

static const char *const DIRECTION_NAMES[] = {
	[DIRECTION_TX] = "TX",
	[DIRECTION_RX] = "RX",
};

/* B: BREQ, S: SREQ, b: LBREQ, s: LSREQ */
static const struct request_sequence REQUEST_SEQUENCES[] = {
	{ 1, 1, "b" },
	{ 1, 3, "BBb" },
	{ 1, 16, "BBBBBBBBBBBBBBBb" },
	{ 2, 1, "s" },
	{ 2, 4, "Bb" },
	{ 2, 7, "BBBs" },
	{ 4, 1, "s" },
	{ 4, 3, "SSs" },
	{ 4, 4, "b" },
	{ 4, 7, "BSSs" },
	{ 4, 9, "BBs" },
	{ 4, 16, "BBBb" },
};

static uint32_t memory_words[WORDS_MAX + 1] __attribute__((aligned(32)));
static uint32_t pattern_seed;
static uint32_t received_words;

static uint32_t pattern_word(uint32_t index) {
	return (pattern_seed << 24) | (index << 12) | (index ^ 0xFFFU);
}

static void fifo_configure(uint32_t burst_words) {
	uint32_t burst_size = __builtin_ctz(burst_words);
	MMICIF_FIFOCFG = MMICIF_FIFOCFG_TXFC | MMICIF_FIFOCFG_RXFC | MMICIF_FIFOCFG_TXFA_4 | MMICIF_FIFOCFG_RXFA_4 |
		(burst_size << MMICIF_FIFOCFG_TXBS_SHIFT) | (burst_size << MMICIF_FIFOCFG_RXBS_SHIFT);
}

static void events_enable(uint32_t requests) {
	MMICIF_IMSC = requests;
	MMICIF_DMAE = requests;
}

static void prepare_words(enum direction direction, uint32_t words) {
	pattern_seed++;
	for (uint32_t i = 0; i <= words; i++) {
		uint32_t source = pattern_word(i);
		memory_words[i] = direction == DIRECTION_TX ? source : UNTOUCHED;
		ati_write32(TARGET + i * sizeof(uint32_t), direction == DIRECTION_TX ? UNTOUCHED : source);
	}

	if (direction == DIRECTION_TX) {
		ati_address_write(W218X_HOST_INDEX_BAM_DWORD, TARGET);
	} else {
		ati_address_write(W218X_HOST_INDEX_BAM_PREFETCH, TARGET);
		test_check("ATI prefetch is ready", ati_wait_read_ready());
	}
}

static uint32_t destination_word(enum direction direction, uint32_t index) {
	return direction == DIRECTION_TX ? ati_read(TARGET + index * sizeof(uint32_t)) : memory_words[index];
}

static void check_words(enum direction direction, uint32_t words) {
	uint32_t matches = 0;
	while (matches < words && destination_word(direction, matches) == pattern_word(matches))
		matches++;
	test_eq_u32("words transferred in order", words, matches);
	test_eq_u32("word after the packet is untouched", UNTOUCHED, destination_word(direction, words));
}

static void check_idle(void) {
	test_eq_u32("TPSCTRL is consumed", 0, MMICIF_TPSCTRL);
	test_eq_u32("MRPSCTRL is consumed", 0, MMICIF_MRPSCTRL);
	test_eq_u32("RPSSTAT holds the last received size", received_words, MMICIF_RPSSTAT & MMICIF_RPSSTAT_RPS);
	test_eq_u32("FIFO is empty", 0, MMICIF_FFSSTAT & MMICIF_FFSSTAT_FFS);
}

static void packet_start(enum direction direction, uint32_t words) {
	MMICIF_ICR = UINT32_MAX;
	if (direction == DIRECTION_TX) {
		MMICIF_TPSCTRL = words;
	} else {
		MMICIF_MRPSCTRL = words;
		received_words = words;
	}
}

static uint32_t request_wait(void) {
	stopwatch_t started = stopwatch_get();
	uint32_t request = 0;
	while (request == 0 && stopwatch_elapsed_us(started) < REQUEST_TIMEOUT_US)
		request = MMICIF_RIS & DMA_REQUESTS;
	return request;
}

static char request_to_name(uint32_t request) {
	switch (request) {
		case MMICIF_RIS_LSREQ:
			return 's';
		case MMICIF_RIS_SREQ:
			return 'S';
		case MMICIF_RIS_LBREQ:
			return 'b';
		case MMICIF_RIS_BREQ:
			return 'B';
	}
	return '?';
}

static void test_request_sequence(enum direction direction, const struct request_sequence *sequence) {
	printf("# %s packet of %lu words, bursts of %lu\n", DIRECTION_NAMES[direction], sequence->words,
		sequence->burst_words);
	fifo_configure(sequence->burst_words);
	prepare_words(direction, sequence->words);
	events_enable(0);
	packet_start(direction, sequence->words);

	char requests[SEQUENCE_WORDS_MAX + 1] = { 0 };
	uint32_t served = 0;
	for (uint32_t i = 0; i < SEQUENCE_WORDS_MAX && served < sequence->words; i++) {
		uint32_t request = request_wait();
		if (request == 0)
			break;
		requests[i] = request_to_name(request);
		bool burst = (request & (MMICIF_RIS_BREQ | MMICIF_RIS_LBREQ)) != 0;
		uint32_t end = MIN(served + (burst ? sequence->burst_words : 1), sequence->words);
		for (; served < end; served++) {
			if (direction == DIRECTION_TX) {
				MMICIF_TXD(0) = memory_words[served];
			} else {
				memory_words[served] = MMICIF_RXD;
			}
		}
		MMICIF_ICR = request;
	}
	stopwatch_usleep_wd(SETTLE_US);

	printf("# requests %s, expected %s\n", requests, sequence->requests);
	test_check("request sequence", strcmp(requests, sequence->requests) == 0);
	test_eq_u32("no event after the last request", 0, MMICIF_RIS);
	check_idle();
	check_words(direction, sequence->words);
}

static void dma_start(enum direction direction, enum port_mode port_mode) {
	uint32_t control = DMAC_CH_CONTROL_TRANSFER_SIZE | DMAC_CH_CONTROL_SB_SIZE_SZ_4 | DMAC_CH_CONTROL_DB_SIZE_SZ_4 |
		DMAC_CH_CONTROL_S_WIDTH_DWORD | DMAC_CH_CONTROL_D_WIDTH_DWORD | DMAC_CH_CONTROL_I;
	uint32_t config = DMAC_CH_CONFIG_ENABLE;

	DMAC_CONFIG = DMAC_CONFIG_ENABLE;
	DMAC_CH_CONFIG(CHANNEL) = 0;
	DMAC_TC_CLEAR = BIT(CHANNEL);
	DMAC_ERR_CLEAR = BIT(CHANNEL);
	DMAC_CH_LLI(CHANNEL) = 0;
	if (direction == DIRECTION_TX) {
		dmac_request_select(MMICIF_DMA_TX_REQUEST, MMICIF_DMA_TX_SELECT);
		DMAC_CH_SRC_ADDR(CHANNEL) = (uint32_t) memory_words;
		DMAC_CH_DST_ADDR(CHANNEL) = (uint32_t) &MMICIF_TXD(0);
		control |= DMAC_CH_CONTROL_S_AHB1 | MMICIF_DMA_TX_AHB | DMAC_CH_CONTROL_SI;
		config |= DMAC_CH_CONFIG_FLOW_CTRL_MEM2PER_PER | (MMICIF_DMA_TX_REQUEST << DMAC_CH_CONFIG_DST_PERIPH_SHIFT);
	} else {
		dmac_request_select(MMICIF_DMA_RX_REQUEST, MMICIF_DMA_RX_SELECT);
		DMAC_CH_SRC_ADDR(CHANNEL) = (uint32_t) &MMICIF_RXD;
		DMAC_CH_DST_ADDR(CHANNEL) = (uint32_t) memory_words;
		control |= MMICIF_DMA_RX_AHB | DMAC_CH_CONTROL_D_AHB1 | DMAC_CH_CONTROL_DI;
		config |= DMAC_CH_CONFIG_FLOW_CTRL_PER2MEM_PER | (MMICIF_DMA_RX_REQUEST << DMAC_CH_CONFIG_SRC_PERIPH_SHIFT);
	}
	if (port_mode == PORT_INCREMENT)
		control |= DMAC_CH_CONTROL_SI | DMAC_CH_CONTROL_DI;
	DMAC_CH_CONTROL(CHANNEL) = control;
	DMAC_CH_CONFIG(CHANNEL) = config;
}

static bool dma_is_complete(void) {
	return (DMAC_RAW_TC_STATUS & BIT(CHANNEL)) != 0;
}

static uint32_t dma_wait(void) {
	uint32_t started = STM_TIM0;
	stopwatch_t timeout_started = stopwatch_get();
	while (!dma_is_complete() && stopwatch_elapsed_us(timeout_started) < DMA_TIMEOUT_US);
	uint32_t elapsed = STM_TIM0 - started;

	test_check("DMAC terminal count", dma_is_complete());
	test_eq_u32("DMAC has no error", 0, DMAC_RAW_ERR_STATUS & BIT(CHANNEL));
	test_eq_u32("DMAC channel stops by itself", 0, DMAC_CH_CONFIG(CHANNEL) & DMAC_CH_CONFIG_ENABLE);
	stopwatch_usleep_wd(SETTLE_US);
	return elapsed;
}

static uint32_t dma_transfer(enum direction direction, enum port_mode port_mode, uint32_t words) {
	printf("# %s DMA packet of %lu words\n", DIRECTION_NAMES[direction], words);
	prepare_words(direction, words);
	dma_start(direction, port_mode);
	events_enable(DMA_REQUESTS);
	packet_start(direction, words);
	uint32_t elapsed = dma_wait();
	check_idle();
	check_words(direction, words);
	return elapsed;
}

static void test_dma_packets(void) {
	static const uint32_t PACKET_WORDS[] = { 1, 4, 7, 61, WORDS_MAX };
	test_category("DMA packets with MMICIF as the flow controller");
	for (enum direction direction = DIRECTION_TX; direction <= DIRECTION_RX; direction++) {
		for (uint32_t i = 0; i < ARRAY_SIZE(PACKET_WORDS); i++)
			dma_transfer(direction, PORT_FIXED, PACKET_WORDS[i]);
	}
}

static void test_dma_port_increment(void) {
	test_category("The FIFO answers at every address of its port");
	dma_transfer(DIRECTION_TX, PORT_INCREMENT, WORDS_MAX);
	dma_transfer(DIRECTION_RX, PORT_INCREMENT, WORDS_MAX);
}

static void test_dma_request_gate(void) {
	static const uint32_t WORDS = 16;
	test_category("DMA requests need DMAE and IMSC");
	prepare_words(DIRECTION_TX, WORDS);
	events_enable(0);
	dma_start(DIRECTION_TX, PORT_FIXED);
	packet_start(DIRECTION_TX, WORDS);

	MMICIF_DMAE = DMA_REQUESTS;
	stopwatch_usleep_wd(SETTLE_US);
	test_eq_u32("DMAE alone moves nothing", (uint32_t) memory_words, DMAC_CH_SRC_ADDR(CHANNEL));
	MMICIF_DMAE = 0;
	MMICIF_IMSC = DMA_REQUESTS;
	stopwatch_usleep_wd(SETTLE_US);
	test_eq_u32("IMSC alone moves nothing", (uint32_t) memory_words, DMAC_CH_SRC_ADDR(CHANNEL));

	MMICIF_DMAE = DMA_REQUESTS;
	dma_wait();
	check_idle();
	check_words(DIRECTION_TX, WORDS);
}

static void test_queued_packet_size(void) {
	static const uint32_t FIRST_WORDS = 5;
	static const uint32_t SECOND_WORDS = 9;
	test_category("TPSCTRL queues the next packet");
	prepare_words(DIRECTION_TX, FIRST_WORDS);
	events_enable(0);
	dma_start(DIRECTION_TX, PORT_FIXED);
	packet_start(DIRECTION_TX, FIRST_WORDS);
	test_eq_u32("idle module takes the first size", 0, MMICIF_TPSCTRL);
	MMICIF_TPSCTRL = SECOND_WORDS;
	test_eq_u32("second size waits", SECOND_WORDS, MMICIF_TPSCTRL);

	events_enable(DMA_REQUESTS);
	dma_wait();
	events_enable(0);
	test_eq_u32("second size is taken after the first packet", 0, MMICIF_TPSCTRL);
	check_words(DIRECTION_TX, FIRST_WORDS);

	prepare_words(DIRECTION_TX, SECOND_WORDS);
	dma_start(DIRECTION_TX, PORT_FIXED);
	events_enable(DMA_REQUESTS);
	dma_wait();
	check_idle();
	check_words(DIRECTION_TX, SECOND_WORDS);
}

static uint32_t dma_measure(uint32_t cycle) {
	MMICIF_TIMA(TIMING_SET) = (MMICIF_TIMA(TIMING_SET) & ~MMICIF_TIMA_CYCLE) | (cycle << MMICIF_TIMA_CYCLE_SHIFT);
	uint32_t elapsed = dma_transfer(DIRECTION_TX, PORT_FIXED, WORDS_MAX);
	printf("# %u words with a bus cycle of %lu clocks: %lu STM ticks\n", WORDS_MAX, cycle, elapsed);
	return elapsed;
}

/* Measured: with cycles of 10 and 14 clocks the transfer takes the same time, so the bus limits only longer cycles. */
static void test_dma_bus_time(void) {
	static const uint32_t SHORT_CYCLE = 20;
	static const uint32_t LONG_CYCLE = 28;
	test_category("DMA transfer time follows a long bus cycle");
	uint32_t shorter = dma_measure(SHORT_CYCLE);
	uint32_t longer = dma_measure(LONG_CYCLE);
	uint32_t expected = WORDS_MAX * BUS_CYCLES_PER_WORD * (LONG_CYCLE - SHORT_CYCLE);
	printf("# difference %lu STM ticks, expected %lu\n", longer - shorter, expected);
	test_check("every word takes two bus cycles",
		test_u32_in_interval(longer - shorter, expected - CYCLE_TOLERANCE, expected + CYCLE_TOLERANCE));
}

int main(void) {
	test_start("MMICIF DMA");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	MMICIF_CONFIG |= MMICIF_CONFIG_RX_EN;

	test_category("Request sequence of a packet");
	for (uint32_t i = 0; i < ARRAY_SIZE(REQUEST_SEQUENCES); i++) {
		test_request_sequence(DIRECTION_TX, &REQUEST_SEQUENCES[i]);
		test_request_sequence(DIRECTION_RX, &REQUEST_SEQUENCES[i]);
	}
	fifo_configure(4);
	test_dma_packets();
	test_dma_port_increment();
	test_dma_request_gate();
	test_queued_packet_size();
	test_dma_bus_time();
	return test_finish();
}
