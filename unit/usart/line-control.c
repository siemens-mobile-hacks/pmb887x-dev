#include <pmb887x.h>

#include "test.h"

#define SLOW_RELOAD 255
#define FAST_RELOAD 27
#define SYNC_BIT_CLOCKS (8 * (SLOW_RELOAD + 1))
#define ASYNC_BIT_CLOCKS (32 * (SLOW_RELOAD + 1))
#define CHARACTER_BITS 10
#define FAST_CHARACTER_US 400
#define LOW_RATE_RELOAD 511
#define LOW_RATE_RMC 64
#define TMO_BITS 20
#define SYNC_DATA_END_BITS_X100 800
#define SYNC_RX_BITS_X100 750
#define SYNC_FIRST_EDGE_BITS_X100 25
#define FIRST_EDGE_BITS_X100 6
#define DATA_END_BITS_X100 900

static uint32_t get_bit_ticks(uint32_t bit_clocks) {
	return (uint64_t) bit_clocks * CPU_OSC_FREQ / cpu_get_fpi1_freq();
}

static void start_usart(uint32_t control, uint32_t reload) {
	SCU_RST_REQ |= SCU_RST_REQ_USART1;
	SCU_RST_REQ &= ~SCU_RST_REQ_USART1;
	USART_CLC(USART1) = 1 << MOD_CLC_RMC_SHIFT;
	USART_BG(USART1) = reload;
	USART_CON(USART1) = control | USART_CON_LB;
	USART_WHBCON(USART1) = USART_WHBCON_SETREN;
}

static void wait_ticks(uint32_t start, uint32_t ticks) {
	while (STM_TIM0 - start < ticks)
		test_watchdog_serve();
}

static void wait_bits(uint32_t bits) {
	wait_ticks(STM_TIM0, bits * get_bit_ticks(ASYNC_BIT_CLOCKS));
}

static uint32_t wait_request_bits_x100(uint32_t request, uint32_t start, uint32_t bit_ticks) {
	while ((USART_RIS(USART1) & request) == 0 && STM_TIM0 - start < 40 * bit_ticks);
	uint32_t elapsed = STM_TIM0 - start;
	test_watchdog_reset();
	return elapsed * 100 / bit_ticks;
}

static void test_run_bit(void) {
	test_category("CON_R gates the transmitter");
	start_usart(USART_CON_M_ASYNC_8BIT, SLOW_RELOAD);
	USART_TXB(USART1) = 0x33;
	wait_bits(2 * CHARACTER_BITS);
	test_eq_u32("a character written while CON_R is clear raises no request", 0,
		USART_RIS(USART1) & (USART_RIS_TB | USART_RIS_TX | USART_RIS_RX));
	USART_CON(USART1) |= USART_CON_CON_R;
	wait_bits(CHARACTER_BITS + 2);
	test_check("setting CON_R sends the waiting character", (USART_RIS(USART1) & USART_RIS_RX) != 0);
	test_eq_u32("waiting character data", 0x33, USART_RXB(USART1));

	USART_ICR(USART1) = 0xFF;
	USART_TXB(USART1) = 0x35;
	wait_bits(CHARACTER_BITS / 2);
	USART_CON(USART1) &= ~USART_CON_CON_R;
	wait_bits(2 * CHARACTER_BITS);
	test_eq_u32("clearing CON_R stops the character", 0, USART_RIS(USART1) & (USART_RIS_TX | USART_RIS_RX));
	uint32_t resumed = STM_TIM0;
	USART_CON(USART1) |= USART_CON_CON_R;
	uint32_t remaining_bits_x100 = wait_request_bits_x100(USART_RIS_RX, resumed, get_bit_ticks(ASYNC_BIT_CLOCKS));
	printf(
		"# character stopped after 5 bits completes %lu.%02lu bits after CON_R\n",
		remaining_bits_x100 / 100,
		remaining_bits_x100 % 100
	);
	test_check(
		"setting CON_R sends only the rest of the character",
		test_u32_in_interval(remaining_bits_x100, 450, 650)
	);
	test_eq_u32("resumed character data", 0x35, USART_RXB(USART1));
}

