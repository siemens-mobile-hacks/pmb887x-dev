#include <string.h>

#include <common/lz4/lz4.h>
#include <common/md5/md5.h>

#include "../commands.h"
#include "../protocol.h"

typedef struct write_begin_request_t write_begin_request_t;
typedef struct write_data_request_t write_data_request_t;

struct write_begin_request_t {
	uint32_t address;
	uint32_t size;
	uint8_t space;
	uint8_t reserved[3];
	uint8_t md5[MD5_DIGEST_SIZE];
};

struct write_data_request_t {
	uint8_t encoding;
	uint8_t reserved[3];
	uint32_t offset;
	uint32_t size;
};

_Static_assert(sizeof(write_begin_request_t) == 28, "write begin request layout");
_Static_assert(sizeof(write_data_request_t) == 12, "write data request layout");

static bool is_session_open;
static flash_block_t session_block;
static uint8_t session_md5[MD5_DIGEST_SIZE];
static _Alignas(uint32_t) uint8_t session_data[FLASH_MAX_BLOCK_SIZE];

static bool is_session_data_valid(void) {
	uint8_t data_md5[MD5_DIGEST_SIZE];
	md5_t md5;
	md5_init(&md5);
	md5_update(&md5, session_data, session_block.nor.size);
	md5_finish(&md5, data_md5);
	return memcmp(data_md5, session_md5, sizeof(data_md5)) == 0;
}

void command_write_begin(const frame_t *frame) {
	write_begin_request_t request;
	if (frame->size != sizeof(request)) {
		protocol_send_error(frame->seq, ERROR_INVALID_ARGUMENT);
		return;
	}
	memcpy(&request, frame->payload, sizeof(request));

	flash_block_t block;
	bool is_block = flash_get_block(request.space, request.address, &block) &&
		block.address == request.address && block.nor.size == request.size;
	if (!is_block) {
		protocol_send_error(frame->seq, ERROR_INVALID_ARGUMENT);
		return;
	}

	session_block = block;
	memcpy(session_md5, request.md5, sizeof(session_md5));
	nor_result_t result = flash_read(request.space, block.address, session_data, block.nor.size);
	if (result.status != NOR_STATUS_DONE) {
		is_session_open = false;
		protocol_send_result(frame->seq, protocol_encode_flash_result(result));
		return;
	}
	uint32_t is_unchanged = is_session_data_valid();
	is_session_open = !is_unchanged;
	frame_send(FRAME_OK, frame->seq, &is_unchanged, sizeof(is_unchanged));
}

void command_write_data(const frame_t *frame) {
	write_data_request_t request;
	if (frame->size < sizeof(request)) {
		protocol_send_error(frame->seq, ERROR_INVALID_ARGUMENT);
		return;
	}
	memcpy(&request, frame->payload, sizeof(request));
	if (!is_session_open) {
		protocol_send_error(frame->seq, ERROR_NO_WRITE_SESSION);
		return;
	}
	if (request.offset > session_block.nor.size || request.size > session_block.nor.size - request.offset) {
		protocol_send_error(frame->seq, ERROR_INVALID_ARGUMENT);
		return;
	}

	const uint8_t *encoded = frame->payload + sizeof(request);
	uint32_t encoded_size = frame->size - sizeof(request);
	uint8_t *target = session_data + request.offset;
	bool is_decoded = false;
	if (request.encoding == ENCODING_RAW && encoded_size == request.size) {
		memcpy(target, encoded, request.size);
		is_decoded = true;
	} else if (request.encoding == ENCODING_LZ4) {
		is_decoded = lz4_decompress(encoded, encoded_size, target, request.size);
	}

	if (!is_decoded) {
		is_session_open = false;
		protocol_send_error(frame->seq, ERROR_INVALID_ARGUMENT);
		return;
	}
	frame_send(FRAME_OK, frame->seq, NULL, 0);
}

void command_write_end(const frame_t *frame) {
	if (!is_session_open) {
		protocol_send_error(frame->seq, ERROR_NO_WRITE_SESSION);
		return;
	}
	is_session_open = false;
	if (!is_session_data_valid()) {
		protocol_send_error(frame->seq, ERROR_HASH);
		return;
	}
	protocol_send_result(frame->seq, protocol_encode_flash_result(flash_block_write(&session_block, session_data)));
}
