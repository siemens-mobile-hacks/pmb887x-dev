#pragma once

#include <pmb887x.h>

enum hcill_packet {
	HCILL_SLEEP_IND = 0x30,
	HCILL_SLEEP_ACK = 0x31,
	HCILL_WAKE_IND = 0x32,
	HCILL_WAKE_ACK = 0x33,
};

struct h4_command {
	uint8_t type;
	uint16_t opcode;
	uint8_t length;
	uint8_t params[];
} __attribute__((packed));

_Static_assert(sizeof(struct h4_command) == 4, "H4 command header");

void h4_init(uint32_t baud);
void h4_set_speed(uint32_t baud);
bool h4_wait_sleep(void);
bool h4_send_before_sleep_ack(uint16_t opcode);
bool h4_request_wake(bool allow_peer_wake);
bool h4_wait_peer_wake(void);
