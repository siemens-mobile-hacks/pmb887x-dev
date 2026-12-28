#include <string.h>

#include <common/md5/md5.h>

#include "../commands.h"
#include "../protocol.h"

void command_hash(const frame_t *frame) {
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
	md5_t md5;
	md5_init(&md5);
	for (uint32_t address = range.address; address != end;) {
		uint32_t size = MIN(end - address, PROTOCOL_MAX_CHUNK_SIZE);
		nor_result_t result = flash_read(range.space, address, protocol_chunk, size);
		if (result.status != NOR_STATUS_DONE) {
			protocol_send_result(seq, protocol_encode_flash_result(result));
			return;
		}
		md5_update(&md5, protocol_chunk, size);
		address += size;
		protocol_report_busy();
	}

	uint8_t digest[MD5_DIGEST_SIZE];
	md5_finish(&md5, digest);
	frame_send(FRAME_OK, seq, digest, sizeof(digest));
}