static void test_receiver_disable(void) {
	test_category("REN cleared inside a character");
	start_usart(USART_CON_M_ASYNC_8BIT | USART_CON_CON_R, SLOW_RELOAD);
	USART_RXFCON(USART1) = USART_RXFCON_RXFEN | (1 << USART_RXFCON_RXFITL_SHIFT);
	USART_TXFCON(USART1) = USART_TXFCON_TXFEN | (1 << USART_TXFCON_TXFITL_SHIFT);
	USART_TXB(USART1) = 0x55;
	USART_TXB(USART1) = 0x66;
	wait_bits(CHARACTER_BITS / 2);
	USART_WHBCON(USART1) = USART_WHBCON_CLRREN;
	wait_bits(2 * CHARACTER_BITS);
	test_eq_u32("only the started character is received", 1, usart_get_rx_fifo_level(USART1));
	test_eq_u32("started character data", 0x55, USART_RXB(USART1));
}

static void test_rate_change(void) {
	static const struct {
		const char *name;
		uint32_t reload;
		uint32_t tx_bits_x100;
	} CASES[] = {
		{ "half the rate", 511, 1300 },
		{ "twice the rate", 127, 700 },
	};

	test_category("BG changed after five bits of a character");
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		uint32_t bit_ticks = get_bit_ticks(ASYNC_BIT_CLOCKS);

		start_usart(USART_CON_M_ASYNC_8BIT | USART_CON_CON_R, SLOW_RELOAD);
		uint32_t start = STM_TIM0;
		USART_TXB(USART1) = 0x55;
		while (STM_TIM0 - start < 5 * bit_ticks);
		USART_BG(USART1) = CASES[i].reload;
		uint32_t end_bits_x100 = wait_request_bits_x100(USART_RIS_TX, start, bit_ticks);
		wait_bits(3);

		printf("# %s: TX after %lu.%02lu original bits\n", CASES[i].name, end_bits_x100 / 100, end_bits_x100 % 100);
		test_check(
			"the rest of the character uses the new rate",
			test_u32_in_interval(end_bits_x100, CASES[i].tx_bits_x100 - 50, CASES[i].tx_bits_x100 + 50)
		);
		test_eq_u32("character data survives the rate change", 0x55, USART_RXB(USART1));
	}
}

static void stop_transmitter(bool disable_module, uint32_t bits) {
	if (disable_module) {
		USART_CLC(USART1) = MOD_CLC_DISR | (1 << MOD_CLC_RMC_SHIFT);
		wait_bits(bits);
		USART_CLC(USART1) = 1 << MOD_CLC_RMC_SHIFT;
	} else {
		USART_CON(USART1) &= ~USART_CON_CON_R;
		wait_bits(bits);
		USART_CON(USART1) |= USART_CON_CON_R;
	}
}

static void test_bit_clock(void) {
	enum stop_action { STOP_NONE, STOP_RUN_BIT, STOP_MODULE };
	static const struct {
		const char *name;
		enum stop_action stop;
		uint32_t write_bits_x100;
	} CASES[] = {
		{ "the first bit starts 1/16 bit after CON_R", STOP_NONE, 0 },
		{ "a later character waits for the next bit", STOP_NONE, 50 },
		{ "CON_R keeps the phase of the bit clock", STOP_RUN_BIT, 0 },
		{ "CLC keeps the phase of the bit clock", STOP_MODULE, 0 },
	};
	uint32_t bit_ticks = get_bit_ticks(ASYNC_BIT_CLOCKS);

	test_category("Phase of the bit clock");
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		start_usart(USART_CON_M_ASYNC_8BIT, SLOW_RELOAD);
		USART_CON(USART1) |= USART_CON_CON_R;
		uint32_t start = STM_TIM0;
		uint32_t run_bits_x100 = 0;
		if (CASES[i].stop != STOP_NONE) {
			wait_ticks(start, 10 * bit_ticks / 3);
			run_bits_x100 = (STM_TIM0 - start) * 100 / bit_ticks;
			stop_transmitter(CASES[i].stop == STOP_MODULE, 2);
			start = STM_TIM0;
		}
		wait_ticks(start, CASES[i].write_bits_x100 * bit_ticks / 100);
		USART_TXB(USART1) = 0x55;
		uint32_t end_bits_x100 = wait_request_bits_x100(USART_RIS_TX, start, bit_ticks);
		uint32_t written_bits_x100 = run_bits_x100 + CASES[i].write_bits_x100;
		uint32_t whole_bits = (written_bits_x100 + 99 - FIRST_EDGE_BITS_X100) / 100;
		uint32_t start_edge_bits_x100 = whole_bits * 100 + FIRST_EDGE_BITS_X100;
		uint32_t expected_bits_x100 = start_edge_bits_x100 - run_bits_x100 + DATA_END_BITS_X100;
		printf("# clock stopped after %lu/100 bits, data bits end after %lu/100 bits, expected %lu/100\n",
			run_bits_x100, end_bits_x100, expected_bits_x100);
		test_check(CASES[i].name,
			test_u32_in_interval(end_bits_x100, expected_bits_x100 - 6, expected_bits_x100 + 6));
	}
}

