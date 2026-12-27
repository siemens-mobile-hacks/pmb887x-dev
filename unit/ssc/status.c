#include <pmb887x.h>

#include "test.h"

#define FAST_RELOAD 3
#define SLOW_RELOAD 999
#define SLOW_BIT_CLOCKS (2 * (SLOW_RELOAD + 1))
#define SLOW_BIT_US 100
#define WORD_BITS 16
#define FIFO_SIZE 32
#define SETTLE_US 20
#define TRANSFER_TIMEOUT_MS 100
#define TRIGGER_LEVEL 2
#define MAX_EVENTS 16
#define ALL_REQUESTS (SSC_RIS_TX | SSC_RIS_RX | SSC_RIS_ERR)
#define ERROR_FLAGS (SSC_CON_TE | SSC_CON_RE | SSC_CON_PE | SSC_CON_BE)
#define RX_FIFO_CONTROL (SSC_RXFCON_RXFEN | (TRIGGER_LEVEL << SSC_RXFCON_RXFITL_SHIFT))
#define TX_TRANSPARENT (SSC_TXFCON_TXFEN | SSC_TXFCON_TXTMEN)
#define TX_FIFO_CONTROL (SSC_TXFCON_TXFEN | (TRIGGER_LEVEL << SSC_TXFCON_TXFITL_SHIFT))

struct request_event {
	uint32_t bits_x100;
	uint32_t rx_level;
	uint32_t tx_level;
};

static struct request_event events[MAX_EVENTS];
static uint32_t event_count;

static void start_ssc(uint32_t control, uint32_t reload, uint32_t rx_fifo_control, uint32_t tx_fifo_control) {
	SCU_RST_REQ |= SCU_RST_REQ_SSC0;
	SCU_RST_REQ &= ~SCU_RST_REQ_SSC0;
	SSC_CLC = 1 << MOD_CLC_RMC_SHIFT;
	SSC_BR = reload;
	SSC_RXFCON = rx_fifo_control;
	SSC_TXFCON = tx_fifo_control;
	SSC_CON = control | SSC_CON_LB | SSC_CON_MS_MASTER | SSC_CON_BM_16;
	SSC_CON |= SSC_CON_EN;
}

static uint32_t get_rx_level(void) {
	return (SSC_FSTAT & SSC_FSTAT_RXFFL) >> SSC_FSTAT_RXFFL_SHIFT;
}

static uint32_t get_tx_level(void) {
	return (SSC_FSTAT & SSC_FSTAT_TXFFL) >> SSC_FSTAT_TXFFL_SHIFT;
}

static uint32_t take_requests(uint32_t mask) {
	uint32_t requests = SSC_RIS & mask;
	SSC_ICR = requests;
	return requests;
}

static void transfer_word(uint32_t value) {
	SSC_TB = value;
	stopwatch_usleep_wd(SETTLE_US);
	while ((SSC_CON & SSC_CON_BSY) != 0)
		test_watchdog_serve();
	stopwatch_usleep_wd(SETTLE_US);
}

static void record_request(uint32_t request, uint32_t words) {
	uint32_t bit_ticks = (uint64_t) SLOW_BIT_CLOCKS * CPU_OSC_FREQ / cpu_get_fpi1_freq();
	uint32_t start = STM_TIM0;

	event_count = 0;
	while (STM_TIM0 - start < words * WORD_BITS * bit_ticks) {
		if (take_requests(request) == 0)
			continue;

		uint32_t bits_x100 = (STM_TIM0 - start) * 100 / bit_ticks;
		if (event_count < MAX_EVENTS)
			events[event_count++] = (struct request_event) { bits_x100, get_rx_level(), get_tx_level() };
	}
	test_watchdog_reset();
}

static void print_events(const char *name) {
	for (uint32_t i = 0; i < event_count; i++) {
		printf(
			"# %s: %lu.%02lu bits, RX level %lu, TX level %lu\n",
			name, events[i].bits_x100 / 100, events[i].bits_x100 % 100, events[i].rx_level, events[i].tx_level
		);
	}
}

