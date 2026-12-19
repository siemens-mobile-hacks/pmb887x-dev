#include <string.h>

#include "acl.h"
#include "test.h"

struct create_connection {
	struct bt_address peer;
	uint16_t packet_types;
	uint8_t repetition;
	uint8_t reserved;
	uint16_t clock;
	uint8_t role_switch;
} __attribute__((packed));

struct completed_packets {
	uint8_t count;
	uint16_t handle;
	uint16_t packets;
} __attribute__((packed));

struct max_slots_change {
	uint16_t handle;
	uint8_t slots;
} __attribute__((packed));

_Static_assert(sizeof(struct max_slots_change) == 3, "Max Slots Change");

struct disconnect_request {
	uint16_t handle;
	uint8_t reason;
} __attribute__((packed));

struct disconnection_complete {
	uint8_t status;
	uint16_t handle;
	uint8_t reason;
} __attribute__((packed));

_Static_assert(sizeof(struct create_connection) == 13, "Create Connection");
_Static_assert(sizeof(struct completed_packets) == 5, "Completed packets for one handle");
_Static_assert(sizeof(struct disconnect_request) == 3, "Disconnect");
_Static_assert(sizeof(struct disconnection_complete) == 4, "Disconnection Complete");

static bool acl_handle_event(struct acl_link *link, const struct hci_event *event) {
	switch (event->code) {
		case HCI_EV_NUM_COMP_PKTS: {
			const struct completed_packets *done = (const void *) event->data;
			if (event->length != sizeof(*done) || done->count != 1 || done->handle != link->handle)
				return false;
			if (!done->packets || done->packets > link->capacity - link->credits)
				return false;
			link->credits += done->packets;
			return true;
		}
		case HCI_EV_MAX_SLOT_CHANGE: {
			const struct max_slots_change *change = (const void *) event->data;
			if (event->length != sizeof(*change) || change->handle != link->handle)
				return false;
			return change->slots == 1 || change->slots == 3 || change->slots == 5;
		}
		case HCI_EV_DISCONN_COMPLETE:
			if (event->length == sizeof(struct disconnection_complete)) {
				const struct disconnection_complete *end = (const void *) event->data;
				printf("# Unexpected ACL disconnect, reason %02X\n", end->reason);
			}
			return false;
		case HCI_EV_HARDWARE_ERROR:
			printf("# Controller hardware error\n");
			return false;
		default:
			printf("# Unexpected HCI event %02X, %u bytes\n", event->code, event->length);
			return false;
	}
}

static enum hci_packet_type acl_read(struct acl_link *link, struct hci_event *event, stopwatch_t deadline) {
	struct hci_acl packet;
	enum hci_packet_type type = hci_receive_packet(event, &packet, deadline);
	if (type == HCI_ACL) {
		if ((packet.handle_flags & HCI_ACL_HANDLE_MASK) != link->handle)
			return HCI_RX_ERROR;
		if (link->queued == HOST_ACL_COUNT) {
			printf("# Controller exceeded the host ACL window\n");
			return HCI_RX_ERROR;
		}
		size_t tail = (link->head + link->queued) % HOST_ACL_COUNT;
		memcpy(&link->incoming[tail], &packet, offsetof(struct hci_acl, data) + packet.length);
		link->queued++;
	}
	return type;
}

static enum hci_packet_type acl_poll(struct acl_link *link, stopwatch_t deadline) {
	struct hci_event event;
	enum hci_packet_type type = acl_read(link, &event, deadline);
	if (type == HCI_EVENT && !acl_handle_event(link, &event))
		return HCI_RX_ERROR;
	return type;
}

bool acl_wait_event(struct acl_link *link, uint8_t expected, struct hci_event *event, uint32_t timeout_ms) {
	stopwatch_t deadline = stopwatch_get() + (stopwatch_t) timeout_ms * NS_PER_MS;
	while (stopwatch_get() < deadline) {
		enum hci_packet_type type = acl_read(link, event, deadline);
		if (type == HCI_RX_ERROR || type == HCI_RX_IDLE)
			return false;
		if (type == HCI_ACL)
			continue;
		if (event->code == expected)
			return true;
		if (!acl_handle_event(link, event))
			return false;
	}
	return false;
}

bool acl_execute(
	struct acl_link *link,
	uint16_t opcode,
	const void *params,
	uint8_t length,
	uint8_t expected,
	void *result,
	size_t size
) {
	if (!hci_send(opcode, params, length))
		return false;

	struct hci_event event;
	if (expected == HCI_EV_CMD_COMPLETE) {
		if (!acl_wait_event(link, HCI_EV_CMD_COMPLETE, &event, 500))
			return false;
		return hci_check_complete(&event, opcode, 0, result, size);
	}
	if (!acl_wait_event(link, HCI_EV_CMD_STATUS, &event, 500) || !hci_check_status(&event, opcode, 0))
		return false;
	if (!acl_wait_event(link, expected, &event, 8000) || event.length != size)
		return false;
	memcpy(result, event.data, size);
	return true;
}

bool acl_connect(struct acl_link *link, const struct bt_address *peer) {
	struct create_connection request = {
		.peer = *peer,
		.packet_types = HCI_DM1 | HCI_DH1 | HCI_DM3 | HCI_DH3 | HCI_DM5 | HCI_DH5,
		.repetition = HCI_PAGE_SCAN_R2,
	};
	struct connection_complete result;
	if (!acl_execute(link, HCI_OP_CREATE_CONN, &request, sizeof(request),
		HCI_EV_CONN_COMPLETE, &result, sizeof(result))) {
		return false;
	}
	if (result.status) {
		printf("# ACL connection failed with status %02X\n", result.status);
		return false;
	}
	if (result.type != ACL_LINK || result.encryption != HCI_ENCRYPTION_OFF)
		return false;
	if (memcmp(&result.peer, peer, sizeof(*peer)))
		return false;
	link->peer = *peer;
	link->handle = result.handle;
	printf("# ACL handle %04X, encryption %u\n", link->handle, result.encryption);
	return true;
}

