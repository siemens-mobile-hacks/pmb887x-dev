#include <dmac.h>
#include <string.h>
#include <usb.h>

#include "device.h"
#include "test.h"

#define IN_SLOT 2
#define OUT_SLOT 3
#define FIFO_SIZE 512

static const size_t SIZES[] = { 0, 1, 31, 32, 63, 64, 65, 128, 511, 512 };
static const struct dma_threshold {
	uint32_t value;
	uint32_t free_in;
	uint32_t available_out;
} DMA_THRESHOLDS[] = {
	{ 0, 64, 63 },
	{ USB_DMA_THRESHOLD_IN_BYTES_64 | USB_DMA_THRESHOLD_OUT_BYTES_32, 63, 31 },
	{ USB_DMA_THRESHOLD_IN_BYTES_16 | USB_DMA_THRESHOLD_OUT_BYTES_8, 15, 7 },
	{ USB_DMA_THRESHOLD_IN_BYTES_4 | USB_DMA_THRESHOLD_OUT_BYTES_2, 3, 1 },
};

static __SRAM_NOINIT uint8_t bytes[FIFO_SIZE + 1];
static __SRAM_NOINIT uint8_t received[FIFO_SIZE + 1];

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

static bool host_read_in_packet(size_t offset) {
	printf("# HOST-CMD: BEGIN\n# HOST-CMD: USB_TRANSFER IN 1 %u %u\n# HOST-CMD: END\n", BULK_SIZE, offset);
	return usb_flush() && usb_test_wait_host();
}

static void test_in_drain(bool rewrite) {
	if (!usb_test_configure(1, 0x20, 5))
		return;
	usb_test_fill(1, bytes, 2 * BULK_SIZE);
	for (size_t i = 0; i < 2 * BULK_SIZE; i++)
		USB_EP_DATA(IN_SLOT) = bytes[i];
	USB_EP_CONFIG(IN_SLOT) &= ~USB_EP_CONFIG_NAK;
	uint32_t toggle = USB_EP_CONFIG(IN_SLOT) & USB_EP_CONFIG_TOGGLE;
	if (!host_read_in_packet(0)) {
		test_check("Host reads the first full packet", false);
		return;
	}
	uint32_t first = USB_EP_COUNT(0);
	bool ready = USB_EP_READY_INT_STATUS_LOW & BIT(1);
	bool done = USB_EP_DONE_INT_STATUS_LOW & BIT(1);
	bool changed = (USB_EP_CONFIG(IN_SLOT) & USB_EP_CONFIG_TOGGLE) != toggle;
	USB_EP_READY_INT_STATUS_LOW = BIT(1);
	if (rewrite) {
		USB_EP_CONTROL(IN_SLOT) &= ~USB_EP_CONTROL_COMMIT;
		USB_EP_CONFIG(IN_SLOT) &= ~(USB_EP_CONFIG_ZLP | USB_EP_CONFIG_NAK);
	}
	if (!host_read_in_packet(BULK_SIZE)) {
		test_check("Host reads the second full packet", false);
		return;
	}
	uint32_t last = USB_EP_COUNT(0);
	bool ready_last = USB_EP_READY_INT_STATUS_LOW & BIT(1);
	bool done_last = USB_EP_DONE_INT_STATUS_LOW & BIT(1);
	bool restored = (USB_EP_CONFIG(IN_SLOT) & USB_EP_CONFIG_TOGGLE) == toggle;
	test_category(rewrite ? "IN with endpoint control and configuration writes" : "Continuous IN");
	test_check("First packet advances the toggle with one packet pending",
		changed && !ready && !done && !(first & (USB_EP_COUNT_HIGH_EMPTY << 8)) &&
		(first & GENMASK(10, 0)) == FIFO_SIZE - BULK_SIZE);
	test_check("Last full packet empties the FIFO and raises READY without DONE",
		restored && ready_last && !done_last && (last & (USB_EP_COUNT_HIGH_EMPTY << 8)) &&
		(last & GENMASK(10, 0)) == FIFO_SIZE);
}

