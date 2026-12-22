#include <pmb887x.h>

#include "dmac.h"
#include "test.h"

#define TX_CHANNEL 1
#define TX_WORDS 64

static uint32_t tx_data[TX_WORDS] __attribute__((aligned(32)));

static void configure_tx(uint32_t txbs) {
	SCU_RST_REQ |= SCU_RST_REQ_DISP;
	SCU_RST_REQ &= ~SCU_RST_REQ_DISP;
	DIF_CLC = 1U << MOD_CLC_RMC_SHIFT;
	DIF_RUNCTRL = 0;
	DIF_ERRIRQSC = DIF_ERRIRQSS;
	DIF_ICR = DIF_ICR_TXBREQ | DIF_ICR_ERR;
	DIF_CON = 0;
	DIF_PERREG = DIF_PERREG_DIFPERMODE_PARALLEL;
	DIF_CSREG = DIF_CSREG_CS1 | DIF_CSREG_BSCONF_4x8BIT;
	DIF_LCDTIM1 = 4U << DIF_LCDTIM1_ACCESSCYCLE_SHIFT;
	DIF_LCDTIM2 = (4U << DIF_LCDTIM2_CSDEACT_SHIFT) | (2U << DIF_LCDTIM2_WRRDDEACT_SHIFT);
	DIF_TXFIFO_CFG = DIF_TXFIFO_CFG_TXFA_4 | txbs;
	DIF_RUNCTRL = DIF_RUNCTRL_RUN;
}

static void start_tx_dma(void) {
	DMAC_TC_CLEAR = BIT(TX_CHANNEL);
	DMAC_ERR_CLEAR = BIT(TX_CHANNEL);
	DMAC_CH_SRC_ADDR(TX_CHANNEL) = (uint32_t) tx_data;
	DMAC_CH_DST_ADDR(TX_CHANNEL) = (uint32_t) &DIF_TXD;
	DMAC_CH_LLI(TX_CHANNEL) = 0;
	DMAC_CH_CONTROL(TX_CHANNEL) = TX_WORDS | DMAC_CH_CONTROL_SB_SIZE_SZ_4 | DMAC_CH_CONTROL_DB_SIZE_SZ_8 |
		DMAC_CH_CONTROL_S_WIDTH_DWORD | DMAC_CH_CONTROL_D_WIDTH_DWORD | DMAC_CH_CONTROL_S_AHB1 |
		DIF_DMA_TX_AHB | DMAC_CH_CONTROL_SI | DMAC_CH_CONTROL_I;
	DMAC_CH_CONFIG(TX_CHANNEL) = (DIF_DMA_TX_REQUEST << DMAC_CH_CONFIG_DST_PERIPH_SHIFT) |
		DMAC_CH_CONFIG_FLOW_CTRL_MEM2PER | DMAC_CH_CONFIG_INT_MASK_ERR |
		DMAC_CH_CONFIG_INT_MASK_TC | DMAC_CH_CONFIG_ENABLE;
}

static uint32_t get_tx_dma_remaining(void) {
	return DMAC_CH_CONTROL(TX_CHANNEL) & DMAC_CH_CONTROL_TRANSFER_SIZE;
}

static void stop_tx_dma(void) {
	DIF_DMAE = 0;
	DIF_IMSC = 0;
	DMAC_CH_CONFIG(TX_CHANNEL) = 0;
	DIF_RUNCTRL = 0;
}

