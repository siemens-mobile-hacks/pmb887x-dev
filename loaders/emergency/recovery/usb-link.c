#include "usb-link.h"

#include <dmac.h>
#include <pmb887x.h>
#include <usb-cdc-acm.h>

#include "cache.h"

#define USB_DMA_CHANNEL 2
#define USB_TRANSFER_MS 2000
#define USB_ENUMERATION_MS 10000
#define IN_SLOT (CDC_DATA_IN_EP + 1)
#define OUT_SLOT (CDC_DATA_OUT_EP + 1)

_Static_assert(CDC_DATA_IN_EP == 3 && CDC_DATA_OUT_EP == 4, "USB DMA routing");

enum dma_state {
	DMA_PENDING,
	DMA_COMPLETE,
	DMA_ERROR,
};

static volatile enum dma_state dma_status;
volatile bool usb_link_configured;
volatile bool usb_link_dtr;
static volatile uint32_t generation;
static uint32_t session;
static bool stalled;
static bool in_active;
static uint32_t send_size;
static stopwatch_t dma_start;
static void (*animate_transfer)(void);

static void usb_handle_irq(void) {
	struct usb_cdc_status status = usb_cdc_poll();
	usb_link_configured = status.configured;
	usb_link_dtr = status.dtr;
	if (generation != status.generation) {
		generation = status.generation;
		DMAC_CH_CONFIG(USB_DMA_CHANNEL) = 0;
		USB_DMA_THRESHOLD(1) = 0;
		USB_EP_CONTROL(IN_SLOT) |= USB_EP_CONTROL_FLUSH;
		USB_EP_CONTROL(OUT_SLOT) |= USB_EP_CONTROL_FLUSH;
		dma_status = DMA_ERROR;
	}
}

static void usb_dma_complete(void) {
	DMAC_TC_CLEAR = BIT(USB_DMA_CHANNEL);
	dma_status = DMA_COMPLETE;
}

static void usb_dma_error(void) {
	if (!(DMAC_ERR_STATUS & BIT(USB_DMA_CHANNEL)))
		return;
	DMAC_CH_CONFIG(USB_DMA_CHANNEL) = 0;
	DMAC_ERR_CLEAR = BIT(USB_DMA_CHANNEL);
	dma_status = DMA_ERROR;
}

static bool usb_link_lock_session(void) {
	cpu_enable_irq(false);
	if (usb_link_configured && session == generation)
		return true;
	cpu_enable_irq(true);
	return false;
}

static void usb_dma_start(uint32_t control, uint32_t config) {
	dma_start = stopwatch_get();
	DMAC_TC_CLEAR = BIT(USB_DMA_CHANNEL);
	DMAC_ERR_CLEAR = BIT(USB_DMA_CHANNEL);
	DMAC_CH_LLI(USB_DMA_CHANNEL) = 0;
	DMAC_CH_CONTROL(USB_DMA_CHANNEL) = control | DMAC_CH_CONTROL_I;
	dma_status = DMA_PENDING;
	DMAC_CH_CONFIG(USB_DMA_CHANNEL) = config | DMAC_CH_CONFIG_INT_MASK_TC |
		DMAC_CH_CONFIG_INT_MASK_ERR | DMAC_CH_CONFIG_ENABLE;
}

static bool usb_dma_wait(void) {
	if (animate_transfer)
		animate_transfer();
	while (dma_status == DMA_PENDING && usb_link_configured && stopwatch_elapsed_ms(dma_start) < USB_TRANSFER_MS) {
		cpu_enable_irq(false);
		if (dma_status == DMA_PENDING)
			__asm__ volatile("mcr p15, 0, %0, c7, c0, 4" :: "r"(0) : "memory");
		cpu_enable_irq(true);
	}
	DMAC_CH_CONFIG(USB_DMA_CHANNEL) = 0;
	USB_DMA_THRESHOLD(1) = 0;
	return dma_status == DMA_COMPLETE && usb_link_configured && session == generation;
}

