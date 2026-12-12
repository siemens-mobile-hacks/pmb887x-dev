#include <string.h>

#include "dma.h"
#include "test.h"

#define READY_EP 1
#define READY_SLOT (READY_EP + 1)
#define IN_EP 3
#define IN_SLOT (IN_EP + 1)
#define MAX_TRANSFER 66048

static const uint8_t STATUS[] = { 'U', 'S', 'B', 'S', 0x78, 0x56, 0x34, 0x12, 0, 0, 0, 0, 0 };
static uint8_t payload[MAX_TRANSFER];
static uint8_t external[2][DMA_BLOCK_SIZE] __attribute__((aligned(16)));
static __SRAM_NOINIT uint8_t internal[2][DMA_BLOCK_SIZE] __attribute__((aligned(16)));

static const struct dma_in_case {
	size_t length;
	uint32_t threshold;
	enum usb_dma_burst burst;
	uint8_t (*blocks)[DMA_BLOCK_SIZE];
	bool continuous;
} CASES[] = {
	{ 64, USB_DMA_THRESHOLD_IN_BYTES_1, DMA_BURST_1, external, false },
	{ 512, USB_DMA_THRESHOLD_IN_BYTES_1, DMA_BURST_1, external, false },
	{ 2048, USB_DMA_THRESHOLD_IN_BYTES_1, DMA_BURST_1, external, false },
	{ 4096, USB_DMA_THRESHOLD_IN_BYTES_1, DMA_BURST_1, external, false },
	{ 16384, USB_DMA_THRESHOLD_IN_BYTES_1, DMA_BURST_1, external, false },
	{ MAX_TRANSFER, USB_DMA_THRESHOLD_IN_BYTES_1, DMA_BURST_1, external, false },
	{ MAX_TRANSFER, USB_DMA_THRESHOLD_IN_BYTES_16, DMA_BURST_1, external, false },
	{ MAX_TRANSFER, USB_DMA_THRESHOLD_IN_BYTES_8, DMA_BURST_8, external, false },
	{ MAX_TRANSFER, USB_DMA_THRESHOLD_IN_BYTES_16, DMA_BURST_16, internal, true },
	{ MAX_TRANSFER, USB_DMA_THRESHOLD_IN_BYTES_16, DMA_BURST_16, internal, false },
};

static void start_in(const uint8_t *data, size_t size, enum usb_dma_burst burst) {
	uint32_t control = DMAC_CH_CONTROL_SI | USB_DMA_EP3_AHB | burst | size;
	uint32_t config = DMAC_CH_CONFIG_FLOW_CTRL_MEM2PER | (USB_DMA_EP3_REQUEST << DMAC_CH_CONFIG_DST_PERIPH_SHIFT);
	usb_dma_start((uint32_t) data, (uint32_t) &USB_EP_DATA(IN_SLOT), control, config);
}

static void test_external_burst(void) {
	if (!usb_test_configure(IN_EP, 0x20, 5))
		return;
	USB_EP_CONTROL(IN_SLOT) &= ~USB_EP_CONTROL_COMMIT;
	USB_EP_CONFIG(IN_SLOT) &= ~(USB_EP_CONFIG_ZLP | USB_EP_CONFIG_NAK);
	USB_DMA_THRESHOLD(1) = USB_DMA_THRESHOLD_IN_BYTES_16;
	start_in(external[0], 32, DMA_BURST_16);
	bool complete = usb_dma_wait();
	USB_DMA_THRESHOLD(1) = 0;
	bool error = DMAC_RAW_ERR_STATUS & BIT(DMA_CHANNEL);
	uint32_t remaining = DMAC_CH_CONTROL(DMA_CHANNEL) & DMAC_CH_CONTROL_TRANSFER_SIZE;
	bool empty = USB_EP_COUNT_HIGH(IN_SLOT) & USB_EP_COUNT_HIGH_EMPTY;
	DMAC_ERR_CLEAR = BIT(DMA_CHANNEL);
	USB_EP_CONTROL(IN_SLOT) |= USB_EP_CONTROL_FLUSH;
	test_check("A 16-byte source burst from SDRAM raises a DMA error before the first byte",
		error && !complete && remaining == 32 && empty);
}