static void test_module_stop(void) {
	static const uint8_t DATA[] = { 0x11, 0x22, 0x33, 0x44, 0x55 };

	test_category("CLC stops the module inside a character");
	start_usart(USART_CON_M_ASYNC_8BIT | USART_CON_CON_R, SLOW_RELOAD);
	USART_RXFCON(USART1) = USART_RXFCON_RXFEN | (1 << USART_RXFCON_RXFITL_SHIFT);
	USART_TXFCON(USART1) = USART_TXFCON_TXFEN | (1 << USART_TXFCON_TXFITL_SHIFT);
	for (uint32_t i = 0; i < ARRAY_SIZE(DATA); i++)
		USART_TXB(USART1) = DATA[i];
	wait_bits(24);
	stop_transmitter(true, 4 * CHARACTER_BITS);
	test_eq_u32("the transmit FIFO is kept", 2, usart_get_tx_fifo_level(USART1));
	test_eq_u32("the receive FIFO is kept", 2, usart_get_rx_fifo_level(USART1));
	wait_bits(3 * CHARACTER_BITS);
	test_eq_u32("all characters arrive", ARRAY_SIZE(DATA), usart_get_rx_fifo_level(USART1));
	for (uint32_t i = 0; i < ARRAY_SIZE(DATA); i++)
		test_eq_u32("character data", DATA[i], USART_RXB(USART1));
}

static void test_stopped_timeout(void) {
	uint32_t bit_ticks = get_bit_ticks(ASYNC_BIT_CLOCKS);

	test_category("A stopped transmitter holds the receive timeout");
	for (uint32_t disable_module = 0; disable_module < 2; disable_module++) {
		start_usart(USART_CON_M_ASYNC_8BIT | USART_CON_CON_R, SLOW_RELOAD);
		USART_TMO(USART1) = TMO_BITS;
		USART_TXB(USART1) = 0x55;
		wait_request_bits_x100(USART_RIS_RX, STM_TIM0, bit_ticks);
		wait_bits(5);
		stop_transmitter(disable_module, 2 * TMO_BITS);
		uint32_t start = STM_TIM0;
		test_eq_u32("no timeout while stopped", 0, USART_RIS(USART1) & USART_RIS_TMO);
		uint32_t rest_bits_x100 = wait_request_bits_x100(USART_RIS_TMO, start, bit_ticks);
		printf("# timeout %lu.%02lu bits after the start\n", rest_bits_x100 / 100, rest_bits_x100 % 100);
		test_check(disable_module ? "CLC keeps the rest of the timeout" : "CON_R keeps the rest of the timeout",
			test_u32_in_interval(rest_bits_x100, 1390, 1460));
	}
}