static void test_tx_request(uint32_t txbs) {
	bool repeats = txbs <= DIF_TXFIFO_CFG_TXBS_8_WORD;
	uint32_t expected_request = repeats ? DIF_RIS_TXBREQ : 0;
	printf("# DIF TX burst %u words, DMA burst 4/8 words\n", 1U << txbs);

	configure_tx(txbs);
	DIF_ISR = DIF_ISR_TXBREQ;
	test_check("software TXBREQ", (DIF_RIS & DIF_RIS_TXBREQ) != 0);
	DIF_TXD = 0;
	DIF_ICR = DIF_ICR_TXBREQ;
	stopwatch_usleep_wd(100);
	uint32_t pio_request = DIF_RIS & DIF_RIS_TXBREQ;
	test_check("PIO drained", !DIF_TXFFS_STAT && !(DIF_STAT & DIF_STAT_BSY) && !DIF_ERRIRQSS);
	test_eq_u32("TXBREQ after PIO", expected_request, pio_request);

	configure_tx(txbs);
	start_tx_dma();
	DIF_IMSC = DIF_IMSC_TXBREQ;
	DIF_DMAE = DIF_DMAE_TXBREQ;
	DIF_ISR = DIF_ISR_TXBREQ;
	stopwatch_usleep_wd(2000);

	uint32_t remaining = get_tx_dma_remaining();
	uint32_t tc = DMAC_RAW_TC_STATUS & BIT(TX_CHANNEL);
	uint32_t request = DIF_RIS & DIF_RIS_TXBREQ;
	uint32_t level = DIF_TXFFS_STAT;
	uint32_t status = DIF_STAT;
	uint32_t errors = DIF_ERRIRQSS;
	uint32_t dma_error = DMAC_RAW_ERR_STATUS & BIT(TX_CHANNEL);

	stop_tx_dma();

	printf("# DMA sent %lu of %u words, terminal count %s, TXBREQ %s\n",
		TX_WORDS - remaining, TX_WORDS, tc ? "set" : "clear", request ? "set" : "clear");
	printf("# FIFO=%lu STAT=%lx ERR=%lx DMA_ERR=%lx\n", level, status, errors, dma_error);
	test_check("DMA drained without errors", !level && !(status & DIF_STAT_BSY) && !errors && !dma_error);
	test_eq_u32("DMA remaining after one software request", repeats ? 0 : TX_WORDS - 8, remaining);
	test_eq_u32("DMA terminal count", repeats ? BIT(TX_CHANNEL) : 0, tc);
	test_eq_u32("TXBREQ after DMA", expected_request, request);
}

static void test_packet_requests(void) {
	static const uint32_t PACKET_WORDS[] = { 1, 3, 4, 7, 8, 15, 16 };
	static const uint32_t REQUESTS[][ARRAY_SIZE(PACKET_WORDS)] = {
		[DIF_TXFIFO_CFG_TXBS_1_WORD] = {
			DIF_RIS_TXLBREQ, DIF_RIS_TXBREQ, DIF_RIS_TXBREQ, DIF_RIS_TXBREQ,
			DIF_RIS_TXBREQ, DIF_RIS_TXBREQ, DIF_RIS_TXBREQ,
		},
		[DIF_TXFIFO_CFG_TXBS_2_WORD] = {
			DIF_RIS_TXLSREQ, DIF_RIS_TXBREQ, DIF_RIS_TXBREQ, DIF_RIS_TXBREQ,
			DIF_RIS_TXBREQ, DIF_RIS_TXBREQ, DIF_RIS_TXBREQ,
		},
		[DIF_TXFIFO_CFG_TXBS_4_WORD] = {
			DIF_RIS_TXLSREQ, DIF_RIS_TXSREQ, DIF_RIS_TXLBREQ, DIF_RIS_TXBREQ,
			DIF_RIS_TXBREQ, DIF_RIS_TXBREQ, DIF_RIS_TXBREQ,
		},
		[DIF_TXFIFO_CFG_TXBS_8_WORD] = {
			DIF_RIS_TXLSREQ, DIF_RIS_TXSREQ, DIF_RIS_TXSREQ, DIF_RIS_TXSREQ,
			DIF_RIS_TXLBREQ, DIF_RIS_TXBREQ, DIF_RIS_TXBREQ,
		},
		[DIF_TXFIFO_CFG_TXBS_16_WORD] = {
			DIF_RIS_TXLSREQ, DIF_RIS_TXSREQ, DIF_RIS_TXSREQ, DIF_RIS_TXSREQ,
			DIF_RIS_TXSREQ, DIF_RIS_TXSREQ, 0,
		},
		[DIF_TXFIFO_CFG_TXBS_32_WORD] = { DIF_RIS_TXLSREQ },
		[DIF_TXFIFO_CFG_TXBS_64_WORD] = { DIF_RIS_TXLSREQ },
		[DIF_TXFIFO_CFG_TXBS_128_WORD] = { DIF_RIS_TXLSREQ },
	};

	for (uint32_t txbs = 0; txbs < ARRAY_SIZE(REQUESTS); txbs++) {
		for (uint32_t i = 0; i < ARRAY_SIZE(PACKET_WORDS); i++) {
			configure_tx(txbs | DIF_TXFIFO_CFG_TXFC);
			DIF_TPS_CTRL = PACKET_WORDS[i];
			stopwatch_usleep_wd(100);
			uint32_t requests = DIF_RIS & (DIF_RIS_TXSREQ | DIF_RIS_TXBREQ | DIF_RIS_TXLSREQ | DIF_RIS_TXLBREQ);
			DIF_RUNCTRL = 0;

			printf("# DIF TX burst %u words, packet %lu words\n", 1U << txbs, PACKET_WORDS[i]);
			test_eq_u32("first TX request of a packet", REQUESTS[txbs][i], requests);
		}
	}
}

