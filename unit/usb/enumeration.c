#include <sio.h>
#include <usb.h>

#include "device.h"
#include "test.h"

static const uint32_t EP0_INTERRUPTS = USB_GLOBAL_INT_STATUS_EP0_IN | USB_GLOBAL_INT_STATUS_EP0_OUT |
	USB_GLOBAL_INT_STATUS_EP_READY_LOW | USB_GLOBAL_INT_STATUS_EVENT;

static const struct control_in_case {
	size_t length;
	bool arm;
	bool in_enabled;
	bool ready_enabled;
} CONTROL_IN_CASES[] = {
	{ 8, true, true, false },
	{ 8, true, false, true },
	{ 8, false, true, true },
	{ sizeof(USB_TEST_DEVICE), true, true, true },
	{ 0, true, true, true },
};

static const struct control_out_case {
	size_t length;
	bool out_enabled;
	bool arm;
} CONTROL_OUT_CASES[] = {
	{ 0, true, true },
	{ 0, true, false },
	{ 7, true, true },
	{ EP0_SIZE, false, true },
	{ EP0_SIZE, true, true },
};

static bool send_device_descriptor(const struct usb_setup *setup) {
	if (setup->bRequest != USB_REQ_GET_DESCRIPTOR || setup->wValue != (USB_DT_DEVICE << 8))
		return false;
	const uint8_t *bytes = (const uint8_t *) &USB_TEST_DEVICE;
	size_t size = MIN(setup->wLength, sizeof(USB_TEST_DEVICE));
	for (size_t i = 0; i < size; i++)
		USB_EP_DATA(EP0_IN_SLOT) = bytes[i];
	USB_EP_CONTROL(EP0_IN_SLOT) |= USB_EP_CONTROL_ARM;
	USB_EP_CONTROL(EP0_IN_SLOT) |= USB_EP_CONTROL_COMMIT;
	return true;
}

static bool enumerate(void) {
	stopwatch_t start = stopwatch_get();
	struct usb_setup setup;
	bool addressed = false;
	uint16_t lengths[8];
	size_t count = 0;
	while (usb_test_next_request(&setup, start)) {
		if (send_device_descriptor(&setup)) {
			if (count < ARRAY_SIZE(lengths))
				lengths[count++] = setup.wLength;
			continue;
		}
		if (!usb_test_handle_request(&setup))
			return false;
		if (setup.bRequest == USB_REQ_SET_ADDRESS)
			addressed = (USB_DEVICE_ADDRESS & USB_DEVICE_ADDRESS_ADDRESS) == setup.wValue && setup.wValue;
		if (setup.bRequest == USB_REQ_SET_CONFIGURATION) {
			sio_init();
			for (size_t i = 0; i < count; i++)
				printf("# Host GET_DESCRIPTOR(Device) request %u, wLength %u\n", i + 1, lengths[i]);
			return count && addressed && setup.wValue == 1;
		}
		if (setup.bRequest == USB_REQ_GET_DESCRIPTOR && (setup.wValue >> 8) == USB_DT_CONFIGURATION) {
			if (!test_wait_for_flag(&USB_GLOBAL_INT_STATUS, USB_GLOBAL_INT_STATUS_EP0_IN, USB_TEST_TIMEOUT_MS))
				return false;
			USB_EP_MAX_PACKET_LOW(0) = EP0_SIZE;
		}
	}
	return false;
}

static void clear_ep0_interrupts(void) {
	USB_EP_READY_INT_STATUS_LOW = BIT(0);
	USB_EP_DONE_INT_STATUS_LOW = BIT(0);
	USB_EVENT_INT_STATUS = UINT8_MAX;
	USB_GLOBAL_INT_STATUS = UINT8_MAX;
}

