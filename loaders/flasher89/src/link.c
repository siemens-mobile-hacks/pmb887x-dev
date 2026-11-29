#include "link.h"

#include <string.h>

#include <dmac.h>
#include <pmb887x.h>
#include <usb.h>

#include "cache.h"

#define LINK_FDV_SCALE				512
#define LINK_USB_MAX_PACKET_SIZE	64
#define LINK_RX_RING_SIZE			1024
#define LINK_RX_TRIGGER_LEVEL		4
#define LINK_TX_TRIGGER_LEVEL		1
#define LINK_TX_DMA_TRIGGER_LEVEL	4
#define LINK_TX_DMA_CHANNEL			1
#define LINK_TX_MAX_SEGMENTS		4
#define LINK_CHARACTER_BITS			10

enum link_usb_endpoint {
	LINK_USB_IN_ENDPOINT = 3,
	LINK_USB_OUT_ENDPOINT = 4,
};

enum link_usb_slot {
	LINK_USB_IN_SLOT = 4,
	LINK_USB_OUT_SLOT = 5,
};

typedef struct link_tx_segment_t link_tx_segment_t;

struct link_tx_segment_t {
	const uint8_t *data;
	uint32_t size;
};

static bool link_is_usb;

static uint32_t link_suspended_baud_rate;
static bool link_is_speed_unconfirmed;
static uint32_t link_previous_bg;
static uint32_t link_previous_fdv;

static link_tx_segment_t link_tx_segments[LINK_TX_MAX_SEGMENTS];
static uint32_t link_tx_first_segment;
static volatile uint32_t link_tx_segment_count;
static uint32_t link_tx_segment_offset;
static uint8_t link_rx_ring[LINK_RX_RING_SIZE];
static uint32_t link_rx_ring_head;
static volatile uint32_t link_rx_ring_size;

static uint8_t link_usb_packet[LINK_USB_MAX_PACKET_SIZE];
static uint32_t link_usb_packet_size;
static uint32_t link_usb_packet_offset;
static bool link_usb_is_in_packet_pending;

static uint32_t link_usb_slot_get_byte_count(uint32_t slot) {
	return USB_EP_COUNT_LOW(slot) | ((USB_EP_COUNT_HIGH(slot) & USB_EP_COUNT_HIGH_VALUE) << 8);
}

static bool link_usb_has_out_packet(void) {
	uint32_t endpoint_mask = BIT(LINK_USB_OUT_ENDPOINT);
	return ((USB_EP_READY_INT_STATUS_LOW | USB_EP_DONE_INT_STATUS_LOW) & endpoint_mask) != 0 ||
		link_usb_slot_get_byte_count(LINK_USB_OUT_SLOT) != 0;
}

static void link_usb_receive_out_packet(void) {
	uint32_t endpoint_mask = BIT(LINK_USB_OUT_ENDPOINT);
	uint32_t size = 0;
	if ((USB_EP_CONFIG(LINK_USB_OUT_SLOT) & USB_EP_CONFIG_ZLP) == 0)
		size = link_usb_slot_get_byte_count(LINK_USB_OUT_SLOT);
	for (uint32_t i = 0; i < size; i++) {
		uint8_t byte = USB_EP_DATA(LINK_USB_OUT_SLOT);
		if (i < sizeof(link_usb_packet))
			link_usb_packet[i] = byte;
	}
	link_usb_packet_size = MIN(size, sizeof(link_usb_packet));
	link_usb_packet_offset = 0;

	USB_EP_READY_INT_STATUS_LOW = endpoint_mask;
	USB_EP_DONE_INT_STATUS_LOW = endpoint_mask;
	USB_EP_CONFIG(LINK_USB_OUT_SLOT) &= ~(USB_EP_CONFIG_ZLP | USB_EP_CONFIG_NAK | USB_EP_CONFIG_STALL);
	USB_EP_CONTROL(LINK_USB_OUT_SLOT) &= ~USB_EP_CONTROL_COMMIT;
	USB_EP_CONTROL(LINK_USB_OUT_SLOT) |= USB_EP_CONTROL_FLUSH | USB_EP_CONTROL_ARM;
}

static void link_usb_wait_in_packet(void) {
	if (!link_usb_is_in_packet_pending)
		return;
	while ((USB_EP_DONE_INT_STATUS_LOW & BIT(LINK_USB_IN_ENDPOINT)) == 0);
	link_usb_is_in_packet_pending = false;
}

