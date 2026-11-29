#include "link-usart.h"

#include "dma-tx.h"
#include "tx-queue.h"

#define LINK_USART_FDV_SCALE			512
#define LINK_USART_CHARACTER_BITS		10
#define LINK_USART_RX_RING_SIZE			1024
#define LINK_USART_RX_TRIGGER_LEVEL		4
#define LINK_USART_TX_TRIGGER_LEVEL		1
#define LINK_USART_TX_DMA_TRIGGER_LEVEL	4

static uint32_t link_usart_suspended_baud_rate;
static bool link_usart_is_speed_unconfirmed;
static uint32_t link_usart_previous_bg;
static uint32_t link_usart_previous_fdv;

static uint8_t link_usart_rx_ring[LINK_USART_RX_RING_SIZE];
static uint32_t link_usart_rx_ring_head;
static volatile uint32_t link_usart_rx_ring_size;

static uint32_t link_usart_get_baud_rate(void) {
	uint32_t max_baud_rate = cpu_get_fpi1_freq() >> 4;
	uint32_t divider = USART_BG(USART0) + 1;
	uint32_t fractional_divider = USART_FDV(USART0) == 0 ? LINK_USART_FDV_SCALE : USART_FDV(USART0);
	return (uint64_t) max_baud_rate * fractional_divider / LINK_USART_FDV_SCALE / divider;
}

#if defined(USART0_DMA_TX_REQUEST)
static uint32_t link_usart_tx_dma_size;

void link_usart_continue_tx(void) {
	if (link_usart_tx_dma_size != 0)
		return;

	uint32_t size;
	const uint8_t *data = tx_queue_get_data(&size);
	if (size == 0)
		return;
	link_usart_tx_dma_size = MIN(size, DMA_TX_MAX_SIZE);
	dma_tx_start(data, link_usart_tx_dma_size);
}

static void link_usart_handle_tx_dma_done(void) {
	tx_queue_consume(link_usart_tx_dma_size);
	link_usart_tx_dma_size = 0;
	link_usart_continue_tx();
}

static void link_usart_handle_tx_dma_error(void) {
	link_usart_tx_dma_size = 0;
	tx_queue_reset();
}
#else
void link_usart_continue_tx(void) {
	USART_ICR(USART0) = USART_ICR_TB;
	for (uint32_t free_size = USART_FIFO_SIZE - usart_get_tx_fifo_level(USART0); free_size != 0; free_size--) {
		uint32_t size;
		const uint8_t *data = tx_queue_get_data(&size);
		if (size == 0)
			return;
		USART_TXB(USART0) = *data;
		tx_queue_consume(sizeof(*data));
	}
}
#endif

static void link_usart_drain_rx_fifo(void) {
	do {
		USART_ICR(USART0) = USART_ICR_RX;
		for (uint32_t level = usart_get_rx_fifo_level(USART0); level != 0; level--) {
			uint8_t byte = (uint8_t) USART_RXB(USART0);
			if (link_usart_rx_ring_size == LINK_USART_RX_RING_SIZE)
				continue;
			uint32_t index = (link_usart_rx_ring_head + link_usart_rx_ring_size) % LINK_USART_RX_RING_SIZE;
			link_usart_rx_ring[index] = byte;
			link_usart_rx_ring_size++;
		}
	} while (usart_get_rx_fifo_level(USART0) != 0);
}

static uint32_t link_usart_read_available(uint8_t *bytes, uint32_t size) {
	bool irq_was_disabled = cpu_enable_irq(false);
	link_usart_drain_rx_fifo();
	uint32_t read_size = MIN(size, link_usart_rx_ring_size);
	cpu_enable_irq(!irq_was_disabled);

	for (uint32_t i = 0; i < read_size; i++)
		bytes[i] = link_usart_rx_ring[(link_usart_rx_ring_head + i) % LINK_USART_RX_RING_SIZE];

	cpu_enable_irq(false);
	link_usart_rx_ring_head = (link_usart_rx_ring_head + read_size) % LINK_USART_RX_RING_SIZE;
	link_usart_rx_ring_size -= read_size;
	cpu_enable_irq(!irq_was_disabled);
	return read_size;
}

bool link_usart_read(uint8_t *bytes, uint32_t size, stopwatch_t idle_timeout) {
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

void link_usart_flush(void) {
	while (usart_get_tx_fifo_level(USART0) != 0);
	stopwatch_usleep(LINK_USART_CHARACTER_BITS * 1000000 / link_usart_get_baud_rate() + 1);
}

void link_usart_suspend(void) {
	usart_flush(USART0);
	link_usart_suspended_baud_rate = link_usart_get_baud_rate();
}

void link_usart_resume(void) {
	usart_set_speed(USART0, link_usart_suspended_baud_rate);

	USART_RXFCON(USART0) = USART_RXFCON_RXFEN | (LINK_USART_RX_TRIGGER_LEVEL << USART_RXFCON_RXFITL_SHIFT);
	USART_ICR(USART0) = USART_ICR_RX | USART_ICR_TB;
	irq_set_handler(VIC_USART0_RX_IRQ, link_usart_drain_rx_fifo);
	VIC_CON(VIC_USART0_RX_IRQ) = 1;

#if defined(USART0_DMA_TX_REQUEST)
	USART_TXFCON(USART0) = USART_TXFCON_TXFEN | (LINK_USART_TX_DMA_TRIGGER_LEVEL << USART_TXFCON_TXFITL_SHIFT);
	dma_tx_init(&(dma_tx_config_t) {
		.request = USART0_DMA_TX_REQUEST,
		.request_select = USART0_DMA_TX_SELECT,
		.destination = (uint32_t) &USART_TXB(USART0),
		.destination_bus = USART0_DMA_TX_AHB,
		.handle_done = link_usart_handle_tx_dma_done,
		.handle_error = link_usart_handle_tx_dma_error,
	});
	USART_DMAE(USART0) = USART_DMAE_TX;
	USART_IMSC(USART0) = USART_IMSC_RX;
#else
	USART_TXFCON(USART0) = USART_TXFCON_TXFEN | (LINK_USART_TX_TRIGGER_LEVEL << USART_TXFCON_TXFITL_SHIFT);
	irq_set_handler(VIC_USART0_TBUF_IRQ, link_usart_continue_tx);
	VIC_CON(VIC_USART0_TBUF_IRQ) = 1;
	USART_IMSC(USART0) = USART_IMSC_RX | USART_IMSC_TB;
#endif
}

void link_usart_set_speed(uint32_t baud_rate) {
	link_usart_previous_bg = USART_BG(USART0);
	link_usart_previous_fdv = USART_FDV(USART0);
	usart_set_speed(USART0, baud_rate);
	link_usart_is_speed_unconfirmed = true;
}

void link_usart_confirm_speed(void) {
	link_usart_is_speed_unconfirmed = false;
}

void link_usart_restore_unconfirmed_speed(void) {
	if (!link_usart_is_speed_unconfirmed)
		return;

	USART_BG(USART0) = link_usart_previous_bg;
	USART_FDV(USART0) = link_usart_previous_fdv;
	link_usart_is_speed_unconfirmed = false;
}
