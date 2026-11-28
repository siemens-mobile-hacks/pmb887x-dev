#include "link.h"

#include <string.h>

#include <pmb887x.h>
#include <usb.h>

#define LINK_FDV_SCALE				512
#define LINK_USB_MAX_PACKET_SIZE	64

enum link_usb_endpoint {
	LINK_USB_IN_ENDPOINT = 3,
	LINK_USB_OUT_ENDPOINT = 4,
};

enum link_usb_slot {
	LINK_USB_IN_SLOT = 4,
	LINK_USB_OUT_SLOT = 5,
};

static bool link_is_usb;

static uint32_t link_suspended_baud_rate;
static bool link_is_speed_unconfirmed;
static uint32_t link_previous_bg;
static uint32_t link_previous_fdv;

static uint8_t link_usb_packet[LINK_USB_MAX_PACKET_SIZE];
static uint32_t link_usb_packet_size;
static uint32_t link_usb_packet_offset;
static bool link_usb_is_in_packet_pending;

static uint32_t link_usb_slot_get_byte_count(uint32_t slot) {
	return USB_EP_COUNT_LOW(slot) | ((USB_EP_COUNT_HIGH(slot) & USB_EP_COUNT_HIGH_VALUE) << 8);
}

static bool link_usb_has_out_packet(void) {
	uint32_t endpoint_mask = BIT(LINK_USB_OUT_ENDPOINT);
	return ((USB_EP_READY_INT_STATUS_LOW | USB_EP_DONE_INT_STATUS_LOW) & endpoint_mask) != 0 ||
		link_usb_slot_get_byte_count(LINK_USB_OUT_SLOT) != 0;
}

static void link_usb_receive_out_packet(void) {
	uint32_t endpoint_mask = BIT(LINK_USB_OUT_ENDPOINT);
	uint32_t size = 0;
	if ((USB_EP_CONFIG(LINK_USB_OUT_SLOT) & USB_EP_CONFIG_ZLP) == 0)
		size = link_usb_slot_get_byte_count(LINK_USB_OUT_SLOT);
	for (uint32_t i = 0; i < size; i++) {
		uint8_t byte = USB_EP_DATA(LINK_USB_OUT_SLOT);
		if (i < sizeof(link_usb_packet))
			link_usb_packet[i] = byte;
	}
	link_usb_packet_size = MIN(size, sizeof(link_usb_packet));
	link_usb_packet_offset = 0;

	USB_EP_READY_INT_STATUS_LOW = endpoint_mask;
	USB_EP_DONE_INT_STATUS_LOW = endpoint_mask;
	USB_EP_CONFIG(LINK_USB_OUT_SLOT) &= ~(USB_EP_CONFIG_ZLP | USB_EP_CONFIG_NAK | USB_EP_CONFIG_STALL);
	USB_EP_CONTROL(LINK_USB_OUT_SLOT) &= ~USB_EP_CONTROL_COMMIT;
	USB_EP_CONTROL(LINK_USB_OUT_SLOT) |= USB_EP_CONTROL_FLUSH | USB_EP_CONTROL_ARM;
}

static void link_usb_wait_in_packet(void) {
	if (!link_usb_is_in_packet_pending)
		return;
	while ((USB_EP_DONE_INT_STATUS_LOW & BIT(LINK_USB_IN_ENDPOINT)) == 0);
	link_usb_is_in_packet_pending = false;
}

static void link_usb_send_in_packet(const uint8_t *data, uint32_t size) {
	uint32_t endpoint_mask = BIT(LINK_USB_IN_ENDPOINT);

	link_usb_wait_in_packet();
	USB_EP_READY_INT_STATUS_LOW = endpoint_mask;
	USB_EP_DONE_INT_STATUS_LOW = endpoint_mask;
	USB_EP_CONTROL(LINK_USB_IN_SLOT) &= ~USB_EP_CONTROL_COMMIT;
	for (uint32_t i = 0; i < size; i++)
		USB_EP_DATA(LINK_USB_IN_SLOT) = data[i];
	USB_EP_CONTROL(LINK_USB_IN_SLOT) |= USB_EP_CONTROL_COMMIT;
	USB_EP_CONFIG(LINK_USB_IN_SLOT) &= ~(USB_EP_CONFIG_ZLP | USB_EP_CONFIG_NAK | USB_EP_CONFIG_STALL);
	link_usb_is_in_packet_pending = true;
}

static bool link_usb_read(uint8_t *bytes, uint32_t size, stopwatch_t idle_timeout) {
	uint32_t offset = 0;
	stopwatch_t idle_start = stopwatch_get();

	while (offset < size) {
		if (link_usb_packet_offset == link_usb_packet_size) {
			if (!link_usb_has_out_packet()) {
				if (stopwatch_elapsed(idle_start) >= idle_timeout)
					return false;
				continue;
			}
			link_usb_receive_out_packet();
			idle_start = stopwatch_get();
		}

		uint32_t part_size = MIN(size - offset, link_usb_packet_size - link_usb_packet_offset);
		memcpy(bytes + offset, link_usb_packet + link_usb_packet_offset, part_size);
		link_usb_packet_offset += part_size;
		offset += part_size;
	}
	return true;
}

static void link_usb_write(const uint8_t *bytes, uint32_t size) {
	uint32_t max_packet_size = USB_EP_MAX_PACKET_LOW(LINK_USB_IN_ENDPOINT) |
		((USB_EP_MAX_PACKET_HIGH(LINK_USB_IN_ENDPOINT) & USB_EP_MAX_PACKET_HIGH_VALUE) << 8);

	for (uint32_t offset = 0; offset < size; offset += max_packet_size)
		link_usb_send_in_packet(bytes + offset, MIN(size - offset, max_packet_size));
}

static bool link_usart_read(uint8_t *bytes, uint32_t size, stopwatch_t idle_timeout) {
	uint32_t offset = 0;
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

void link_init(void) {
	link_is_usb = usb_is_configured();
}

void link_suspend(void) {
	if (link_is_usb)
		return;

	uint32_t max_baud_rate = cpu_get_fpi1_freq() >> 4;
	uint32_t divider = USART_BG(USART0) + 1;
	uint32_t fractional_divider = USART_FDV(USART0) == 0 ? LINK_FDV_SCALE : USART_FDV(USART0);

	usart_flush(USART0);
	link_suspended_baud_rate = (uint64_t) max_baud_rate * fractional_divider / LINK_FDV_SCALE / divider;
}

void link_resume(void) {
	if (link_is_usb) {
		USB_GLOBAL_INT_ENABLE = 0;
	} else {
		usart_set_speed(USART0, link_suspended_baud_rate);
	}
}

bool link_read(void *data, uint32_t size, uint32_t idle_timeout_ms) {
	stopwatch_t idle_timeout = (stopwatch_t) idle_timeout_ms * stopwatch_ticks_per_ms();
	if (link_is_usb)
		return link_usb_read(data, size, idle_timeout);
	return link_usart_read(data, size, idle_timeout);
}

void link_write(const void *data, uint32_t size) {
	if (link_is_usb) {
		link_usb_write(data, size);
	} else {
		usart_write(USART0, data, size);
	}
}

void link_flush(void) {
	if (link_is_usb) {
		link_usb_wait_in_packet();
	} else {
		usart_flush(USART0);
	}
}

void link_set_speed(uint32_t baud_rate) {
	if (link_is_usb)
		return;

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
