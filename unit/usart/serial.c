#include <gpio.h>
#include <pmb887x.h>
#include <sio.h>
#include <stopwatch.h>

#include "test.h"

#define TX_BYTES 32768
#define WIRE_BYTES (TX_BYTES + 2)
#define WIRE_CRC32 0xAE289701UL
#define USART_BAUD 921600
#define TX_TIMEOUT_MS 1500
#define TIMEOUT_POLL_INTERVAL 256
#define CHARACTER_US 100

static void test_usart_tx(void) {
	USART_CLC(USART1) = 1 << MOD_CLC_RMC_SHIFT;
	USART_CON(USART1) = USART_CON_M_ASYNC_8BIT | USART_CON_FDE;
	usart_set_speed(USART1, USART_BAUD);
	USART_FCCON(USART1) = 0;
	USART_DMAE(USART1) = 0;
	gpio_init_output(GPIO_USART1_TXD, GPIO_OS_ALT0, GPIO_PS_ALT, false, GPIO_PPEN_PUSHPULL, GPIO_PDPU_NONE, GPIO_ENAQ_OFF);
	USART_TXFCON(USART1) = USART_TXFCON_TXFEN | USART_TXFCON_TXFFLU;
	USART_CON(USART1) |= USART_CON_CON_R;

	stopwatch_t start = stopwatch_get();
	uint32_t sent = 0;
	uint32_t polls = 0;
	while (sent < TX_BYTES) {
		if (++polls % TIMEOUT_POLL_INTERVAL == 0) {
			test_watchdog_serve();
			if (stopwatch_elapsed_ms(start) >= TX_TIMEOUT_MS)
				break;
		}
		if (usart_get_tx_fifo_level(USART1) < USART_FIFO_SIZE)
			USART_TXB(USART1) = (uint8_t) sent++;
	}
	while (usart_get_tx_fifo_level(USART1) && stopwatch_elapsed_ms(start) < TX_TIMEOUT_MS)
		test_watchdog_serve();

	uint32_t elapsed_us = stopwatch_elapsed_us(start);
	uint32_t expected_us = (TX_BYTES - 1) * 10ULL * 1000000 / USART_BAUD;
	printf("# USART1 queued %lu bytes and drained the FIFO in %lu us, expected %lu us\n",
		sent, elapsed_us, expected_us);
	test_check("USART1 drains a continuous 8N1 stream at 921600 baud",
		sent == TX_BYTES && test_u32_in_interval(elapsed_us, expected_us * 97 / 100, expected_us * 103 / 100));
}

static void send_character(uint32_t control, uint8_t value) {
	USART_CON(USART1) = control | USART_CON_FDE;
	USART_CON(USART1) |= USART_CON_CON_R;
	USART_ICR(USART1) = USART_ICR_TX;
	USART_TXB(USART1) = value;
	stopwatch_usleep_wd(CHARACTER_US);
	test_eq_u32("character is transmitted", USART_RIS_TX, USART_RIS(USART1) & USART_RIS_TX);
}

static void test_wire_characters(void) {
	stopwatch_usleep_wd(CHARACTER_US);
	USART_TXFCON(USART1) = 0;
	send_character(USART_CON_M_SYNC_8BIT, 0x5A);
	send_character(USART_CON_M_ASYNC_PARITY_7BIT, 0xC1);
	send_character(USART_CON_M_ASYNC_PARITY_7BIT, 0x43);
}

int main(void) {
	test_start("USART1 serial transmission");
	test_usart_tx();
	test_wire_characters();
	if (test_is_qemu()) {
		printf("# HOST-CMD: BEGIN\n");
		printf("# HOST-CMD: EXPECT_SERIAL USART1 %u 0x%08lX\n", WIRE_BYTES, WIRE_CRC32);
		printf("# HOST-CMD: END\n");
	}
	return test_finish();
}
