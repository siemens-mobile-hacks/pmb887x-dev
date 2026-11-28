#include "../commands.h"
#include "../link.h"
#include "../protocol.h"
#include "../watchdog.h"

void command_exit(const frame_t *frame) {
	frame_send(FRAME_OK, frame->seq, NULL, 0);
	link_flush();
	watchdog_halt();
}