static void test_receive_error_flag(void) {
	test_category("RE flag after an unread word");
	start_ssc(0, FAST_RELOAD, 0, 0);
	transfer_word(0x1111);
	transfer_word(0x2222);
	test_eq_u32("overrun with REN clear sets no flag", 0, SSC_CON & ERROR_FLAGS);
	test_eq_u32("overrun with REN clear raises no ERR", 0, SSC_RIS & SSC_RIS_ERR);
	test_eq_u32("the unread word is replaced", 0x2222, SSC_RB);

	start_ssc(SSC_CON_REN, FAST_RELOAD, 0, 0);
	transfer_word(0x1111);
	transfer_word(0x2222);
	test_eq_u32("overrun with REN set sets RE", SSC_CON_RE, SSC_CON & ERROR_FLAGS);
	test_eq_u32("overrun with REN set raises ERR", SSC_RIS_ERR, take_requests(SSC_RIS_ERR));
	test_eq_u32("clearing ERR keeps RE", SSC_CON_RE, SSC_CON & ERROR_FLAGS);

	test_eq_u32("read the last word", 0x2222, SSC_RB);
	transfer_word(0x3333);
	test_eq_u32("a good word keeps RE", SSC_CON_RE, SSC_CON & ERROR_FLAGS);
	test_eq_u32("a good word raises no ERR", 0, SSC_RIS & SSC_RIS_ERR);

	SSC_CON = SSC_CON_EN | SSC_CON_MS_MASTER;
	test_eq_u32("a CON write keeps RE", SSC_CON_RE, SSC_CON & ERROR_FLAGS);
	SSC_WHBCON = SSC_WHBCON_CLRRE;
	test_eq_u32("WHBCON.CLRRE clears RE", 0, SSC_CON & ERROR_FLAGS);
}

static void test_flag_commands(void) {
	static const struct {
		uint32_t set;
		uint32_t clear;
		uint32_t flag;
	} CASES[] = {
		{ SSC_WHBCON_SETTE, SSC_WHBCON_CLRTE, SSC_CON_TE },
		{ SSC_WHBCON_SETRE, SSC_WHBCON_CLRRE, SSC_CON_RE },
		{ SSC_WHBCON_SETPE, SSC_WHBCON_CLRPE, SSC_CON_PE },
		{ SSC_WHBCON_SETBE, SSC_WHBCON_CLRBE, SSC_CON_BE },
	};

	test_category("WHBCON error flag commands");
	start_ssc(0, FAST_RELOAD, 0, 0);
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		SSC_WHBCON = CASES[i].set;
		test_eq_u32("set command sets only its flag", CASES[i].flag, SSC_CON & ERROR_FLAGS);
		SSC_WHBCON = CASES[i].clear;
		test_eq_u32("clear command clears its flag", 0, SSC_CON & ERROR_FLAGS);
		SSC_WHBCON = CASES[i].set | CASES[i].clear;
		test_eq_u32("set and clear together keep a clear flag", 0, SSC_CON & ERROR_FLAGS);
		SSC_WHBCON = CASES[i].set;
		SSC_WHBCON = CASES[i].set | CASES[i].clear;
		test_eq_u32("set and clear together keep a set flag", CASES[i].flag, SSC_CON & ERROR_FLAGS);
		SSC_WHBCON = CASES[i].clear;
	}
	test_eq_u32("flag commands raise no request", 0, SSC_RIS & ALL_REQUESTS);
}

static void check_fifo_order(const uint16_t *words, uint32_t first) {
	bool is_order_kept = true;

	for (uint32_t i = 0; i < FIFO_SIZE - 1; i++)
		is_order_kept &= words[i] == first + i;
	test_check("older words stay in order", is_order_kept);
	test_eq_u32("the last word is replaced", first + FIFO_SIZE, words[FIFO_SIZE - 1]);
}

static void test_rx_fifo_overflow(bool is_enabled) {
	uint16_t words[FIFO_SIZE];

	test_category(is_enabled ? "RX FIFO overflow with REN set" : "RX FIFO overflow with REN clear");
	start_ssc(is_enabled ? SSC_CON_REN : 0, FAST_RELOAD, RX_FIFO_CONTROL, 0);
	for (uint32_t i = 0; i < FIFO_SIZE; i++)
		transfer_word(0x100 + i);
	test_eq_u32("a full FIFO is no error", 0, SSC_CON & ERROR_FLAGS);
	transfer_word(0x100 + FIFO_SIZE);
	test_eq_u32("RE flag follows REN", is_enabled ? SSC_CON_RE : 0, SSC_CON & ERROR_FLAGS);
	test_eq_u32("ERR request follows REN", is_enabled ? SSC_RIS_ERR : 0, SSC_RIS & SSC_RIS_ERR);
	for (uint32_t i = 0; i < FIFO_SIZE; i++)
		words[i] = SSC_RB;
	check_fifo_order(words, 0x100);
}

