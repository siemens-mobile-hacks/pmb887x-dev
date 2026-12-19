#pragma once

#include <pmb887x.h>
#include <bt-hci.h>

enum hci_packet_type {
	HCI_RX_ERROR,
	HCI_RX_IDLE,
	HCI_EVENT,
	HCI_ACL,
};

#define HOST_ACL_COUNT 5
#define HOST_ACL_SIZE 339

struct hci_acl {
	uint16_t handle_flags;
	uint16_t length;
	uint8_t data[HOST_ACL_SIZE];
};

struct bt_address {
	uint8_t bytes[6];
};

struct remote_name_request {
	struct bt_address peer;
	uint8_t repetition;
	uint8_t reserved;
	uint16_t clock;
} __attribute__((packed));

struct remote_name_complete {
	uint8_t status;
	struct bt_address peer;
	uint8_t name[HCI_MAX_NAME_LENGTH];
};

_Static_assert(sizeof(struct remote_name_request) == 10, "Remote Name Request");
_Static_assert(sizeof(struct remote_name_complete) == 255, "Remote Name Request Complete");

struct authentication_complete {
	uint8_t status;
	uint16_t handle;
} __attribute__((packed));

_Static_assert(sizeof(struct authentication_complete) == 3, "Authentication Complete");

struct connection_complete {
	uint8_t status;
	uint16_t handle;
	struct bt_address peer;
	uint8_t type;
	uint8_t encryption;
} __attribute__((packed));

_Static_assert(sizeof(struct connection_complete) == 11, "Connection Complete");

struct add_sco {
	uint16_t acl_handle;
	uint16_t packet_types;
};

_Static_assert(sizeof(struct add_sco) == 4, "Add SCO Connection");

struct pin_reply {
	struct bt_address peer;
	uint8_t length;
	uint8_t pin[16];
};

struct encryption_request {
	uint16_t handle;
	uint8_t enabled;
} __attribute__((packed));

struct link_key {
	struct bt_address peer;
	uint8_t key[HCI_LINK_KEY_SIZE];
};

struct key_notification {
	struct link_key link;
	uint8_t type;
};

struct encryption_change {
	uint8_t status;
	uint16_t handle;
	uint8_t enabled;
} __attribute__((packed));

_Static_assert(sizeof(struct encryption_request) == 3, "Set Connection Encryption");
_Static_assert(sizeof(struct link_key) == 22, "Link Key Request Reply");
_Static_assert(sizeof(struct pin_reply) == 23, "PIN Code Request Reply");
_Static_assert(sizeof(struct key_notification) == 23, "Link Key Notification");
_Static_assert(sizeof(struct encryption_change) == 4, "Encryption Change");

struct hci_event {
	uint8_t code;
	uint8_t length;
	uint8_t data[HCI_MAX_EVENT_PLEN];
};

struct hci_version {
	uint8_t hci_version;
	uint16_t hci_revision;
	uint8_t lmp_version;
	uint16_t manufacturer;
	uint16_t lmp_subversion;
} __attribute__((packed));

_Static_assert(sizeof(struct hci_version) == 8, "HCI local version information");

struct buffer_size {
	uint16_t acl_size;
	uint8_t sco_size;
	uint16_t acl_count;
	uint16_t sco_count;
} __attribute__((packed));

_Static_assert(sizeof(struct buffer_size) == 7, "HCI buffer size");

bool hci_send_acl(uint16_t handle_flags, const void *data, uint16_t length);
enum hci_packet_type hci_receive_packet(struct hci_event *event, struct hci_acl *acl, stopwatch_t deadline);
bool hci_send(uint16_t opcode, const void *params, uint8_t length);
bool hci_receive(struct hci_event *event, stopwatch_t deadline);
bool hci_check_status(const struct hci_event *event, uint16_t opcode, uint8_t expected);
bool hci_check_complete(const struct hci_event *event, uint16_t opcode, uint8_t status, void *reply, size_t size);
bool hci_expect_complete(uint16_t opcode, uint8_t status, void *reply, size_t size, uint32_t timeout_ms);
bool hci_command(uint16_t opcode, const void *params, uint8_t length, void *reply, size_t size, uint32_t timeout_ms);
void bt_print_address(const struct bt_address *address);
