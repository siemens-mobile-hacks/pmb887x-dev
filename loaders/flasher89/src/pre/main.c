#include <pmb887x.h>

#include "crc.h"
#include "sdram.h"
#include "watchdog.h"

enum command {
	CMD_PING = 0x41,
	CMD_GOTO = 0x47,
	CMD_RAM_WRITE = 0x57,
};

enum status {
	STATUS_FAILURE = 0x1C,
	STATUS_PONG = 0x52,
	STATUS_READY = 0xA5,
	STATUS_SUCCESS = 0xC1,
};

typedef struct ram_write_header_t ram_write_header_t;
typedef void (*payload_entry_t)(void);

struct ram_write_header_t {
	uint32_t address;
	uint32_t size;
};

static void receive(void *data, uint32_t size) {
	uint8_t *bytes = data;
	uint32_t offset = 0;

	while (offset < size) {
		if (usart_get_rx_fifo_level(USART0) == 0) {
			watchdog_serve();
			continue;
		}
		bytes[offset++] = (uint8_t) USART_RXB(USART0);
	}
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

static void handle_ram_write(void) {
	ram_write_header_t header;
	uint32_t received_crc;
	receive(&header, sizeof(header));
	receive((void *) header.address, header.size);
	receive(&received_crc, sizeof(received_crc));

	uint32_t crc = ~crc32_update(CRC32_INITIAL_VALUE, (const void *) header.address, header.size);
	usart_putc(USART0, crc == received_crc ? STATUS_SUCCESS : STATUS_FAILURE);
}

static void __attribute__((noreturn)) handle_goto(void) {
	uint32_t address;
	receive(&address, sizeof(address));
	usart_putc(USART0, STATUS_SUCCESS);
	usart_flush(USART0);
	cache_sync();
	((payload_entry_t) address)();
	while (true);
}

int main(void) {
	watchdog_init();
	sdram_init();
	USART_RXFCON(USART0) = USART_RXFCON_RXFEN | USART_RXFCON_RXFFLU;
	USART_TXFCON(USART0) = USART_TXFCON_TXFEN | USART_TXFCON_TXFFLU;
	usart_putc(USART0, STATUS_READY);

	while (true) {
		uint8_t command;
		receive(&command, sizeof(command));
		switch (command) {
			case CMD_PING:
				usart_putc(USART0, STATUS_PONG);
				break;
			case CMD_RAM_WRITE:
				handle_ram_write();
				break;
			case CMD_GOTO:
				handle_goto();
		}
	}
}
