#include "device.h"
#include "test.h"

#define IN_SLOT 2
#define OUT_SLOT 3

static void test_out(void) {
	uint8_t byte;
	usb_test_fill(2, &byte, 1);
	for (uint32_t i = 0; i < 4; i++) {
		if (!usb_test_configure(2, 0x20, 2))
			return;

		uint32_t pid = (i & 1) ? USB_EP_CONFIG_TOGGLE : 0;
		uint32_t initial = i < 2 ? pid : pid ^ USB_EP_CONFIG_TOGGLE;
		USB_EP_CONFIG(OUT_SLOT) = initial;
		bool sent = usb_test_transfer(USB_TEST_OUT, 2, 1);
		bool received = sent && USB_EP_COUNT_LOW(OUT_SLOT) == 1 && USB_EP_DATA(OUT_SLOT) == byte;
		const char *name = pid ? "OUT records DATA1" : "OUT records DATA0";
		test_check(name, received && (USB_EP_CONFIG(OUT_SLOT) & USB_EP_CONFIG_TOGGLE) == pid);
	}
}

static void test_in(void) {
	if (!usb_test_configure(1, 0x20, 2))
		return;

	USB_EP_CONFIG(IN_SLOT) |= USB_EP_CONFIG_TOGGLE;
	USB_EP_DATA(IN_SLOT) = 0;
	USB_EP_CONTROL(IN_SLOT) |= USB_EP_CONTROL_COMMIT;
	USB_EP_CONFIG(IN_SLOT) &= ~USB_EP_CONFIG_NAK;
	bool dropped = usb_test_transfer(USB_TEST_NAK_IN, 1, 1);
	test_check("Host drops duplicate IN after acknowledging it", dropped &&
		USB_EP_COUNT_LOW(IN_SLOT) == BULK_SIZE && !(USB_EP_CONFIG(IN_SLOT) & USB_EP_CONFIG_TOGGLE) &&
		(USB_EP_DONE_INT_STATUS_LOW & BIT(1)));

	uint8_t byte;
	usb_test_fill(1, &byte, 1);
	USB_EP_DATA(IN_SLOT) = byte;
	USB_EP_CONTROL(IN_SLOT) |= USB_EP_CONTROL_COMMIT;
	USB_EP_CONFIG(IN_SLOT) &= ~USB_EP_CONFIG_NAK;
	test_check("Host accepts the next IN", usb_test_transfer(USB_TEST_IN, 1, 1));
}

int main(void) {
	if (!usb_test_connect())
		return 1;
	test_start("USB bulk data toggles");
	test_out();
	test_in();
	return test_finish();
}