static bool test_control_in(const struct control_in_case *c) {
	printf("# Control IN, %u bytes, %s, IN_ENABLE %u, READY interrupt %u\n",
		c->length, c->arm ? "ARM" : "clear NAK", c->in_enabled, c->ready_enabled);
	USB_EP_MAX_PACKET_LOW(0) = EP0_SIZE;
	USB_EP_READY_INT_ENABLE_LOW = c->ready_enabled ? BIT(0) : 0;
	clear_ep0_interrupts();
	enum usb_test_operation operation = c->length ? USB_TEST_DESCRIPTOR : USB_TEST_IN;
	if (!usb_test_start_transfer(operation, 0, c->length))
		return test_check("Host starts control IN", false);
	struct usb_setup setup;
	if (!usb_test_next_request(&setup, stopwatch_get()))
		return test_check("Host sends the control IN request", false);

	USB_EP_CONFIG(EP0_OUT_SLOT) |= USB_EP_CONFIG_NAK;
	USB_EP_CONTROL(EP0_IN_SLOT) = c->in_enabled ? USB_EP_CONTROL_IN_ENABLE : 0;
	if (!c->length) {
		USB_EP_CONTROL(EP0_IN_SLOT) |= USB_EP_CONTROL_ARM;
		USB_EP_CONTROL(EP0_IN_SLOT) |= USB_EP_CONTROL_COMMIT;
	} else if (c->arm) {
		if (setup.wLength != c->length || !send_device_descriptor(&setup))
			return test_check("Host sends GET_DESCRIPTOR", false);
	} else if (!usb_test_ep0_send(&USB_TEST_DEVICE, c->length)) {
		return test_check("Device sends the descriptor by clearing NAK", false);
	}
	if (!test_wait_for_flag(&USB_GLOBAL_INT_STATUS, USB_GLOBAL_INT_STATUS_EP0_IN, USB_TEST_TIMEOUT_MS))
		return test_check("Host reads the IN data", false);

	uint32_t in = USB_GLOBAL_INT_STATUS & EP0_INTERRUPTS;
	bool ready = USB_EP_READY_INT_STATUS_LOW & BIT(0);
	bool early_done = USB_EP_DONE_INT_STATUS_LOW & BIT(0);
	clear_ep0_interrupts();
	USB_EP_CONFIG(EP0_OUT_SLOT) &= ~USB_EP_CONFIG_NAK;
	if (!usb_test_wait_host())
		return test_check("Host verifies the control IN response", false);

	uint32_t out = USB_GLOBAL_INT_STATUS & EP0_INTERRUPTS;
	bool done = USB_EP_DONE_INT_STATUS_LOW & BIT(0);
	bool event = USB_EVENT_INT_STATUS & USB_EVENT_INT_STATUS_EP_DONE_LOW;
	bool zlp = USB_EP_CONFIG(EP0_OUT_SLOT) & USB_EP_CONFIG_ZLP;

	uint32_t expected_in = USB_GLOBAL_INT_STATUS_EP0_IN;
	bool expected_ready = c->length && c->in_enabled;
	if (expected_ready && c->ready_enabled)
		expected_in |= USB_GLOBAL_INT_STATUS_EP_READY_LOW;
	uint32_t expected_out = USB_GLOBAL_INT_STATUS_EP0_OUT;
	if (c->arm)
		expected_out |= USB_GLOBAL_INT_STATUS_EVENT;

	test_check("Only nonempty IN data with IN_ENABLE raises READY before the status stage",
		ready == expected_ready && !early_done);
	test_eq_u32("Only enabled READY reaches the global IN summary", expected_in, in);
	test_check("OUT ZLP signals DONE only for an armed IN transfer", zlp && done == c->arm && event == c->arm);
	return test_eq_u32("Only DONE raises EVENT in the global OUT summary", expected_out, out);
}

