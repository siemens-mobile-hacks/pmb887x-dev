#include <dmac.h>
#include <pmb887x.h>
#include <sio.h>
#include <usb.h>
#include <usb-cdc-acm.h>

#include "cgu/clock.h"
#include "device.h"
#include "test.h"

#define DMA_CHANNEL 0
#define IN_SLOT (CDC_DATA_IN_EP + 1)
#define OUT_SLOT (CDC_DATA_OUT_EP + 1)
#define DMA_BLOCK_SIZE 2048
#define PAYLOAD_SIZE (64 * 1024 + 13)
#define PAYLOAD_SEED 0x12345678UL
#define PAYLOAD_CRC32 0x618D3170UL
#define TRANSFER_TIMEOUT_MS 1500

static const uint8_t XORSHIFT32_END[] = { 0x00, 0xFF };
static __SRAM_NOINIT uint8_t payload[PAYLOAD_SIZE] __attribute__((aligned(16)));

static bool dma_transfer(
	uint32_t source,
	uint32_t destination,
	uint32_t control,
	uint32_t config,
	stopwatch_t deadline
) {
	DMAC_TC_CLEAR = BIT(DMA_CHANNEL);
	DMAC_ERR_CLEAR = BIT(DMA_CHANNEL);
	DMAC_CH_SRC_ADDR(DMA_CHANNEL) = source;
	DMAC_CH_DST_ADDR(DMA_CHANNEL) = destination;
	DMAC_CH_CONTROL(DMA_CHANNEL) = control | DMAC_CH_CONTROL_I;
	DMAC_CH_CONFIG(DMA_CHANNEL) = config | DMAC_CH_CONFIG_ENABLE;
	while (!(DMAC_RAW_TC_STATUS & BIT(DMA_CHANNEL))) {
		test_watchdog_serve();
		usb_cdc_poll();
		if ((DMAC_RAW_ERR_STATUS & BIT(DMA_CHANNEL)) || stopwatch_get() >= deadline) {
			DMAC_CH_CONFIG(DMA_CHANNEL) = 0;
			USB_DMA_THRESHOLD(1) = 0;
			return false;
		}
	}
	return true;
}

static bool cdc_receive(uint8_t *data, uint32_t length) {
	stopwatch_t deadline = stopwatch_get() + TRANSFER_TIMEOUT_MS * stopwatch_ticks_per_ms();
	uint32_t config = DMAC_CH_CONFIG_FLOW_CTRL_PER2MEM | (USB_DMA_EP4_REQUEST << DMAC_CH_CONFIG_SRC_PERIPH_SHIFT);
	while (length) {
		uint32_t size = MIN(length, DMA_BLOCK_SIZE);
		uint32_t control = DMAC_CH_CONTROL_DI | USB_DMA_EP4_AHB | size;
		if (size == DMA_BLOCK_SIZE) {
			USB_DMA_THRESHOLD(1) = USB_DMA_THRESHOLD_OUT_BYTES_16;
			control |= DMAC_CH_CONTROL_SB_SIZE_SZ_16 | DMAC_CH_CONTROL_DB_SIZE_SZ_16;
		} else {
			USB_DMA_THRESHOLD(1) = USB_DMA_THRESHOLD_OUT_BYTES_1;
		}
		if (!dma_transfer((uint32_t) &USB_EP_DATA(OUT_SLOT), (uint32_t) data, control, config, deadline))
			return false;
		data += size;
		length -= size;
	}

	USB_DMA_THRESHOLD(1) = 0;
	USB_EP_DONE_INT_STATUS_LOW = BIT(CDC_DATA_OUT_EP);
	USB_EP_READY_INT_STATUS_LOW = BIT(CDC_DATA_OUT_EP);
	USB_EP_CONFIG(OUT_SLOT) &= ~(USB_EP_CONFIG_ZLP | USB_EP_CONFIG_NAK);
	USB_EP_CONTROL(OUT_SLOT) |= USB_EP_CONTROL_ARM;
	return true;
}

static bool cdc_send_payload(void) {
	stopwatch_t deadline = stopwatch_get() + TRANSFER_TIMEOUT_MS * stopwatch_ticks_per_ms();
	USB_EP_DONE_INT_STATUS_LOW = BIT(CDC_DATA_IN_EP);
	USB_EP_CONTROL(IN_SLOT) &= ~USB_EP_CONTROL_COMMIT;
	USB_EP_CONFIG(IN_SLOT) &= ~(USB_EP_CONFIG_ZLP | USB_EP_CONFIG_NAK);
	USB_DMA_THRESHOLD(1) = USB_DMA_THRESHOLD_IN_BYTES_16;

	uint32_t config = DMAC_CH_CONFIG_FLOW_CTRL_MEM2PER | (USB_DMA_EP3_REQUEST << DMAC_CH_CONFIG_DST_PERIPH_SHIFT);
	for (uint32_t offset = 0; offset < sizeof(payload); offset += DMA_BLOCK_SIZE) {
		uint32_t size = MIN(sizeof(payload) - offset, DMA_BLOCK_SIZE);
		uint32_t control = DMAC_CH_CONTROL_SI |
			USB_DMA_EP3_AHB |
			size |
			DMAC_CH_CONTROL_SB_SIZE_SZ_16 |
			DMAC_CH_CONTROL_DB_SIZE_SZ_16;
		if (!dma_transfer((uint32_t) &payload[offset], (uint32_t) &USB_EP_DATA(IN_SLOT), control, config, deadline))
			return false;
	}

	USB_DMA_THRESHOLD(1) = 0;
	USB_EP_CONTROL(IN_SLOT) |= USB_EP_CONTROL_COMMIT;
	while (!(USB_EP_DONE_INT_STATUS_LOW & BIT(CDC_DATA_IN_EP))) {
		usb_cdc_poll();
		test_watchdog_serve();
		if (stopwatch_get() >= deadline)
			return false;
	}
	return true;
}

