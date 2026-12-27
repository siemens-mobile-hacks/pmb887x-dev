#include <pmb887x.h>

#include "test.h"

#define SLOW_RELOAD 255
#define FAST_RELOAD 27
#define SYNC_BIT_CLOCKS (8 * (SLOW_RELOAD + 1))
#define ASYNC_BIT_CLOCKS (32 * (SLOW_RELOAD + 1))
#define CHARACTER_BITS 10
#define FAST_CHARACTER_US 400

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

static void wait_bits(uint32_t bits) {
	uint32_t ticks = bits * get_bit_ticks(ASYNC_BIT_CLOCKS);
	uint32_t start = STM_TIM0;

	while (STM_TIM0 - start < ticks)
		test_watchdog_serve();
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
	test_synchronous_mode();
	test_irda_pulse();
	return test_finish();
}
