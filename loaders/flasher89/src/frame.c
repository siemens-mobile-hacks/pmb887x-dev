#include "frame.h"

#include <stddef.h>

#include <common/xxh32/xxh32.h>

#include "link.h"
#include "watchdog.h"

#define FRAME_MAGIC				0x8956
#define FRAME_GAP_TIMEOUT_MS	100
#define FRAME_RESYNC_IDLE_MS	20

enum frame_receive_status {
	FRAME_RECEIVE_DONE,
	FRAME_RECEIVE_TIMEOUT,
	FRAME_RECEIVE_CORRUPTED,
};

typedef struct frame_header_t frame_header_t;

struct frame_header_t {
	uint16_t magic;
	uint8_t type;
	uint8_t seq;
	uint32_t size;
};

_Static_assert(sizeof(frame_header_t) == 8, "frame header layout");

static _Alignas(uint32_t) uint8_t frame_rx_payload[FRAME_MAX_PAYLOAD_SIZE];
static frame_header_t frame_async_header;
static uint32_t frame_async_hash;

static void frame_discard_until_idle(void) {
	uint8_t byte;
	while (link_read(&byte, sizeof(byte), FRAME_RESYNC_IDLE_MS));
}

static uint32_t frame_get_hash(const frame_header_t *header, const void *payload) {
	return xxh32(payload, header->size, xxh32(header, sizeof(*header), 0));
}

static enum frame_receive_status frame_receive_once(frame_t *frame, uint32_t timeout_ms) {
	frame_header_t header;
	uint8_t *header_bytes = (uint8_t *) &header;

	uint16_t magic = 0;
	while (magic != FRAME_MAGIC) {
		uint8_t byte;
		if (!link_read(&byte, sizeof(byte), timeout_ms))
			return FRAME_RECEIVE_TIMEOUT;
		magic = (magic >> 8) | (byte << 8);
	}
	header.magic = magic;

	uint32_t header_rest_size = sizeof(header) - sizeof(header.magic);
	if (!link_read(header_bytes + sizeof(header.magic), header_rest_size, FRAME_GAP_TIMEOUT_MS))
		return FRAME_RECEIVE_CORRUPTED;
	if (header.size > FRAME_MAX_PAYLOAD_SIZE)
		return FRAME_RECEIVE_CORRUPTED;

	uint32_t hash;
	if (header.size != 0 && !link_read(frame_rx_payload, header.size, FRAME_GAP_TIMEOUT_MS))
		return FRAME_RECEIVE_CORRUPTED;
	if (!link_read(&hash, sizeof(hash), FRAME_GAP_TIMEOUT_MS))
		return FRAME_RECEIVE_CORRUPTED;
	if (hash != frame_get_hash(&header, frame_rx_payload))
		return FRAME_RECEIVE_CORRUPTED;

	frame->type = header.type;
	frame->seq = header.seq;
	frame->size = header.size;
	frame->payload = frame_rx_payload;
	return FRAME_RECEIVE_DONE;
}

bool frame_receive(frame_t *frame, uint32_t timeout_ms) {
	while (true) {
		enum frame_receive_status status = frame_receive_once(frame, timeout_ms);
		if (status == FRAME_RECEIVE_DONE)
			return true;
		if (status == FRAME_RECEIVE_TIMEOUT)
			return false;

		frame_discard_until_idle();
		frame_send(FRAME_NAK, 0, NULL, 0);
	}
}

void frame_send(enum frame_type type, uint8_t seq, const void *payload, uint32_t size) {
	frame_header_t header = { .magic = FRAME_MAGIC, .type = type, .seq = seq, .size = size };
	uint32_t hash = frame_get_hash(&header, payload);
	link_write(&header, sizeof(header));
	watchdog_report_progress();
	if (size != 0)
		link_write(payload, size);
	link_write(&hash, sizeof(hash));
}

void frame_send_async(enum frame_type type, uint8_t seq, const void *payload, uint32_t size) {
	link_flush();
	frame_async_header = (frame_header_t) { .magic = FRAME_MAGIC, .type = type, .seq = seq, .size = size };
	link_write_async(&frame_async_header, sizeof(frame_async_header));
	watchdog_report_progress();
	if (size != 0)
		link_write_async(payload, size);
	frame_async_hash = frame_get_hash(&frame_async_header, payload);
	link_write_async(&frame_async_hash, sizeof(frame_async_hash));
}
