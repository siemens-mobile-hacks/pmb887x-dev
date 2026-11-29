#pragma once

#include <stdint.h>

#include <pmb887x.h>

#define DMA_TX_MAX_SIZE	DMAC_CH_CONTROL_TRANSFER_SIZE

typedef struct dma_tx_config_t dma_tx_config_t;

struct dma_tx_config_t {
	uint32_t request;
	uint32_t request_select;
	uint32_t destination;
	uint32_t destination_bus;
	void (*handle_done)(void);
	void (*handle_error)(void);
};

void dma_tx_init(const dma_tx_config_t *config);
void dma_tx_start(const void *data, uint32_t size);