static void test_low_rate(void) {
	test_category("Low baud rate");
	start_usart(USART_CON_M_ASYNC_8BIT, LOW_RATE_RELOAD);
	USART_CLC(USART1) = LOW_RATE_RMC << MOD_CLC_RMC_SHIFT;
	USART_TXB(USART1) = 0x55;
	uint32_t start = STM_TIM0;
	USART_CON(USART1) |= USART_CON_CON_R;
	uint32_t bit_ticks = get_bit_ticks(32 * (LOW_RATE_RELOAD + 1) * LOW_RATE_RMC);
	uint32_t end_bits_x100 = wait_request_bits_x100(USART_RIS_TX, start, bit_ticks);
	printf("# data bits end after %lu.%02lu bits\n", end_bits_x100 / 100, end_bits_x100 % 100);
	test_check("a character at a low rate keeps its duration", test_u32_in_interval(end_bits_x100, 900, 912));
}

static void test_half_duplex(void) {
	const uint32_t requests = USART_RIS_TB | USART_RIS_TX;

	test_category("Synchronous mode with REN set and LB clear");
	start_usart(USART_CON_M_SYNC_8BIT, SLOW_RELOAD);
	USART_TXFCON(USART1) = USART_TXFCON_TXFEN | (1 << USART_TXFCON_TXFITL_SHIFT);
	USART_CON(USART1) = USART_CON_M_SYNC_8BIT | USART_CON_CON_R;
	USART_TXB(USART1) = 0xA5;
	wait_bits(CHARACTER_BITS);
	test_eq_u32("a character written during reception is not sent", 0, USART_RIS(USART1) & requests);
	USART_WHBCON(USART1) = USART_WHBCON_CLRREN;
	USART_TXB(USART1) = 0x5A;
	wait_bits(CHARACTER_BITS);
	test_eq_u32("the waiting FIFO does not start after reception", 0, USART_RIS(USART1) & requests);
	test_eq_u32("the FIFO keeps both characters", 2, usart_get_tx_fifo_level(USART1));
	USART_TXFCON(USART1) |= USART_TXFCON_TXFFLU;
	USART_ICR(USART1) = 0xFF;
	USART_TXB(USART1) = 0x33;
	wait_bits(CHARACTER_BITS);
	test_eq_u32("a write into the empty FIFO starts it", requests, USART_RIS(USART1) & requests);

	start_usart(USART_CON_M_SYNC_8BIT, SLOW_RELOAD);
	USART_CON(USART1) = USART_CON_M_SYNC_8BIT | USART_CON_CON_R;
	USART_TXB(USART1) = 0xA5;
	wait_bits(CHARACTER_BITS);
	test_eq_u32("the single buffer is not sent during reception", 0, USART_RIS(USART1) & requests);
	USART_WHBCON(USART1) = USART_WHBCON_CLRREN;
	USART_TXB(USART1) = 0x5A;
	wait_bits(CHARACTER_BITS);
	test_eq_u32("the next write starts the single buffer", requests, USART_RIS(USART1) & requests);
}

static void test_synchronous_mode(void) {
	uint32_t bit_ticks = get_bit_ticks(SYNC_BIT_CLOCKS);

	test_category("Synchronous mode");
	start_usart(USART_CON_M_SYNC_8BIT | USART_CON_CON_R, SLOW_RELOAD);
	USART_TXFCON(USART1) = USART_TXFCON_TXFEN | (1 << USART_TXFCON_TXFITL_SHIFT);
	uint32_t start = STM_TIM0;
	for (uint32_t i = 0; i < 4; i++)
		USART_TXB(USART1) = 0x55;
	uint32_t load_bits_x100[2];
	for (uint32_t i = 0; i < ARRAY_SIZE(load_bits_x100); i++) {
		while (usart_get_tx_fifo_level(USART1) > 1 - i && STM_TIM0 - start < 40 * bit_ticks);
		load_bits_x100[i] = (STM_TIM0 - start) * 100 / bit_ticks;
	}
	wait_bits(CHARACTER_BITS);

	uint32_t spacing_bits_x100 = load_bits_x100[1] - load_bits_x100[0];
	printf("# synchronous characters start every %lu.%02lu bits\n", spacing_bits_x100 / 100, spacing_bits_x100 % 100);
	test_check("one idle bit separates eight-bit characters", test_u32_in_interval(spacing_bits_x100, 870, 930));
	test_eq_u32("received data", 0x55, USART_RXB(USART1));
	test_eq_u32("reception clears REN", 0, USART_CON(USART1) & USART_CON_REN);
}

