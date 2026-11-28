#include <stddef.h>

#include <pmb887x.h>

#include <common/preloader/protocol.h>

#include "sdram.h"
#include "usb.h"
#include "crc.h"
#include "wdt.h"

#define MAX_PAYLOAD_SIZE	0x400
#define DELAY_LOOPS			3000000

/* STM_TIM4 counts 2^16 timer ticks; 1984 is about 5 s at 26 MHz. */
#define IDLE_EXIT_TIM4_TICKS	1984

typedef void (*payload_entry_t)(void);

static void __attribute__((noinline)) disable_interrupts_after_delay(void) {
	for (uint32_t i = DELAY_LOOPS; i != 0; i--)
		__asm__ volatile ("nop");
	cpu_enable_irq(false);
	cpu_enable_fiq(false);
}

static void __attribute__((noreturn)) cpu_reset(void) {
	disable_interrupts_after_delay();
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

static void __attribute__((noreturn)) reject_request(void) {
	usb_send_byte(PRELOADER_NAK);
	cpu_reset();
}

static bool receive_request(preloader_request_t *request) {
	uint32_t idle_start = STM_TIM4;
	while (usb_is_recv_empty() || usb_recv() != PRELOADER_SYNC) {
		if (STM_TIM4 - idle_start > IDLE_EXIT_TIM4_TICKS)
			cpu_reset();
	}
	usb_recv_buffer(request, sizeof(*request));
	if (request->crc != crc32(request, offsetof(preloader_request_t, crc)))
		return false;
	if (request->encoding != PRELOADER_ENCODING_RAW)
		return false;

	usb_recv_buffer((void *) request->address, request->payload_size);
	return true;
}

static void __attribute__((noreturn)) start_payload(payload_entry_t entry) {
	disable_interrupts_after_delay();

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
