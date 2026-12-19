#pragma once

#include "bt.h"

struct acl_link {
	struct bt_address peer;
	uint16_t handle;
	uint16_t mtu;
	uint16_t credits;
	uint16_t capacity;
	struct hci_acl incoming[HOST_ACL_COUNT];
	size_t head;
	size_t queued;
	size_t sent;
};

bool acl_wait_event(struct acl_link *link, uint8_t expected, struct hci_event *event, uint32_t timeout_ms);
bool acl_execute(
	struct acl_link *link,
	uint16_t opcode,
	const void *params,
	uint8_t length,
	uint8_t expected,
	void *result,
	size_t size
);
bool acl_connect(struct acl_link *link, const struct bt_address *peer);
bool acl_accept_pairing(struct acl_link *link, const uint8_t *pin);
bool acl_add_sco(struct acl_link *link, uint16_t *sco_handle);
bool acl_disconnect(struct acl_link *link, uint16_t handle);
bool acl_check_released(const struct acl_link *link);
bool acl_wait_complete(struct acl_link *link);
bool acl_send(struct acl_link *link, uint16_t flags, const void *data, uint16_t length);
bool acl_receive(struct acl_link *link, struct hci_acl *packet, stopwatch_t deadline);
bool acl_wait_full(struct acl_link *link);
bool acl_check_paused(struct acl_link *link);
