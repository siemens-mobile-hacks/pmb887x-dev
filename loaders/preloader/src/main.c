#include <stddef.h>
#include <string.h>

#include <pmb887x.h>

#include <common/lz4/lz4.h>
#include <common/preloader/protocol.h>

#include "sdram.h"
#include "crc.h"

#define DTCM_ADDRESS				0x01002000
#define DTCM_REGION_SIZE_8K			(4U << 2)
#define DTCM_REGION_ENABLE			BIT(0)
#define MAX_PAYLOAD_SIZE			0x1000
#define WDT_SERVE_INTERVAL_BYTES	256
#define RECEIVE_TIMEOUT_MS			200

typedef void (*payload_entry_t)(void);

static void dtcm_enable(void) {
	uint32_t region = DTCM_ADDRESS | DTCM_REGION_SIZE_8K | DTCM_REGION_ENABLE;
	__asm__ volatile("mcr p15, 0, %0, c9, c1, 0" : : "r" (region) : "memory");
}

static void dtcm_disable(void) {
	uint32_t region;
	__asm__ volatile("mrc p15, 0, %0, c9, c1, 0" : "=r" (region));
	region &= ~DTCM_REGION_ENABLE;
	__asm__ volatile("mcr p15, 0, %0, c9, c1, 0" : : "r" (region) : "memory");
}

static void cache_sync(void) {
	uint32_t value = 0;
	__asm__ volatile("1: mrc p15, 0, r15, c7, c10, 3\n\t"
		"nop\n\t"
		"nop\n\t"
		"nop\n\t"
		"bne 1b" : : : "cc", "memory");
	__asm__ volatile("mcr p15, 0, %0, c7, c10, 4" : : "r" (value) : "memory");
	__asm__ volatile("mcr p15, 0, %0, c7, c5, 0" : : "r" (value) : "memory");
}

static bool receive_bytes(void *data, uint32_t size) {
	uint8_t *bytes = data;
	uint32_t offset = 0;
	stopwatch_t idle_timeout = (stopwatch_t) RECEIVE_TIMEOUT_MS * stopwatch_ticks_per_ms();
	stopwatch_t idle_start = stopwatch_get();

	while (offset < size) {
		if (usart_get_rx_fifo_level(USART0) == 0) {
			if (stopwatch_elapsed(idle_start) >= idle_timeout)
				return false;
			continue;
		}

		bytes[offset++] = (uint8_t) USART_RXB(USART0);
		idle_start = stopwatch_get();
		if (offset % WDT_SERVE_INTERVAL_BYTES == 0)
			wdt_serve();
	}
	return true;
}

static bool receive_request(preloader_request_t *request, void *payload) {
	uint8_t sync;
	if (!receive_bytes(&sync, sizeof(sync)))
		return false;
	if (sync != PRELOADER_SYNC)
		return false;
	if (!receive_bytes(request, sizeof(*request)))
		return false;
	if (request->crc != crc32(request, offsetof(preloader_request_t, crc)))
		return false;
	if (request->payload_size > MAX_PAYLOAD_SIZE)
		return false;
	return receive_bytes(payload, request->payload_size);
}

static void send_info(void) {
	preloader_info_t info = {
		.version = PRELOADER_PROTOCOL_VERSION,
		.features = PRELOADER_FEATURE_LZ4 | PRELOADER_FEATURE_SET_SPEED,
		.max_payload_size = MAX_PAYLOAD_SIZE,
	};
	info.crc = crc32(&info, offsetof(preloader_info_t, crc));
	usart_write(USART0, &info, sizeof(info));
}

static void send_status(enum preloader_status status) {
	usart_putc(USART0, status);
	usart_flush(USART0);
}

static bool decode_payload(const preloader_request_t *request, const void *payload) {
	void *memory = (void *) request->address;

	switch (request->encoding) {
		case PRELOADER_ENCODING_RAW:
			memcpy(memory, payload, request->payload_size);
			return true;
		case PRELOADER_ENCODING_LZ4:
			return lz4_decompress(payload, request->payload_size, memory, request->memory_size);
	}
	return false;
}

static bool is_memory_valid(const preloader_request_t *request) {
	return request->memory_crc == crc32((const void *) request->address, request->memory_size);
}

static void cmd_write(const preloader_request_t *request, const void *payload) {
	bool is_written = decode_payload(request, payload) && is_memory_valid(request);
	send_status(is_written ? PRELOADER_OK : PRELOADER_NAK);
}

static void cmd_set_speed(const preloader_request_t *request) {
	send_status(PRELOADER_OK);
	usart_set_speed(USART0, request->argument);
}

static void cmd_go(const preloader_request_t *request) {
	if (!is_memory_valid(request)) {
		send_status(PRELOADER_NAK);
		return;
	}

	send_status(PRELOADER_OK);
	cache_sync();
	dtcm_disable();
	((payload_entry_t) request->argument)();
	while (true);
}

int main(void) {
	dtcm_enable();
	wdt_init();
	sdram_init();
	USART_RXFCON(USART0) = USART_RXFCON_RXFEN | USART_RXFCON_RXFFLU;
	USART_TXFCON(USART0) = USART_TXFCON_TXFEN | USART_TXFCON_TXFFLU;
	send_info();

	while (true) {
		preloader_request_t request;
		void *payload = (void *) DTCM_ADDRESS;
		wdt_serve();
		if (!receive_request(&request, payload))
			continue;

		switch (request.command) {
			case PRELOADER_HELLO:
				send_info();
				break;
			case PRELOADER_WRITE:
				cmd_write(&request, payload);
				break;
			case PRELOADER_SET_SPEED:
				cmd_set_speed(&request);
				break;
			case PRELOADER_GO:
				cmd_go(&request);
				break;
			default:
				send_status(PRELOADER_NAK);
				break;
		}
	}
}
