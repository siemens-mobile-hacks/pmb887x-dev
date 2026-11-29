#pragma once

#include <stdbool.h>
#include <stdint.h>

#define FRAME_MAX_PAYLOAD_SIZE	0x10100
#define FRAME_HEADER_SIZE		8
#define FRAME_HASH_SIZE			4

enum frame_type {
	FRAME_HELLO = 0x01,
	FRAME_PING = 0x02,
	FRAME_SET_SPEED = 0x03,
	FRAME_EXIT = 0x04,
	FRAME_FLASH_INFO = 0x05,
	FRAME_DUMP_CFI = 0x06,
	FRAME_READ = 0x10,
	FRAME_HASH = 0x11,
	FRAME_BLANK_CHECK = 0x12,
	FRAME_SEARCH = 0x13,
	FRAME_WRITE_BEGIN = 0x21,
	FRAME_WRITE_DATA = 0x22,
	FRAME_WRITE_END = 0x23,
	FRAME_OK = 0x80,
	FRAME_ERROR = 0x81,
	FRAME_NAK = 0x82,
	FRAME_BUSY = 0x83,
};

typedef struct frame_t frame_t;

struct frame_t {
	uint8_t type;
	uint8_t seq;
	uint32_t size;
	const uint8_t *payload;
};

bool frame_receive(frame_t *frame, uint32_t timeout_ms);
void frame_send(enum frame_type type, uint8_t seq, const void *payload, uint32_t size);
void frame_send_async(enum frame_type type, uint8_t seq, void *frame, uint32_t payload_size);
