#include <stddef.h>

#include <pmb887x.h>

#include <common/preloader/protocol.h>

#include "sdram.h"
#include "usb.h"
#include "crc.h"
#include "wdt.h"

#define MAX_PAYLOAD_SIZE	0x400

typedef void (*payload_entry_t)(void);

static void __attribute__((noinline)) delay(void) {
	for (volatile uint32_t i = 0; i < 1000000; i++)
		__asm__ volatile ("nop");
}

static void __attribute__((noreturn)) reject_request(void) {
	usb_send_byte(PRELOADER_NAK);
	delay();
	cpu_enable_irq(false);
	cpu_enable_fiq(false);
	wdt_set_endinit(false);
	CGU_CON1 = 0;
	CGU_CON2 = 0;
	CGU_CON3 = 0;
	while (true);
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

static void send_info(void) {
	preloader_info_t info = {
		.version = PRELOADER_PROTOCOL_VERSION,
		.max_payload_size = MAX_PAYLOAD_SIZE,
	};
	info.crc = crc32(&info, offsetof(preloader_info_t, crc));
	usb_send((const uint8_t *) &info, sizeof(info));
}

static bool receive_request(preloader_request_t *request) {
	while (usb_recv() != PRELOADER_SYNC);
	usb_recv_buffer(request, sizeof(*request));
	if (request->crc != crc32(request, offsetof(preloader_request_t, crc)))
		return false;
	if (request->encoding != PRELOADER_ENCODING_RAW)
		return false;

	usb_recv_buffer((void *) request->address, request->payload_size);
	return true;
}

static void __attribute__((noreturn)) start_payload(payload_entry_t entry) {
	delay();

	cpu_enable_irq(false);
	cpu_enable_fiq(false);

	GPTU_CLC(GPTU0) = 0;
	GPTU_CLC(GPTU1) = 0;
	USART_CLC(USART0) = 1 << MOD_CLC_RMC_SHIFT;

	cache_sync();
	entry();
	while (true);
}

__attribute__((section(".startup"), noreturn))
void _start(void) {
	sdram_init();

	usb_recv_reset();
	send_info();

	while (true) {
		preloader_request_t request;
		if (!receive_request(&request))
			reject_request();

		switch (request.command) {
			case PRELOADER_HELLO:
				send_info();
				break;
			case PRELOADER_WRITE:
			case PRELOADER_GO:
				if (request.memory_crc != crc32((const void *) request.address, request.memory_size))
					reject_request();
				usb_send_byte(PRELOADER_OK);
				if (request.command == PRELOADER_GO)
					start_payload((payload_entry_t) request.argument);
				break;
			default:
				reject_request();
		}
		usb_recv_reset();
	}
}
