#include <pmb887x.h>

#include "test.h"

#define USIF_DIVIDER_TX_BYTES 16
#define USIF_TX_TIMEOUT_MS 2000
#define USIF_REFERENCE_CLOCK_HZ 96000000
#define USIF_REFERENCE_BAUD_HZ 115200
#define USIF_UART_FRAME_BITS 10

static const uint32_t DIVIDERS[] = {
	CGU_CON3_MMCI_CLKDIV_DIV1,
	CGU_CON3_MMCI_CLKDIV_DIV2,
	CGU_CON3_MMCI_CLKDIV_DIV4,
	CGU_CON3_MMCI_CLKDIV_DIV8,
};

static bool measure_usif_tx(uint32_t *elapsed_us) {
	USIF_RUNCTRL = USIF_RUNCTRL_RUN;
	stopwatch_t start = stopwatch_get();
	USIF_TPS_CTRL = USIF_DIVIDER_TX_BYTES;
	for (uint32_t index = 0; index < USIF_DIVIDER_TX_BYTES / 4; index++)
		USIF_TXD = 0x55AA55AA;
	while ((USIF_TXFIFO_STAT & (USIF_TXFIFO_STAT_TXFFS | USIF_TXFIFO_STAT_TXBUSY)) != 0 &&
		stopwatch_elapsed_ms(start) < USIF_TX_TIMEOUT_MS)
		test_watchdog_serve();
	*elapsed_us = stopwatch_elapsed_us(start);
	bool completed = (USIF_TXFIFO_STAT & (USIF_TXFIFO_STAT_TXFFS | USIF_TXFIFO_STAT_TXBUSY)) == 0;
	USIF_RUNCTRL = 0;
	return completed;
}

static uint32_t measure_txend(uint32_t idle_us, uint32_t switch_us, uint32_t pause_us) {
	uint32_t clocks = CGU_CON3 & ~(CGU_CON3_MMCI_CLKSEL | CGU_CON3_MMCI_CLKDIV);
	CGU_CON3 = clocks | CGU_CON3_MMCI_CLKSEL_OSC | CGU_CON3_MMCI_CLKDIV_DIV1;
	USIF_MODE_CFG = 0;
	USIF_PRTC_CFG = 8 << USIF_PRTC_CFG_CLEN_SHIFT;
	USIF_BC_CFG = (CPU_OSC_FREQ / (16 * 1000) - 1) << USIF_BC_CFG_BCRV_SHIFT;
	USIF_FDIV_CFG = 0;
	USIF_TXFIFO_CFG = USIF_TXFIFO_CFG_TXFA_1;
	USIF_RUNCTRL = USIF_RUNCTRL_RUN;
	USIF_PIRQSC = USIF_PIRQSC_TXEND;
	if (idle_us)
		stopwatch_usleep_wd(idle_us);
	USIF_TPS_CTRL = 1;
	stopwatch_t start = stopwatch_get();
	USIF_TXD = 0x55;
	if (switch_us) {
		stopwatch_usleep_wd(switch_us);
		if (pause_us) {
			CGU_CON3 = clocks | CGU_CON3_MMCI_CLKSEL_DISABLE;
			stopwatch_usleep_wd(pause_us);
		}
		CGU_CON3 = clocks | CGU_CON3_MMCI_CLKSEL_OSC | CGU_CON3_MMCI_CLKDIV_DIV2;
	}
	while (!(USIF_PIRQSS & USIF_PIRQSS_TXEND)) {
		if (stopwatch_elapsed_ms(start) >= 60) {
			USIF_RUNCTRL = 0;
			test_check("USIF signals TXEND within 60 ms", false);
			return 0;
		}
		test_watchdog_serve();
	}
	uint32_t elapsed_us = stopwatch_elapsed_us(start);
	USIF_RUNCTRL = 0;
	return elapsed_us;
}

static void test_clock_change_during_frame(void) {
	uint32_t immediate = measure_txend(0, 0, 0);
	uint32_t delayed = measure_txend(4500, 0, 0);
	printf("# USIF 1000 baud TXEND after immediate TXD and after 4500 us idle: %lu/%lu us\n", immediate, delayed);
	test_check("First 8N1 byte reaches TXEND in 11.125 ms at 1000 baud", test_u32_in_interval(immediate, 11025, 11225));
	test_check("Starting halfway through a bit shortens the wait by 500 us",
		test_u32_in_interval(delayed, 10525, 10725));

	uint32_t early = measure_txend(0, 2000, 0);
	uint32_t late = measure_txend(0, 6000, 0);
	uint32_t paused = measure_txend(0, 2000, 12000);
	printf("# USIF 1000 to 500 baud after 2 ms, after 6 ms and after 2 ms plus a 12 ms pause: %lu/%lu/%lu us\n",
		early, late, paused);
	test_check("Switching to 500 baud after 2 ms gives TXEND at 20.25 ms", test_u32_in_interval(early, 20050, 20450));
	test_check("Four more bits at 1000 instead of 500 baud save 4 ms",
		test_u32_in_interval(early - late, 3800, 4200));
	test_check("Stopping the USIF clock adds only the 12 ms pause",
		test_u32_in_interval(paused - early, 11800, 12200));
}

int main(void) {
	test_start("CGU USIF clock test");
	USIF_CLC = (1U << MOD_CLC_RMC_SHIFT);
	uint32_t elapsed_us[ARRAY_SIZE(DIVIDERS)] = { 0 };
	bool completed[ARRAY_SIZE(DIVIDERS)] = { false };
	USIF_MODE_CFG = USIF_MODE_CFG_RXEN;
	USIF_PRTC_CFG = 8 << USIF_PRTC_CFG_CLEN_SHIFT;
	USIF_BC_CFG = 5 << USIF_BC_CFG_BCRV_SHIFT;
	USIF_FDIV_CFG = (72 << USIF_FDIV_CFG_INC_SHIFT) | (553 << USIF_FDIV_CFG_DEC_SHIFT);
	USIF_ICTMO_CFG = 58 << USIF_ICTMO_CFG_TMO_SHIFT;
	for (uint32_t index = 0; index < ARRAY_SIZE(DIVIDERS); index++) {
		CGU_CON3 = (CGU_CON3 & ~(CGU_CON3_MMCI_CLKSEL | CGU_CON3_MMCI_CLKDIV)) |
			CGU_CON3_MMCI_CLKSEL_OSC | DIVIDERS[index];
		stopwatch_usleep_wd(2000);
		completed[index] = measure_usif_tx(&elapsed_us[index]);
	}

	printf("# USIF TX with MMCI/USIF OSC /1/2/4/8: %lu/%lu/%lu/%lu us\n",
		elapsed_us[0], elapsed_us[1], elapsed_us[2], elapsed_us[3]);
	uint32_t baud_hz = (uint64_t) USIF_REFERENCE_BAUD_HZ * CPU_OSC_FREQ / USIF_REFERENCE_CLOCK_HZ;
	uint32_t expected_us = USIF_DIVIDER_TX_BYTES * USIF_UART_FRAME_BITS * 1000000 / baud_hz;
	bool rate_matches = true;
	for (uint32_t index = 0; index < ARRAY_SIZE(DIVIDERS); index++) {
		uint32_t expected = expected_us << index;
		rate_matches = rate_matches && completed[index] &&
			test_u32_in_interval(elapsed_us[index], expected * 97 / 100, expected * 103 / 100);
	}
	test_check("USIF TX rate follows all OSC dividers", rate_matches);
	test_clock_change_during_frame();
	return test_finish();
}
