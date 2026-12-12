#include "sd-transport.h"

#define MCI_FIFO_HALF_WORDS		8

uint32_t sd_transport_start(__attribute__((unused)) uint32_t *_words, __attribute__((unused)) uint32_t _total_words,
	__attribute__((unused)) bool _is_write
) {
	return 0;
}

void sd_transport_abort(void) {
	MCI_DATACTRL = 0;
}

static bool sd_transport_is_stuck(stopwatch_t start) {
	return (MCI_STATUS & MCI_DATA_ERRORS) != 0 || stopwatch_elapsed_ms(start) >= MCI_DATA_WAIT_MS;
}

bool sd_transport_move(uint32_t *words, uint32_t total_words, bool is_write) {
	uint32_t moved = 0;
	stopwatch_t start = stopwatch_get();
	while (moved < total_words) {
		if (is_write && (MCI_STATUS & MCI_STATUS_TXFIFOHALFEMPTY) != 0) {
			for (uint32_t i = 0; i < MCI_FIFO_HALF_WORDS; i++)
				MCI_FIFO(0) = words[moved++];
			continue;
		}
		uint32_t buffered = is_write ? 0 : total_words - moved - (MCI_FIFOCNT & MCI_FIFOCNT_DATACOUNT);
		if (buffered != 0) {
			for (uint32_t i = 0; i < buffered; i++)
				words[moved++] = MCI_FIFO(0);
		} else if (sd_transport_is_stuck(start)) {
			return false;
		} else {
			wdt_serve();
		}
	}
	return true;
}
