#include <sio.h>
#include <usb.h>

#include "device.h"
#include "test.h"

/* Clearing bit 2 prevents enumeration on EP0 OUT and stalls traffic on bulk IN. */
#define EP_CONTROL_REQUIRED_BIT2 BIT(2)
#define USB_CABLE_TIMEOUT_MS 60000

enum console_endpoint {
	CONSOLE_IN = 3,
	CONSOLE_OUT = 4,
};

struct test_configuration {
	struct usb_configuration_descriptor config;
	struct usb_interface_descriptor interface;
	struct usb_endpoint_descriptor endpoints[10];
} __attribute__((packed));
_Static_assert(sizeof(struct test_configuration) == 88, "USB test configuration size");

static const char *const OPERATIONS[] = {
	[USB_TEST_IN] = "IN",
	[USB_TEST_OUT] = "OUT",
	[USB_TEST_STALL_IN] = "STALL_IN",
	[USB_TEST_NAK_IN] = "NAK_IN",
	[USB_TEST_CLEAR_HALT] = "CLEAR_HALT",
	[USB_TEST_RESET] = "RESET",
	[USB_TEST_DUPLEX] = "DUPLEX",
};

static const struct usb_device_descriptor DEVICE = {
	.bLength = sizeof(struct usb_device_descriptor),
	.bDescriptorType = USB_DT_DEVICE,
	.bcdUSB = 0x0110,
	.bMaxPacketSize0 = EP0_SIZE,
	.idVendor = 0x058B,
	.idProduct = 0x0015,
	.bcdDevice = 0x8876,
	.bNumConfigurations = 1,
};

static struct test_configuration configuration = {
	.config = {
		.bLength = sizeof(struct usb_configuration_descriptor),
		.bDescriptorType = USB_DT_CONFIGURATION,
		.wTotalLength = sizeof(struct test_configuration),
		.bNumInterfaces = 1,
		.bConfigurationValue = 1,
		.bmAttributes = USB_CONFIG_SELF_POWERED,
		.bMaxPower = 50,
	},
	.interface = {
		.bLength = sizeof(struct usb_interface_descriptor),
		.bDescriptorType = USB_DT_INTERFACE,
		.bNumEndpoints = 10,
		.bInterfaceClass = 0xFF,
	},
};

void usb_test_fill(uint32_t ep, uint8_t *bytes, size_t size) {
	for (size_t i = 0; i < size; i++)
		bytes[i] = i * 37 + (i >> 8) + 0x53 + ep;
}

bool usb_test_start_transfer(enum usb_test_operation operation, uint32_t endpoint, size_t size) {
	printf("# HOST-CMD: BEGIN\n");
	printf("# HOST-CMD: USB_TRANSFER %s %lu %u\n", OPERATIONS[operation], endpoint, size);
	printf("# HOST-CMD: END\n");
	return usb_flush();
}

bool usb_test_wait_host(void) {
	stopwatch_t start = stopwatch_get();
	while (USB_EP_COUNT_LOW(CONSOLE_OUT + 1) == 0) {
		test_watchdog_serve();
		if (stopwatch_elapsed_ms(start) >= USB_TEST_TIMEOUT_MS)
			return false;
	}
	uint8_t ack;
	return usb_read_packet(&ack, 1) == 1 && ack == 'K';
}

bool usb_test_transfer(enum usb_test_operation operation, uint32_t endpoint, size_t size) {
	return usb_test_start_transfer(operation, endpoint, size) && usb_test_wait_host();
}

static void set_fifo(uint32_t ep, uint32_t start, uint32_t size_code, uint32_t packet) {
	USB_EP_FIFO_START(ep) = start;
	USB_EP_FIFO_SIZE(ep) = size_code << USB_EP_FIFO_SIZE_SIZE_SHIFT;
	USB_EP_MAX_PACKET_LOW(ep) = packet;
	USB_EP_MAX_PACKET_HIGH(ep) = 0;
}

