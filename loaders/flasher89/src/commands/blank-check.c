#include <string.h>

#include "../commands.h"
#include "../protocol.h"

#define BLANK_BYTE	0xFF

static bool is_filled(const uint8_t *data, uint32_t size, uint8_t value) {
	for (uint32_t i = 0; i < size; i++) {
		if (data[i] != value)
			return false;
	}
	return true;
}

void command_blank_check(const frame_t *frame) {
	range_request_t range;
	if (frame->size != sizeof(range)) {
		protocol_send_error(frame->seq, ERROR_INVALID_ARGUMENT);
		return;
	}
	memcpy(&range, frame->payload, sizeof(range));
	if (!flash_is_range_valid(range.space, range.address, range.size)) {
		protocol_send_error(frame->seq, ERROR_INVALID_ARGUMENT);
		return;
	}

	uint8_t seq = frame->seq;
	uint32_t end = range.address + range.size;
	uint32_t is_blank = true;
	for (uint32_t address = range.address; address != end && is_blank;) {
		uint32_t size = MIN(end - address, PROTOCOL_MAX_CHUNK_SIZE);
		nor_result_t result = flash_read(range.space, address, protocol_chunk, size);
		if (result.status != NOR_STATUS_DONE) {
			protocol_send_result(seq, protocol_encode_flash_result(result));
			return;
		}
		is_blank = is_filled(protocol_chunk, size, BLANK_BYTE);
		address += size;
		protocol_report_busy();
	}
	frame_send(FRAME_OK, seq, &is_blank, sizeof(is_blank));
}
