#include <string.h>

#include <common/lz4/lz4.h>

#include "../commands.h"
#include "../protocol.h"

typedef struct read_response_t read_response_t;

struct read_response_t {
	uint32_t encoding;
	uint8_t data[PROTOCOL_MAX_CHUNK_SIZE];
};

static read_response_t response;

void command_read(const frame_t *frame) {
	range_request_t range;
	if (frame->size != sizeof(range)) {
		protocol_send_error(frame->seq, ERROR_INVALID_ARGUMENT);
		return;
	}
	memcpy(&range, frame->payload, sizeof(range));
	if (range.size > PROTOCOL_MAX_CHUNK_SIZE) {
		protocol_send_error(frame->seq, ERROR_INVALID_ARGUMENT);
		return;
	}
	if (!flash_is_range_valid(range.space, range.address, range.size)) {
		protocol_send_error(frame->seq, ERROR_INVALID_ARGUMENT);
		return;
	}

	const uint8_t *data = flash_read(range.space, range.address, protocol_chunk, range.size);
	uint32_t data_size = range.size == 0 ? 0 : lz4_compress(data, range.size, response.data, range.size - 1);
	response.encoding = ENCODING_LZ4;
	if (data_size == 0) {
		memcpy(response.data, data, range.size);
		data_size = range.size;
		response.encoding = ENCODING_RAW;
	}
	frame_send(FRAME_OK, frame->seq, &response, sizeof(response.encoding) + data_size);
}
