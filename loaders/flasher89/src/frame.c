#include "frame.h"

#include <stddef.h>
#include <string.h>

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

_Static_assert(sizeof(frame_header_t) == FRAME_HEADER_SIZE, "frame header layout");

static _Alignas(uint32_t) uint8_t frame_rx_payload[FRAME_MAX_PAYLOAD_SIZE];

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

void frame_send_async(enum frame_type type, uint8_t seq, void *frame, uint32_t payload_size) {
	frame_header_t *header = frame;
	uint8_t *payload = (uint8_t *) (header + 1);

	link_flush();
	*header = (frame_header_t) { .magic = FRAME_MAGIC, .type = type, .seq = seq, .size = payload_size };
	link_write_async(frame, sizeof(*header) + payload_size);
	watchdog_report_progress();
	uint32_t hash = frame_get_hash(header, payload);
	memcpy(payload + payload_size, &hash, sizeof(hash));
	link_write_async(payload + payload_size, sizeof(hash));
}