static void link_usb_send_in_packet(const uint8_t *data, uint32_t size) {
	uint32_t endpoint_mask = BIT(LINK_USB_IN_ENDPOINT);

	link_usb_wait_in_packet();
	USB_EP_READY_INT_STATUS_LOW = endpoint_mask;
	USB_EP_DONE_INT_STATUS_LOW = endpoint_mask;
	USB_EP_CONTROL(LINK_USB_IN_SLOT) &= ~USB_EP_CONTROL_COMMIT;
	for (uint32_t i = 0; i < size; i++)
		USB_EP_DATA(LINK_USB_IN_SLOT) = data[i];
	USB_EP_CONTROL(LINK_USB_IN_SLOT) |= USB_EP_CONTROL_COMMIT;
	USB_EP_CONFIG(LINK_USB_IN_SLOT) &= ~(USB_EP_CONFIG_ZLP | USB_EP_CONFIG_NAK | USB_EP_CONFIG_STALL);
	link_usb_is_in_packet_pending = true;
}

static bool link_usb_read(uint8_t *bytes, uint32_t size, stopwatch_t idle_timeout) {
	uint32_t offset = 0;
	stopwatch_t idle_start = stopwatch_get();

	while (offset < size) {
		if (link_usb_packet_offset == link_usb_packet_size) {
			if (!link_usb_has_out_packet()) {
				if (stopwatch_elapsed(idle_start) >= idle_timeout)
					return false;
				continue;
			}
			link_usb_receive_out_packet();
			idle_start = stopwatch_get();
		}

		uint32_t part_size = MIN(size - offset, link_usb_packet_size - link_usb_packet_offset);
		memcpy(bytes + offset, link_usb_packet + link_usb_packet_offset, part_size);
		link_usb_packet_offset += part_size;
		offset += part_size;
	}
	return true;
}

static void link_usb_write(const uint8_t *bytes, uint32_t size) {
	uint32_t max_packet_size = USB_EP_MAX_PACKET_LOW(LINK_USB_IN_ENDPOINT) |
		((USB_EP_MAX_PACKET_HIGH(LINK_USB_IN_ENDPOINT) & USB_EP_MAX_PACKET_HIGH_VALUE) << 8);

	for (uint32_t offset = 0; offset < size; offset += max_packet_size)
		link_usb_send_in_packet(bytes + offset, MIN(size - offset, max_packet_size));
}

static uint32_t link_usart_get_baud_rate(void) {
	uint32_t max_baud_rate = cpu_get_fpi1_freq() >> 4;
	uint32_t divider = USART_BG(USART0) + 1;
	uint32_t fractional_divider = USART_FDV(USART0) == 0 ? LINK_FDV_SCALE : USART_FDV(USART0);
	return (uint64_t) max_baud_rate * fractional_divider / LINK_FDV_SCALE / divider;
}

#if defined(USART0_DMA_TX_REQUEST)
static uint32_t link_tx_dma_size;

static void link_usart_start_tx_dma(void) {
	if (link_tx_dma_size != 0 || link_tx_segment_count == 0)
		return;

	const link_tx_segment_t *segment = &link_tx_segments[link_tx_first_segment];
	link_tx_dma_size = MIN(segment->size - link_tx_segment_offset, DMAC_CH_CONTROL_TRANSFER_SIZE);
	DMAC_CH_SRC_ADDR(LINK_TX_DMA_CHANNEL) = (uint32_t) segment->data + link_tx_segment_offset;
	DMAC_CH_DST_ADDR(LINK_TX_DMA_CHANNEL) = (uint32_t) &USART_TXB(USART0);
	DMAC_CH_LLI(LINK_TX_DMA_CHANNEL) = 0;
	DMAC_CH_CONTROL(LINK_TX_DMA_CHANNEL) = (
		link_tx_dma_size |
		DMAC_CH_CONTROL_SB_SIZE_SZ_1 | DMAC_CH_CONTROL_DB_SIZE_SZ_1 |
		DMAC_CH_CONTROL_S_WIDTH_BYTE | DMAC_CH_CONTROL_D_WIDTH_BYTE |
		DMAC_CH_CONTROL_S_AHB1 | USART0_DMA_TX_AHB |
		DMAC_CH_CONTROL_SI | DMAC_CH_CONTROL_I
	);
	DMAC_CH_CONFIG(LINK_TX_DMA_CHANNEL) = (
		(USART0_DMA_TX_REQUEST << DMAC_CH_CONFIG_DST_PERIPH_SHIFT) | DMAC_CH_CONFIG_FLOW_CTRL_MEM2PER |
		DMAC_CH_CONFIG_INT_MASK_TC | DMAC_CH_CONFIG_INT_MASK_ERR | DMAC_CH_CONFIG_ENABLE
	);
}