static bool test_in(const struct dma_in_case *c) {
	bool paused = c->length == DMA_FIFO_SIZE;
	uint32_t threshold = 1U << (c->threshold - 1);
	uint32_t burst = c->burst == DMA_BURST_16 ? 16 : c->burst == DMA_BURST_8 ? 8 : 1;
	printf("# IN %u bytes from %s, threshold %lu, burst %lu, %s threshold between blocks\n",
		c->length, c->blocks == internal ? "SRAM" : "SDRAM", threshold, burst, c->continuous ? "keep" : "reset");
	if (paused && !usb_test_configure(READY_EP, 0x40, 2))
		return false;
	if (!usb_test_configure(IN_EP, 0x20, 5))
		return false;
	enum usb_test_operation operation = paused ? USB_TEST_DMA_IN_PAUSED : USB_TEST_DMA_IN;
	if (!usb_test_start_transfer(operation, IN_EP, c->length))
		return test_check("Host starts the IN transfer", false);

	USB_EP_DONE_INT_STATUS_LOW = BIT(IN_EP);
	USB_EP_CONTROL(IN_SLOT) &= ~USB_EP_CONTROL_COMMIT;
	USB_EP_CONFIG(IN_SLOT) &= ~(USB_EP_CONFIG_ZLP | USB_EP_CONFIG_NAK);
	uint32_t toggle = USB_EP_CONFIG(IN_SLOT) & USB_EP_CONFIG_TOGGLE;
	for (size_t offset = 0; offset < c->length; offset += DMA_BLOCK_SIZE) {
		size_t length = MIN(c->length - offset, DMA_BLOCK_SIZE);
		uint8_t *block = c->blocks[(offset / DMA_BLOCK_SIZE) % 2];
		memcpy(block, payload + offset, length);
		if (offset && !usb_dma_wait())
			return test_check("DMA completes the previous IN block", false);
		if (offset && !c->continuous)
			USB_DMA_THRESHOLD(1) = 0;
		USB_EP_READY_INT_STATUS_LOW = BIT(IN_EP);
		if (!offset || !c->continuous)
			USB_DMA_THRESHOLD(1) = c->threshold;
		start_in(block, length, c->burst);
	}
	if (!usb_dma_wait())
		return test_check("DMA completes the last IN block", false);
	USB_DMA_THRESHOLD(1) = 0;
	bool full = false;
	if (paused) {
		uint32_t count = USB_EP_COUNT(IN_EP - 1);
		full = !(count & GENMASK(10, 0)) && (count & (USB_EP_COUNT_HIGH_FULL << 8)) &&
			!(USB_EP_READY_INT_STATUS_LOW & BIT(IN_EP)) && !(USB_EP_DONE_INT_STATUS_LOW & BIT(IN_EP));
		USB_EP_DATA(READY_SLOT) = 'K';
		USB_EP_CONTROL(READY_SLOT) |= USB_EP_CONTROL_COMMIT;
		USB_EP_CONFIG(READY_SLOT) &= ~USB_EP_CONFIG_NAK;
	}
	if (!test_wait_for_flag(&USB_EP_READY_INT_STATUS_LOW, BIT(IN_EP), USB_TEST_TIMEOUT_MS))
		return test_check("Host drains the IN FIFO", false);
	uint32_t count = USB_EP_COUNT(IN_EP - 1);
	stopwatch_t start = stopwatch_get();
	while ((count & GENMASK(10, 0)) != DMA_FIFO_SIZE || !(count & (USB_EP_COUNT_HIGH_EMPTY << 8))) {
		test_watchdog_serve();
		if (stopwatch_elapsed_ms(start) >= USB_TEST_TIMEOUT_MS)
			return test_check("All IN FIFO space is free", false);
		count = USB_EP_COUNT(IN_EP - 1);
	}
	bool done = USB_EP_DONE_INT_STATUS_LOW & BIT(IN_EP);
	bool changed = (USB_EP_CONFIG(IN_SLOT) & USB_EP_CONFIG_TOGGLE) != toggle;
	USB_DMA_THRESHOLD(1) = USB_DMA_THRESHOLD_IN_BYTES_1;
	start_in(STATUS, sizeof(STATUS), DMA_BURST_1);
	if (!usb_dma_wait())
		return test_check("DMA transfers the status packet", false);
	USB_DMA_THRESHOLD(1) = 0;
	USB_EP_CONTROL(IN_SLOT) |= USB_EP_CONTROL_COMMIT;
	if (!usb_test_wait_host())
		return test_check("Host verifies the data and separate status", false);

	bool status_done = USB_EP_DONE_INT_STATUS_LOW & BIT(IN_EP);
	bool status_toggle = (USB_EP_CONFIG(IN_SLOT) & USB_EP_CONFIG_TOGGLE) != toggle;
	if (paused)
		test_check("DMA terminal count precedes USB completion with the FIFO full", full);
	test_check("Full packets advance the toggle without DONE",
		!done && changed == ((c->length / BULK_SIZE) % 2 != 0));
	return test_check("Host receives a separate 13-byte status and EP3 signals DONE",
		status_done && status_toggle != changed);
}

int main(void) {
	if (!usb_test_connect())
		return 1;
	test_start("USB bulk IN DMA");
	usb_dma_init();
	usb_test_fill(IN_EP, payload, sizeof(payload));
	test_external_burst();
	for (size_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		if (!test_in(&CASES[i]))
			break;
	}
	return test_finish();
}
