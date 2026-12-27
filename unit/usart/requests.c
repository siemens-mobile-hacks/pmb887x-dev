#include <pmb887x.h>

#include "test.h"

#define SLOW_RELOAD 255
#define SYNC_BIT_CLOCKS (8 * (SLOW_RELOAD + 1))
#define ASYNC_BIT_CLOCKS (32 * (SLOW_RELOAD + 1))
#define MAX_EVENTS 16
#define TOLERANCE_BITS_X100 25
#define TRANSMIT_REQUESTS (USART_RIS_TX | USART_RIS_TB)

struct request_event {
	uint32_t bits_x100;
	uint32_t requests;
	uint32_t rx_level;
	uint32_t tx_level;
};

static struct request_event events[MAX_EVENTS];
static uint32_t event_count;

static uint32_t get_bit_ticks(uint32_t bit_clocks) {
	return (uint64_t) bit_clocks * CPU_OSC_FREQ / cpu_get_fpi1_freq();
}

static void start_usart(uint32_t control, uint32_t rx_fifo_control, uint32_t tx_fifo_control) {
	SCU_RST_REQ |= SCU_RST_REQ_USART1;
	SCU_RST_REQ &= ~SCU_RST_REQ_USART1;
	USART_CLC(USART1) = 1 << MOD_CLC_RMC_SHIFT;
	USART_BG(USART1) = SLOW_RELOAD;
	USART_RXFCON(USART1) = rx_fifo_control;
	USART_TXFCON(USART1) = tx_fifo_control;
	USART_CON(USART1) = control | USART_CON_LB | USART_CON_CON_R;
	USART_WHBCON(USART1) = USART_WHBCON_SETREN;
}

static void send_characters(uint32_t count) {
	for (uint32_t i = 0; i < count; i++)
		USART_TXB(USART1) = 0x50 + i;
}

static uint32_t take_requests(uint32_t mask) {
	uint32_t requests = USART_RIS(USART1) & mask;
	USART_ICR(USART1) = requests;
	return requests;
}

static void record_requests(uint32_t mask, uint32_t bit_ticks, uint32_t bits) {
	uint32_t start = STM_TIM0;

	event_count = 0;
	while (STM_TIM0 - start < bits * bit_ticks) {
		if ((USART_RIS(USART1) & mask) == 0)
			continue;

		uint32_t event_start = STM_TIM0;
		while (STM_TIM0 - event_start < bit_ticks / 8);
		uint32_t requests = take_requests(mask);
		if (event_count < MAX_EVENTS) {
			events[event_count++] = (struct request_event) {
				.bits_x100 = (event_start - start) * 100 / bit_ticks,
				.requests = requests,
				.rx_level = usart_get_rx_fifo_level(USART1),
				.tx_level = usart_get_tx_fifo_level(USART1),
			};
		}
	}
	test_watchdog_reset();
}

static void print_events(const char *name) {
	for (uint32_t i = 0; i < event_count; i++) {
		printf(
			"# %s: %lu.%02lu bits:%s%s%s, RX level %lu, TX level %lu\n",
			name,
			events[i].bits_x100 / 100,
			events[i].bits_x100 % 100,
			(events[i].requests & USART_RIS_TB) ? " TB" : "",
			(events[i].requests & USART_RIS_TX) ? " TX" : "",
			(events[i].requests & USART_RIS_RX) ? " RX" : "",
			events[i].rx_level,
			events[i].tx_level
		);
	}
}

static void check_time(const char *name, uint32_t expected_bits_x100, uint32_t actual_bits_x100) {
	uint32_t minimum = expected_bits_x100 - TOLERANCE_BITS_X100;
	uint32_t maximum = expected_bits_x100 + TOLERANCE_BITS_X100;

	test_check(name, test_u32_in_interval(actual_bits_x100, minimum, maximum));
}

static void test_character_requests(void) {
	static const struct {
		const char *name;
		uint32_t control;
		uint32_t bit_clocks;
		uint32_t requests[3];
		uint32_t tx_bits_x100;
		uint32_t rx_bits_x100;
	} CASES[] = {
		{
			"asynchronous, one stop bit", USART_CON_M_ASYNC_8BIT, ASYNC_BIT_CLOCKS,
			{ USART_RIS_TB, USART_RIS_TX, USART_RIS_RX }, 900, 950,
		},
		{
			"asynchronous, two stop bits", USART_CON_M_ASYNC_8BIT | USART_CON_STP_TWO, ASYNC_BIT_CLOCKS,
			{ USART_RIS_TB, USART_RIS_TX, USART_RIS_RX }, 900, 1050,
		},
		{
			"synchronous", USART_CON_M_SYNC_8BIT, SYNC_BIT_CLOCKS,
			{ USART_RIS_TB, USART_RIS_RX, USART_RIS_TX }, 800, 750,
		},
	};

	test_category("Requests of one character without FIFO");
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		start_usart(CASES[i].control, 0, 0);
		send_characters(1);
		record_requests(USART_RIS_TB | USART_RIS_TX | USART_RIS_RX, get_bit_ticks(CASES[i].bit_clocks), 16);
		print_events(CASES[i].name);
		if (!test_eq_u32("one character raises three separate requests", 3, event_count))
			continue;

		for (uint32_t event = 0; event < 3; event++) {
			test_eq_u32("request order", CASES[i].requests[event], events[event].requests);
			if (events[event].requests == USART_RIS_TX)
				check_time("TX comes right after the last data bit", CASES[i].tx_bits_x100, events[event].bits_x100);
			if (events[event].requests == USART_RIS_RX)
				check_time("RX comes in the middle of the last bit", CASES[i].rx_bits_x100, events[event].bits_x100);
		}
	}
}

