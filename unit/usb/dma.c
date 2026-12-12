#include "dma.h"
#include "test.h"

static volatile bool complete;

static void usb_dma_complete(void) {
	DMAC_TC_CLEAR = BIT(DMA_CHANNEL);
	complete = true;
}

void usb_dma_init(void) {
	SCU_RST_REQ |= SCU_RST_REQ_DMA1;
	SCU_RST_REQ &= ~SCU_RST_REQ_DMA1;
	DMAC_CONFIG = DMAC_CONFIG_ENABLE;
	dmac_request_select(USB_DMA_EP3_REQUEST, USB_DMA_EP3_SELECT);
	dmac_request_select(USB_DMA_EP4_REQUEST, USB_DMA_EP4_SELECT);
	irq_set_handler(VIC_DMAC_CH0_IRQ + DMA_CHANNEL, usb_dma_complete);
	VIC_CON(VIC_DMAC_CH0_IRQ + DMA_CHANNEL) = 1;
	cpu_enable_irq(true);
}

void usb_dma_start(uint32_t source, uint32_t destination, uint32_t control, uint32_t config) {
	complete = false;
	DMAC_CH_SRC_ADDR(DMA_CHANNEL) = source;
	DMAC_CH_DST_ADDR(DMA_CHANNEL) = destination;
	DMAC_CH_CONTROL(DMA_CHANNEL) = control | DMAC_CH_CONTROL_I;
	DMAC_CH_CONFIG(DMA_CHANNEL) = config | DMAC_CH_CONFIG_INT_MASK_TC | DMAC_CH_CONFIG_ENABLE;
}

bool usb_dma_wait(void) {
	stopwatch_t start = stopwatch_get();
	while (!complete) {
		test_watchdog_serve();
		if ((DMAC_RAW_ERR_STATUS & BIT(DMA_CHANNEL)) || stopwatch_elapsed_ms(start) >= USB_TEST_TIMEOUT_MS) {
			DMAC_CH_CONFIG(DMA_CHANNEL) = 0;
			USB_DMA_THRESHOLD(1) = 0;
			return false;
		}
	}
	DMAC_CH_CONFIG(DMA_CHANNEL) = 0;
	return true;
}
