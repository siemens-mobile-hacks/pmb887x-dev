#include "tx-queue.h"

#include <stddef.h>

typedef struct tx_queue_segment_t tx_queue_segment_t;

struct tx_queue_segment_t {
	const uint8_t *data;
	uint32_t size;
};

static tx_queue_segment_t tx_queue_segments[TX_QUEUE_MAX_SEGMENTS];
static uint32_t tx_queue_first_segment;
static volatile uint32_t tx_queue_segment_count;
static uint32_t tx_queue_segment_offset;

void tx_queue_push(const void *data, uint32_t size) {
	uint32_t index = (tx_queue_first_segment + tx_queue_segment_count) % TX_QUEUE_MAX_SEGMENTS;
	tx_queue_segments[index] = (tx_queue_segment_t) { .data = data, .size = size };
	tx_queue_segment_count++;
}

uint32_t tx_queue_get_segment_count(void) {
	return tx_queue_segment_count;
}

const uint8_t *tx_queue_get_data(uint32_t *size) {
	if (tx_queue_segment_count == 0) {
		*size = 0;
		return NULL;
	}

	const tx_queue_segment_t *segment = &tx_queue_segments[tx_queue_first_segment];
	*size = segment->size - tx_queue_segment_offset;
	return segment->data + tx_queue_segment_offset;
}

void tx_queue_consume(uint32_t size) {
	tx_queue_segment_offset += size;
	if (tx_queue_segment_offset == tx_queue_segments[tx_queue_first_segment].size) {
		tx_queue_segment_offset = 0;
		tx_queue_first_segment = (tx_queue_first_segment + 1) % TX_QUEUE_MAX_SEGMENTS;
		tx_queue_segment_count--;
	}
}

void tx_queue_reset(void) {
	tx_queue_segment_offset = 0;
	tx_queue_segment_count = 0;
}
