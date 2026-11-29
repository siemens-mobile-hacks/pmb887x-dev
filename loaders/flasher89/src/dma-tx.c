#include "dma-tx.h"

#include <dmac.h>

#include "cache.h"
#include "chip.h"

#define DMA_TX_CHANNEL	1

static dma_tx_config_t dma_tx_config;

static void dma_tx_handle_done(void) {
	DMAC_TC_CLEAR = BIT(DMA_TX_CHANNEL);
	dma_tx_config.handle_done();
}

static void dma_tx_handle_error(void) {
	DMAC_CH_CONFIG(DMA_TX_CHANNEL) = 0;
	DMAC_ERR_CLEAR = BIT(DMA_TX_CHANNEL);
	dma_tx_config.handle_error();
}

void dma_tx_init(const dma_tx_config_t *config) {
	dma_tx_config = *config;

	DMAC_CONFIG = DMAC_CONFIG_ENABLE;
	DMAC_SYNC = 0;
	DMAC_CH_CONFIG(DMA_TX_CHANNEL) = 0;
	DMAC_TC_CLEAR = BIT(DMA_TX_CHANNEL);
	DMAC_ERR_CLEAR = BIT(DMA_TX_CHANNEL);
	if (!chip_is_pmb8875())
		dmac_request_select(config->request, config->request_select);

	irq_set_handler(VIC_DMAC_CH0_IRQ + DMA_TX_CHANNEL, dma_tx_handle_done);
	VIC_CON(VIC_DMAC_CH0_IRQ + DMA_TX_CHANNEL) = 1;
	irq_set_handler(VIC_DMAC_ERR_IRQ, dma_tx_handle_error);
	VIC_CON(VIC_DMAC_ERR_IRQ) = 1;
}

void dma_tx_start(const void *data, uint32_t size) {
	cache_clean_range(data, size);

	DMAC_CH_SRC_ADDR(DMA_TX_CHANNEL) = (uint32_t) data;
	DMAC_CH_DST_ADDR(DMA_TX_CHANNEL) = dma_tx_config.destination;
	DMAC_CH_LLI(DMA_TX_CHANNEL) = 0;
	DMAC_CH_CONTROL(DMA_TX_CHANNEL) = (
		size |
		DMAC_CH_CONTROL_SB_SIZE_SZ_1 | DMAC_CH_CONTROL_DB_SIZE_SZ_1 |
		DMAC_CH_CONTROL_S_WIDTH_BYTE | DMAC_CH_CONTROL_D_WIDTH_BYTE |
		DMAC_CH_CONTROL_S_AHB1 | dma_tx_config.destination_bus |
		DMAC_CH_CONTROL_SI | DMAC_CH_CONTROL_I
	);
	DMAC_CH_CONFIG(DMA_TX_CHANNEL) = (
		(dma_tx_config.request << DMAC_CH_CONFIG_DST_PERIPH_SHIFT) | DMAC_CH_CONFIG_FLOW_CTRL_MEM2PER |
		DMAC_CH_CONFIG_INT_MASK_TC | DMAC_CH_CONFIG_INT_MASK_ERR | DMAC_CH_CONFIG_ENABLE
	);
}
