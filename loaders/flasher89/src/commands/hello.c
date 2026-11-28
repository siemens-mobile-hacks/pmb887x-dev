#include "../commands.h"
#include "../protocol.h"

typedef struct hello_response_t hello_response_t;

struct hello_response_t {
	uint32_t protocol_version;
	uint32_t chip_id;
	uint32_t max_chunk_size;
};

_Static_assert(sizeof(hello_response_t) == 12, "hello response layout");

void command_hello(const frame_t *frame) {
	hello_response_t response = {
		.protocol_version = PROTOCOL_VERSION,
		.chip_id = SCU_CHIPID,
		.max_chunk_size = PROTOCOL_MAX_CHUNK_SIZE,
	};
	frame_send(FRAME_OK, frame->seq, &response, sizeof(response));
}