static bool check_payload(void) {
	uint32_t state = PAYLOAD_SEED;
	for (size_t i = 0; i < sizeof(payload); i++) {
		state ^= state << 13;
		state ^= state >> 17;
		state ^= state << 5;
		if (payload[i] != (uint8_t) state) {
			printf("# OUT byte %u: expected %02X, received %02X\n", i, (uint8_t) state, payload[i]);
			return false;
		}
	}
	return true;
}

static void report_transfer(const char *direction, uint32_t elapsed_us) {
	uint32_t rate = sizeof(payload) * 1000 / elapsed_us;
	printf("# Bulk %s: %u bytes in %lu us (%lu kB/s)\n", direction, sizeof(payload), elapsed_us, rate);
}

int main(void) {
	usb_test_prepare();
	printf("# HOST-CMD: BEGIN\n");
	printf("# HOST-CMD: CDC_ACM %04X:%04X\n", USB_VID, USB_PID);
	printf("# HOST-CMD: SEND \"!\"\n");
	printf("# HOST-CMD: END\n");
	if (!usb_test_release_console() || !usb_cdc_start() || !usb_test_wait_for_connection())
		return 1;

	SCU_RST_REQ |= SCU_RST_REQ_DMA1;
	SCU_RST_REQ &= ~SCU_RST_REQ_DMA1;
	DMAC_CONFIG = DMAC_CONFIG_ENABLE;
	dmac_request_select(USB_DMA_EP3_REQUEST, USB_DMA_EP3_SELECT);
	dmac_request_select(USB_DMA_EP4_REQUEST, USB_DMA_EP4_SELECT);

	stopwatch_t attach = stopwatch_get();
	while (!usb_cdc_poll().configured) {
		test_watchdog_serve();
		if (stopwatch_elapsed_ms(attach) >= TRANSFER_TIMEOUT_MS)
			return 1;
	}

	sio_init();
	uint8_t trigger;
	bool opened = cdc_receive(&trigger, 1) && trigger == '!';
	test_start("USB CDC ACM DMA");
	if (!test_check("Host opens the CDC ACM port after USB re-enumeration", opened))
		return test_finish();

	cgu_pll_enable();
	cgu_ahb_select(CGU_AHB_PLL);
	cgu_fpi1_select(CGU_FPI1_PLL_DIV_2, 0);
	printf("# HOST-CMD: BEGIN\n");
	printf("# HOST-CMD: SEND_XORSHIFT32 %u 0x%08lX 0x%08lX\n", PAYLOAD_SIZE, PAYLOAD_SEED, PAYLOAD_CRC32);
	printf("# HOST-CMD: END\n");
	if (!usb_flush())
		return 1;
	stopwatch_t start = stopwatch_get();
	bool received = cdc_receive(payload, sizeof(payload));
	uint32_t rx_us = stopwatch_elapsed_us(start);
	if (!test_check("Bulk OUT DMA preserves full packets and the 13-byte tail", received && check_payload()))
		return test_finish();
	report_transfer("OUT", rx_us);

	printf("# HOST-CMD: BEGIN\n");
	printf("# HOST-CMD: SEND \"!\"\n");
	printf("# HOST-CMD: EXPECT_XORSHIFT32 %u 0x%08lX 0x%08lX\n", PAYLOAD_SIZE, PAYLOAD_SEED, PAYLOAD_CRC32);
	printf("# HOST-CMD: SEND \"K\"\n");
	printf("# HOST-CMD: END\n");
	if (!usb_flush())
		return 1;
	bool ready = cdc_receive(&trigger, 1) && trigger == '!';
	start = stopwatch_get();
	bool sent = ready && cdc_send_payload();
	uint32_t tx_us = stopwatch_elapsed_us(start);
	bool framed = sent && usb_write_packet(XORSHIFT32_END, sizeof(XORSHIFT32_END)) && usb_flush();
	bool verified = framed && cdc_receive(&trigger, 1) && trigger == 'K';
	if (test_check("Host verifies the full bulk IN DMA stream", verified))
		report_transfer("IN", tx_us);
	return test_finish();
}
