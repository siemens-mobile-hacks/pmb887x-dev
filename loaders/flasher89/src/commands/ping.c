#include "../commands.h"

void command_ping(const frame_t *frame) {
	frame_send(FRAME_OK, frame->seq, frame->payload, frame->size);
}
