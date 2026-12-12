#pragma once

#include <pmb887x.h>

enum hci_opcode {
	HCI_INQUIRY = 0x0401,
	HCI_INQUIRY_CANCEL = 0x0402,
	HCI_CREATE_CONNECTION = 0x0405,
	HCI_DISCONNECT = 0x0406,
	HCI_ADD_SCO = 0x0407,
	HCI_ACCEPT_CONNECTION_REQUEST = 0x0409,
	HCI_REJECT_CONNECTION_REQUEST = 0x040A,
	HCI_LINK_KEY_REPLY = 0x040B,
	HCI_LINK_KEY_NEGATIVE = 0x040C,
	HCI_PIN_REPLY = 0x040D,
	HCI_PIN_NEGATIVE = 0x040E,
	HCI_AUTHENTICATION_REQUESTED = 0x0411,
	HCI_SET_ENCRYPTION = 0x0413,
	HCI_REMOTE_NAME_REQUEST = 0x0419,
	HCI_READ_REMOTE_FEATURES = 0x041B,
	HCI_READ_REMOTE_VERSION = 0x041D,
	HCI_SNIFF_MODE = 0x0803,
	HCI_EXIT_SNIFF_MODE = 0x0804,
	HCI_ROLE_DISCOVERY = 0x0809,
	HCI_READ_LINK_POLICY = 0x080C,
	HCI_WRITE_LINK_POLICY = 0x080D,
	HCI_RESET = 0x0C03,
	HCI_SET_EVENT_FILTER = 0x0C05,
	HCI_READ_STORED_LINK_KEY = 0x0C0D,
	HCI_DELETE_STORED_LINK_KEY = 0x0C12,
	HCI_WRITE_LOCAL_NAME = 0x0C13,
	HCI_READ_LOCAL_NAME = 0x0C14,
	HCI_READ_PAGE_TIMEOUT = 0x0C17,
	HCI_READ_SCAN_ENABLE = 0x0C19,
	HCI_WRITE_SCAN_ENABLE = 0x0C1A,
	HCI_READ_PAGE_ACTIVITY = 0x0C1B,
	HCI_WRITE_PAGE_ACTIVITY = 0x0C1C,
	HCI_READ_INQUIRY_ACTIVITY = 0x0C1D,
	HCI_WRITE_INQUIRY_ACTIVITY = 0x0C1E,
	HCI_READ_AUTH_ENABLE = 0x0C1F,
	HCI_WRITE_AUTH_ENABLE = 0x0C20,
	HCI_READ_ENCRYPTION_MODE = 0x0C21,
	HCI_WRITE_ENCRYPTION_MODE = 0x0C22,
	HCI_READ_CLASS = 0x0C23,
	HCI_WRITE_CLASS = 0x0C24,
	HCI_READ_VOICE_SETTING = 0x0C25,
	HCI_SET_CONTROLLER_TO_HOST_FLOW_CONTROL = 0x0C31,
	HCI_HOST_BUFFER_SIZE = 0x0C33,
	HCI_HOST_COMPLETED_PACKETS = 0x0C35,
	HCI_READ_SUPERVISION_TIMEOUT = 0x0C36,
	HCI_WRITE_SUPERVISION_TIMEOUT = 0x0C37,
	HCI_READ_IAC = 0x0C39,
	HCI_WRITE_IAC = 0x0C3A,
	HCI_READ_INQUIRY_SCAN_TYPE = 0x0C42,
	HCI_WRITE_INQUIRY_SCAN_TYPE = 0x0C43,
	HCI_READ_INQUIRY_MODE = 0x0C44,
	HCI_WRITE_INQUIRY_MODE = 0x0C45,
	HCI_READ_PAGE_SCAN_TYPE = 0x0C46,
	HCI_WRITE_PAGE_SCAN_TYPE = 0x0C47,
	HCI_READ_AFH_ASSESSMENT = 0x0C48,
	HCI_WRITE_AFH_ASSESSMENT = 0x0C49,
	HCI_READ_LOCAL_VERSION = 0x1001,
	HCI_READ_LOCAL_FEATURES = 0x1003,
	HCI_READ_BUFFER_SIZE = 0x1005,
	HCI_READ_BD_ADDR = 0x1009,
	HCI_READ_RSSI = 0x1405,
	HCI_READ_AFH_MAP = 0x1406,
};

enum hci_role {
	HCI_ROLE_CENTRAL = 0,
	HCI_ROLE_PERIPHERAL = 1,
};

enum hci_status {
	HCI_UNKNOWN_CONNECTION = 0x02,
	HCI_REJECTED_ADDRESS = 0x0F,
	HCI_INVALID_PARAMETERS = 0x12,
	HCI_REMOTE_USER_TERMINATED = 0x13,
	HCI_LOCAL_HOST_TERMINATED = 0x16,
	HCI_PAIRING_NOT_ALLOWED = 0x18,
};

enum hci_event_code {
	HCI_INQUIRY_COMPLETE = 0x01,
	HCI_INQUIRY_RESULT = 0x02,
	HCI_CONNECTION_COMPLETE = 0x03,
	HCI_CONNECTION_REQUEST = 0x04,
	HCI_DISCONNECTION_COMPLETE = 0x05,
	HCI_AUTHENTICATION_COMPLETE = 0x06,
	HCI_REMOTE_NAME_COMPLETE = 0x07,
	HCI_ENCRYPTION_CHANGE = 0x08,
	HCI_REMOTE_FEATURES_COMPLETE = 0x0B,
	HCI_REMOTE_VERSION_COMPLETE = 0x0C,
	HCI_COMMAND_COMPLETE = 0x0E,
	HCI_COMMAND_STATUS = 0x0F,
	HCI_HARDWARE_ERROR = 0x10,
	HCI_PACKETS_COMPLETED = 0x13,
	HCI_MODE_CHANGE = 0x14,
	HCI_PIN_REQUEST = 0x16,
	HCI_LINK_KEY_REQUEST = 0x17,
	HCI_LINK_KEY_NOTIFICATION = 0x18,
	HCI_MAX_SLOTS_CHANGE = 0x1B,
	HCI_INQUIRY_RESULT_RSSI = 0x22,
};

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

struct hci_event {
	uint8_t code;
	uint8_t length;
	uint8_t data[255];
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
