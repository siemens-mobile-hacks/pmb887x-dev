#include "device.h"
#include "test.h"

#define IN_SLOT 8
#define OUT_SLOT 9

int main(void) {
	if (!usb_test_connect())
		return 1;
	test_start("USB simultaneous IN and OUT");

	uint8_t bytes[31];
	usb_test_fill(7, bytes, sizeof(bytes));
	if (!usb_test_configure(7, 0x20, 2))
		return test_finish();
	if (!usb_test_configure(8, 0x22, 2))
		return test_finish();
	for (size_t i = 0; i < sizeof(bytes); i++)
		USB_EP_DATA(IN_SLOT) = bytes[i];
	USB_EP_CONFIG(IN_SLOT) &= ~USB_EP_CONFIG_NAK;
	if (!usb_test_start_transfer(USB_TEST_DUPLEX, 7, sizeof(bytes))) {
		test_check("Host reads the duplex transfer request", false);
		return test_finish();
	}
	if (!test_wait_for_flag(&USB_EP_DONE_INT_STATUS_HIGH, BIT(0), USB_TEST_TIMEOUT_MS)) {
		test_check("EP8 completes while EP7 holds a short packet", false);
		return test_finish();
	}
	bool buffered = USB_EP_COUNT_LOW(IN_SLOT) == BULK_SIZE - sizeof(bytes);
	bool pending = !(USB_EP_DONE_INT_STATUS_LOW & BIT(7));
	USB_EP_CONTROL(IN_SLOT) |= USB_EP_CONTROL_COMMIT;
	if (!usb_test_wait_host()) {
		test_check("Host verifies the duplex transfer", false);
		return test_finish();
	}

	bool both = (USB_EP_DONE_INT_STATUS_LOW & BIT(7)) && (USB_EP_DONE_INT_STATUS_HIGH & BIT(0));
	USB_EP_DONE_INT_STATUS_LOW = BIT(7);
	bool independent = !(USB_EP_DONE_INT_STATUS_LOW & BIT(7)) && (USB_EP_DONE_INT_STATUS_HIGH & BIT(0));
	if (!test_eq_u32("EP8 holds the complete OUT packet", sizeof(bytes), USB_EP_COUNT_LOW(OUT_SLOT)))
		return test_finish();
	uint8_t received[sizeof(bytes)];
	for (size_t i = 0; i < sizeof(received); i++)
		received[sizeof(bytes) - 1 - i] = USB_EP_DATA(OUT_SLOT);

	test_check("EP8 completes while EP7 holds a short packet", buffered && pending);
	test_check("Both DONE banks remain pending after the host verifies IN", both);
	test_check("Clearing EP7 DONE leaves EP8 DONE pending", independent);
	test_eq_memory("EP8 retains the reversed payload until read", bytes, received, sizeof(bytes));
	return test_finish();
}
