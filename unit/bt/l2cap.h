#pragma once

#include "acl.h"

#define L2CAP_MTU 672
#define L2CAP_TEST_PSM 0x10F1

struct l2cap_channel {
	struct acl_link *link;
	uint16_t remote;
	uint16_t peer_mtu;
	bool configured_in;
	bool configured_out;
};

struct l2cap_frame {
	uint16_t length;
	uint16_t cid;
	uint8_t data[L2CAP_MTU];
};

bool l2cap_connect(struct l2cap_channel *channel, uint16_t psm);
bool l2cap_disconnect(struct l2cap_channel *channel);
bool l2cap_send(struct l2cap_channel *channel, const void *data, size_t size);
bool l2cap_receive(struct l2cap_channel *channel, struct l2cap_frame *frame, stopwatch_t deadline);
bool l2cap_wait_closed(struct l2cap_channel *channel, uint32_t timeout_ms);