static void test_synchronous_clock(void) {
	static const struct {
		const char *name;
		bool is_reception;
		uint32_t start_bits_x100;
	} CASES[] = {
		{ "the first shift clock starts 1/4 bit after CON_R", false, 0 },
		{ "a later character waits for the next shift clock", false, 150 },
		{ "reception starts at the first shift clock", true, 0 },
		{ "later reception waits for the next shift clock", true, 150 },
	};
	uint32_t bit_ticks = get_bit_ticks(SYNC_BIT_CLOCKS);

	test_category("Phase of the synchronous shift clock");
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		start_usart(USART_CON_M_SYNC_8BIT, SLOW_RELOAD);
		USART_WHBCON(USART1) = USART_WHBCON_CLRREN;
		USART_CON(USART1) = USART_CON_M_SYNC_8BIT | USART_CON_CON_R;
		uint32_t start = STM_TIM0;
		wait_ticks(start, CASES[i].start_bits_x100 * bit_ticks / 100);
		if (CASES[i].is_reception) {
			USART_WHBCON(USART1) = USART_WHBCON_SETREN;
		} else {
			USART_TXB(USART1) = 0x55;
		}
		uint32_t end_bits_x100 = wait_request_bits_x100(USART_RIS_TX | USART_RIS_RX, start, bit_ticks);
		uint32_t edge_bits_x100 = CASES[i].start_bits_x100 / 100 * 100 + SYNC_FIRST_EDGE_BITS_X100;
		if (edge_bits_x100 < CASES[i].start_bits_x100)
			edge_bits_x100 += 100;
		uint32_t duration_bits_x100 = CASES[i].is_reception ? SYNC_RX_BITS_X100 : SYNC_DATA_END_BITS_X100;
		uint32_t expected_bits_x100 = edge_bits_x100 + duration_bits_x100;
		printf("# request after %lu/100 bits, expected %lu/100\n", end_bits_x100, expected_bits_x100);
		test_check(CASES[i].name,
			test_u32_in_interval(end_bits_x100, expected_bits_x100 - 15, expected_bits_x100 + 15));
	}
}

static void test_synchronous_reception(void) {
	uint32_t bit_ticks = get_bit_ticks(SYNC_BIT_CLOCKS);

	test_category("Synchronous reception without LB");
	start_usart(USART_CON_M_SYNC_8BIT, SLOW_RELOAD);
	USART_CON(USART1) = USART_CON_M_SYNC_8BIT | USART_CON_CON_R;
	wait_ticks(STM_TIM0, 3 * bit_ticks);
	USART_WHBCON(USART1) = USART_WHBCON_CLRREN;
	wait_request_bits_x100(USART_RIS_RX, STM_TIM0, bit_ticks);
	test_eq_u32("clearing REN does not abort the reception", USART_RIS_RX, USART_RIS(USART1) & USART_RIS_RX);
	test_eq_u32("an idle line reads as ones", 0xFF, USART_RXB(USART1));

	start_usart(USART_CON_M_SYNC_8BIT, SLOW_RELOAD);
	USART_CON(USART1) = USART_CON_M_SYNC_8BIT | USART_CON_CON_R;
	wait_request_bits_x100(USART_RIS_RX, STM_TIM0, bit_ticks);
	test_eq_u32("reception clears REN", 0, USART_CON(USART1) & USART_CON_REN);
	USART_ICR(USART1) = 0xFF;
	wait_bits(CHARACTER_BITS);
	test_eq_u32("one REN receives one character", 0, USART_RIS(USART1) & USART_RIS_RX);

	start_usart(USART_CON_M_SYNC_8BIT, SLOW_RELOAD);
	USART_ABCON(USART1) = USART_ABCON_RXINV;
	USART_CON(USART1) = USART_CON_M_SYNC_8BIT | USART_CON_CON_R;
	wait_request_bits_x100(USART_RIS_RX, STM_TIM0, bit_ticks);
	test_eq_u32("RXINV inverts the received data", 0x00, USART_RXB(USART1));
}

