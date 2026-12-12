#include "device.h"
#include "test.h"

#define IN_SLOT 2
#define OUT_SLOT 3
#define FIFO_SIZE 512

static uint8_t bytes[FIFO_SIZE + 1];
static uint8_t received[FIFO_SIZE + 1];
static const size_t SIZES[] = { 0, 1, 31, 32, 63, 64, 65, 128, 511, 512 };

static bool test_out(size_t size) {
	if (!usb_test_configure(2, 0x20, 5))
		return false;
	if (!usb_test_transfer(USB_TEST_OUT, 2, size))
		return test_check("Host completes bulk OUT", false);

	uint32_t count = USB_EP_COUNT(1);
	uint32_t config = USB_EP_CONFIG(OUT_SLOT);
	bool ready = USB_EP_READY_INT_STATUS_LOW & BIT(2);
	bool done = USB_EP_DONE_INT_STATUS_LOW & BIT(2);

	printf("# Bulk OUT, %u bytes\n", size);
	bool full_packets = size && !(size % BULK_SIZE);
	uint32_t flags = full_packets ? USB_EP_COUNT_HIGH_ARMED : 0;
	if (!size)
		flags |= USB_EP_COUNT_HIGH_EMPTY;
	if (size <= FIFO_SIZE / 4)
		flags |= USB_EP_COUNT_HIGH_LOW_LEVEL;
	if (size >= FIFO_SIZE * 3 / 4)
		flags |= USB_EP_COUNT_HIGH_HIGH_LEVEL;
	if (size == FIFO_SIZE)
		flags |= USB_EP_COUNT_HIGH_FULL;
	if (!test_eq_u32("OUT byte count, watermarks and ARM state", size | (flags << 8), count))
		return false;
	test_check("OUT signals READY on full FIFO and DONE on short packet",
		ready == (size == FIFO_SIZE) && done == !full_packets);
	if (size) {
		for (size_t i = 0; i < size; i++)
			received[i] = USB_EP_DATA(OUT_SLOT);
		test_eq_memory("OUT payload", bytes, received, size);
	} else {
		test_check("OUT ZLP is recorded in the endpoint configuration", config & USB_EP_CONFIG_ZLP);
	}
	return true;
}

static bool test_in(size_t size) {
	if (!usb_test_configure(1, 0x20, 5))
		return false;
	for (size_t i = 0; i < size; i++)
		USB_EP_DATA(IN_SLOT) = bytes[i];
	if (!size)
		USB_EP_CONFIG(IN_SLOT) |= USB_EP_CONFIG_ZLP;
	USB_EP_CONTROL(IN_SLOT) |= USB_EP_CONTROL_COMMIT;
	USB_EP_CONFIG(IN_SLOT) &= ~USB_EP_CONFIG_NAK;
	if (!usb_test_transfer(USB_TEST_IN, 1, size))
		return test_check("Host verifies bulk IN", false);

	uint32_t count = USB_EP_COUNT(0);
	bool commit = USB_EP_CONTROL(IN_SLOT) & USB_EP_CONTROL_COMMIT;
	bool ready = USB_EP_READY_INT_STATUS_LOW & BIT(1);
	bool done = USB_EP_DONE_INT_STATUS_LOW & BIT(1);

	printf("# Bulk IN, %u bytes\n", size);
	bool full_packets = size && !(size % BULK_SIZE);
	uint32_t flags = USB_EP_COUNT_HIGH_EMPTY | USB_EP_COUNT_HIGH_LOW_LEVEL;
	if (full_packets)
		flags |= USB_EP_COUNT_HIGH_ARMED;
	test_eq_u32("Empty IN FIFO reports free space and ARM state", FIFO_SIZE | (flags << 8), count);
	test_check("IN signals READY after data and holds COMMIT until a short packet",
		ready == (size != 0) && done == !full_packets && commit == full_packets);
	if (full_packets) {
		if (!usb_test_transfer(USB_TEST_IN, 1, 0))
			return test_check("Host receives the terminating IN ZLP", false);
		test_check("Next IN token receives the terminating ZLP and clears COMMIT",
			(USB_EP_DONE_INT_STATUS_LOW & BIT(1)) &&
			(USB_EP_CONFIG(IN_SLOT) & USB_EP_CONFIG_ZLP) && !(USB_EP_CONTROL(IN_SLOT) & USB_EP_CONTROL_COMMIT));
	}
	return true;
}