static bool test_control_out(const struct control_out_case *c) {
	printf("# Control OUT, %u bytes, OUT_ENABLE %u, ARM %u\n", c->length, c->out_enabled, c->arm);
	USB_EP_CONTROL(EP0_OUT_SLOT) = EP_CONTROL_REQUIRED_BIT2 | (c->out_enabled ? USB_EP_CONTROL_OUT_ENABLE : 0);
	USB_EP_CONTROL(EP0_IN_SLOT) = USB_EP_CONTROL_IN_ENABLE;
	clear_ep0_interrupts();
	if (!usb_test_start_transfer(USB_TEST_OUT, 0, c->length) || !usb_test_wait_setup())
		return test_check("Host starts control OUT", false);
	struct usb_setup setup;
	usb_test_read_setup(&setup);
	bool out_ready = false;
	bool early_done = false;
	if (c->length) {
		if (!test_wait_for_flag(&USB_GLOBAL_INT_STATUS, USB_GLOBAL_INT_STATUS_EP0_OUT, USB_TEST_TIMEOUT_MS))
			return test_check("EP0 receives the OUT packet", false);
		out_ready = USB_EP_READY_INT_STATUS_LOW & BIT(0);
		early_done = USB_EP_DONE_INT_STATUS_LOW & BIT(0);
		USB_EP_CONTROL(EP0_OUT_SLOT) |= USB_EP_CONTROL_FLUSH;
		clear_ep0_interrupts();
	}

	if (c->arm)
		USB_EP_CONTROL(EP0_IN_SLOT) |= USB_EP_CONTROL_ARM;
	USB_EP_CONFIG(EP0_IN_SLOT) |= USB_EP_CONFIG_ZLP;
	USB_EP_CONTROL(EP0_IN_SLOT) |= USB_EP_CONTROL_COMMIT;
	USB_EP_CONFIG(EP0_IN_SLOT) &= ~USB_EP_CONFIG_NAK;
	if (!usb_test_wait_host())
		return test_check("Host receives the IN status ZLP", false);

	bool ready = USB_EP_READY_INT_STATUS_LOW & BIT(0);
	bool done = USB_EP_DONE_INT_STATUS_LOW & BIT(0);
	bool event = USB_EVENT_INT_STATUS & USB_EVENT_INT_STATUS_EP_DONE_LOW;
	bool commit = USB_EP_CONTROL(EP0_IN_SLOT) & USB_EP_CONTROL_COMMIT;
	uint32_t status = USB_GLOBAL_INT_STATUS & EP0_INTERRUPTS;
	uint32_t expected = USB_GLOBAL_INT_STATUS_EP0_IN;
	if (c->arm)
		expected |= USB_GLOBAL_INT_STATUS_EVENT;

	if (c->length) {
		bool expected_ready = c->out_enabled && c->length == EP0_SIZE;
		test_check("Only a full enabled OUT FIFO raises READY before the status stage",
			out_ready == expected_ready && !early_done);
	}
	test_check("IN status ZLP consumes COMMIT and signals DONE only with ARM",
		!ready && commit != c->arm && done == c->arm && event == c->arm);
	return test_eq_u32("IN status ZLP interrupt summary", expected, status);
}

int main(void) {
	if (!usb_test_init())
		return 1;
	USB_EP_CONTROL(EP0_IN_SLOT) = USB_EP_CONTROL_IN_ENABLE;
	USB_EP_CONTROL(EP0_IN_SLOT) |= USB_EP_CONTROL_ARM;
	USB_EP_CONFIG(EP0_OUT_SLOT) = 0;
	USB_EP_CONTROL(EP0_OUT_SLOT) = USB_EP_CONTROL_OUT_ENABLE | USB_EP_CONTROL_ARM | EP_CONTROL_REQUIRED_BIT2;
	if (!usb_test_attach())
		return 1;
	bool configured = enumerate();
	test_start("USB enumeration at fixed EP0 packet size");
	if (!test_check("Host reads the device descriptor, assigns an address and configures the device", configured))
		return test_finish();
	USB_EP_DONE_INT_ENABLE_LOW = BIT(0);
	USB_EVENT_INT_ENABLE = USB_EVENT_INT_ENABLE_EP_DONE_LOW;
	for (size_t i = 0; i < ARRAY_SIZE(CONTROL_IN_CASES); i++) {
		if (!test_control_in(&CONTROL_IN_CASES[i]))
			return test_finish();
	}
	USB_EP_READY_INT_ENABLE_LOW = BIT(0);
	for (size_t i = 0; i < ARRAY_SIZE(CONTROL_OUT_CASES); i++) {
		if (!test_control_out(&CONTROL_OUT_CASES[i]))
			return test_finish();
	}
	USB_EVENT_INT_STATUS = UINT8_MAX;
	USB_GLOBAL_INT_STATUS = UINT8_MAX;
	bool reset = usb_test_start_transfer(USB_TEST_RESET, 0, 0) &&
		test_wait_for_flag(&USB_EVENT_INT_STATUS, USB_EVENT_INT_STATUS_RESET, USB_TEST_TIMEOUT_MS);
	test_check("Host repeats enumeration after bus reset", reset && enumerate());
	return test_finish();
}
