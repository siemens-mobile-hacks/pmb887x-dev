#include <bt/BRF6150.h>

#include "bt.h"
#include "h4.h"
#include "test.h"

#define BTSB_HEADER_SIZE 32

extern const uint8_t brf6150_init_script[];
extern const uint8_t brf6150_init_script_end[];

static const struct hci_version BT_VERSION = {
	.hci_version = 2,
	.hci_revision = 0,
	.lmp_version = 2,
	.manufacturer = 0x000D,
	.lmp_subversion = 0x0E1B,
};
static const uint8_t BT_FEATURES[8] = { 0xFF, 0xFF, 0x2D, 0xF8, 0x1B, 0x18, 0, 0x80 };
static const struct buffer_size BT_BUFFERS = { .acl_size = 339, .sco_size = 180, .acl_count = 6, .sco_count = 4 };

struct link_key_request {
	struct bt_address address;
	uint8_t all;
};

struct link_key_count {
	uint16_t capacity;
	uint16_t stored;
};

_Static_assert(sizeof(struct link_key_request) == 7, "Stored link key request");
_Static_assert(sizeof(struct link_key_count) == 4, "Stored link key count");

enum btsb_action {
	BTSB_SEND = 1,
	BTSB_WAIT = 2,
	BTSB_SERIAL = 3,
	BTSB_COMMENT = 6,
};

struct btsb_record {
	uint16_t action;
	uint16_t length;
	uint8_t data[];
} __attribute__((packed));

struct btsb_serial {
	uint32_t baud;
	uint32_t flow;
} __attribute__((packed));

struct btsb_wait {
	uint32_t timeout_ms;
	uint32_t size;
	uint8_t response[7];
} __attribute__((packed));

_Static_assert(sizeof(struct btsb_record) == 4, "BTSB record header");
_Static_assert(sizeof(struct btsb_serial) == 8, "BTSB serial settings");
_Static_assert(sizeof(struct btsb_wait) == 15, "BTSB command response");

static bool brf6150_load_patch(const uint8_t *script, size_t size) {
	if (!bt_board_set_reset(false))
		return false;
	if (!test_wait_for_flag(&USART_FCSTAT(USART1), USART_FCSTAT_CTS, 200)) {
		printf("# BRF6150 did not assert CTS after reset\n");
		return false;
	}

	const struct h4_command *command = NULL;
	size_t offset = BTSB_HEADER_SIZE;
	while (offset < size) {
		if (size - offset < sizeof(struct btsb_record))
			return false;
		const struct btsb_record *record = (const void *) (script + offset);
		offset += sizeof(*record);
		if (record->length > size - offset)
			return false;
		switch (record->action) {
			case BTSB_SEND:
				command = (const void *) record->data;
				if (record->length < sizeof(*command) || record->length != sizeof(*command) + command->length)
					return false;
				break;
			case BTSB_WAIT: {
				const struct btsb_wait *wait = (const void *) record->data;
				if (!command || record->length != sizeof(*wait))
					return false;
				if (!hci_command(command->opcode, command->params, command->length, NULL, 0, wait->timeout_ms)) {
					printf("# BRF6150 patch failed at offset %04X\n", offset);
					return false;
				}
				command = NULL;
				break;
			}
			case BTSB_SERIAL: {
				const struct btsb_serial *serial = (const void *) record->data;
				if (record->length != sizeof(*serial) || serial->flow != 1)
					return false;
				h4_set_speed(serial->baud);
				break;
			}
			case BTSB_COMMENT:
				break;
			default:
				return false;
		}
		offset += record->length;
	}
	return command == NULL;
}

static bool brf6150_check_empty_keys(void) {
	static const struct link_key_request ALL = { .all = HCI_ALL_KEYS };
	struct link_key_count count;
	if (!hci_command(HCI_OP_READ_STORED_LINK_KEY, &ALL, sizeof(ALL), &count, sizeof(count), 500))
		return false;
	if (count.stored)
		return false;

	uint16_t deleted;
	if (!hci_command(HCI_OP_DELETE_STORED_LINK_KEY, &ALL, sizeof(ALL), &deleted, sizeof(deleted), 500))
		return false;
	return deleted == 0;
}

