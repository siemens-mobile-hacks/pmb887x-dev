#include <bt/BRF6150.h>

#include "bt.h"
#include "h4.h"
#include "test.h"

#define BTSB_V007_SIZE 0x2D35
#define BTSB_V007_CRC 0xA8C7224A
#define BTSB_HEADER_SIZE 32
#define BTSB_MAGIC 0x42535442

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

static uint32_t brf6150_script_crc(const uint8_t *data) {
	uint32_t crc = 0xFFFFFFFF;
	for (size_t i = 0; i < BTSB_V007_SIZE; i++) {
		crc ^= data[i];
		for (size_t bit = 0; bit < 8; bit++)
			crc = (crc >> 1) ^ ((crc & 1) ? 0xEDB88320 : 0);
	}
	return ~crc;
}

static __SRAM const uint8_t *brf6150_find_script(void) {
	uint32_t select = EBU_ADDRSEL(0);
	if (!(select & EBU_ADDRSEL_REGENAB) || (select & EBU_ADDRSEL_BASE) != 0xA0000000)
		return NULL;
	uint32_t base = select & EBU_ADDRSEL_BASE;
	uint32_t mask = (select & EBU_ADDRSEL_MASK) >> EBU_ADDRSEL_MASK_SHIFT;
	size_t size = 1u << (27 - mask);
	printf("# Searching for BRF6150 patch ");
	const uint8_t *script = NULL;
	for (size_t offset = 0; offset + BTSB_V007_SIZE <= size; offset += 4) {
		if ((offset & 0xFFFF) == 0) {
			test_heartbeat();
			test_watchdog_serve();
			if (!test_check_invariant("CTS stays inactive in reset", !(USART_FCSTAT(USART1) & USART_FCSTAT_CTS)))
				return NULL;
		}
		uint32_t address = base + offset;
		if (MMIO32(address) != BTSB_MAGIC || MMIO32(address + 4) != 1)
			continue;
		if (brf6150_script_crc((const uint8_t *) address) == BTSB_V007_CRC) {
			script = (const uint8_t *) address;
			break;
		}
	}
	test_heartbeat_end();
	return script;
}

static bool brf6150_load_patch(const uint8_t *script) {
	if (!bt_board_set_reset(false))
		return false;
	if (!test_wait_for_flag(&USART_FCSTAT(USART1), USART_FCSTAT_CTS, 200)) {
		printf("# BRF6150 did not assert CTS after reset\n");
		return false;
	}

	const struct h4_command *command = NULL;
	size_t offset = BTSB_HEADER_SIZE;
	while (offset < BTSB_V007_SIZE) {
		if (BTSB_V007_SIZE - offset < sizeof(struct btsb_record))
			return false;
		const struct btsb_record *record = (const void *) (script + offset);
		offset += sizeof(*record);
		if (record->length > BTSB_V007_SIZE - offset)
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

	const uint8_t *script = brf6150_find_script();
	if (!test_check("BRF6150 patch v007 matches its CRC", script != NULL))
		return false;
	printf("# BRF6150 patch at %08lX\n", (uint32_t) script);
	if (!test_check("BRF6150 boots and executes the patch", brf6150_load_patch(script)))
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
