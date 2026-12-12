#pragma once

#include <pmb887x.h>

#define MCI_DATA_WAIT_MS	1000
#define MCI_DATA_ERRORS ( \
	MCI_STATUS_DATACRCFAIL | \
	MCI_STATUS_DATATIMEOUT | \
	MCI_STATUS_TXUNDERRUN | \
	MCI_STATUS_RXOVERRUN | \
	MCI_STATUS_STARTBITERR \
)

uint32_t sd_transport_start(uint32_t *words, uint32_t total_words, bool is_write);
void sd_transport_abort(void);
bool sd_transport_move(uint32_t *words, uint32_t total_words, bool is_write);