bool bt_controller_init(struct bt_controller *controller) {
	static const struct buffer_size HOST = { .acl_size = HOST_ACL_SIZE, .acl_count = HOST_ACL_COUNT };
	static const uint8_t SYSTEM_STATUS_PREFIX[] = {
		0x04, 0x1B, 0x04, 0x05, 0x90, 0x65, 0x01, 0x01, 0x02, 0x00,
		0x01, 0x01, 0x00, 0x3B, 0x2B, 0x0E, 0x00, 0x03,
	};
	static const uint8_t PATCH_VERSION[] = { 0xFF, 0x00, 0x04, 0x1B, 0x22, 0x04 };
	static const uint8_t ACL_FLOW_CONTROL = HCI_FLOW_ACL;
	static const uint8_t MAX_VOICE_CONNECTIONS = 1;
	static const uint8_t AFH = HCI_AFH_ENABLED;

	size_t script_size = brf6150_init_script_end - brf6150_init_script;
	if (!test_check("BRF6150 boots and executes the patch", brf6150_load_patch(brf6150_init_script, script_size)))
		return false;

	if (!hci_command(HCI_OP_READ_LOCAL_VERSION, NULL, 0, &controller->version, sizeof(controller->version), 500))
		return false;
	if (!hci_command(HCI_OP_HOST_BUFFER_SIZE, &HOST, sizeof(HOST), NULL, 0, 500))
		return false;
	if (!hci_command(HCI_OP_HC2H_FLOW_CONTROL, &ACL_FLOW_CONTROL, 1, NULL, 0, 500))
		return false;
	if (!hci_command(HCI_OP_READ_BUFFER_SIZE, NULL, 0, &controller->buffers, sizeof(controller->buffers), 500))
		return false;
	if (!brf6150_check_empty_keys())
		return false;
	if (!hci_command(BRF6150_SET_MAX_VOICE_CONNECTIONS, &MAX_VOICE_CONNECTIONS, 1, NULL, 0, 500))
		return false;
	if (!hci_command(HCI_OP_READ_LOCAL_FEATURES, NULL, 0, controller->features, sizeof(controller->features), 500))
		return false;
	if (!hci_command(HCI_OP_WRITE_AFH_ASSESSMENT, &AFH, 1, NULL, 0, 500))
		return false;

	uint8_t reply[20];
	if (!hci_command(BRF6150_GET_SYSTEM_STATUS, NULL, 0, reply, sizeof(reply), 500))
		return false;
	if (!test_eq_memory("BRF6150 system status", SYSTEM_STATUS_PREFIX, reply, sizeof(SYSTEM_STATUS_PREFIX)))
		return false;
	if (!hci_command(BRF6150_READ_PATCH_VERSION, NULL, 0, reply, sizeof(PATCH_VERSION), 500))
		return false;
	if (!test_eq_memory("BRF6150 patch version", PATCH_VERSION, reply, sizeof(PATCH_VERSION)))
		return false;
	return hci_command(HCI_OP_READ_BD_ADDR, NULL, 0, &controller->local, sizeof(controller->local), 500);
}

void bt_controller_check(const struct bt_controller *controller) {
	test_id_u32("Bluetooth manufacturer", BT_VERSION.manufacturer, controller->version.manufacturer);
	test_eq_memory("Controller version and revision", &BT_VERSION, &controller->version, sizeof(BT_VERSION));
	test_eq_memory("Supported LMP features", BT_FEATURES, controller->features, sizeof(BT_FEATURES));
	test_eq_memory("ACL and SCO buffer sizes and counts", &BT_BUFFERS, &controller->buffers, sizeof(BT_BUFFERS));
}
