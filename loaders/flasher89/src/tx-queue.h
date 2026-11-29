#pragma once

#include <stdint.h>

#define TX_QUEUE_MAX_SEGMENTS	4

void tx_queue_push(const void *data, uint32_t size);
uint32_t tx_queue_get_segment_count(void);
const uint8_t *tx_queue_get_data(uint32_t *size);
void tx_queue_consume(uint32_t size);
void tx_queue_reset(void);