static void link_usart_handle_tx_dma_done(void) {
	DMAC_TC_CLEAR = BIT(LINK_TX_DMA_CHANNEL);
	link_tx_segment_offset += link_tx_dma_size;
	link_tx_dma_size = 0;
	if (link_tx_segment_offset == link_tx_segments[link_tx_first_segment].size) {
		link_tx_segment_offset = 0;
		link_tx_first_segment = (link_tx_first_segment + 1) % LINK_TX_MAX_SEGMENTS;
		link_tx_segment_count--;
	}
	link_usart_start_tx_dma();
}

static void link_usart_handle_tx_dma_error(void) {
	DMAC_CH_CONFIG(LINK_TX_DMA_CHANNEL) = 0;
	DMAC_ERR_CLEAR = BIT(LINK_TX_DMA_CHANNEL);
	link_tx_dma_size = 0;
	link_tx_segment_offset = 0;
	link_tx_segment_count = 0;
}
#else
static void link_usart_fill_tx_fifo(void) {
	USART_ICR(USART0) = USART_ICR_TB;
	uint32_t free_size = USART_FIFO_SIZE - usart_get_tx_fifo_level(USART0);
	while (free_size != 0 && link_tx_segment_count != 0) {
		const link_tx_segment_t *segment = &link_tx_segments[link_tx_first_segment];
		USART_TXB(USART0) = segment->data[link_tx_segment_offset++];
		free_size--;
		if (link_tx_segment_offset == segment->size) {
			link_tx_segment_offset = 0;
			link_tx_first_segment = (link_tx_first_segment + 1) % LINK_TX_MAX_SEGMENTS;
			link_tx_segment_count--;
		}
	}
}
#endif

static void link_usart_drain_rx_fifo(void) {
	do {
		USART_ICR(USART0) = USART_ICR_RX;
		for (uint32_t level = usart_get_rx_fifo_level(USART0); level != 0; level--) {
			uint8_t byte = (uint8_t) USART_RXB(USART0);
			if (link_rx_ring_size == LINK_RX_RING_SIZE)
				continue;
			link_rx_ring[(link_rx_ring_head + link_rx_ring_size) % LINK_RX_RING_SIZE] = byte;
			link_rx_ring_size++;
		}
	} while (usart_get_rx_fifo_level(USART0) != 0);
}

static void link_usart_enqueue(const void *data, uint32_t size) {
	if (size == 0)
		return;
	while (link_tx_segment_count == LINK_TX_MAX_SEGMENTS);

#if defined(USART0_DMA_TX_REQUEST)
	cache_clean_range(data, size);
#endif

	bool irq_was_disabled = cpu_enable_irq(false);
	uint32_t index = (link_tx_first_segment + link_tx_segment_count) % LINK_TX_MAX_SEGMENTS;
	link_tx_segments[index] = (link_tx_segment_t) { .data = data, .size = size };
	link_tx_segment_count++;
#if defined(USART0_DMA_TX_REQUEST)
	link_usart_start_tx_dma();
#else
	link_usart_fill_tx_fifo();
#endif
	cpu_enable_irq(!irq_was_disabled);
}

static void link_usart_flush(void) {
	while (link_tx_segment_count != 0);
	while (usart_get_tx_fifo_level(USART0) != 0);
	stopwatch_usleep(LINK_CHARACTER_BITS * 1000000 / link_usart_get_baud_rate() + 1);
}

static uint32_t link_usart_read_available(uint8_t *bytes, uint32_t size) {
	bool irq_was_disabled = cpu_enable_irq(false);
	link_usart_drain_rx_fifo();
	uint32_t read_size = MIN(size, link_rx_ring_size);
	cpu_enable_irq(!irq_was_disabled);

	for (uint32_t i = 0; i < read_size; i++)
		bytes[i] = link_rx_ring[(link_rx_ring_head + i) % LINK_RX_RING_SIZE];

	cpu_enable_irq(false);
	link_rx_ring_head = (link_rx_ring_head + read_size) % LINK_RX_RING_SIZE;
	link_rx_ring_size -= read_size;
	cpu_enable_irq(!irq_was_disabled);
	return read_size;
}

static bool link_usart_read(uint8_t *bytes, uint32_t size, stopwatch_t idle_timeout) {
	uint32_t offset = 0;
	stopwatch_t idle_start = stopwatch_get();

	while (offset < size) {
		uint32_t read_size = link_usart_read_available(bytes + offset, size - offset);
		if (read_size == 0) {
			if (stopwatch_elapsed(idle_start) >= idle_timeout)
				return false;
			continue;
		}

		offset += read_size;
		idle_start = stopwatch_get();
	}
	return true;
}