static void test_dma_thresholds(void) {
	test_category("DMA request thresholds");
	if (!usb_test_configure(1, 0x10, 2))
		return;
	if (!usb_test_configure(2, 0x20, 2))
		return;
	if (!test_check("Host sends a short OUT packet", usb_test_transfer(USB_TEST_OUT, 2, BULK_SIZE - 1)))
		return;

	SCU_RST_REQ |= SCU_RST_REQ_DMA1;
	SCU_RST_REQ &= ~SCU_RST_REQ_DMA1;
	dmac_request_select(USB_DMA_EP1_REQUEST, USB_DMA_EP1_SELECT);
	dmac_request_select(USB_DMA_EP2_REQUEST, USB_DMA_EP2_SELECT);
	DMAC_CONFIG = DMAC_CONFIG_ENABLE;

	usb_test_fill(1, bytes, BULK_SIZE - 1);
	memset(received, 0, BULK_SIZE - 1);
	DMAC_CH_SRC_ADDR(0) = (uint32_t) bytes;
	DMAC_CH_DST_ADDR(0) = (uint32_t) &USB_EP_DATA(IN_SLOT);
	DMAC_CH_CONTROL(0) = DMAC_CH_CONTROL_I | DMAC_CH_CONTROL_SI | USB_DMA_EP1_AHB | (BULK_SIZE - 1);
	DMAC_CH_CONFIG(0) = (USB_DMA_EP1_REQUEST << DMAC_CH_CONFIG_DST_PERIPH_SHIFT) |
		DMAC_CH_CONFIG_FLOW_CTRL_MEM2PER |
		DMAC_CH_CONFIG_ENABLE;

	DMAC_CH_SRC_ADDR(1) = (uint32_t) &USB_EP_DATA(OUT_SLOT);
	DMAC_CH_DST_ADDR(1) = (uint32_t) received;
	DMAC_CH_CONTROL(1) = DMAC_CH_CONTROL_I | DMAC_CH_CONTROL_DI | USB_DMA_EP2_AHB | (BULK_SIZE - 1);
	DMAC_CH_CONFIG(1) = (USB_DMA_EP2_REQUEST << DMAC_CH_CONFIG_SRC_PERIPH_SHIFT) |
		DMAC_CH_CONFIG_FLOW_CTRL_PER2MEM |
		DMAC_CH_CONFIG_ENABLE;

	for (size_t i = 0; i < ARRAY_SIZE(DMA_THRESHOLDS); i++) {
		const struct dma_threshold *threshold = &DMA_THRESHOLDS[i];
		USB_DMA_THRESHOLD(0) = threshold->value;
		stopwatch_msleep_wd(1);
		if (threshold->value) {
			printf("# DMA thresholds in bytes, IN %lu, OUT %lu\n",
				threshold->free_in + 1, threshold->available_out + 1);
		} else {
			printf("# DMA requests disabled\n");
		}
		test_eq_u32("IN free bytes when DMA stops", threshold->free_in, USB_EP_COUNT_LOW(IN_SLOT));
		test_eq_u32("OUT bytes left when DMA stops", threshold->available_out, USB_EP_COUNT_LOW(OUT_SLOT));
	}

	USB_DMA_THRESHOLD(0) = USB_DMA_THRESHOLD_IN_BYTES_2 | USB_DMA_THRESHOLD_OUT_BYTES_1;
	bool sent = test_wait_for_flag(&DMAC_RAW_TC_STATUS, BIT(0), USB_TEST_TIMEOUT_MS);
	if (!test_check("Lowering the IN threshold completes the DMA transfer", sent))
		return;
	bool drained = test_wait_for_flag(&DMAC_RAW_TC_STATUS, BIT(1), USB_TEST_TIMEOUT_MS);
	if (!test_check("Lowering the OUT threshold completes the DMA transfer", drained))
		return;
	USB_DMA_THRESHOLD(0) = 0;

	USB_EP_CONTROL(IN_SLOT) |= USB_EP_CONTROL_COMMIT;
	USB_EP_CONFIG(IN_SLOT) &= ~USB_EP_CONFIG_NAK;
	test_check("Host verifies IN DMA data", usb_test_transfer(USB_TEST_IN, 1, BULK_SIZE - 1));
	usb_test_fill(2, bytes, BULK_SIZE - 1);
	test_eq_memory("OUT DMA data", bytes, received, BULK_SIZE - 1);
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
	test_in_drain(false);
	test_in_drain(true);
	test_dma_thresholds();
	return test_finish();
}