/* Answers pairing that the peer starts with a PIN; the peer then switches encryption on. */
bool acl_accept_pairing(struct acl_link *link, const uint8_t *pin) {
	struct hci_event event;
	if (!acl_wait_event(link, HCI_EV_PIN_CODE_REQ, &event, 4000))
		return false;
	if (event.length != sizeof(link->peer) || memcmp(&link->peer, event.data, sizeof(link->peer)))
		return false;

	struct pin_reply reply = { .peer = link->peer, .length = BT_HOST_REPLY_SIZE };
	memcpy(reply.pin, pin, BT_HOST_REPLY_SIZE);
	struct bt_address peer;
	if (!acl_execute(link, HCI_OP_PIN_CODE_REPLY, &reply, sizeof(reply), HCI_EV_CMD_COMPLETE, &peer, sizeof(peer)))
		return false;
	if (memcmp(&link->peer, &peer, sizeof(peer)) || !acl_wait_event(link, HCI_EV_LINK_KEY_NOTIFY, &event, 4000))
		return false;

	const struct encryption_change *change = (const void *) event.data;
	return acl_wait_event(link, HCI_EV_ENCRYPT_CHANGE, &event, 3000) && event.length == sizeof(*change) &&
		!change->status && change->handle == link->handle && change->enabled;
}

bool acl_add_sco(struct acl_link *link, uint16_t *sco_handle) {
	struct add_sco request = { link->handle, HCI_HV3 };
	struct connection_complete result;
	if (!acl_execute(link, HCI_OP_ADD_SCO, &request, sizeof(request), HCI_EV_CONN_COMPLETE, &result, sizeof(result)))
		return false;
	*sco_handle = result.handle;
	return !result.status && result.type == SCO_LINK;
}

bool acl_disconnect(struct acl_link *link, uint16_t handle) {
	struct disconnect_request request = { handle, HCI_ERROR_REMOTE_USER_TERM };
	struct disconnection_complete result;
	if (!acl_execute(link, HCI_OP_DISCONNECT, &request, sizeof(request),
		HCI_EV_DISCONN_COMPLETE, &result, sizeof(result))) {
		return false;
	}
	printf("# Disconnect reason %02X\n", result.reason);
	return !result.status && result.handle == handle && result.reason == HCI_ERROR_LOCAL_HOST_TERM;
}

bool acl_check_released(const struct acl_link *link) {
	struct disconnect_request request = { link->handle, HCI_ERROR_REMOTE_USER_TERM };
	if (!hci_send(HCI_OP_DISCONNECT, &request, sizeof(request)))
		return false;
	struct hci_event event;
	if (!hci_receive(&event, stopwatch_get() + 500 * NS_PER_MS))
		return false;
	return hci_check_status(&event, HCI_OP_DISCONNECT, HCI_ERROR_UNKNOWN_CONN_ID);
}

static bool acl_wait_credits(struct acl_link *link, uint16_t minimum) {
	stopwatch_t deadline = stopwatch_get() + 2000 * NS_PER_MS;
	while (link->credits < minimum) {
		enum hci_packet_type type = acl_poll(link, deadline);
		if (type == HCI_RX_ERROR || type == HCI_RX_IDLE)
			return false;
	}
	return true;
}

bool acl_send(struct acl_link *link, uint16_t flags, const void *data, uint16_t length) {
	if (length > link->mtu || !acl_wait_credits(link, 1))
		return false;
	if (!hci_send_acl(link->handle | flags, data, length))
		return false;
	link->credits--;
	link->sent++;
	return true;
}

bool acl_receive(struct acl_link *link, struct hci_acl *packet, stopwatch_t deadline) {
	while (!link->queued) {
		enum hci_packet_type type = acl_poll(link, deadline);
		if (type == HCI_RX_ERROR || type == HCI_RX_IDLE)
			return false;
	}
	const struct hci_acl *next = &link->incoming[link->head];
	memcpy(packet, next, offsetof(struct hci_acl, data) + next->length);
	link->head = (link->head + 1) % HOST_ACL_COUNT;
	link->queued--;

	struct completed_packets done = { .count = 1, .handle = link->handle, .packets = 1 };
	return hci_send(HCI_OP_HOST_NUM_COMPL_PKTS, &done, sizeof(done));
}

bool acl_wait_complete(struct acl_link *link) {
	return acl_wait_credits(link, link->capacity);
}

bool acl_wait_full(struct acl_link *link) {
	stopwatch_t deadline = stopwatch_get() + 2000 * NS_PER_MS;
	while (link->queued < HOST_ACL_COUNT) {
		enum hci_packet_type type = acl_poll(link, deadline);
		if (type == HCI_RX_ERROR || type == HCI_RX_IDLE)
			return false;
	}
	return true;
}

bool acl_check_paused(struct acl_link *link) {
	stopwatch_t deadline = stopwatch_get() + 150 * NS_PER_MS;
	enum hci_packet_type type;
	do {
		type = acl_poll(link, deadline);
	} while (type == HCI_EVENT);
	return type == HCI_RX_IDLE;
}
