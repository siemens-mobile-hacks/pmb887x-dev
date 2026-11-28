#include "../link.h"

#include <string.h>

#include <pmb887x.h>

#define LINK_MAX_PACKET_SIZE	64

enum link_endpoint {
	LINK_IN_ENDPOINT = 3,
	LINK_OUT_ENDPOINT = 4,
};

enum link_slot {
	LINK_IN_SLOT = 4,
	LINK_OUT_SLOT = 5,
};

static uint8_t link_packet[LINK_MAX_PACKET_SIZE];
static uint32_t link_packet_size;
static uint32_t link_packet_offset;
static bool link_is_in_packet_pending;

static uint32_t link_slot_get_byte_count(uint32_t slot) {
	return USB_EP_COUNT_LOW(slot) | ((USB_EP_COUNT_HIGH(slot) & USB_EP_COUNT_HIGH_VALUE) << 8);
}

static bool link_has_out_packet(void) {
	uint32_t endpoint_mask = BIT(LINK_OUT_ENDPOINT);
	return ((USB_EP_READY_INT_STATUS_LOW | USB_EP_DONE_INT_STATUS_LOW) & endpoint_mask) != 0 ||
		link_slot_get_byte_count(LINK_OUT_SLOT) != 0;
}

static void link_receive_out_packet(void) {
	uint32_t endpoint_mask = BIT(LINK_OUT_ENDPOINT);
	uint32_t size = 0;
	if ((USB_EP_CONFIG(LINK_OUT_SLOT) & USB_EP_CONFIG_ZLP) == 0)
		size = link_slot_get_byte_count(LINK_OUT_SLOT);
	for (uint32_t i = 0; i < size; i++) {
		uint8_t byte = USB_EP_DATA(LINK_OUT_SLOT);
		if (i < sizeof(link_packet))
			link_packet[i] = byte;
	}
	link_packet_size = MIN(size, sizeof(link_packet));
	link_packet_offset = 0;

	USB_EP_READY_INT_STATUS_LOW = endpoint_mask;
	USB_EP_DONE_INT_STATUS_LOW = endpoint_mask;
	USB_EP_CONFIG(LINK_OUT_SLOT) &= ~(USB_EP_CONFIG_ZLP | USB_EP_CONFIG_NAK | USB_EP_CONFIG_STALL);
	USB_EP_CONTROL(LINK_OUT_SLOT) &= ~USB_EP_CONTROL_COMMIT;
	USB_EP_CONTROL(LINK_OUT_SLOT) |= USB_EP_CONTROL_FLUSH | USB_EP_CONTROL_ARM;
}

static void link_wait_in_packet(void) {
	if (!link_is_in_packet_pending)
		return;
	while ((USB_EP_DONE_INT_STATUS_LOW & BIT(LINK_IN_ENDPOINT)) == 0);
	link_is_in_packet_pending = false;
}

static void link_send_in_packet(const uint8_t *data, uint32_t size) {
	uint32_t endpoint_mask = BIT(LINK_IN_ENDPOINT);

	link_wait_in_packet();
	USB_EP_READY_INT_STATUS_LOW = endpoint_mask;
	USB_EP_DONE_INT_STATUS_LOW = endpoint_mask;
	USB_EP_CONTROL(LINK_IN_SLOT) &= ~USB_EP_CONTROL_COMMIT;
	for (uint32_t i = 0; i < size; i++)
		USB_EP_DATA(LINK_IN_SLOT) = data[i];
	USB_EP_CONTROL(LINK_IN_SLOT) |= USB_EP_CONTROL_COMMIT;
	USB_EP_CONFIG(LINK_IN_SLOT) &= ~(USB_EP_CONFIG_ZLP | USB_EP_CONFIG_NAK | USB_EP_CONFIG_STALL);
	link_is_in_packet_pending = true;
}

void link_suspend(void) {
}

void link_resume(void) {
	USB_GLOBAL_INT_ENABLE = 0;
}

bool link_read(void *data, uint32_t size, uint32_t idle_timeout_ms) {
	uint8_t *bytes = data;
	uint32_t offset = 0;
	stopwatch_t idle_timeout = (stopwatch_t) idle_timeout_ms * stopwatch_ticks_per_ms();
	stopwatch_t idle_start = stopwatch_get();

	while (offset < size) {
		if (link_packet_offset == link_packet_size) {
			if (!link_has_out_packet()) {
				if (stopwatch_elapsed(idle_start) >= idle_timeout)
					return false;
				continue;
			}
			link_receive_out_packet();
			idle_start = stopwatch_get();
		}

		uint32_t part_size = MIN(size - offset, link_packet_size - link_packet_offset);
		memcpy(bytes + offset, link_packet + link_packet_offset, part_size);
		link_packet_offset += part_size;
		offset += part_size;
	}
	return true;
}

void link_write(const void *data, uint32_t size) {
	const uint8_t *bytes = data;
	uint32_t max_packet_size = USB_EP_MAX_PACKET_LOW(LINK_IN_ENDPOINT) |
		((USB_EP_MAX_PACKET_HIGH(LINK_IN_ENDPOINT) & USB_EP_MAX_PACKET_HIGH_VALUE) << 8);

	for (uint32_t offset = 0; offset < size; offset += max_packet_size)
		link_send_in_packet(bytes + offset, MIN(size - offset, max_packet_size));
}

void link_flush(void) {
	link_wait_in_packet();
}

void link_set_speed(__attribute__((unused)) uint32_t _baud_rate) {
}

void link_confirm_speed(void) {
}

void link_restore_unconfirmed_speed(void) {
}