static void test_rx_fifo_requests(void) {
	static const uint32_t LEVELS[] = { 3, 4, 5 };

	test_category("RX requests with FIFO trigger level 3");
	start_usart(
		USART_CON_M_ASYNC_8BIT,
		USART_RXFCON_RXFEN | (3 << USART_RXFCON_RXFITL_SHIFT),
		USART_TXFCON_TXFEN | (1 << USART_TXFCON_TXFITL_SHIFT)
	);
	send_characters(5);
	record_requests(USART_RIS_RX, get_bit_ticks(ASYNC_BIT_CLOCKS), 60);
	print_events("RX FIFO");
	if (test_eq_u32("every character at or above the level raises RX", ARRAY_SIZE(LEVELS), event_count)) {
		for (uint32_t i = 0; i < ARRAY_SIZE(LEVELS); i++)
			test_eq_u32("RX FIFO level at the request", LEVELS[i], events[i].rx_level);
	}

	(void) USART_RXB(USART1);
	stopwatch_usleep_wd(10);
	test_eq_u32("RXB read above the level raises no request", 0, take_requests(USART_RIS_RX));
}

static void test_rx_transparent_requests(void) {
	static const uint32_t READ_REQUESTS[] = { USART_RIS_RX, USART_RIS_RX, 0 };

	test_category("RX requests in transparent mode");
	start_usart(
		USART_CON_M_ASYNC_8BIT,
		USART_RXFCON_RXFEN | USART_RXFCON_RXTMEN,
		USART_TXFCON_TXFEN | (1 << USART_TXFCON_TXFITL_SHIFT)
	);
	send_characters(3);
	record_requests(USART_RIS_RX, get_bit_ticks(ASYNC_BIT_CLOCKS), 40);
	print_events("transparent RX FIFO");
	test_eq_u32("only the first unread character raises RX", 1, event_count);
	test_eq_u32("all characters wait in RX FIFO", ARRAY_SIZE(READ_REQUESTS), usart_get_rx_fifo_level(USART1));
	for (uint32_t i = 0; i < ARRAY_SIZE(READ_REQUESTS); i++) {
		(void) USART_RXB(USART1);
		stopwatch_usleep_wd(10);
		test_eq_u32("RXB read raises RX while characters remain", READ_REQUESTS[i], take_requests(USART_RIS_RX));
	}
}

static void test_tx_fifo_requests(void) {
	static const struct {
		uint32_t requests;
		uint32_t level;
	} EXPECTED[] = {
		{ USART_RIS_TB, 3 },
		{ USART_RIS_TB | USART_RIS_TX, 2 },
		{ USART_RIS_TB | USART_RIS_TX, 1 },
		{ USART_RIS_TB | USART_RIS_TX, 0 },
		{ USART_RIS_TX, 0 },
	};

	test_category("TX and TB requests with FIFO trigger level 3");
	start_usart(USART_CON_M_ASYNC_8BIT, 0, USART_TXFCON_TXFEN | (3 << USART_TXFCON_TXFITL_SHIFT));
	send_characters(6);
	take_requests(TRANSMIT_REQUESTS);
	record_requests(TRANSMIT_REQUESTS, get_bit_ticks(ASYNC_BIT_CLOCKS), 75);
	print_events("TX FIFO");
	if (!test_eq_u32("requests start at the level and follow every character", ARRAY_SIZE(EXPECTED), event_count))
		return;
	for (uint32_t i = 0; i < ARRAY_SIZE(EXPECTED); i++) {
		test_eq_u32("TX FIFO level at the request", EXPECTED[i].level, events[i].tx_level);
		test_eq_u32("requests at this level", EXPECTED[i].requests, events[i].requests);
	}
}

static void test_tx_transparent_requests(void) {
	test_category("TB requests in transparent mode");
	start_usart(USART_CON_M_ASYNC_8BIT, 0, 0);
	take_requests(TRANSMIT_REQUESTS);
	USART_TXFCON(USART1) = USART_TXFCON_TXFEN | USART_TXFCON_TXTMEN;
	stopwatch_usleep_wd(10);
	test_eq_u32("enabling transparent mode raises TB", USART_RIS_TB, take_requests(TRANSMIT_REQUESTS));

	uint32_t levels[USART_FIFO_SIZE];
	uint32_t requests[USART_FIFO_SIZE];
	send_characters(1);
	stopwatch_usleep_wd(10);
	take_requests(TRANSMIT_REQUESTS);
	for (uint32_t i = 0; i < USART_FIFO_SIZE; i++) {
		send_characters(1);
		stopwatch_usleep_wd(10);
		requests[i] = take_requests(TRANSMIT_REQUESTS);
		levels[i] = usart_get_tx_fifo_level(USART1);
	}
	USART_TXFCON(USART1) |= USART_TXFCON_TXFFLU;
	stopwatch_usleep_wd(10);
	uint32_t flush_requests = take_requests(TRANSMIT_REQUESTS);

	for (uint32_t i = 0; i < USART_FIFO_SIZE; i++) {
		uint32_t level = i + 1;

		test_eq_u32("write fills TX FIFO", level, levels[i]);
		test_eq_u32("write raises TB until TX FIFO is full", level < USART_FIFO_SIZE ? USART_RIS_TB : 0, requests[i]);
	}
	test_eq_u32("flushing TX FIFO raises TB", USART_RIS_TB, flush_requests);
}

int main(void) {
	test_start("USART request timing test");
	test_character_requests();
	test_rx_fifo_requests();
	test_rx_transparent_requests();
	test_tx_fifo_requests();
	test_tx_transparent_requests();
	return test_finish();
}
