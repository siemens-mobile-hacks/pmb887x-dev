#include <stddef.h>

#include "../clocks.h"
#include "../commands.h"
#include "../link.h"

void command_exit(const frame_t *frame) {
	frame_send(FRAME_OK, frame->seq, NULL, 0);
	link_flush();
	clocks_reset_cpu();
}
