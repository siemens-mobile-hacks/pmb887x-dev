#include "link-usb.h"

#include <string.h>

#include "tx-queue.h"

#define LINK_USB_MAX_PACKET_SIZE		64
#define LINK_USB_SHORT_PACKET_RESERVE	1

enum link_usb_endpoint {
	LINK_USB_IN_ENDPOINT = 3,
	LINK_USB_OUT_ENDPOINT = 4,
};

enum link_usb_slot {
	LINK_USB_IN_SLOT = 4,
	LINK_USB_OUT_SLOT = 5,
};

static uint8_t link_usb_packet[LINK_USB_MAX_PACKET_SIZE];
static uint32_t link_usb_packet_size;
static uint32_t link_usb_packet_offset;
static bool link_usb_is_in_transfer_committed;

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

bool link_usb_is_tx_idle(void) {
	return (USB_EP_COUNT_HIGH(LINK_USB_IN_SLOT) & USB_EP_COUNT_HIGH_EMPTY) != 0;
}

void link_usb_continue_tx(void) {
	uint32_t endpoint_mask = BIT(LINK_USB_IN_ENDPOINT);
	USB_EP_READY_INT_STATUS_LOW = endpoint_mask;
	USB_EP_DONE_INT_STATUS_LOW = endpoint_mask;

	if (link_usb_is_in_transfer_committed) {
		if (!link_usb_is_tx_idle())
			return;
		link_usb_is_in_transfer_committed = false;
	}
	if (tx_queue_get_segment_count() == 0) {
		USB_EP_READY_INT_ENABLE_LOW &= ~endpoint_mask;
		return;
	}

	uint32_t fifo_free_size = link_usb_slot_get_byte_count(LINK_USB_IN_SLOT);
	if (fifo_free_size <= LINK_USB_SHORT_PACKET_RESERVE)
		return;

	USB_EP_CONTROL(LINK_USB_IN_SLOT) &= ~USB_EP_CONTROL_COMMIT;
	uint32_t free_size = fifo_free_size - LINK_USB_SHORT_PACKET_RESERVE;
	while (free_size != 0) {
		uint32_t size;
		const uint8_t *data = tx_queue_get_data(&size);
		if (size == 0)
			break;

		uint32_t part_size = MIN(size, free_size);
		for (uint32_t i = 0; i < part_size; i++)
			USB_EP_DATA(LINK_USB_IN_SLOT) = data[i];
		tx_queue_consume(part_size);
		free_size -= part_size;
	}
	USB_EP_CONTROL(LINK_USB_IN_SLOT) |= USB_EP_CONTROL_COMMIT;
	USB_EP_CONFIG(LINK_USB_IN_SLOT) &= ~(USB_EP_CONFIG_ZLP | USB_EP_CONFIG_NAK | USB_EP_CONFIG_STALL);
	USB_EP_READY_INT_ENABLE_LOW |= endpoint_mask;
	link_usb_is_in_transfer_committed = true;
}

static void link_usb_handle_interrupt(void) {
	USB_EVENT_INT_STATUS = USB_EVENT_INT_STATUS_EP_DONE_LOW;
	USB_GLOBAL_INT_STATUS = USB_GLOBAL_INT_STATUS_EVENT | USB_GLOBAL_INT_STATUS_EP_READY_LOW;
	link_usb_continue_tx();
}

static void link_usb_poll_tx(void) {
	bool irq_was_disabled = cpu_enable_irq(false);
	link_usb_continue_tx();
	cpu_enable_irq(!irq_was_disabled);
}

bool link_usb_read(uint8_t *bytes, uint32_t size, stopwatch_t idle_timeout) {
	uint32_t offset = 0;
	stopwatch_t idle_start = stopwatch_get();

	while (offset < size) {
		if (link_usb_packet_offset == link_usb_packet_size) {
			if (!link_usb_has_out_packet()) {
				if (stopwatch_elapsed_ns(idle_start) >= idle_timeout)
					return false;
				link_usb_poll_tx();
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

void link_usb_resume(void) {
	link_usb_is_in_transfer_committed = true;

	USB_GLOBAL_INT_ENABLE = 0;
	USB_EP_READY_INT_ENABLE_LOW = 0;
	USB_EP_DONE_INT_ENABLE_LOW = BIT(LINK_USB_IN_ENDPOINT);
	USB_EVENT_INT_ENABLE = USB_EVENT_INT_ENABLE_EP_DONE_LOW;
	USB_EVENT_INT_STATUS = USB_EVENT_INT_STATUS_EP_DONE_LOW;
	USB_GLOBAL_INT_STATUS = USB_GLOBAL_INT_STATUS_EVENT | USB_GLOBAL_INT_STATUS_EP_READY_LOW;
	irq_set_handler(VIC_USB_IRQ, link_usb_handle_interrupt);
	VIC_CON(VIC_USB_IRQ) = 1;
	USB_GLOBAL_INT_ENABLE = USB_GLOBAL_INT_ENABLE_EVENT | USB_GLOBAL_INT_ENABLE_EP_READY_LOW;
}