static void test_tx_fifo_overflow(bool is_enabled) {
	uint16_t words[FIFO_SIZE + 1];

	test_category(is_enabled ? "TX FIFO overflow with TEN set" : "TX FIFO overflow with TEN clear");
	start_ssc(is_enabled ? SSC_CON_TEN : 0, SLOW_RELOAD, RX_FIFO_CONTROL, TX_FIFO_CONTROL);
	SSC_TB = 0x55AA;
	stopwatch_usleep_wd(2 * SLOW_BIT_US);
	for (uint32_t i = 0; i < FIFO_SIZE; i++)
		SSC_TB = 0x200 + i;
	uint32_t full_flags = SSC_CON & ERROR_FLAGS;
	SSC_TB = 0x200 + FIFO_SIZE;
	uint32_t flags = SSC_CON & ERROR_FLAGS;
	uint32_t requests = SSC_RIS & SSC_RIS_ERR;

	uint32_t count = 0;
	stopwatch_t start = stopwatch_get();
	while (count < ARRAY_SIZE(words) && stopwatch_elapsed_ms(start) < TRANSFER_TIMEOUT_MS) {
		if (get_rx_level() != 0)
			words[count++] = SSC_RB;
		test_watchdog_serve();
	}

	test_eq_u32("a full FIFO is no error", 0, full_flags);
	test_eq_u32("TE flag follows TEN", is_enabled ? SSC_CON_TE : 0, flags);
	test_eq_u32("ERR request follows TEN", is_enabled ? SSC_RIS_ERR : 0, requests);
	if (test_eq_u32("the word in transfer and the FIFO are sent", ARRAY_SIZE(words), count))
		check_fifo_order(words + 1, 0x200);
}

static void test_buffer_overwrite(void) {
	test_category("TB overwrite without FIFO, TEN set");
	start_ssc(SSC_CON_TEN, SLOW_RELOAD, RX_FIFO_CONTROL, 0);
	SSC_TB = 0x1111;
	stopwatch_usleep_wd(2 * SLOW_BIT_US);
	SSC_TB = 0x2222;
	SSC_TB = 0x3333;
	test_eq_u32("overwrite sets no flag", 0, SSC_CON & ERROR_FLAGS);
	test_eq_u32("overwrite raises no ERR", 0, SSC_RIS & SSC_RIS_ERR);
	stopwatch_usleep_wd(3 * WORD_BITS * SLOW_BIT_US);
	test_eq_u32("two words are sent", 2, get_rx_level());
	test_eq_u32("the first word", 0x1111, SSC_RB);
	test_eq_u32("the last written word", 0x3333, SSC_RB);
}

static void test_disabled_write(void) {
	test_category("TB writes while SSC is disabled");
	start_ssc(0, FAST_RELOAD, RX_FIFO_CONTROL, 0);
	SSC_CON &= ~SSC_CON_EN;
	SSC_TB = 0x1111;
	SSC_CON |= SSC_CON_EN;
	stopwatch_usleep_wd(SETTLE_US);
	test_eq_u32("without FIFO enabling SSC sends nothing", 0, get_rx_level());
	transfer_word(0x2222);
	test_eq_u32("without FIFO the next write sends one word", 1, get_rx_level());
	test_eq_u32("the word written while enabled", 0x2222, SSC_RB);

	start_ssc(0, FAST_RELOAD, RX_FIFO_CONTROL, TX_FIFO_CONTROL);
	SSC_CON &= ~SSC_CON_EN;
	for (uint32_t i = 0; i < 3; i++)
		SSC_TB = 0x100 + i;
	SSC_CON |= SSC_CON_EN;
	stopwatch_usleep_wd(SETTLE_US);
	test_eq_u32("enabling SSC keeps the words in TX FIFO", 3, get_tx_level());
	transfer_word(0x103);
	test_eq_u32("a write to a waiting TX FIFO starts no transfer", 4, get_tx_level());
	SSC_TXFCON |= SSC_TXFCON_TXFLU;
	transfer_word(0x200);
	test_eq_u32("a write after the flush is sent", 1, get_rx_level());
	test_eq_u32("the word written after the flush", 0x200, SSC_RB);
}

static void test_disable_during_word(void) {
	test_category("SSC disabled during a word without FIFO");
	start_ssc(0, SLOW_RELOAD, RX_FIFO_CONTROL, 0);
	SSC_TB = 0x1111;
	stopwatch_usleep_wd(2 * SLOW_BIT_US);
	SSC_TB = 0x2222;
	SSC_CON &= ~SSC_CON_EN;
	stopwatch_usleep_wd(2 * WORD_BITS * SLOW_BIT_US);
	SSC_CON |= SSC_CON_EN;
	stopwatch_usleep_wd(2 * WORD_BITS * SLOW_BIT_US);
	test_eq_u32("neither word is received", 0, get_rx_level());
	SSC_TB = 0x3333;
	stopwatch_usleep_wd(3 * WORD_BITS * SLOW_BIT_US);
	test_eq_u32("the next write sends one word", 1, get_rx_level());
	test_eq_u32("the word written after enabling", 0x3333, SSC_RB);
}