static void test_refill(void) {
	if (!usb_test_configure(2, 0x20, 5))
		return;
	if (!usb_test_start_transfer(USB_TEST_OUT, 2, sizeof(bytes))) {
		test_check("Host reads the OUT refill request", false);
		return;
	}
	if (!test_wait_for_flag(&USB_EP_READY_INT_STATUS_LOW, BIT(2), USB_TEST_TIMEOUT_MS)) {
		test_check("Full OUT FIFO raises READY", false);
		return;
	}
	uint32_t count = USB_EP_COUNT(1);
	if (!test_eq_u32("OUT FIFO byte count before draining", FIFO_SIZE, count & GENMASK(10, 0)))
		return;
	if (!(count & (USB_EP_COUNT_HIGH_FULL << 8))) {
		test_check("OUT FIFO is full before draining", false);
		return;
	}
	for (size_t i = 0; i < FIFO_SIZE; i++)
		received[i] = USB_EP_DATA(OUT_SLOT);
	if (!usb_test_wait_host()) {
		test_check("Host completes the OUT refill", false);
		return;
	}
	if (!test_check("OUT resumes after draining a full FIFO", USB_EP_DONE_INT_STATUS_LOW & BIT(2)))
		return;
	if (!test_eq_u32("OUT FIFO holds one byte after refill", 1, USB_EP_COUNT(1) & GENMASK(10, 0)))
		return;
	received[FIFO_SIZE] = USB_EP_DATA(OUT_SLOT);
	usb_test_fill(2, bytes, sizeof(bytes));
	test_eq_memory("OUT preserves the byte crossing the FIFO boundary", bytes, received, sizeof(bytes));

	if (!usb_test_configure(1, 0x20, 5))
		return;
	usb_test_fill(1, bytes, sizeof(bytes));
	for (size_t i = 0; i < FIFO_SIZE; i++)
		USB_EP_DATA(IN_SLOT) = bytes[i];
	USB_EP_CONFIG(IN_SLOT) &= ~USB_EP_CONFIG_NAK;
	if (!usb_test_start_transfer(USB_TEST_IN, 1, sizeof(bytes))) {
		test_check("Host reads the IN refill request", false);
		return;
	}
	if (!test_wait_for_flag(&USB_EP_READY_INT_STATUS_LOW, BIT(1), USB_TEST_TIMEOUT_MS)) {
		test_check("Drained IN FIFO raises READY", false);
		return;
	}
	USB_EP_DATA(IN_SLOT) = bytes[FIFO_SIZE];
	USB_EP_CONTROL(IN_SLOT) |= USB_EP_CONTROL_COMMIT;
	test_check("IN continues across FIFO refill and ends on the last byte",
		usb_test_wait_host() && (USB_EP_DONE_INT_STATUS_LOW & BIT(1)));
}

int main(void) {
	if (!usb_test_connect())
		return 1;
	test_start("USB bulk");
	usb_test_fill(2, bytes, sizeof(bytes));
	for (size_t i = 0; i < ARRAY_SIZE(SIZES); i++) {
		if (!test_out(SIZES[i]))
			return test_finish();
	}
	usb_test_fill(1, bytes, sizeof(bytes));
	for (size_t i = 0; i < ARRAY_SIZE(SIZES); i++) {
		if (!test_in(SIZES[i]))
			return test_finish();
	}
	test_refill();
	return test_finish();
}
