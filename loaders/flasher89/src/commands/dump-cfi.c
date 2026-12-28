#include <string.h>

#include "../commands.h"
#include "../protocol.h"

static uint16_t words[NOR_CFI_DUMP_WORDS];

void command_dump_cfi(const frame_t *frame) {
	uint32_t address;
	if (frame->size != sizeof(address)) {
		protocol_send_error(frame->seq, ERROR_INVALID_ARGUMENT);
		return;
	}
	memcpy(&address, frame->payload, sizeof(address));

	const flash_window_t *window = flash_find_window(address);
	if (window == NULL) {
		protocol_send_error(frame->seq, ERROR_INVALID_ARGUMENT);
		return;
	}
	uint32_t word_count = nor_dump_cfi(window->die, words);
	frame_send(FRAME_OK, frame->seq, words, word_count * sizeof(words[0]));
}
