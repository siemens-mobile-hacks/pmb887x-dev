#include <sio.h>
#include <usb.h>

#include "device.h"
#include "test.h"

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

static bool test_descriptor(size_t length) {
	struct usb_setup setup;
	if (!usb_test_start_transfer(USB_TEST_DESCRIPTOR, 0, length))
		return test_check("Host starts the descriptor transfer", false);
	if (!usb_test_next_request(&setup, stopwatch_get()))
		return test_check("Host sends GET_DESCRIPTOR", false);
	if (setup.wLength != length || !send_device_descriptor(&setup) || !usb_test_wait_host())
		return test_check("Host verifies the device descriptor", false);
	uint32_t events = USB_GLOBAL_INT_STATUS_EP0_IN | USB_GLOBAL_INT_STATUS_EP0_OUT;
	printf("# Device descriptor, %u bytes\n", length);
	return test_check("Descriptor transfer ends with an OUT ZLP",
		(USB_GLOBAL_INT_STATUS & events) == events && (USB_EP_CONFIG(EP0_OUT_SLOT) & USB_EP_CONFIG_ZLP));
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
	if (!test_descriptor(8) || !test_descriptor(sizeof(USB_TEST_DEVICE)))
		return test_finish();
	USB_EVENT_INT_STATUS = UINT8_MAX;
	USB_GLOBAL_INT_STATUS = UINT8_MAX;
	bool reset = usb_test_start_transfer(USB_TEST_RESET, 0, 0) &&
		test_wait_for_flag(&USB_EVENT_INT_STATUS, USB_EVENT_INT_STATUS_RESET, USB_TEST_TIMEOUT_MS);
	test_check("Host repeats enumeration after bus reset", reset && enumerate());
	return test_finish();
}
