#include <dmac.h>

#include "cache.h"
#include "sd-transport.h"

#define SD_DMA_CHANNEL	1

static volatile bool sd_dma_is_done;
static volatile uint32_t sd_dma_status;
static bool sd_dma_is_configured;

static void sd_dma_handle_data_end(void) {
	sd_dma_status = MCI_STATUS;
	MCI_MASK0 = 0;
	sd_dma_is_done = true;
}

static void __attribute__((target("arm"))) sd_dma_wait_for_interrupt(void) {
	__asm__ volatile("mcr p15, 0, %0, c7, c0, 4" :: "r"(0) : "memory");
}

static void sd_dma_configure(void) {
	DMAC_CONFIG = DMAC_CONFIG_ENABLE;
	irq_set_handler(VIC_MCI_INTR0_IRQ, sd_dma_handle_data_end);
	VIC_CON(VIC_MCI_INTR0_IRQ) = 1;
	sd_dma_is_configured = true;
}

uint32_t sd_transport_start(uint32_t *words, uint32_t total_words, bool is_write) {
	if (!sd_dma_is_configured)
		sd_dma_configure();

	DMAC_CH_CONFIG(SD_DMA_CHANNEL) = 0;
	DMAC_TC_CLEAR = BIT(SD_DMA_CHANNEL);
	DMAC_ERR_CLEAR = BIT(SD_DMA_CHANNEL);
	DMAC_CH_LLI(SD_DMA_CHANNEL) = 0;
	uint32_t control = total_words | DMAC_CH_CONTROL_SB_SIZE_SZ_8 | DMAC_CH_CONTROL_DB_SIZE_SZ_8 |
		DMAC_CH_CONTROL_S_WIDTH_DWORD | DMAC_CH_CONTROL_D_WIDTH_DWORD | DMAC_CH_CONTROL_I;
	if (is_write) {
		cache_clean_range(words, total_words * 4);
		dmac_request_select(MCI_DMA_TX_REQUEST, MCI_DMA_TX_SELECT);
		DMAC_CH_SRC_ADDR(SD_DMA_CHANNEL) = (uint32_t) words;
		DMAC_CH_DST_ADDR(SD_DMA_CHANNEL) = (uint32_t) &MCI_FIFO(0);
		DMAC_CH_CONTROL(SD_DMA_CHANNEL) = control | DMAC_CH_CONTROL_S_AHB1 | MCI_DMA_TX_AHB | DMAC_CH_CONTROL_SI;
		DMAC_CH_CONFIG(SD_DMA_CHANNEL) = (MCI_DMA_TX_REQUEST << DMAC_CH_CONFIG_DST_PERIPH_SHIFT) |
			DMAC_CH_CONFIG_FLOW_CTRL_MEM2PER_PER | DMAC_CH_CONFIG_ENABLE;
	} else {
		cache_flush_range(words, total_words * 4);
		dmac_request_select(MCI_DMA_RX_REQUEST, MCI_DMA_RX_SELECT);
		DMAC_CH_SRC_ADDR(SD_DMA_CHANNEL) = (uint32_t) &MCI_FIFO(0);
		DMAC_CH_DST_ADDR(SD_DMA_CHANNEL) = (uint32_t) words;
		DMAC_CH_CONTROL(SD_DMA_CHANNEL) = control | MCI_DMA_RX_AHB | DMAC_CH_CONTROL_D_AHB1 | DMAC_CH_CONTROL_DI;
		DMAC_CH_CONFIG(SD_DMA_CHANNEL) = (MCI_DMA_RX_REQUEST << DMAC_CH_CONFIG_SRC_PERIPH_SHIFT) |
			DMAC_CH_CONFIG_FLOW_CTRL_PER2MEM_PER | DMAC_CH_CONFIG_ENABLE;
	}

	sd_dma_is_done = false;
	MCI_MASK0 = MCI_STATUS_DATAEND | MCI_DATA_ERRORS;
	return MCI_DATACTRL_DMAENABLE;
}

void sd_transport_abort(void) {
	MCI_MASK0 = 0;
	MCI_DATACTRL = 0;
	DMAC_CH_CONFIG(SD_DMA_CHANNEL) = 0;
}

static bool sd_dma_wait_data_end(stopwatch_t start) {
	while (true) {
		bool irq_was_disabled = cpu_enable_irq(false);
		if (sd_dma_is_done || stopwatch_elapsed_ms(start) >= MCI_DATA_WAIT_MS) {
			cpu_enable_irq(!irq_was_disabled);
			return sd_dma_is_done;
		}
		sd_dma_wait_for_interrupt();
		cpu_enable_irq(true);
	}
}

bool sd_transport_move(__attribute__((unused)) uint32_t *_words, __attribute__((unused)) uint32_t _total_words,
	__attribute__((unused)) bool _is_write
) {
	stopwatch_t start = stopwatch_get();
	bool is_ended = sd_dma_wait_data_end(start);
	MCI_MASK0 = 0;
	while ((DMAC_RAW_TC_STATUS & BIT(SD_DMA_CHANNEL)) == 0 && stopwatch_elapsed_ms(start) < MCI_DATA_WAIT_MS)
		wdt_serve();
	bool is_complete = is_ended && (sd_dma_status & MCI_DATA_ERRORS) == 0 &&
		(DMAC_RAW_TC_STATUS & BIT(SD_DMA_CHANNEL)) != 0;
	DMAC_CH_CONFIG(SD_DMA_CHANNEL) = 0;
	return is_complete;
}
