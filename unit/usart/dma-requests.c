#include <pmb887x.h>
#include <string.h>

#include <sio.h>

#include "dmac.h"
#include "test.h"

#define USART_IRQ_MASK			0xFF
#define USART_BG_RELOAD			0x0C
#define USART_FDV_RELOAD		0x1D8
#define USART_FIFO_DEPTH		8
#define DMA_CHANNEL				0
#define DMA_REQUEST_COUNT		16
#define BLOCK_SIZE				24
#define TRANSFER_TIMEOUT_MS		8

#if DMAC_HAS_REQUEST_SELECTOR
#define DMA_SELECT_COUNT		2
#else
#define DMA_SELECT_COUNT		1
#endif

struct usart_state {
	uint32_t txd_pin;
	uint32_t con;
	uint32_t bg;
	uint32_t fdv;
	uint32_t rxfcon;
	uint32_t txfcon;
	uint32_t imsc;
	uint32_t dmae;
};

static uint8_t block_tx[BLOCK_SIZE] __attribute__((aligned(16)));
static uint8_t block_rx[BLOCK_SIZE] __attribute__((aligned(16)));

/* The TX pin is parked high for the whole sweep: on the phone the loopback bytes reach the pin and the
   host would take a zero byte for the end of the test output. */
static struct usart_state usart0_enter_loopback(void) {
	sio_flush();
	stopwatch_msleep(2);

	struct usart_state state = {
		.txd_pin = GPIO_PIN(GPIO_USART0_TXD),
		.con = USART_CON(USART0),
		.bg = USART_BG(USART0),
		.fdv = USART_FDV(USART0),
		.rxfcon = USART_RXFCON(USART0),
		.txfcon = USART_TXFCON(USART0),
		.imsc = USART_IMSC(USART0),
		.dmae = USART_DMAE(USART0),
	};
	uint32_t control = USART_CON_M_ASYNC_8BIT | USART_CON_FDE | USART_CON_LB;

	GPIO_PIN(GPIO_USART0_TXD) = GPIO_PS_MANUAL | GPIO_DIR_OUT | GPIO_DATA_HIGH;
	USART_CON(USART0) = control;
	USART_BG(USART0) = USART_BG_RELOAD;
	USART_FDV(USART0) = USART_FDV_RELOAD;
	USART_DMAE(USART0) = 0;
	USART_IMSC(USART0) = 0;
	USART_ICR(USART0) = USART_IRQ_MASK;
	USART_WHBCON(USART0) = USART_WHBCON_CLRPE | USART_WHBCON_CLRFE | USART_WHBCON_CLROE;
	USART_CON(USART0) = control | USART_CON_CON_R;
	USART_WHBCON(USART0) = USART_WHBCON_SETREN;
	return state;
}

static void usart0_leave_loopback(const struct usart_state *state) {
	USART_DMAE(USART0) = 0;
	USART_CON(USART0) = state->con & ~USART_CON_CON_R;
	USART_BG(USART0) = state->bg;
	USART_FDV(USART0) = state->fdv;
	USART_RXFCON(USART0) = state->rxfcon | USART_RXFCON_RXFFLU;
	USART_TXFCON(USART0) = state->txfcon | USART_TXFCON_TXFFLU;
	USART_ICR(USART0) = USART_IRQ_MASK;
	USART_WHBCON(USART0) = USART_WHBCON_CLRPE | USART_WHBCON_CLRFE | USART_WHBCON_CLROE;
	USART_CON(USART0) = state->con;
	USART_WHBCON(USART0) = USART_WHBCON_SETREN;
	USART_IMSC(USART0) = state->imsc;
	USART_DMAE(USART0) = state->dmae;
	stopwatch_msleep(2);
	GPIO_PIN(GPIO_USART0_TXD) = state->txd_pin;
	stopwatch_msleep(2);
}

