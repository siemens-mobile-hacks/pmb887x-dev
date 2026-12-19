#pragma once

#include "l2cap.h"

#define RFCOMM_FRAME_MTU 96

struct rfcomm_session {
	struct l2cap_channel channel;
	uint8_t dlci;
	uint16_t credits;
	uint16_t mtu;
	uint16_t received_frames;
	bool peer_status;
	bool local_status;
};

bool rfcomm_start(struct rfcomm_session *session, struct acl_link *link);
bool rfcomm_negotiate(struct rfcomm_session *session, uint8_t channel);
bool rfcomm_open_channel(struct rfcomm_session *session);
bool rfcomm_exchange_status(struct rfcomm_session *session);
bool rfcomm_connect(struct rfcomm_session *session, struct acl_link *link, uint8_t channel);
bool rfcomm_write(struct rfcomm_session *session, const void *data, size_t size);
bool rfcomm_read(struct rfcomm_session *session, void *data, size_t capacity, size_t *received, uint32_t timeout_ms);
bool rfcomm_close_channel(struct rfcomm_session *session);
bool rfcomm_disconnect(struct rfcomm_session *session);
bool rfcomm_wait_closed(struct rfcomm_session *session, uint32_t timeout_ms);
