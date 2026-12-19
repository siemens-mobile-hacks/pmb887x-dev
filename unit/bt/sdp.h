#pragma once

#include "l2cap.h"

enum sdp_service_class {
	SDP_HANDSFREE_AUDIO_GATEWAY = 0x111F,
};

bool sdp_find_rfcomm_channel(struct acl_link *link, uint16_t service_class, uint8_t *channel);
