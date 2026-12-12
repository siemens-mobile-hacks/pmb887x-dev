#pragma once

#include <dmac.h>
#include "device.h"

#define DMA_CHANNEL 2
#define DMA_BLOCK_SIZE 2048
#define DMA_FIFO_SIZE 512

enum usb_dma_burst {
	DMA_BURST_1 = DMAC_CH_CONTROL_SB_SIZE_SZ_1 | DMAC_CH_CONTROL_DB_SIZE_SZ_1,
	DMA_BURST_8 = DMAC_CH_CONTROL_SB_SIZE_SZ_8 | DMAC_CH_CONTROL_DB_SIZE_SZ_8,
	DMA_BURST_16 = DMAC_CH_CONTROL_SB_SIZE_SZ_16 | DMAC_CH_CONTROL_DB_SIZE_SZ_16,
};

void usb_dma_init(void);
void usb_dma_start(uint32_t source, uint32_t destination, uint32_t control, uint32_t config);
bool usb_dma_wait(void);
