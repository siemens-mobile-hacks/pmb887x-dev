#include <string.h>

#include "device.h"
#include "test.h"

static const struct control_case {
	enum usb_test_operation operation;
	uint8_t size;
} CASES[] = {
	{ USB_TEST_IN, 31 },
	{ USB_TEST_IN, 32 },
	{ USB_TEST_IN, 33 },
	{ USB_TEST_IN, 67 },
	{ USB_TEST_OUT, 0 },
	{ USB_TEST_OUT, 7 },
	{ USB_TEST_OUT, 32 },
	{ USB_TEST_STALL_IN, 1 },
	{ USB_TEST_IN, 1 },
};

static bool test_control(const struct control_case *c) {
	bool stall = c->operation == USB_TEST_STALL_IN;
	bool input = c->operation != USB_TEST_OUT;
	struct usb_setup expected = {
		.bmRequestType = input ? 0xC0 : 0x40,
		.bRequest = 0x51,
		.wValue = 0x1234,
		.wIndex = 0x5678,
		.wLength = c->size,
	};
	uint8_t bytes[67];
	usb_test_fill(0, bytes, sizeof(bytes));
	USB_GLOBAL_INT_STATUS = UINT8_MAX;
	USB_EVENT_INT_STATUS = UINT8_MAX;
	if (!usb_test_start_transfer(c->operation, 0, c->size))
		return test_check("Host reads the control transfer request", false);
	if (!usb_test_wait_setup())
		return test_check("EP0 receives the SETUP packet", false);

	uint32_t setup_event = USB_EVENT_INT_STATUS;
	struct usb_setup setup;
	usb_test_read_setup(&setup);
	if (memcmp(&setup, &expected, sizeof(setup)) != 0)
		return test_eq_memory("SETUP request", &expected, &setup, sizeof(setup));

	bool data_ok = true;
	if (stall) {
		USB_EP_CONFIG(EP0_IN_SLOT) |= USB_EP_CONFIG_STALL;
	} else if (input) {
		if (!usb_test_ep0_send(bytes, c->size))
			return test_check("Host reads the control IN data", false);
	} else {
		if (c->size) {
			if (!test_wait_for_flag(&USB_GLOBAL_INT_STATUS, USB_GLOBAL_INT_STATUS_EP0_OUT, USB_TEST_TIMEOUT_MS))
				return test_check("EP0 receives the OUT data", false);
			if (USB_EP_CONFIG(EP0_OUT_SLOT) & USB_EP_CONFIG_SETUP)
				return test_check("EP0 receives data before another SETUP", false);
			uint32_t count = USB_EP_COUNT_LOW(EP0_OUT_SLOT);
			if (count != c->size)
				return test_eq_u32("Control OUT byte count", c->size, count);
			for (size_t i = 0; i < count; i++)
				data_ok &= USB_EP_DATA(EP0_OUT_SLOT) == bytes[i];
			USB_GLOBAL_INT_STATUS = USB_GLOBAL_INT_STATUS_EP0_OUT;
			USB_EP_CONTROL(EP0_OUT_SLOT) |= USB_EP_CONTROL_FLUSH;
			USB_EP_CONFIG(EP0_OUT_SLOT) &= ~USB_EP_CONFIG_NAK;
		}
		usb_test_ep0_ack();
	}

	if (!usb_test_wait_host())
		return test_check("Host completes the control transfer", false);
	uint32_t status = USB_GLOBAL_INT_STATUS & (USB_GLOBAL_INT_STATUS_EP0_IN | USB_GLOBAL_INT_STATUS_EP0_OUT);
	uint32_t in = USB_EP_CONFIG(EP0_IN_SLOT);
	uint32_t out = USB_EP_CONFIG(EP0_OUT_SLOT);
	printf("# Control %s, %u bytes at EP0\n", input ? "IN" : "OUT", c->size);
	test_check("SETUP latches the request and raises the setup event", setup_event & USB_EVENT_INT_STATUS_SETUP);
	if (stall) {
		test_check("Host sees STALL without a successful status stage",
			!status && (in & USB_EP_CONFIG_STALL));
	} else if (input) {
		uint32_t events = USB_GLOBAL_INT_STATUS_EP0_IN | USB_GLOBAL_INT_STATUS_EP0_OUT;
		uint32_t toggle = ((c->size + EP0_SIZE - 1) / EP0_SIZE) % 2 ? 0 : USB_EP_CONFIG_TOGGLE;
		test_check("Control IN alternates packet toggle and ends with an OUT ZLP",
			status == events &&
			(in & (USB_EP_CONFIG_TOGGLE | USB_EP_CONFIG_NAK)) == (toggle | USB_EP_CONFIG_NAK) &&
			(out & USB_EP_CONFIG_ZLP));
	} else {
		test_check("Control OUT delivers its data and ends with an IN ZLP",
			data_ok && status == USB_GLOBAL_INT_STATUS_EP0_IN && (in & USB_EP_CONFIG_ZLP));
	}
	return true;
}

int main(void) {
	if (!usb_test_connect())
		return 1;
	test_start("USB control endpoint");
	test_check("Host configured the device at a nonzero address", USB_DEVICE_ADDRESS & USB_DEVICE_ADDRESS_ADDRESS);
	for (size_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		if (!test_control(&CASES[i]))
			break;
	}
	return test_finish();
}
