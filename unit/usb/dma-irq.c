#include <usb.h>

#include "device.h"
#include "test.h"

#define CONSOLE_SOURCES (BIT(2) | BIT(3))
#define DMA_SUMMARIES (USB_GLOBAL_INT_STATUS_DMA0 | USB_GLOBAL_INT_STATUS_DMA1)

static const uint32_t ENDPOINTS[] = { 1, 2, 5, 6, 7, 8, 9, 10 };

static void select_sources(uint32_t sources) {
	USB_DMA0_INT_ENABLE = sources & USB_DMA0_INT_ENABLE_SOURCES;
	USB_DMA1_INT_ENABLE = sources >> 8;
	USB_GLOBAL_INT_STATUS = DMA_SUMMARIES;
	USB_DMA0_INT_STATUS = USB_DMA0_INT_STATUS_SOURCES;
	USB_DMA1_INT_STATUS = USB_DMA1_INT_STATUS_SOURCES;
}

static bool test_source(uint32_t ep, size_t size, bool enabled) {
	uint32_t slot = ep + 1;
	uint32_t source = BIT(ep - 1);
	printf("# EP%lu %s, %u bytes, DMA interrupt %s\n", ep, (ep & 1) ? "IN" : "OUT", size, enabled ? "on" : "off");
	if (!usb_test_configure(ep, 0x20, 2))
		return false;
	uint8_t expected[BULK_SIZE];
	usb_test_fill(ep, expected, size);
	select_sources(enabled ? source : 0);
	if (ep & 1) {
		for (size_t i = 0; i < size; i++)
			USB_EP_DATA(slot) = expected[i];
		USB_EP_CONTROL(slot) |= USB_EP_CONTROL_COMMIT;
		USB_EP_CONFIG(slot) &= ~USB_EP_CONFIG_NAK;
	}
	if (!usb_test_transfer((ep & 1) ? USB_TEST_IN : USB_TEST_OUT, ep, size))
		return test_check("Host completes the data transfer", false);

	uint32_t sources = USB_DMA0_INT_STATUS | (USB_DMA1_INT_STATUS << 8);
	uint32_t packed = USB_DMA_EP_READY_INT_STATUS;
	uint32_t summary = USB_GLOBAL_INT_STATUS & DMA_SUMMARIES;
	USB_DMA0_INT_STATUS = source & USB_DMA0_INT_STATUS_SOURCES;
	USB_DMA1_INT_STATUS = source >> 8;
	uint32_t remaining = USB_DMA0_INT_STATUS | (USB_DMA1_INT_STATUS << 8);
	if (!(ep & 1)) {
		if (!test_eq_u32("OUT byte count before reading the FIFO", size, USB_EP_COUNT_LOW(slot)))
			return false;
		uint8_t received[BULK_SIZE];
		for (size_t i = 0; i < size; i++)
			received[i] = USB_EP_DATA(slot);
		test_eq_memory("OUT payload", expected, received, size);
	} else if (size == BULK_SIZE) {
		if (!test_check("Host receives the terminating IN ZLP", usb_test_transfer(USB_TEST_IN, ep, 0)))
			return false;
	}

	test_eq_u32("DMA sources include EP3 and EP4 console traffic", CONSOLE_SOURCES | source, sources);
	uint32_t dma_mask = USB_DMA_EP_READY_INT_STATUS_DMA0 | USB_DMA_EP_READY_INT_STATUS_DMA1;
	test_eq_u32("Packed DMA status spans both banks", sources, packed & dma_mask);
	uint32_t group = ep <= 8 ? USB_GLOBAL_INT_STATUS_DMA0 : USB_GLOBAL_INT_STATUS_DMA1;
	test_eq_u32("Only the enabled DMA group reaches global status", enabled ? group : 0, summary);
	test_eq_u32("W1C preserves unrelated DMA sources", CONSOLE_SOURCES, remaining);
	return true;
}

static bool test_console(uint32_t source) {
	if (!usb_test_configure(10, 0x20, 2))
		return false;
	select_sources(source);
	printf("# Only EP%u DMA enabled during console output\n", source == BIT(2) ? 3 : 4);
	if (!usb_flush())
		return test_check("Host reads EP3 console data", false);
	uint32_t in = USB_DMA0_INT_STATUS;
	uint32_t summary = USB_GLOBAL_INT_STATUS & DMA_SUMMARIES;
	USB_GLOBAL_INT_STATUS = DMA_SUMMARIES;
	USB_DMA0_INT_STATUS = BIT(2);
	if (!usb_test_transfer(USB_TEST_OUT, 10, 1))
		return test_check("Host acknowledges on EP4", false);
	uint32_t after_ack = USB_GLOBAL_INT_STATUS & DMA_SUMMARIES;
	USB_DMA0_INT_STATUS = BIT(3);
	uint32_t remaining = USB_DMA0_INT_STATUS;
	test_eq_u32("Console output sets only the EP3 source", BIT(2), in);
	test_eq_u32("EP3 ignores the EP4 enable", source == BIT(2) ? USB_GLOBAL_INT_STATUS_DMA0 : 0, summary);
	test_eq_u32("Console exchange reaches DMA0", USB_GLOBAL_INT_STATUS_DMA0, after_ack);
	test_eq_u32("Clearing EP4 preserves EP3", BIT(2), remaining);
	return true;
}

static bool test_pending_pair(uint32_t source) {
	if (!usb_test_configure(6, 0x20, 2))
		return false;
	if (!usb_test_configure(10, 0x22, 2))
		return false;
	select_sources(source);
	if (!usb_test_transfer(USB_TEST_OUT, 6, 7))
		return test_check("Host writes EP6", false);
	if (!usb_test_transfer(USB_TEST_OUT, 10, 7))
		return test_check("Host writes EP10 while EP6 is pending", false);

	uint32_t sources = USB_DMA0_INT_STATUS | (USB_DMA1_INT_STATUS << 8);
	uint32_t summary = USB_GLOBAL_INT_STATUS & DMA_SUMMARIES;
	USB_DMA0_INT_STATUS = source & USB_DMA0_INT_STATUS_SOURCES;
	USB_DMA1_INT_STATUS = source >> 8;
	uint32_t remaining = USB_DMA0_INT_STATUS | (USB_DMA1_INT_STATUS << 8);
	uint32_t both = BIT(5) | BIT(9) | CONSOLE_SOURCES;
	printf("# EP6 and EP10 pending, only EP%u enabled\n", source == BIT(5) ? 6 : 10);
	test_eq_u32("Both banks latch pending data endpoints", both, sources);
	test_eq_u32("Only the selected bank raises its summary",
		source == BIT(5) ? USB_GLOBAL_INT_STATUS_DMA0 : USB_GLOBAL_INT_STATUS_DMA1, summary);
	test_eq_u32("W1C leaves the masked endpoint pending", both & ~source, remaining);
	return true;
}

int main(void) {
	if (!usb_test_connect())
		return 1;
	test_start("USB DMA interrupt sources");
	if (!test_console(BIT(2)) || !test_console(BIT(3)))
		return test_finish();
	if (!test_pending_pair(BIT(5)) || !test_pending_pair(BIT(9)))
		return test_finish();
	for (size_t i = 0; i < ARRAY_SIZE(ENDPOINTS); i++) {
		uint32_t ep = ENDPOINTS[i];
		if (!test_source(ep, BULK_SIZE - 1, false))
			break;
		if (!test_source(ep, BULK_SIZE - 1, true))
			break;
		if (!test_source(ep, BULK_SIZE, true))
			break;
	}
	return test_finish();
}