static void test_receive_timeout(void) {
	enum timeout_action { ACTION_NONE, ACTION_DOUBLE_RATE, ACTION_WRITE_TMO };
	static const struct {
		const char *name;
		uint32_t timeout;
		enum timeout_action action;
		uint32_t end_bits_x100;
	} CASES[] = {
		{ "TMO of one bit", 1, ACTION_NONE, 44 },
		{ "TMO of 20 bits", TMO_BITS, ACTION_NONE, 1944 },
		{ "the new rate applies to the rest of the timeout", TMO_BITS, ACTION_DOUBLE_RATE, 1222 },
		{ "writing TMO cancels the running timeout", TMO_BITS, ACTION_WRITE_TMO, 0 },
	};
	uint32_t bit_ticks = get_bit_ticks(ASYNC_BIT_CLOCKS);

	test_category("Receive timeout");
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		start_usart(USART_CON_M_ASYNC_8BIT | USART_CON_CON_R, SLOW_RELOAD);
		USART_TMO(USART1) = CASES[i].timeout;
		USART_TXB(USART1) = 0x55;
		uint32_t start = STM_TIM0;
		uint32_t rx_bits_x100 = wait_request_bits_x100(USART_RIS_RX, start, bit_ticks);
		if (CASES[i].action != ACTION_NONE)
			wait_ticks(start, (rx_bits_x100 + 500) * bit_ticks / 100);
		if (CASES[i].action == ACTION_DOUBLE_RATE)
			USART_BG(USART1) = (SLOW_RELOAD + 1) / 2 - 1;
		if (CASES[i].action == ACTION_WRITE_TMO)
			USART_TMO(USART1) = CASES[i].timeout;
		uint32_t end_bits_x100 = wait_request_bits_x100(USART_RIS_TMO, start, bit_ticks) - rx_bits_x100;
		if (CASES[i].action == ACTION_WRITE_TMO) {
			test_eq_u32(CASES[i].name, 0, USART_RIS(USART1) & USART_RIS_TMO);
			continue;
		}
		printf("# timeout after %lu/100 bits, expected %lu/100\n", end_bits_x100, CASES[i].end_bits_x100);
		test_check(CASES[i].name,
			test_u32_in_interval(end_bits_x100, CASES[i].end_bits_x100 - 10, CASES[i].end_bits_x100 + 10));
	}
}

static void test_irda_pulse(void) {
	static const struct {
		const char *name;
		uint32_t pulse;
		uint32_t requests;
		uint32_t data;
	} CASES[] = {
		{ "3/16 bit pulse", 0, USART_RIS_RX, 0xA5 },
		{ "fixed pulse", USART_PMW_IRPW | 42, USART_RIS_RX, 0xA5 },
		{ "fixed pulse of zero width", USART_PMW_IRPW, 0, 0 },
	};

	test_category("IrDA mode");
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		start_usart(USART_CON_M_ASYNC_IRDA_8BIT, FAST_RELOAD);
		USART_PMW(USART1) = CASES[i].pulse;
		USART_CON(USART1) |= USART_CON_CON_R;
		stopwatch_usleep_wd(2 * FAST_CHARACTER_US);
		USART_ICR(USART1) = 0xFF;
		USART_TXB(USART1) = 0xA5;
		stopwatch_usleep_wd(4 * FAST_CHARACTER_US);
		printf("# %s\n", CASES[i].name);
		test_check("character is transmitted", (USART_RIS(USART1) & USART_RIS_TX) != 0);
		test_eq_u32("RX request", CASES[i].requests, USART_RIS(USART1) & USART_RIS_RX);
		test_eq_u32("received data", CASES[i].data, USART_RXB(USART1));
	}
}

int main(void) {
	test_start("USART line control test");
	test_run_bit();
	test_receiver_disable();
	test_rate_change();
	test_bit_clock();
	test_module_stop();
	test_receive_timeout();
	test_stopped_timeout();
	test_low_rate();
	test_synchronous_mode();
	test_synchronous_clock();
	test_synchronous_reception();
	test_half_duplex();
	test_irda_pulse();
	return test_finish();
}