static void link_usart_start_interrupts(void) {
	USART_RXFCON(USART0) = USART_RXFCON_RXFEN | (LINK_RX_TRIGGER_LEVEL << USART_RXFCON_RXFITL_SHIFT);
	USART_ICR(USART0) = USART_ICR_RX | USART_ICR_TB;
	irq_set_handler(VIC_USART0_RX_IRQ, link_usart_drain_rx_fifo);
	VIC_CON(VIC_USART0_RX_IRQ) = 1;

#if defined(USART0_DMA_TX_REQUEST)
	USART_TXFCON(USART0) = USART_TXFCON_TXFEN | (LINK_TX_DMA_TRIGGER_LEVEL << USART_TXFCON_TXFITL_SHIFT);
	DMAC_CONFIG = DMAC_CONFIG_ENABLE;
	DMAC_SYNC = 0;
	DMAC_CH_CONFIG(LINK_TX_DMA_CHANNEL) = 0;
	DMAC_TC_CLEAR = BIT(LINK_TX_DMA_CHANNEL);
	DMAC_ERR_CLEAR = BIT(LINK_TX_DMA_CHANNEL);
	dmac_request_select(USART0_DMA_TX_REQUEST, USART0_DMA_TX_SELECT);
	irq_set_handler(VIC_DMAC_CH0_IRQ + LINK_TX_DMA_CHANNEL, link_usart_handle_tx_dma_done);
	VIC_CON(VIC_DMAC_CH0_IRQ + LINK_TX_DMA_CHANNEL) = 1;
	irq_set_handler(VIC_DMAC_ERR_IRQ, link_usart_handle_tx_dma_error);
	VIC_CON(VIC_DMAC_ERR_IRQ) = 1;
	USART_DMAE(USART0) = USART_DMAE_TX;
	USART_IMSC(USART0) = USART_IMSC_RX;
#else
	USART_TXFCON(USART0) = USART_TXFCON_TXFEN | (LINK_TX_TRIGGER_LEVEL << USART_TXFCON_TXFITL_SHIFT);
	irq_set_handler(VIC_USART0_TBUF_IRQ, link_usart_fill_tx_fifo);
	VIC_CON(VIC_USART0_TBUF_IRQ) = 1;
	USART_IMSC(USART0) = USART_IMSC_RX | USART_IMSC_TB;
#endif
}

void link_init(void) {
	link_is_usb = usb_is_configured();
}

void link_suspend(void) {
	if (link_is_usb)
		return;

	usart_flush(USART0);
	link_suspended_baud_rate = link_usart_get_baud_rate();
}

void link_resume(void) {
	if (link_is_usb) {
		USB_GLOBAL_INT_ENABLE = 0;
	} else {
		usart_set_speed(USART0, link_suspended_baud_rate);
		link_usart_start_interrupts();
	}
}

bool link_read(void *data, uint32_t size, uint32_t idle_timeout_ms) {
	stopwatch_t idle_timeout = (stopwatch_t) idle_timeout_ms * stopwatch_ticks_per_ms();
	if (link_is_usb)
		return link_usb_read(data, size, idle_timeout);
	return link_usart_read(data, size, idle_timeout);
}

void link_write(const void *data, uint32_t size) {
	link_write_async(data, size);
	if (!link_is_usb)
		while (link_tx_segment_count != 0);
}

void link_write_async(const void *data, uint32_t size) {
	if (link_is_usb) {
		link_usb_write(data, size);
	} else {
		link_usart_enqueue(data, size);
	}
}

void link_flush(void) {
	if (link_is_usb) {
		link_usb_wait_in_packet();
	} else {
		link_usart_flush();
	}
}

void link_set_speed(uint32_t baud_rate) {
	if (link_is_usb)
		return;

	link_usart_flush();
	link_previous_bg = USART_BG(USART0);
	link_previous_fdv = USART_FDV(USART0);
	usart_set_speed(USART0, baud_rate);
	link_is_speed_unconfirmed = true;
}

void link_confirm_speed(void) {
	link_is_speed_unconfirmed = false;
}

void link_restore_unconfirmed_speed(void) {
	if (!link_is_speed_unconfirmed)
		return;

	link_usart_flush();
	USART_BG(USART0) = link_previous_bg;
	USART_FDV(USART0) = link_previous_fdv;
	link_is_speed_unconfirmed = false;
}