static void reset_transfer(void) {
	USART_DMAE(USART0) = 0;
	DMAC_CH_CONFIG(DMA_CHANNEL) = 0;
	DMAC_TC_CLEAR = BIT(DMA_CHANNEL);
	DMAC_ERR_CLEAR = BIT(DMA_CHANNEL);
	DMAC_CONFIG = DMAC_CONFIG_ENABLE;
	DMAC_SYNC = 0;
	DMAC_CH_LLI(DMA_CHANNEL) = 0;
	USART_RXFCON(USART0) = USART_RXFCON_RXFEN | USART_RXFCON_RXFFLU | (1 << USART_RXFCON_RXFITL_SHIFT);
	USART_TXFCON(USART0) = USART_TXFCON_TXFEN | USART_TXFCON_TXFFLU | (4 << USART_TXFCON_TXFITL_SHIFT);
	USART_ICR(USART0) = USART_IRQ_MASK;
	USART_WHBCON(USART0) = USART_WHBCON_CLRPE | USART_WHBCON_CLRFE | USART_WHBCON_CLROE;

	for (uint32_t i = 0; i < sizeof(block_tx); i++)
		block_tx[i] = (uint8_t) ((i * 29 + 0x53) ^ (i >> 3));
	memset(block_rx, 0, sizeof(block_rx));
}

static uint32_t usart0_get_rx_level(void) {
	return (USART_FSTAT(USART0) & USART_FSTAT_RXFFL) >> USART_FSTAT_RXFFL_SHIFT;
}

static uint32_t usart0_get_tx_level(void) {
	return (USART_FSTAT(USART0) & USART_FSTAT_TXFFL) >> USART_FSTAT_TXFFL_SHIFT;
}

/* The block is longer than the TX FIFO, so a request line that is merely stuck high loses bytes. */
static bool is_tx_request(uint32_t request, uint32_t select) {
	reset_transfer();
	dmac_request_select(request, select);

	DMAC_CH_SRC_ADDR(DMA_CHANNEL) = (uint32_t) block_tx;
	DMAC_CH_DST_ADDR(DMA_CHANNEL) = (uint32_t) &USART_TXB(USART0);
	DMAC_CH_CONTROL(DMA_CHANNEL) = (
		sizeof(block_tx) | DMAC_CH_CONTROL_SB_SIZE_SZ_1 | DMAC_CH_CONTROL_DB_SIZE_SZ_1 |
		DMAC_CH_CONTROL_S_WIDTH_BYTE | DMAC_CH_CONTROL_D_WIDTH_BYTE |
		DMAC_CH_CONTROL_S_AHB1 | DMAC_CH_CONTROL_D_AHB1 | DMAC_CH_CONTROL_SI | DMAC_CH_CONTROL_I
	);
	DMAC_CH_CONFIG(DMA_CHANNEL) = (
		(request << DMAC_CH_CONFIG_DST_PERIPH_SHIFT) | DMAC_CH_CONFIG_FLOW_CTRL_MEM2PER | DMAC_CH_CONFIG_ENABLE
	);
	USART_DMAE(USART0) = USART_DMAE_TX;

	uint32_t received = 0;
	stopwatch_t start = stopwatch_get();
	while (received < sizeof(block_rx) && stopwatch_elapsed_ms(start) < TRANSFER_TIMEOUT_MS) {
		while (received < sizeof(block_rx) && usart0_get_rx_level() != 0)
			block_rx[received++] = USART_RXB(USART0);
		test_watchdog_serve();
	}

	bool is_complete = (DMAC_RAW_TC_STATUS & BIT(DMA_CHANNEL)) != 0 && (DMAC_RAW_ERR_STATUS & BIT(DMA_CHANNEL)) == 0;
	bool is_data_valid = received == sizeof(block_rx) && memcmp(block_tx, block_rx, sizeof(block_tx)) == 0;
	reset_transfer();
	return is_complete && is_data_valid;
}

