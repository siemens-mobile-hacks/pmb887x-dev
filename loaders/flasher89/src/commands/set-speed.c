#include <string.h>

#include "../commands.h"
#include "../protocol.h"
#include "../link.h"

void command_set_speed(const frame_t *frame) {
	uint32_t baud_rate;
	if (frame->size != sizeof(baud_rate)) {
		protocol_send_error(frame->seq, ERROR_INVALID_ARGUMENT);
		return;
	}
	memcpy(&baud_rate, frame->payload, sizeof(baud_rate));
	if (baud_rate == 0) {
		protocol_send_error(frame->seq, ERROR_INVALID_ARGUMENT);
		return;
	}

	frame_send(FRAME_OK, frame->seq, NULL, 0);
	link_set_speed(baud_rate);
}
