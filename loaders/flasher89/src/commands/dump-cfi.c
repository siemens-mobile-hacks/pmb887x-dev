#include <string.h>

#include "../commands.h"
#include "../protocol.h"

static uint16_t words[FLASH_MAX_CFI_DUMP_WORDS];

void command_dump_cfi(const frame_t *frame) {
	uint32_t address;
	if (frame->size != sizeof(address)) {
		protocol_send_error(frame->seq, ERROR_INVALID_ARGUMENT);
		return;
	}
	memcpy(&address, frame->payload, sizeof(address));

	uint32_t word_count = flash_dump_cfi(address, words);
	if (word_count == 0) {
		protocol_send_error(frame->seq, ERROR_INVALID_ARGUMENT);
		return;
	}
	frame_send(FRAME_OK, frame->seq, words, word_count * sizeof(words[0]));
}