bool usb_link_receive(void *data, uint32_t size) {
	uint8_t *bytes = data;
	cache_flush_range(bytes, size);
	uint32_t config = DMAC_CH_CONFIG_FLOW_CTRL_PER2MEM | (USB_DMA_EP4_REQUEST << DMAC_CH_CONFIG_SRC_PERIPH_SHIFT);
	while (size) {
		uint32_t count = MIN(size, USB_DMA_CHUNK);
		uint32_t control = DMAC_CH_CONTROL_DI | USB_DMA_EP4_AHB | count;
		if (!usb_link_lock_session())
			return false;
		USB_DMA_THRESHOLD(1) = USB_DMA_THRESHOLD_OUT_BYTES_1;
		DMAC_CH_SRC_ADDR(USB_DMA_CHANNEL) = (uint32_t) &USB_EP_DATA(OUT_SLOT);
		DMAC_CH_DST_ADDR(USB_DMA_CHANNEL) = (uint32_t) bytes;
		usb_dma_start(control, config);
		cpu_enable_irq(true);
		if (!usb_dma_wait())
			return false;
		bytes += count;
		size -= count;
	}

	if (!usb_link_lock_session())
		return false;
	USB_EP_DONE_INT_STATUS_LOW = BIT(CDC_DATA_OUT_EP);
	USB_EP_READY_INT_STATUS_LOW = BIT(CDC_DATA_OUT_EP);
	USB_EP_CONFIG(OUT_SLOT) &= ~(USB_EP_CONFIG_ZLP | USB_EP_CONFIG_NAK);
	USB_EP_CONTROL(OUT_SLOT) |= USB_EP_CONTROL_ARM;
	cpu_enable_irq(true);
	return true;
}

bool usb_link_start_send(const void *data, uint32_t size) {
	if (size > USB_DMA_CHUNK)
		return false;
	if (size)
		cache_clean_range(data, size);
	if (!usb_link_lock_session())
		return false;
	send_size = size;
	if (!in_active) {
		USB_EP_DONE_INT_STATUS_LOW = BIT(CDC_DATA_IN_EP);
		USB_EP_CONTROL(IN_SLOT) &= ~USB_EP_CONTROL_COMMIT;
		uint32_t config = USB_EP_CONFIG(IN_SLOT);
		if (config & (USB_EP_CONFIG_ZLP | USB_EP_CONFIG_NAK))
			USB_EP_CONFIG(IN_SLOT) = config & ~(USB_EP_CONFIG_ZLP | USB_EP_CONFIG_NAK);
		in_active = true;
	}
	if (size) {
		USB_EP_READY_INT_STATUS_LOW = BIT(CDC_DATA_IN_EP);
		USB_DMA_THRESHOLD(1) = USB_DMA_THRESHOLD_IN_BYTES_1;
		DMAC_CH_SRC_ADDR(USB_DMA_CHANNEL) = (uint32_t) data;
		DMAC_CH_DST_ADDR(USB_DMA_CHANNEL) = (uint32_t) &USB_EP_DATA(IN_SLOT);
		usb_dma_start(DMAC_CH_CONTROL_SI | USB_DMA_EP3_AHB | size,
			DMAC_CH_CONFIG_FLOW_CTRL_MEM2PER | (USB_DMA_EP3_REQUEST << DMAC_CH_CONFIG_DST_PERIPH_SHIFT));
	}
	cpu_enable_irq(true);
	return true;
}

bool usb_link_wait_send(bool finish) {
	uint32_t size = send_size;
	if (size && !usb_dma_wait())
		return false;
	if (!finish)
		return true;
	bool short_packet = size == 0 || size % CDC_DATA_SIZE != 0;
	if (short_packet) {
		if (!usb_link_lock_session())
			return false;
		if (!size)
			USB_EP_CONFIG(IN_SLOT) |= USB_EP_CONFIG_ZLP;
		USB_EP_CONTROL(IN_SLOT) |= USB_EP_CONTROL_COMMIT;
		cpu_enable_irq(true);
	}

	stopwatch_t start = stopwatch_get();
	while (usb_link_configured && session == generation && stopwatch_elapsed_ms(start) < USB_TRANSFER_MS) {
		if (short_packet) {
			if (USB_EP_DONE_INT_STATUS_LOW & BIT(CDC_DATA_IN_EP)) {
				in_active = false;
				return true;
			}
		} else if (USB_EP_READY_INT_STATUS_LOW & BIT(CDC_DATA_IN_EP)) {
			uint32_t count = USB_EP_COUNT(CDC_DATA_IN_EP - 1);
			if ((count & GENMASK(10, 0)) == CDC_FIFO_SIZE && (count & (USB_EP_COUNT_HIGH_EMPTY << 8)))
				return true;
		}
	}
	return false;
}

