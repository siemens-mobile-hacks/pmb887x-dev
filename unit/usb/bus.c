#include "device.h"
#include "test.h"

#define FRAME_MASK GENMASK(10, 0)
#define IN_SLOT 2
#define OUT_SLOT 3

static void test_frames(void) {
	USB_GLOBAL_INT_STATUS = USB_GLOBAL_INT_STATUS_SOF;
	stopwatch_t start = stopwatch_get();
	uint32_t previous = USB_FRAME_NUMBER;
	uint32_t first_high = (previous & USB_FRAME_NUMBER_HIGH_BITS) >> USB_FRAME_NUMBER_HIGH_BITS_SHIFT;
	uint32_t frame = (first_high << 7) | (previous & USB_FRAME_NUMBER_LOW_BITS);
	bool sequential = true;
	bool sof = true;
	bool split = true;
	size_t count = 0;
	while (count < 2048 && stopwatch_elapsed_ms(start) < 2200) {
		test_watchdog_serve();
		uint32_t packed = USB_FRAME_NUMBER;
		if (packed == previous)
			continue;
		uint32_t high = USB_FRAME_NUMBER_HIGH;
		uint32_t low = USB_FRAME_NUMBER_LOW;
		split &= (packed & (USB_FRAME_NUMBER_HIGH_BITS | USB_FRAME_NUMBER_LOW_BITS)) ==
			((high << USB_FRAME_NUMBER_HIGH_BITS_SHIFT) | low);
		uint32_t next = (high << 7) | low;
		sequential &= next == ((frame + 1) & FRAME_MASK);
		sof &= (USB_GLOBAL_INT_STATUS & USB_GLOBAL_INT_STATUS_SOF) != 0;
		USB_GLOBAL_INT_STATUS = USB_GLOBAL_INT_STATUS_SOF;
		sof &= !(USB_GLOBAL_INT_STATUS & USB_GLOBAL_INT_STATUS_SOF);
		frame = next;
		previous = packed;
		count++;
	}
	uint32_t elapsed = stopwatch_elapsed_us(start);
	printf("# %u frames in %lu us, last frame %lu, packed %08lX\n", count, elapsed, frame, previous);
	test_check("2048 frames take 2048 ms within two frame periods",
		count == 2048 && elapsed >= 2046000 && elapsed <= 2050000);
	test_check("Packed frame agrees with the 4-bit high and 7-bit low registers", split);
	test_check("Frame counter advances by one and wraps at 2048", sequential);
	test_check("Each SOF sets a new W1C interrupt", sof);
}

static void test_reset(void) {
	uint8_t bytes[7];
	if (!usb_test_configure(2, 0x20, 2))
		return;
	if (!usb_test_configure(1, 0x20, 2))
		return;
	if (!test_check("Host fills the shared FIFO", usb_test_transfer(USB_TEST_OUT, 2, sizeof(bytes))))
		return;
	USB_EP_DATA(IN_SLOT) = 0xA5;

	USB_EVENT_INT_STATUS = UINT8_MAX;
	USB_GLOBAL_INT_STATUS = USB_GLOBAL_INT_STATUS_EP0_OUT;
	if (!usb_test_start_transfer(USB_TEST_RESET, 0, 0)) {
		test_check("Host reads the bus reset request", false);
		return;
	}
	if (!test_wait_for_flag(&USB_EVENT_INT_STATUS, USB_EVENT_INT_STATUS_RESET, USB_TEST_TIMEOUT_MS)) {
		test_check("USB detects the bus reset", false);
		return;
	}
	uint32_t address = USB_DEVICE_ADDRESS;
	uint32_t enable = USB_EP_ENABLE_LOW;
	if (!usb_test_wait_setup()) {
		test_check("EP0 receives the first SETUP after bus reset", false);
		return;
	}
	uint32_t free_bytes = USB_EP_COUNT_LOW(IN_SLOT);
	uint32_t used_bytes = USB_EP_COUNT_LOW(OUT_SLOT);
	if (used_bytes == sizeof(bytes)) {
		for (size_t i = 0; i < sizeof(bytes); i++)
			bytes[i] = USB_EP_DATA(OUT_SLOT);
	}
	if (!usb_test_enumerate()) {
		test_check("Host re-enumerates the device", false);
		return;
	}

	uint8_t expected[sizeof(bytes)];
	usb_test_fill(2, expected, sizeof(expected));
	expected[0] = 0xA5;
	test_check("Bus reset clears the address and disables data endpoints",
		address == USB_DEVICE_ADDRESS_ENABLE && enable == BIT(0));
	if (!test_check("Both FIFO counts survive until the first SETUP",
		free_bytes == BULK_SIZE - 1 && used_bytes == sizeof(bytes))) {
		return;
	}
	test_eq_memory("Shared RAM retains the IN marker and OUT data across reset", expected, bytes, sizeof(bytes));
	test_check("Device enumerates again and accepts OUT traffic", USB_DEVICE_ADDRESS & USB_DEVICE_ADDRESS_ADDRESS);
	test_eq_u32("IN FIFO is empty after re-enumeration", BULK_SIZE, USB_EP_COUNT_LOW(IN_SLOT));

	USB_EP_ENABLE_LOW |= BIT(1);
	USB_EP_CONTROL(IN_SLOT) |= USB_EP_CONTROL_ARM;
	USB_EP_CONTROL(IN_SLOT) |= USB_EP_CONTROL_COMMIT;
	USB_EP_CONFIG(IN_SLOT) &= ~USB_EP_CONFIG_NAK;
	test_check("First IN after rearming sends a ZLP without stale data", usb_test_transfer(USB_TEST_IN, 1, 0));
}

int main(void) {
	if (!usb_test_connect())
		return 1;
	test_start("USB bus");
	test_frames();
	test_reset();
	return test_finish();
}