static void test_dma_request_mask(void) {
	configure_tx(DIF_TXFIFO_CFG_TXBS_8_WORD);
	start_tx_dma();
	DIF_DMAE = DIF_DMAE_TXBREQ;
	DIF_ISR = DIF_ISR_TXBREQ;
	stopwatch_usleep_wd(2000);
	uint32_t masked = get_tx_dma_remaining();
	DIF_IMSC = DIF_IMSC_TXBREQ;
	stopwatch_usleep_wd(2000);
	uint32_t unmasked = get_tx_dma_remaining();
	stop_tx_dma();

	test_eq_u32("IMSC masks the DMA request", TX_WORDS, masked);
	test_eq_u32("setting IMSC passes the pending request to DMA", 0, unmasked);
}

static void test_tx_fifo_depth(void) {
	configure_tx(DIF_TXFIFO_CFG_TXBS_8_WORD);
	DIF_RUNCTRL = 0;
	DIF_LCDTIM1 = DIF_LCDTIM1_ADDRDELAY | DIF_LCDTIM1_ACCESSCYCLE | DIF_LCDTIM1_DATADELAY;
	DIF_LCDTIM2 = DIF_LCDTIM2_CSACT | DIF_LCDTIM2_CSDEACT | DIF_LCDTIM2_WRRDACT | DIF_LCDTIM2_WRRDDEACT;
	DIF_ERRIRQSM = DIF_ERRIRQSM_TXFOFL;
	DIF_ERRIRQSC = DIF_ERRIRQSC_TXFOFL;
	DIF_RUNCTRL = DIF_RUNCTRL_RUN;

	uint32_t peak = 0;
	for (uint32_t i = 0; i < 256; i++) {
		DIF_TXD = i;
		uint32_t level = DIF_TXFFS_STAT;
		if (level > peak)
			peak = level;
		if (DIF_ERRIRQSS & DIF_ERRIRQSS_TXFOFL)
			break;
	}
	printf("# Peak TX FIFO level %lu words\n", peak);
	test_check("TX FIFO overflow", (DIF_ERRIRQSS & DIF_ERRIRQSS_TXFOFL) != 0);
	test_eq_u32("peak TX FIFO level", 16, peak);
}

int main(void) {
	test_start("DIFv2 continuous TX burst requests");
	cpu_enable_irq(false);
	DMAC_CONFIG = DMAC_CONFIG_ENABLE;
	dmac_request_select(DIF_DMA_TX_REQUEST, DIF_DMA_TX_SELECT);
	for (uint32_t txbs = DIF_TXFIFO_CFG_TXBS_1_WORD; txbs <= DIF_TXFIFO_CFG_TXBS_128_WORD; txbs++)
		test_tx_request(txbs);
	test_packet_requests();
	test_dma_request_mask();
	test_tx_fifo_depth();
	return test_finish();
}
