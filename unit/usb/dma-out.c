#include <string.h>

#include "dma.h"
#include "test.h"

#define OUT_EP 4
#define OUT_SLOT (OUT_EP + 1)
#define PAYLOAD_SIZE (2 * DMA_BLOCK_SIZE + 13)

static const struct dma_out_case {
	uint32_t threshold;
	enum usb_dma_burst burst;
	const char *name;
} CASES[] = {
	{ USB_DMA_THRESHOLD_OUT_BYTES_1, DMA_BURST_1, "SDRAM, threshold 1, burst 1" },
	{ USB_DMA_THRESHOLD_OUT_BYTES_16, DMA_BURST_1, "SDRAM, threshold 16, burst 1" },
	{ USB_DMA_THRESHOLD_OUT_BYTES_8, DMA_BURST_8, "SDRAM, threshold 8, burst 8" },
	{ USB_DMA_THRESHOLD_OUT_BYTES_16, DMA_BURST_16, "SRAM, threshold 16, burst 16" },
};

static uint8_t expected[PAYLOAD_SIZE];
static uint8_t external[PAYLOAD_SIZE] __attribute__((aligned(16)));
static __SRAM_NOINIT uint8_t internal[PAYLOAD_SIZE] __attribute__((aligned(16)));

static bool test_out(const struct dma_out_case *c) {
	test_category(c->name);
	uint8_t *data = c->burst == DMA_BURST_16 ? internal : external;
	memset(data, 0, PAYLOAD_SIZE);
	if (!usb_test_configure(OUT_EP, 0x20, 5))
		return false;
	if (!usb_test_start_transfer(USB_TEST_DMA_OUT, OUT_EP, PAYLOAD_SIZE))
		return test_check("Host starts the OUT transfer", false);
	if (!test_wait_for_flag(&USB_EP_READY_INT_STATUS_LOW, BIT(OUT_EP), USB_TEST_TIMEOUT_MS))
		return test_check("Host fills the FIFO before DMA starts", false);
	uint32_t count = USB_EP_COUNT(OUT_EP - 1);
	bool done = USB_EP_DONE_INT_STATUS_LOW & BIT(OUT_EP);
	uint32_t config = DMAC_CH_CONFIG_FLOW_CTRL_PER2MEM | (USB_DMA_EP4_REQUEST << DMAC_CH_CONFIG_SRC_PERIPH_SHIFT);
	bool threshold_exceeds_burst = c->threshold == USB_DMA_THRESHOLD_OUT_BYTES_16 && c->burst == DMA_BURST_1;
	uint32_t pending = 0;
	uint32_t remaining = 0;
	USB_DMA_THRESHOLD(1) = c->threshold;
	for (size_t offset = 0; offset < PAYLOAD_SIZE; offset += DMA_BLOCK_SIZE) {
		size_t length = MIN(PAYLOAD_SIZE - offset, DMA_BLOCK_SIZE);
		uint32_t control = DMAC_CH_CONTROL_DI | USB_DMA_EP4_AHB | length;
		if (length == DMA_BLOCK_SIZE) {
			control |= c->burst;
		} else {
			USB_DMA_THRESHOLD(1) = USB_DMA_THRESHOLD_OUT_BYTES_1;
		}
		usb_dma_start((uint32_t) &USB_EP_DATA(OUT_SLOT), (uint32_t) (data + offset), control, config);
		if (threshold_exceeds_burst && offset == DMA_BLOCK_SIZE) {
			if (!test_wait_for_flag(&USB_EP_DONE_INT_STATUS_LOW, BIT(OUT_EP), USB_TEST_TIMEOUT_MS)) {
				DMAC_CH_CONFIG(DMA_CHANNEL) = 0;
				USB_DMA_THRESHOLD(1) = 0;
				return test_check("Host sends the short OUT packet", false);
			}
			stopwatch_msleep_wd(1);
			pending = USB_EP_COUNT(OUT_EP - 1) & GENMASK(10, 0);
			remaining = DMAC_CH_CONTROL(DMA_CHANNEL) & DMAC_CH_CONTROL_TRANSFER_SIZE;
			USB_DMA_THRESHOLD(1) = USB_DMA_THRESHOLD_OUT_BYTES_1;
		}
		if (!usb_dma_wait())
			return test_check("OUT DMA completes the block", false);
	}
	USB_DMA_THRESHOLD(1) = 0;
	uint32_t after = USB_EP_COUNT(OUT_EP - 1);
	bool finished = USB_EP_DONE_INT_STATUS_LOW & BIT(OUT_EP);
	USB_EP_DONE_INT_STATUS_LOW = BIT(OUT_EP);
	USB_EP_READY_INT_STATUS_LOW = BIT(OUT_EP);
	USB_EP_CONFIG(OUT_SLOT) &= ~(USB_EP_CONFIG_ZLP | USB_EP_CONFIG_NAK);
	USB_EP_CONTROL(OUT_SLOT) |= USB_EP_CONTROL_ARM;
	if (!usb_test_wait_host())
		return test_check("EP4 receives a separate packet after rearming", false);
	if (threshold_exceeds_burst)
		test_check("Threshold 16 stops single transfers with two block bytes and the tail pending",
			pending == 15 && remaining == 2);
	test_check("A full FIFO pauses OUT without completing the transfer",
		(count & GENMASK(10, 0)) == DMA_FIFO_SIZE && (count & (USB_EP_COUNT_HIGH_FULL << 8)) && !done);
	test_check("The short packet signals DONE and DMA drains the FIFO",
		finished && (after & (USB_EP_COUNT_HIGH_EMPTY << 8)));
	return test_eq_memory("OUT DMA preserves both blocks and the 13-byte tail", expected, data, PAYLOAD_SIZE);
}

int main(void) {
	if (!usb_test_connect())
		return 1;
	test_start("USB bulk OUT DMA");
	usb_dma_init();
	usb_test_fill(OUT_EP, expected, sizeof(expected));
	for (size_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		if (!test_out(&CASES[i]))
			break;
	}
	return test_finish();
}