static void test_repeated_read(void) {
	test_category("Second read of a word without FIFO");
	start_ssc(0, FAST_RELOAD, 0, 0);
	transfer_word(0x1111);
	test_eq_u32("RB returns the word", 0x1111, SSC_RB);
	test_eq_u32("RB returns the same word again", 0x1111, SSC_RB);
}

static void test_empty_read(void) {
	static const struct {
		const char *name;
		uint32_t control;
		uint32_t rx_fifo_control;
		uint32_t flags;
		uint32_t requests;
	} CASES[] = {
		{ "FIFO off, REN set", SSC_CON_REN, 0, 0, 0 },
		{ "FIFO on, REN clear", 0, RX_FIFO_CONTROL, 0, 0 },
		{ "FIFO on, REN set", SSC_CON_REN, RX_FIFO_CONTROL, SSC_CON_RE, SSC_RIS_ERR },
	};

	test_category("Read of an empty RB");
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		start_ssc(CASES[i].control, FAST_RELOAD, CASES[i].rx_fifo_control, 0);
		(void) SSC_RB;
		stopwatch_usleep_wd(SETTLE_US);
		printf("# %s\n", CASES[i].name);
		test_eq_u32("RE flag", CASES[i].flags, SSC_CON & ERROR_FLAGS);
		test_eq_u32("requests", CASES[i].requests, SSC_RIS & ALL_REQUESTS);
	}
}

static void test_word_requests(void) {
	test_category("Requests of one word without FIFO");
	start_ssc(0, SLOW_RELOAD, 0, 0);
	test_eq_u32("enabling SSC raises no request", 0, SSC_RIS & ALL_REQUESTS);
	SSC_TB = 0x1234;
	record_request(SSC_RIS_TX, 2);
	print_events("TX");
	if (test_eq_u32("one word raises TX once", 1, event_count))
		test_check("TX comes within one bit after the write", events[0].bits_x100 <= 110);
	test_eq_u32("RX is latched after the word", SSC_RIS_RX, SSC_RIS & ALL_REQUESTS);
	test_eq_u32("word data", 0x1234, SSC_RB);
	test_eq_u32("RB read keeps RX latched", SSC_RIS_RX, SSC_RIS & ALL_REQUESTS);
}

static void check_event_levels(const uint32_t *levels, uint32_t count, bool is_rx) {
	if (!test_eq_u32("request count", count, event_count))
		return;
	for (uint32_t i = 0; i < count; i++)
		test_eq_u32("FIFO level at the request", levels[i], is_rx ? events[i].rx_level : events[i].tx_level);
}

static void test_fifo_requests(void) {
	static const uint32_t RX_LEVELS[] = { 2, 3, 4 };
	static const uint32_t TX_LEVELS[] = { 2, 1, 0 };

	test_category("Requests with FIFO trigger level 2");
	start_ssc(0, SLOW_RELOAD, RX_FIFO_CONTROL, TX_FIFO_CONTROL);
	for (uint32_t i = 0; i < 4; i++)
		SSC_TB = i;
	record_request(SSC_RIS_RX, 5);
	print_events("RX");
	check_event_levels(RX_LEVELS, ARRAY_SIZE(RX_LEVELS), true);
	(void) SSC_RB;
	stopwatch_usleep_wd(SETTLE_US);
	test_eq_u32("RB read above the level raises no RX", 0, SSC_RIS & SSC_RIS_RX);

	start_ssc(0, SLOW_RELOAD, 0, TX_FIFO_CONTROL);
	for (uint32_t i = 0; i < 5; i++)
		SSC_TB = i;
	stopwatch_usleep_wd(SLOW_BIT_US);
	take_requests(SSC_RIS_TX);
	record_request(SSC_RIS_TX, 6);
	print_events("TX");
	check_event_levels(TX_LEVELS, ARRAY_SIZE(TX_LEVELS), false);
}

