#pragma once

#include <stdbool.h>
#include <stdint.h>

#define RX_BUFFER	((volatile bcore_usb_rx_buffer_t *) 0x2160u)

typedef struct bcore_usb_rx_buffer_t bcore_usb_rx_buffer_t;

struct bcore_usb_rx_buffer_t {
	uint16_t busy;
	uint8_t frame[0x80Au];
	uint32_t parse_position;
	uint32_t received_size;
	uint16_t reserved;
	uint16_t payload_position;
};

void usb_send(const uint8_t *data, uint32_t size);
static inline void usb_send_byte(uint8_t byte) {
	usb_send(&byte, 1);
}

void usb_recv_reset(void);

static inline bool usb_is_recv_empty(void) {
	return RX_BUFFER->parse_position >= RX_BUFFER->received_size;
}

uint8_t usb_recv(void);
void usb_recv_buffer(void *buf, uint32_t len);
