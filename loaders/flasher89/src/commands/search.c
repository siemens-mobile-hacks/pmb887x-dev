#include <stddef.h>
#include <string.h>

#include "../commands.h"
#include "../protocol.h"

#define SEARCH_MAX_PATTERN_SIZE	0x200
#define SEARCH_FULL_MASK		0xFF
#define SEARCH_MAX_MATCHES		64
#define SEARCH_CHUNK_SIZE		(PROTOCOL_MAX_CHUNK_SIZE - SEARCH_MAX_PATTERN_SIZE)

typedef struct search_request_t search_request_t;
typedef struct search_response_t search_response_t;

struct search_request_t {
	range_request_t range;
	uint16_t pattern_size;
	uint16_t alignment;
};

struct search_response_t {
	uint32_t match_count;
	uint32_t addresses[SEARCH_MAX_MATCHES];
};

_Static_assert(sizeof(search_request_t) == 16, "search request layout");

static uint32_t search_find_anchor(const uint8_t *mask, uint32_t size) {
	for (uint32_t i = 0; i < size; i++) {
		if (mask[i] == SEARCH_FULL_MASK)
			return i;
	}
	return 0;
}

static bool search_is_match(const uint8_t *data, const uint8_t *pattern, const uint8_t *mask, uint32_t size) {
	for (uint32_t i = 0; i < size; i++) {
		if (((data[i] ^ pattern[i]) & mask[i]) != 0)
			return false;
	}
	return true;
}

void command_search(const frame_t *frame) {
	search_request_t request;
	if (frame->size < sizeof(request)) {
		protocol_send_error(frame->seq, ERROR_INVALID_ARGUMENT);
		return;
	}
	memcpy(&request, frame->payload, sizeof(request));

	uint32_t pattern_size = request.pattern_size;
	if (pattern_size == 0 || pattern_size > SEARCH_MAX_PATTERN_SIZE) {
		protocol_send_error(frame->seq, ERROR_INVALID_ARGUMENT);
		return;
	}
	if (frame->size != sizeof(request) + pattern_size * 2) {
		protocol_send_error(frame->seq, ERROR_INVALID_ARGUMENT);
		return;
	}
	uint32_t alignment = request.alignment;
	bool is_power_of_two = alignment != 0 && (alignment & (alignment - 1)) == 0;
	if (!is_power_of_two) {
		protocol_send_error(frame->seq, ERROR_INVALID_ARGUMENT);
		return;
	}
	if (!flash_is_range_valid(request.range.space, request.range.address, request.range.size)) {
		protocol_send_error(frame->seq, ERROR_INVALID_ARGUMENT);
		return;
	}

	uint8_t seq = frame->seq;
	const uint8_t *pattern = frame->payload + sizeof(request);
	const uint8_t *mask = pattern + pattern_size;
	uint32_t anchor = search_find_anchor(mask, pattern_size);
	uint8_t anchor_byte = pattern[anchor];
	uint8_t anchor_mask = mask[anchor];
	search_response_t response = { .match_count = 0 };
	uint32_t end = request.range.address + request.range.size;
	uint8_t *chunk = protocol_chunk + SEARCH_MAX_PATTERN_SIZE;
	uint32_t carry_size = 0;
	for (uint32_t address = request.range.address; address != end;) {
		uint32_t chunk_size = MIN(end - address, SEARCH_CHUNK_SIZE);
		nor_result_t result = flash_read(request.range.space, address, chunk, chunk_size);
		if (result.status != NOR_STATUS_DONE) {
			protocol_send_result(seq, protocol_encode_flash_result(result));
			return;
		}

		const uint8_t *buffer = chunk - carry_size;
		uint32_t buffer_address = address - carry_size;
		uint32_t buffer_size = carry_size + chunk_size;
		uint32_t offset = (alignment - buffer_address % alignment) % alignment;
		for (; offset + pattern_size <= buffer_size; offset += alignment) {
			if (((buffer[offset + anchor] ^ anchor_byte) & anchor_mask) != 0)
				continue;
			if (!search_is_match(buffer + offset, pattern, mask, pattern_size))
				continue;
			if (response.match_count < SEARCH_MAX_MATCHES)
				response.addresses[response.match_count] = buffer_address + offset;
			response.match_count++;
			protocol_report_busy();
		}

		carry_size = MIN(buffer_size, pattern_size - 1);
		memmove(chunk - carry_size, buffer + buffer_size - carry_size, carry_size);
		address += chunk_size;
		protocol_report_busy();
	}

	uint32_t address_count = MIN(response.match_count, SEARCH_MAX_MATCHES);
	uint32_t response_size = offsetof(search_response_t, addresses) + address_count * sizeof(response.addresses[0]);
	frame_send(FRAME_OK, seq, &response, response_size);
}