static void test_transparent_requests(void) {
	static const uint32_t READ_REQUESTS[] = { SSC_RIS_RX, SSC_RIS_RX, 0 };

	test_category("Requests in transparent mode");
	start_ssc(0, SLOW_RELOAD, SSC_RXFCON_RXFEN | SSC_RXFCON_RXTMEN, TX_TRANSPARENT);
	uint32_t enable_requests = take_requests(ALL_REQUESTS);
	for (uint32_t i = 0; i < ARRAY_SIZE(READ_REQUESTS); i++) {
		SSC_TB = i;
		stopwatch_usleep_wd(3);
		take_requests(ALL_REQUESTS);
	}
	record_request(SSC_RIS_RX, 4);
	print_events("RX");
	test_eq_u32("enabling transparent mode raises TX", SSC_RIS_TX, enable_requests);
	test_eq_u32("only the first unread word raises RX", 1, event_count);
	for (uint32_t i = 0; i < ARRAY_SIZE(READ_REQUESTS); i++) {
		(void) SSC_RB;
		stopwatch_usleep_wd(SETTLE_US);
		test_eq_u32("RB read raises RX while words remain", READ_REQUESTS[i], take_requests(SSC_RIS_RX));
	}
}

static void test_tx_transparent_fill(void) {
	uint32_t levels[FIFO_SIZE];
	uint32_t requests[FIFO_SIZE];

	test_category("TX requests while a transparent FIFO fills");
	start_ssc(0, SLOW_RELOAD, 0, TX_TRANSPARENT);
	SSC_TB = 0;
	stopwatch_usleep_wd(2 * SLOW_BIT_US);
	take_requests(SSC_RIS_TX);
	for (uint32_t i = 0; i < FIFO_SIZE; i++) {
		SSC_TB = i;
		stopwatch_usleep_wd(3);
		requests[i] = take_requests(SSC_RIS_TX);
		levels[i] = get_tx_level();
	}
	SSC_TB = 0;
	stopwatch_usleep_wd(3);
	uint32_t overflow_requests = take_requests(SSC_RIS_TX);
	SSC_TXFCON |= SSC_TXFCON_TXFLU;
	stopwatch_usleep_wd(3);
	uint32_t flush_requests = take_requests(SSC_RIS_TX);

	for (uint32_t i = 0; i < FIFO_SIZE; i++) {
		test_eq_u32("write fills TX FIFO", i + 1, levels[i]);
		test_eq_u32("write raises TX", SSC_RIS_TX, requests[i]);
	}
	test_eq_u32("a write to a full TX FIFO raises no TX", 0, overflow_requests);
	test_eq_u32("flushing TX FIFO raises TX", SSC_RIS_TX, flush_requests);
}

static void test_tx_control_requests(void) {
	static const struct {
		const char *name;
		uint32_t before;
		uint32_t control;
		uint32_t requests;
	} CASES[] = {
		{ "FIFO enabled", 0, SSC_TXFCON_TXFEN, 0 },
		{ "FIFO flushed", SSC_TXFCON_TXFEN, SSC_TXFCON_TXFEN | SSC_TXFCON_TXFLU, 0 },
		{ "FIFO enabled and flushed", 0, SSC_TXFCON_TXFEN | SSC_TXFCON_TXFLU, 0 },
		{ "disabled FIFO flushed", 0, SSC_TXFCON_TXFLU, 0 },
		{ "transparent FIFO enabled", 0, TX_TRANSPARENT, SSC_RIS_TX },
		{ "transparent FIFO enabled and flushed", 0, TX_TRANSPARENT | SSC_TXFCON_TXFLU, SSC_RIS_TX },
		{ "transparent FIFO unchanged", TX_TRANSPARENT, TX_TRANSPARENT, 0 },
		{ "FIFO made transparent", SSC_TXFCON_TXFEN, TX_TRANSPARENT, 0 },
		{ "FIFO made normal and flushed", TX_TRANSPARENT, SSC_TXFCON_TXFEN | SSC_TXFCON_TXFLU, SSC_RIS_TX },
	};

	test_category("TX request after a TXFCON write");
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		start_ssc(0, FAST_RELOAD, 0, 0);
		SSC_TXFCON = CASES[i].before;
		take_requests(ALL_REQUESTS);
		SSC_TXFCON = CASES[i].control;
		test_eq_u32(CASES[i].name, CASES[i].requests, SSC_RIS & ALL_REQUESTS);
	}
}

int main(void) {
	test_start("SSC error flag and request test");
	test_receive_error_flag();
	test_flag_commands();
	test_rx_fifo_overflow(false);
	test_rx_fifo_overflow(true);
	test_tx_fifo_overflow(false);
	test_tx_fifo_overflow(true);
	test_buffer_overwrite();
	test_disabled_write();
	test_disable_during_word();
	test_repeated_read();
	test_empty_read();
	test_word_requests();
	test_fifo_requests();
	test_transparent_requests();
	test_tx_transparent_fill();
	test_tx_control_requests();
	return test_finish();
}
