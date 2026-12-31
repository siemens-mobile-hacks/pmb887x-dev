#include <gpio.h>
#include <pmb887x.h>
#include <sio.h>
#include <stopwatch.h>

#include "cgu/clock.h"
#include "test.h"

#define TX_BYTES 32768
#define TX_CRC32 0xB4676D1EUL
#define USIF_PACKET_BYTES 8192
#define USIF_FIFO_STAGES 8
#define TX_TIMEOUT_MS 1500
#define TIMEOUT_POLL_INTERVAL 256

static bool usif_send_packet(uint32_t offset) {
	USIF_PIRQSC = USIF_PIRQSC_TXEND;
	USIF_TPS_CTRL = USIF_PACKET_BYTES;
	stopwatch_t start = stopwatch_get();
	uint32_t sent = 0;
	uint32_t polls = 0;
	while (true) {
		if (++polls % TIMEOUT_POLL_INTERVAL == 0) {
			test_watchdog_serve();
			if (stopwatch_elapsed_ms(start) >= TX_TIMEOUT_MS)
				break;
		}
		if (sent < USIF_PACKET_BYTES && (USIF_TXFIFO_STAT & USIF_TXFIFO_STAT_TXFFS) < USIF_FIFO_STAGES) {
			USIF_TXD = 0xA5000000 | (offset + sent);
			sent += 4;
		}
		if (USIF_PIRQSS & USIF_PIRQSS_TXEND) {
			if (sent == USIF_PACKET_BYTES && USIF_TXFIFO_STAT == 0)
				return true;
			break;
		}
	}
	printf("# USIF queued %lu bytes in %lu us, TXEND=%u, TXFIFO_STAT=0x%08lX\n",
		sent, stopwatch_elapsed_us(start), !!(USIF_PIRQSS & USIF_PIRQSS_TXEND), USIF_TXFIFO_STAT);
	return false;
}

static void configure_usif(uint32_t mode, uint32_t reload) {
	USIF_CLC = 1 << MOD_CLC_RMC_SHIFT;
	USIF_RUNCTRL = 0;
	CGU_CON3 = (CGU_CON3 & ~(CGU_CON3_MMCI_CLKSEL | CGU_CON3_MMCI_CLKDIV)) |
		CGU_CON3_MMCI_CLKSEL_OSC | CGU_CON3_MMCI_CLKDIV_DIV1;
	USIF_MODE_CFG = mode;
	USIF_PRTC_CFG = 8 << USIF_PRTC_CFG_CLEN_SHIFT;
	USIF_BC_CFG = reload << USIF_BC_CFG_BCRV_SHIFT;
	USIF_FDIV_CFG = 0;
	USIF_TXFIFO_CFG = USIF_TXFIFO_CFG_TXFA_1;
	USIF_RUNCTRL = USIF_RUNCTRL_RUN;
}

static void test_independent_clocks(void) {
	sio_flush();
	cgu_fpi1_select(CGU_FPI1_OSC, 0);
	configure_usif(USIF_MODE_CFG_LB, 338);
	USART_CLC(USART1) = 1 << MOD_CLC_RMC_SHIFT;
	USART_CON(USART1) = USART_CON_M_ASYNC_8BIT | USART_CON_FDE | USART_CON_LB;
	usart_set_speed(USART1, 1200);
	USART_TXFCON(USART1) = 0;
	USART_RXFCON(USART1) = 0;
	USART_ICR(USART1) = 0xFF;
	USART_CON(USART1) |= USART_CON_CON_R;
	USART_WHBCON(USART1) = USART_WHBCON_SETREN;
	USIF_PIRQSC = USIF_PIRQSC_TXEND;
	USIF_TPS_CTRL = 4;
	USIF_TXD = 0x12345678;
	stopwatch_t start = stopwatch_get();
	USART_TXB(USART1) = 0x5A;
	stopwatch_usleep_wd(3000);
	bool usif_pending = !(USIF_PIRQSS & USIF_PIRQSS_TXEND);
	cgu_fpi1_select(CGU_FPI1_DISABLED, 0);
	stopwatch_usleep_wd(12000);
	cgu_fpi1_select(CGU_FPI1_OSC, 0);
	bool usif_complete = USIF_PIRQSS & USIF_PIRQSS_TXEND;
	while (!(USART_RIS(USART1) & USART_RIS_RX) && stopwatch_elapsed_ms(start) < 50)
		test_watchdog_serve();

	uint32_t elapsed_us = stopwatch_elapsed_us(start);
	printf("# USART1 8N1 at 1200 baud with a 12000 us pause took %lu us, expected 20333 us\n", elapsed_us);
	test_check("USIF is still transmitting before FPI1 stops", usif_pending);
	test_check("USIF completes on OSC while FPI1 is stopped", usif_complete);
	test_check("USART1 resumes the remaining frame after FPI1 restarts",
		test_u32_in_interval(elapsed_us, 19900, 20800) && USART_RXB(USART1) == 0x5A);
}

static void test_usif_tx(void) {
	configure_usif(0, 1);
	gpio_init_output(GPIO_USIF_TXD_MTSR, GPIO_OS_ALT0, GPIO_PS_ALT, false, GPIO_PPEN_PUSHPULL, GPIO_PDPU_NONE, GPIO_ENAQ_OFF);
	for (uint32_t offset = 0; offset < TX_BYTES; offset += USIF_PACKET_BYTES) {
		bool completed = usif_send_packet(offset);
		test_check("USIF signals TXEND with an empty FIFO after 8192 bytes", completed);
		if (!completed)
			break;
	}
}

int main(void) {
	test_start("USIF serial transmission");
	test_independent_clocks();
	test_usif_tx();
	if (test_is_qemu()) {
		printf("# HOST-CMD: BEGIN\n");
		printf("# HOST-CMD: EXPECT_SERIAL USIF %u 0x%08lX\n", TX_BYTES, TX_CRC32);
		printf("# HOST-CMD: EXPECT_SERIAL USART1 0 0\n");
		printf("# HOST-CMD: END\n");
	}
	return test_finish();
}
