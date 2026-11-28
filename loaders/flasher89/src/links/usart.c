#include "../link.h"

#include <pmb887x.h>

#define LINK_FDV_SCALE	512

static uint32_t link_suspended_baud_rate;
static bool link_is_speed_unconfirmed;
static uint32_t link_previous_bg;
static uint32_t link_previous_fdv;

void link_suspend(void) {
	uint32_t max_baud_rate = cpu_get_fpi1_freq() >> 4;
	uint32_t divider = USART_BG(USART0) + 1;
	uint32_t fractional_divider = USART_FDV(USART0) == 0 ? LINK_FDV_SCALE : USART_FDV(USART0);

	usart_flush(USART0);
	link_suspended_baud_rate = (uint64_t) max_baud_rate * fractional_divider / LINK_FDV_SCALE / divider;
}

void link_resume(void) {
	usart_set_speed(USART0, link_suspended_baud_rate);
}

bool link_read(void *data, uint32_t size, uint32_t idle_timeout_ms) {
	uint8_t *bytes = data;
	uint32_t offset = 0;
	stopwatch_t idle_timeout = (stopwatch_t) idle_timeout_ms * stopwatch_ticks_per_ms();
	stopwatch_t idle_start = stopwatch_get();

	while (offset < size) {
		uint32_t fifo_level = usart_get_rx_fifo_level(USART0);
		if (fifo_level == 0) {
			if (stopwatch_elapsed(idle_start) >= idle_timeout)
				return false;
			continue;
		}

		uint32_t batch_size = MIN(size - offset, fifo_level);
		for (uint32_t i = 0; i < batch_size; i++)
			bytes[offset++] = (uint8_t) USART_RXB(USART0);
		idle_start = stopwatch_get();
	}
	return true;
}

void link_write(const void *data, uint32_t size) {
	usart_write(USART0, data, size);
}

void link_flush(void) {
	usart_flush(USART0);
}

void link_set_speed(uint32_t baud_rate) {
	usart_flush(USART0);
	link_previous_bg = USART_BG(USART0);
	link_previous_fdv = USART_FDV(USART0);
	usart_set_speed(USART0, baud_rate);
	link_is_speed_unconfirmed = true;
}

void link_confirm_speed(void) {
	link_is_speed_unconfirmed = false;
}

void link_restore_unconfirmed_speed(void) {
	if (!link_is_speed_unconfirmed)
		return;

	usart_flush(USART0);
	USART_BG(USART0) = link_previous_bg;
	USART_FDV(USART0) = link_previous_fdv;
	link_is_speed_unconfirmed = false;
}