bool usb_link_send(const void *data, uint32_t size) {
	const uint8_t *bytes = data;
	do {
		uint32_t count = MIN(size, USB_DMA_CHUNK);
		if (!usb_link_start_send(bytes, count) || !usb_link_wait_send(count == size))
			return false;
		bytes += count;
		size -= count;
	} while (size);
	return true;
}

bool usb_link_start(uint8_t luns, void (*animate)(void)) {
	usb_link_configured = false;
	DMAC_CONFIG = DMAC_CONFIG_ENABLE;
	dmac_request_select(USB_DMA_EP3_REQUEST, USB_DMA_EP3_SELECT);
	dmac_request_select(USB_DMA_EP4_REQUEST, USB_DMA_EP4_SELECT);
	irq_set_handler(VIC_DMAC_CH0_IRQ + USB_DMA_CHANNEL, usb_dma_complete);
	irq_set_handler(VIC_DMAC_ERR_IRQ, usb_dma_error);
	irq_set_handler(VIC_USB_IRQ, usb_handle_irq);
	VIC_CON(VIC_DMAC_CH0_IRQ + USB_DMA_CHANNEL) = 1;
	VIC_CON(VIC_DMAC_ERR_IRQ) = 1;
	if (!(luns ? usb_msc_start(luns - 1) : usb_cdc_start()))
		return false;
	VIC_CON(VIC_USB_IRQ) = 1;
	stopwatch_t start = stopwatch_get();
	while (!usb_link_configured && stopwatch_elapsed_ms(start) < USB_ENUMERATION_MS) {
		if (animate)
			animate();
	}
	animate_transfer = animate;
	session = generation;
	in_active = false;
	stalled = false;
	return usb_link_configured;
}

void usb_link_stop(void) {
	VIC_CON(VIC_USB_IRQ) = 0;
	VIC_CON(VIC_DMAC_CH0_IRQ + USB_DMA_CHANNEL) = 0;
	VIC_CON(VIC_DMAC_ERR_IRQ) = 0;
	DMAC_CH_CONFIG(USB_DMA_CHANNEL) = 0;
	USB_DMA_THRESHOLD(1) = 0;
	USB_GLOBAL_INT_ENABLE = 0;
	USB_CFG = 0;
	usb_link_configured = false;
	usb_link_dtr = false;
	animate_transfer = NULL;
	usb_cdc_set_status(NULL, 0);
}

bool usb_link_poll_reset(void) {
	if (session == generation)
		return false;
	session = generation;
	in_active = false;
	stalled = false;
	return true;
}

bool usb_link_has_packet(uint32_t *size) {
	if (!usb_link_configured || session != generation)
		return false;
	if (stalled || ((USB_EP_CONFIG(IN_SLOT) | USB_EP_CONFIG(OUT_SLOT)) & USB_EP_CONFIG_STALL))
		return false;
	uint32_t count = USB_EP_COUNT(CDC_DATA_OUT_EP - 1) & GENMASK(10, 0);
	if (!count && !(USB_EP_CONFIG(OUT_SLOT) & USB_EP_CONFIG_ZLP))
		return false;
	*size = count;
	return true;
}

void usb_link_stall(void) {
	if (!usb_link_lock_session())
		return;
	stalled = true;
	USB_EP_CONFIG(IN_SLOT) |= USB_EP_CONFIG_STALL;
	USB_EP_CONFIG(OUT_SLOT) |= USB_EP_CONFIG_STALL;
	cpu_enable_irq(true);
}
