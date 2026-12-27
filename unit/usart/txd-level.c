#include <pmb887x.h>
#include <stopwatch.h>

#include "test.h"

#define SLOW_BAUD 1200
#define CHARACTER_TIMEOUT_MS 50
#define SETTLE_US 100

struct character_levels {
	uint32_t samples;
	uint32_t low_samples;
	uint32_t after;
};

static uint32_t txd_level(void) {
	return GPIO_PIN(GPIO_USART1_TXD) & GPIO_DATA;
}

static void configure_transmitter(uint32_t pin) {
	USART_CLC(USART1) = 1 << MOD_CLC_RMC_SHIFT;
	usart_set_speed(USART1, SLOW_BAUD);
	USART_IMSC(USART1) = 0;
	USART_TXFCON(USART1) = 0;
	USART_CON(USART1) = USART_CON_M_ASYNC_8BIT | USART_CON_CON_R;
	USART_ICR(USART1) = 0xFF;
	GPIO_PIN(GPIO_USART1_TXD) = pin;
	stopwatch_usleep_wd(SETTLE_US);
}

static struct character_levels send_zero_character(void) {
	struct character_levels levels = { 0 };
	stopwatch_t start = stopwatch_get();

	USART_ICR(USART1) = USART_ICR_TX;
	USART_TXB(USART1) = 0x00;
	while ((USART_RIS(USART1) & USART_RIS_TX) == 0 && stopwatch_elapsed_ms(start) < CHARACTER_TIMEOUT_MS) {
		levels.samples++;
		if (txd_level() == 0)
			levels.low_samples++;
	}
	levels.after = txd_level();
	return levels;
}

int main(void) {
	test_start("USART TXD level test");
	uint32_t saved_pin = GPIO_PIN(GPIO_USART1_TXD);

	configure_transmitter(GPIO_OS_ALT0 | GPIO_PS_ALT | GPIO_DIR_IN);
	uint32_t idle = txd_level();
	struct character_levels character = send_zero_character();

	configure_transmitter(GPIO_OS_ALT0 | GPIO_PS_ALT | GPIO_DIR_OUT | GPIO_DATA_LOW);
	uint32_t latched = txd_level();

	configure_transmitter(GPIO_OS_ALT0 | GPIO_PS_ALT | GPIO_DIR_IN);
	USART_ABCON(USART1) = USART_ABCON_TXINV;
	stopwatch_usleep_wd(SETTLE_US);
	uint32_t inverted_idle = txd_level();
	USART_ABCON(USART1) = 0;

	USART_CLC(USART1) = (1 << MOD_CLC_RMC_SHIFT) | MOD_CLC_DISR;
	GPIO_PIN(GPIO_USART1_TXD) = saved_pin;

	printf("# TXD: idle %d, 0x00 low in %lu of %lu samples, after %d, DIR_OUT readback %d\n",
		idle != 0, character.low_samples, character.samples, character.after != 0, latched != 0);
	test_eq_u32("idle transmitter drives TXD high", GPIO_DATA, idle);
	test_check("a 0x00 character drives TXD low", character.low_samples != 0);
	test_eq_u32("TXD returns high after the character", GPIO_DATA, character.after);
	test_eq_u32("TXINV drives idle TXD low", 0, inverted_idle);
	test_eq_u32("with DIR_OUT, DATA reads the output latch instead of TXD", 0, latched);

	return test_finish();
}
