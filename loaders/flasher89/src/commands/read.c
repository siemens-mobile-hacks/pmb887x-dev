#include <stddef.h>
#include <string.h>

#include <common/lz4/lz4.h>
#include <common/xxh32/xxh32.h>

#include "../commands.h"
#include "../link.h"
#include "../protocol.h"

#define READ_SAMPLE_SIZE				0x1000
#define READ_SAMPLE_MAX_COMPRESSED_SIZE	(READ_SAMPLE_SIZE / 4)
#define READ_RESPONSE_HEADER_SIZE		(offsetof(read_response_t, data) - FRAME_HEADER_SIZE)

typedef struct read_response_t read_response_t;
typedef struct read_slot_t read_slot_t;

struct read_response_t {
	uint8_t frame_header[FRAME_HEADER_SIZE];
	uint32_t encoding;
	uint32_t data_hash;
	uint8_t data[PROTOCOL_MAX_CHUNK_SIZE];
	uint8_t frame_hash[FRAME_HASH_SIZE];
};

struct read_slot_t {
	bool is_prepared;
	range_request_t range;
	read_response_t *response;
	uint32_t payload_size;
	read_response_t raw;
	read_response_t compressed;
};

static read_slot_t read_slots[2];
static __SRAM_NOINIT uint16_t read_lz4_positions[LZ4_POSITION_COUNT];
static uint32_t read_next_slot;
static range_request_t read_prefetch_range;
static bool read_is_prefetch_pending;

static bool read_is_range_valid(const range_request_t *range) {
	return range->size <= PROTOCOL_MAX_CHUNK_SIZE && flash_is_range_valid(range->space, range->address, range->size);
}

static bool read_slot_can_compress_quickly(read_slot_t *slot, uint32_t size) {
	if (!link_is_usb() || size <= READ_SAMPLE_SIZE)
		return true;
	uint32_t sample_compressed_size = lz4_compress(
		read_lz4_positions, slot->raw.data, READ_SAMPLE_SIZE, slot->compressed.data, READ_SAMPLE_MAX_COMPRESSED_SIZE
	);
	return sample_compressed_size != 0;
}

static nor_result_t read_slot_prepare(read_slot_t *slot, const range_request_t *range) {
	uint32_t size = range->size;
	slot->is_prepared = false;
	nor_result_t result = flash_read(range->space, range->address, slot->raw.data, size);
	if (result.status != NOR_STATUS_DONE)
		return result;

	slot->raw.encoding = ENCODING_RAW;
	slot->raw.data_hash = xxh32(slot->raw.data, size, 0);

	uint32_t compressed_size = 0;
	if (size != 0 && read_slot_can_compress_quickly(slot, size))
		compressed_size = lz4_compress(read_lz4_positions, slot->raw.data, size, slot->compressed.data, size - 1);
	slot->compressed.encoding = ENCODING_LZ4;
	slot->compressed.data_hash = slot->raw.data_hash;

	slot->range = *range;
	slot->response = compressed_size != 0 ? &slot->compressed : &slot->raw;
	slot->payload_size = READ_RESPONSE_HEADER_SIZE + (compressed_size != 0 ? compressed_size : size);
	slot->is_prepared = true;
	return result;
}

void command_read(const frame_t *frame) {
	range_request_t range;
	if (frame->size != sizeof(range)) {
		protocol_send_error(frame->seq, ERROR_INVALID_ARGUMENT);
		return;
	}
	memcpy(&range, frame->payload, sizeof(range));
	if (!read_is_range_valid(&range)) {
		protocol_send_error(frame->seq, ERROR_INVALID_ARGUMENT);
		return;
	}

	read_slot_t *slot = &read_slots[read_next_slot];
	if (!slot->is_prepared || memcmp(&slot->range, &range, sizeof(range)) != 0) {
		nor_result_t result = read_slot_prepare(slot, &range);
		if (result.status != NOR_STATUS_DONE) {
			protocol_send_result(frame->seq, protocol_encode_flash_result(result));
			return;
		}
	}
	frame_send_async(FRAME_OK, frame->seq, slot->response, slot->payload_size);

	slot->is_prepared = false;
	read_next_slot ^= 1;
	read_prefetch_range = range;
	read_prefetch_range.address += range.size;
	read_is_prefetch_pending = range.size != 0 && read_is_range_valid(&read_prefetch_range);
}

void command_read_prefetch(void) {
	if (!read_is_prefetch_pending)
		return;

	read_is_prefetch_pending = false;
	read_slot_prepare(&read_slots[read_next_slot], &read_prefetch_range);
}

void command_read_cancel_prefetch(void) {
	read_is_prefetch_pending = false;
	read_slots[0].is_prepared = false;
	read_slots[1].is_prepared = false;
}