bool usb_test_configure(uint32_t ep, uint32_t start, uint32_t size_code) {
	if (!usb_flush())
		return test_check("Host reads pending console output before endpoint configuration", false);

	uint32_t slot = ep + 1;
	uint32_t mask = BIT(ep % 8);
	if (ep < 8) {
		USB_EP_ENABLE_LOW |= mask;
	} else {
		USB_EP_ENABLE_HIGH |= mask;
	}
	set_fifo(ep, start, size_code, BULK_SIZE);
	USB_EP_CONFIG(slot) = (USB_EP_CONFIG(slot) & USB_EP_CONFIG_TOGGLE) | USB_EP_CONFIG_NAK;
	uint32_t direction = (ep & 1) ? (USB_EP_CONTROL_IN_ENABLE | EP_CONTROL_REQUIRED_BIT2) : USB_EP_CONTROL_OUT_ENABLE;
	USB_EP_CONTROL(slot) = direction | USB_EP_CONTROL_FLUSH | USB_EP_CONTROL_ARM;
	if (ep < 8) {
		USB_EP_READY_INT_STATUS_LOW = mask;
		USB_EP_DONE_INT_STATUS_LOW = mask;
	} else {
		USB_EP_READY_INT_STATUS_HIGH = mask;
		USB_EP_DONE_INT_STATUS_HIGH = mask;
	}
	return true;
}

bool usb_test_wait_setup(void) {
	if (!test_wait_for_flag(&USB_GLOBAL_INT_STATUS, USB_GLOBAL_INT_STATUS_EP0_OUT, USB_TEST_TIMEOUT_MS))
		return false;
	return USB_EP_CONFIG(EP0_OUT_SLOT) & USB_EP_CONFIG_SETUP;
}

void usb_test_read_setup(struct usb_setup *setup) {
	uint8_t *bytes = (uint8_t *) setup;
	for (size_t i = 0; i < sizeof(*setup); i++)
		bytes[i] = USB_SETUP_PACKET(i);
	USB_GLOBAL_INT_STATUS = USB_GLOBAL_INT_STATUS_EP0_OUT | USB_GLOBAL_INT_STATUS_EP0_IN;
	USB_EVENT_INT_STATUS = USB_EVENT_INT_STATUS_SETUP;
	USB_EP_MAX_PACKET_LOW(0) = EP0_SIZE;
	USB_EP_CONTROL(EP0_OUT_SLOT) |= USB_EP_CONTROL_FLUSH;
	USB_EP_CONFIG(EP0_OUT_SLOT) &= ~(USB_EP_CONFIG_NAK | USB_EP_CONFIG_STALL);
	USB_EP_CONTROL(EP0_IN_SLOT) |= USB_EP_CONTROL_FLUSH;
	USB_EP_CONFIG(EP0_IN_SLOT) &= ~(USB_EP_CONFIG_ZLP | USB_EP_CONFIG_STALL);
}

void usb_test_ep0_ack(void) {
	USB_EP_CONFIG(EP0_IN_SLOT) |= USB_EP_CONFIG_ZLP;
	USB_EP_CONFIG(EP0_IN_SLOT) &= ~(USB_EP_CONFIG_NAK | USB_EP_CONFIG_STALL);
}

bool usb_test_ep0_send(const void *data, size_t length) {
	const uint8_t *bytes = data;
	while (length) {
		size_t count = MIN(length, EP0_SIZE);
		USB_GLOBAL_INT_STATUS = USB_GLOBAL_INT_STATUS_EP0_IN;
		for (size_t i = 0; i < count; i++)
			USB_EP_DATA(EP0_IN_SLOT) = *bytes++;
		length -= count;
		USB_EP_MAX_PACKET_LOW(0) = count;
		USB_EP_CONFIG(EP0_IN_SLOT) &= ~(USB_EP_CONFIG_ZLP | USB_EP_CONFIG_NAK);
		if (!length) {
			USB_EP_CONTROL(EP0_IN_SLOT) |= USB_EP_CONTROL_COMMIT;
		} else if (!test_wait_for_flag(&USB_GLOBAL_INT_STATUS, USB_GLOBAL_INT_STATUS_EP0_IN, USB_TEST_TIMEOUT_MS)) {
			return false;
		}
	}
	return true;
}

