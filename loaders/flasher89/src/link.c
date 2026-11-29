#include "link.h"

#include <pmb887x.h>
#include <usb.h>

#include "link-usart.h"
#include "link-usb.h"
#include "tx-queue.h"

static bool link_is_usb_configured;

static void link_continue_tx(void) {
	bool irq_was_disabled = cpu_enable_irq(false);
	if (link_is_usb_configured) {
		link_usb_continue_tx();
	} else {
		link_usart_continue_tx();
	}
	cpu_enable_irq(!irq_was_disabled);
}

static void link_wait_tx_segments(uint32_t max_segment_count) {
	while (tx_queue_get_segment_count() > max_segment_count) {
		if (link_is_usb_configured)
			link_continue_tx();
	}
}

void link_init(void) {
	link_is_usb_configured = usb_is_configured();
}

bool link_is_usb(void) {
	return link_is_usb_configured;
}

void link_suspend(void) {
	if (!link_is_usb_configured)
		link_usart_suspend();
}

void link_resume(void) {
	if (link_is_usb_configured) {
		link_usb_resume();
	} else {
		link_usart_resume();
	}
}

bool link_read(void *data, uint32_t size, uint32_t idle_timeout_ms) {
	stopwatch_t idle_timeout = (stopwatch_t) idle_timeout_ms * stopwatch_ticks_per_ms();
	if (link_is_usb_configured)
		return link_usb_read(data, size, idle_timeout);
	return link_usart_read(data, size, idle_timeout);
}

void link_write(const void *data, uint32_t size) {
	link_write_async(data, size);
	link_wait_tx_segments(0);
}

void link_write_async(const void *data, uint32_t size) {
	if (size == 0)
		return;
	link_wait_tx_segments(TX_QUEUE_MAX_SEGMENTS - 1);

	bool irq_was_disabled = cpu_enable_irq(false);
	tx_queue_push(data, size);
	link_continue_tx();
	cpu_enable_irq(!irq_was_disabled);
}

void link_flush(void) {
	link_wait_tx_segments(0);
	if (link_is_usb_configured) {
		while (!link_usb_is_tx_idle())
			link_continue_tx();
	} else {
		link_usart_flush();
	}
}

void link_set_speed(uint32_t baud_rate) {
	if (link_is_usb_configured)
		return;

	link_flush();
	link_usart_set_speed(baud_rate);
}

void link_confirm_speed(void) {
	if (!link_is_usb_configured)
		link_usart_confirm_speed();
}

void link_restore_unconfirmed_speed(void) {
	if (link_is_usb_configured)
		return;

	link_flush();
	link_usart_restore_unconfirmed_speed();
}
