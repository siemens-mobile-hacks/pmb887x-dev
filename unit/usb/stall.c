#include "device.h"
#include "test.h"

#define IN_SLOT 2

int main(void) {
	if (!usb_test_connect())
		return 1;
	test_start("USB bulk handshake and halt recovery");

	if (!usb_test_configure(1, 0x20, 2))
		return test_finish();
	uint8_t byte;
	usb_test_fill(1, &byte, 1);
	USB_EP_DATA(IN_SLOT) = byte;
	USB_EP_CONFIG(IN_SLOT) &= ~USB_EP_CONFIG_NAK;
	if (!usb_test_transfer(USB_TEST_NAK_IN, 1, 1)) {
		test_check("Host retries the uncommitted IN packet", false);
		return test_finish();
	}
	test_check("Uncommitted short IN stays buffered across host retries",
		USB_EP_COUNT_LOW(IN_SLOT) == BULK_SIZE - 1 && !(USB_EP_DONE_INT_STATUS_LOW & BIT(1)));
	USB_EP_CONTROL(IN_SLOT) |= USB_EP_CONTROL_COMMIT;
	bool sent = usb_test_transfer(USB_TEST_IN, 1, 1);
	if (!test_check("COMMIT releases the buffered byte", sent && (USB_EP_DONE_INT_STATUS_LOW & BIT(1))))
		return test_finish();

	if (!usb_test_configure(1, 0x20, 2))
		return test_finish();
	USB_EP_CONFIG(IN_SLOT) |= USB_EP_CONFIG_STALL;
	bool stalled = usb_test_transfer(USB_TEST_STALL_IN, 1, 1);
	if (!test_check("Halted EP1 returns STALL without completing the transfer",
		stalled && (USB_EP_CONFIG(IN_SLOT) & USB_EP_CONFIG_STALL) && !(USB_EP_DONE_INT_STATUS_LOW & BIT(1)))) {
		return test_finish();
	}

	USB_GLOBAL_INT_STATUS = USB_GLOBAL_INT_STATUS_EP0_OUT;
	if (!usb_test_start_transfer(USB_TEST_CLEAR_HALT, 1, 0)) {
		test_check("Host reads the clear halt request", false);
		return test_finish();
	}
	if (!usb_test_wait_setup()) {
		test_check("EP0 receives the CLEAR_FEATURE setup packet", false);
		return test_finish();
	}
	struct usb_setup setup;
	usb_test_read_setup(&setup);
	bool clear_halt = setup.bmRequestType == 2 && setup.bRequest == USB_REQ_CLEAR_FEATURE &&
		setup.wIndex == (USB_ENDPOINT_IN | 1) && !setup.wValue && !setup.wLength;
	if (!clear_halt) {
		test_check("CLEAR_FEATURE targets the halted IN endpoint", false);
		return test_finish();
	}

	USB_EP_CONFIG(IN_SLOT) = USB_EP_CONFIG_NAK;
	USB_EP_CONTROL(IN_SLOT) |= USB_EP_CONTROL_FLUSH | USB_EP_CONTROL_ARM;
	usb_test_ep0_ack();
	if (!test_check("Host clears the halt on EP1 IN", usb_test_wait_host()))
		return test_finish();

	USB_EP_DATA(IN_SLOT) = byte;
	USB_EP_CONTROL(IN_SLOT) |= USB_EP_CONTROL_COMMIT;
	USB_EP_CONFIG(IN_SLOT) &= ~USB_EP_CONFIG_NAK;
	sent = usb_test_transfer(USB_TEST_IN, 1, 1);
	test_check("EP1 resumes with DATA0 after clearing halt", sent && (USB_EP_CONFIG(IN_SLOT) & USB_EP_CONFIG_TOGGLE));
	return test_finish();
}
