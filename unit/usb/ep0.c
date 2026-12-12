#include <string.h>

#include "device.h"
#include "test.h"

#define LONG_CONTROL_SIZE (2 * EP0_SIZE + 3)

static const struct control_case {
	enum usb_test_operation operation;
	uint8_t size;
} CASES[] = {
	{ USB_TEST_IN, EP0_SIZE - 1 },
	{ USB_TEST_IN, EP0_SIZE },
	{ USB_TEST_IN, EP0_SIZE + 1 },
	{ USB_TEST_IN, LONG_CONTROL_SIZE },
	{ USB_TEST_OUT, 0 },
	{ USB_TEST_OUT, 7 },
	{ USB_TEST_OUT, EP0_SIZE },
	{ USB_TEST_STALL_IN, 1 },
	{ USB_TEST_IN, 1 },
};

static const struct ep0_in_case {
	const char *name;
	enum usb_test_operation operation;
	uint8_t size;
	uint8_t first;
	uint8_t second;
} IN_CASES[] = {
	{ "COMMIT followed by ARM sends eight bytes", USB_TEST_IN, 8, USB_EP_CONTROL_COMMIT, USB_EP_CONTROL_ARM },
	{ "ARM followed by COMMIT sends eight bytes", USB_TEST_IN, 8, USB_EP_CONTROL_ARM, USB_EP_CONTROL_COMMIT },
	{ "ARM and COMMIT send a ZLP", USB_TEST_IN, 0, USB_EP_CONTROL_ARM, USB_EP_CONTROL_COMMIT },
	{ "ARM and COMMIT send 63 bytes", USB_TEST_IN, 63, USB_EP_CONTROL_ARM, USB_EP_CONTROL_COMMIT },
	{ "ARM and COMMIT send a full packet", USB_TEST_IN, 64, USB_EP_CONTROL_ARM, USB_EP_CONTROL_COMMIT },
	{ "NAK clear pads with 0xFF and keeps COMMIT", USB_TEST_IN_PADDED, 8, USB_EP_CONTROL_COMMIT, 0 },
	{ "ARM alone holds the short packet", USB_TEST_NAK_IN, 8, USB_EP_CONTROL_ARM, 0 },
	{ "COMMIT alone holds the short packet", USB_TEST_NAK_IN, 8, USB_EP_CONTROL_COMMIT, 0 },
};

static bool test_fixed_mps(const struct ep0_in_case *c) {
	uint8_t bytes[EP0_SIZE];
	usb_test_fill(0, bytes, c->size);
	USB_GLOBAL_INT_STATUS = UINT8_MAX;
	if (!usb_test_start_transfer(c->operation, 0, c->size) || !usb_test_wait_setup())
		return test_check("Host starts the fixed MPS control transfer", false);

	uint32_t initial = USB_EP_CONFIG(EP0_IN_SLOT);
	USB_GLOBAL_INT_STATUS = USB_GLOBAL_INT_STATUS_EP0_OUT;
	USB_EVENT_INT_STATUS = USB_EVENT_INT_STATUS_SETUP;
	USB_EP_CONTROL(EP0_OUT_SLOT) |= USB_EP_CONTROL_FLUSH;
	USB_EP_CONFIG(EP0_OUT_SLOT) &= ~USB_EP_CONFIG_NAK;
	for (size_t i = 0; i < c->size; i++)
		USB_EP_DATA(EP0_IN_SLOT) = bytes[i];
	bool padded = c->operation == USB_TEST_IN_PADDED;
	if (padded)
		USB_EP_CONFIG(EP0_IN_SLOT) &= ~USB_EP_CONFIG_NAK;
	USB_EP_CONTROL(EP0_IN_SLOT) |= c->first;
	if (c->second)
		USB_EP_CONTROL(EP0_IN_SLOT) |= c->second;
	if (!usb_test_wait_host())
		return test_check(c->name, false);

	uint32_t events = USB_GLOBAL_INT_STATUS & (USB_GLOBAL_INT_STATUS_EP0_IN | USB_GLOBAL_INT_STATUS_EP0_OUT);
	uint32_t config = USB_EP_CONFIG(EP0_IN_SLOT);
	uint32_t count = USB_EP_COUNT_LOW(EP0_IN_SLOT);
	bool armed = USB_EP_COUNT_HIGH(EP0_IN_SLOT) & USB_EP_COUNT_HIGH_ARMED;
	bool commit = USB_EP_CONTROL(EP0_IN_SLOT) & USB_EP_CONTROL_COMMIT;
	uint32_t handshake = USB_EP_CONFIG_TOGGLE | USB_EP_CONFIG_NAK;
	if ((initial & handshake) != handshake)
		return test_check("SETUP selects DATA1 with NAK set", false);
	if (c->operation == USB_TEST_NAK_IN) {
		USB_EP_CONTROL(EP0_IN_SLOT) = USB_EP_CONTROL_IN_ENABLE | USB_EP_CONTROL_FLUSH;
		return test_check(c->name, !events && count + c->size == EP0_SIZE && (config & handshake) == handshake &&
			armed == (c->first == USB_EP_CONTROL_ARM) && commit == (c->first == USB_EP_CONTROL_COMMIT));
	}

	if (padded)
		USB_EP_CONTROL(EP0_IN_SLOT) = USB_EP_CONTROL_IN_ENABLE;
	return test_check(c->name, events == (USB_GLOBAL_INT_STATUS_EP0_IN | USB_GLOBAL_INT_STATUS_EP0_OUT) &&
		count == EP0_SIZE && (config & handshake) == USB_EP_CONFIG_NAK && !armed && commit == padded &&
		(USB_EP_CONFIG(EP0_OUT_SLOT) & USB_EP_CONFIG_ZLP));
}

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
	uint8_t bytes[LONG_CONTROL_SIZE];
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
	printf("# EP0 maximum packet size %u bytes\n", EP0_SIZE);
	test_check("Host configured the device at a nonzero address", USB_DEVICE_ADDRESS & USB_DEVICE_ADDRESS_ADDRESS);
	for (size_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		if (!test_control(&CASES[i]))
			return test_finish();
	}

	if (EP0_SIZE != 64)
		return test_finish();
	test_category("EP0 IN at fixed MPS");
	USB_EP_MAX_PACKET_LOW(0) = EP0_SIZE;
	USB_EP_CONTROL(EP0_IN_SLOT) = USB_EP_CONTROL_IN_ENABLE;
	for (size_t i = 0; i < ARRAY_SIZE(IN_CASES); i++) {
		if (!test_fixed_mps(&IN_CASES[i]))
			break;
	}
	return test_finish();
}