/* The bytes arrive at line speed, so a request line that is merely stuck high reads an empty FIFO. */
static bool is_rx_request(uint32_t request, uint32_t select) {
	reset_transfer();
	dmac_request_select(request, select);

	DMAC_CH_SRC_ADDR(DMA_CHANNEL) = (uint32_t) &USART_RXB(USART0);
	DMAC_CH_DST_ADDR(DMA_CHANNEL) = (uint32_t) block_rx;
	DMAC_CH_CONTROL(DMA_CHANNEL) = (
		sizeof(block_rx) | DMAC_CH_CONTROL_SB_SIZE_SZ_1 | DMAC_CH_CONTROL_DB_SIZE_SZ_1 |
		DMAC_CH_CONTROL_S_WIDTH_BYTE | DMAC_CH_CONTROL_D_WIDTH_BYTE |
		DMAC_CH_CONTROL_S_AHB1 | DMAC_CH_CONTROL_D_AHB1 | DMAC_CH_CONTROL_DI | DMAC_CH_CONTROL_I
	);
	DMAC_CH_CONFIG(DMA_CHANNEL) = (
		(request << DMAC_CH_CONFIG_SRC_PERIPH_SHIFT) | DMAC_CH_CONFIG_FLOW_CTRL_PER2MEM | DMAC_CH_CONFIG_ENABLE
	);
	USART_DMAE(USART0) = USART_DMAE_RX;

	uint32_t sent = 0;
	stopwatch_t start = stopwatch_get();
	while ((DMAC_RAW_TC_STATUS & BIT(DMA_CHANNEL)) == 0 && stopwatch_elapsed_ms(start) < TRANSFER_TIMEOUT_MS) {
		if (sent < sizeof(block_tx) && usart0_get_tx_level() < USART_FIFO_DEPTH / 2)
			USART_TXB(USART0) = block_tx[sent++];
		test_watchdog_serve();
	}

	bool is_complete = (DMAC_RAW_TC_STATUS & BIT(DMA_CHANNEL)) != 0 && (DMAC_RAW_ERR_STATUS & BIT(DMA_CHANNEL)) == 0;
	bool is_data_valid = memcmp(block_tx, block_rx, sizeof(block_tx)) == 0;
	reset_transfer();
	return is_complete && sent == sizeof(block_tx) && is_data_valid;
}

int main(void) {
	test_start("USART0 DMA request lines");

	uint16_t tx_requests[DMA_SELECT_COUNT] = {0};
	uint16_t rx_requests[DMA_SELECT_COUNT] = {0};
#if DMAC_HAS_REQUEST_SELECTOR
	uint32_t dmars = SCU_DMARS;
#endif
	struct usart_state state = usart0_enter_loopback();
	for (uint32_t select = 0; select < DMA_SELECT_COUNT; select++) {
		for (uint32_t request = 0; request < DMA_REQUEST_COUNT; request++) {
			if (is_tx_request(request, select))
				tx_requests[select] |= BIT(request);
			if (is_rx_request(request, select))
				rx_requests[select] |= BIT(request);
		}
	}
#if DMAC_HAS_REQUEST_SELECTOR
	SCU_DMARS = dmars;
#endif
	usart0_leave_loopback(&state);

	test_category("Discovery");
	for (uint32_t select = 0; select < DMA_SELECT_COUNT; select++) {
		printf(
			"# select %lu: TX request mask %04X, RX request mask %04X\n",
			select,
			tx_requests[select],
			rx_requests[select]
		);
	}

	test_category("Mapping");
	test_eq_u32("USART0 TX request line", BIT(USART0_DMA_TX_REQUEST), tx_requests[USART0_DMA_TX_SELECT]);
	test_eq_u32("USART0 RX request line", BIT(USART0_DMA_RX_REQUEST), rx_requests[USART0_DMA_RX_SELECT]);
	return test_finish();
}