bool usb_test_enumerate(void) {
	stopwatch_t start = stopwatch_get();
	while (stopwatch_elapsed_ms(start) < 2000) {
		test_watchdog_serve();
		if (!(USB_GLOBAL_INT_STATUS & USB_GLOBAL_INT_STATUS_EP0_OUT))
			continue;
		if (!(USB_EP_CONFIG(EP0_OUT_SLOT) & USB_EP_CONFIG_SETUP)) {
			USB_GLOBAL_INT_STATUS = USB_GLOBAL_INT_STATUS_EP0_OUT;
			continue;
		}

		struct usb_setup setup;
		usb_test_read_setup(&setup);
		switch (setup.bRequest) {
			case USB_REQ_GET_DESCRIPTOR:
				if ((setup.wValue >> 8) == USB_DT_DEVICE) {
					if (!usb_test_ep0_send(&DEVICE, MIN(setup.wLength, sizeof(DEVICE))))
						return false;
				} else if ((setup.wValue >> 8) == USB_DT_CONFIGURATION) {
					if (!usb_test_ep0_send(&configuration, MIN(setup.wLength, sizeof(configuration))))
						return false;
				} else {
					USB_EP_CONFIG(EP0_IN_SLOT) |= USB_EP_CONFIG_STALL;
				}
				break;
			case USB_REQ_SET_ADDRESS:
				usb_test_ep0_ack();
				if (!test_wait_for_flag(&USB_EP_CONFIG(EP0_IN_SLOT), USB_EP_CONFIG_NAK, 50))
					return false;
				USB_DEVICE_ADDRESS = USB_DEVICE_ADDRESS_ENABLE | setup.wValue;
				break;
			case USB_REQ_SET_CONFIGURATION:
				USB_EP_CONFIG(CONSOLE_IN + 1) = USB_EP_CONFIG_NAK;
				USB_EP_CONFIG(CONSOLE_OUT + 1) = USB_EP_CONFIG_NAK;
				if (!usb_test_configure(CONSOLE_IN, 0x00, 2))
					return false;
				if (!usb_test_configure(CONSOLE_OUT, 0x04, 2))
					return false;
				usb_test_ep0_ack();
				return usb_test_wait_host();
			default:
				USB_EP_CONFIG(EP0_IN_SLOT) |= USB_EP_CONFIG_STALL;
		}
	}
	return false;
}

void usb_test_prepare(void) {
	test_prepare();
	if (!sio_is_usb())
		printf("# Connect the USB cable within %u seconds\n", USB_CABLE_TIMEOUT_MS / 1000);
}

bool usb_test_release_console(void) {
	if (sio_is_usb()) {
		if (!usb_flush())
			return false;
		stopwatch_msleep_wd(30);
	} else {
		sio_flush();
	}
	return true;
}

bool usb_test_wait_for_connection(void) {
	uint32_t timeout_ms = sio_is_usb() ? USB_TEST_TIMEOUT_MS : USB_CABLE_TIMEOUT_MS;
	return test_wait_for_flag(&USB_EVENT_INT_STATUS, USB_EVENT_INT_STATUS_SETUP, timeout_ms);
}

bool usb_test_connect(void) {
	for (size_t i = 0; i < ARRAY_SIZE(configuration.endpoints); i++) {
		uint32_t ep = i + 1;
		configuration.endpoints[i] = (struct usb_endpoint_descriptor) {
			.bLength = sizeof(struct usb_endpoint_descriptor),
			.bDescriptorType = USB_DT_ENDPOINT,
			.bEndpointAddress = ep | ((ep & 1) ? USB_ENDPOINT_IN : 0),
			.bmAttributes = USB_ENDPOINT_BULK,
			.wMaxPacketSize = BULK_SIZE,
		};
	}
	usb_test_prepare();
	printf("# HOST-CMD: BEGIN\n# HOST-CMD: USB_TEST\n# HOST-CMD: END\n");
	if (!usb_test_release_console() || !usb_device_init())
		return false;

	set_fifo(0, 0x50, 1, EP0_SIZE);
	USB_EP_ENABLE_LOW = BIT(0);
	USB_EP_CONFIG(EP0_OUT_SLOT) = 0;
	USB_EP_CONTROL(EP0_OUT_SLOT) = USB_EP_CONTROL_ARM | EP_CONTROL_REQUIRED_BIT2;
	USB_EP_CONTROL(EP0_IN_SLOT) = USB_EP_CONTROL_FLUSH;
	USB_GLOBAL_INT_STATUS = UINT8_MAX;
	USB_EVENT_INT_STATUS = UINT8_MAX;
	USB_DEVICE_ADDRESS = USB_DEVICE_ADDRESS_ENABLE;
	if (!usb_device_attach() || !usb_test_wait_for_connection() || !usb_test_enumerate())
		return false;

	sio_init();
	return true;
}
