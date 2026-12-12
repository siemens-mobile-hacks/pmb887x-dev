#include <string.h>

#include "link.h"
#include "test.h"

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

struct remote_features {
	uint8_t status;
	uint16_t handle;
	uint8_t features[8];
} __attribute__((packed));

struct remote_version {
	uint8_t status;
	uint16_t handle;
	uint8_t version;
	uint16_t manufacturer;
	uint16_t subversion;
} __attribute__((packed));

struct link_rssi {
	uint16_t handle;
	int8_t rssi;
} __attribute__((packed));

struct afh_map {
	uint16_t handle;
	uint8_t mode;
	uint8_t channels[10];
} __attribute__((packed));

_Static_assert(sizeof(struct remote_name_request) == 10, "Remote Name Request");
_Static_assert(sizeof(struct remote_name_complete) == 255, "Remote Name Request Complete");
_Static_assert(sizeof(struct remote_features) == 11, "Read Remote Supported Features Complete");
_Static_assert(sizeof(struct remote_version) == 8, "Read Remote Version Information Complete");
_Static_assert(sizeof(struct link_rssi) == 3, "Read RSSI");
_Static_assert(sizeof(struct afh_map) == 13, "Read AFH Channel Map");

static void bt_remote(struct acl_link *link) {
	struct remote_version version;
	if (!test_check("Read remote LMP version",
		acl_execute(link, HCI_OP_READ_REMOTE_VERSION, &link->handle, sizeof(link->handle),
			HCI_EV_REMOTE_VERSION, &version, sizeof(version)) &&
		!version.status && version.handle == link->handle)) {
		return;
	}
	printf("# Peer LMP version %u, manufacturer %04X, revision %04X\n",
		version.version, version.manufacturer, version.subversion);

	struct remote_features features;
	if (!test_check("Read remote LMP features",
		acl_execute(link, HCI_OP_READ_REMOTE_FEATURES, &link->handle, sizeof(link->handle),
			HCI_EV_REMOTE_FEATURES, &features, sizeof(features)) &&
		!features.status && features.handle == link->handle)) {
		return;
	}

	struct remote_name_request request = { .peer = link->peer, .repetition = HCI_PAGE_SCAN_R1 };
	struct remote_name_complete reply;
	if (!test_check("Remote name request completes for the connected host",
		acl_execute(link, HCI_OP_REMOTE_NAME_REQ, &request, sizeof(request),
			HCI_EV_REMOTE_NAME, &reply, sizeof(reply)) &&
		!reply.status && !memcmp(&reply.peer, &link->peer, sizeof(reply.peer)))) {
		return;
	}

	USART_RXFCON(USART0) |= USART_RXFCON_RXFFLU;
	printf("# HOST-CMD: BEGIN\n# HOST-CMD: BT_REMOTE %u %u %u ",
		version.version, version.manufacturer, version.subversion);
	for (size_t i = 0; i < sizeof(features.features); i++)
		printf("%02x", features.features[i]);
	printf(" ");
	for (size_t i = 0; i < sizeof(reply.name) && reply.name[i]; i++)
		printf("%02x", reply.name[i]);
	printf("\n# HOST-CMD: END\n");
	test_check("Remote version, features and name match the host adapter", bt_wait_exchange());

	struct link_rssi signal;
	if (!test_check("Read RSSI for the connected handle",
		acl_execute(link, HCI_OP_READ_RSSI, &link->handle, sizeof(link->handle),
			HCI_EV_CMD_COMPLETE, &signal, sizeof(signal)) &&
		signal.handle == link->handle)) {
		return;
	}
	printf("# Link RSSI %d dB\n", signal.rssi);

	uint16_t unused = 0x0EFF;
	struct hci_event event;
	if (!test_check("Reject RSSI for an unused handle",
		hci_send(HCI_OP_READ_RSSI, &unused, sizeof(unused)) &&
		acl_wait_event(link, HCI_EV_CMD_COMPLETE, &event, 500) &&
		hci_check_complete(&event, HCI_OP_READ_RSSI, HCI_ERROR_UNKNOWN_CONN_ID, &signal, sizeof(signal)))) {
		return;
	}

	struct afh_map map;
	if (!test_check("AFH is enabled on the connected handle",
		acl_execute(link, HCI_OP_READ_AFH_CHANNEL_MAP, &link->handle, sizeof(link->handle),
			HCI_EV_CMD_COMPLETE, &map, sizeof(map)) &&
		map.handle == link->handle && map.mode == HCI_AFH_ENABLED)) {
		return;
	}
	size_t used = 0;
	for (size_t i = 0; i < sizeof(map.channels); i++)
		used += __builtin_popcount(map.channels[i]);
	printf("# AFH uses %u channels\n", used);
	test_check("AFH uses at least 20 of the 79 RF channels", !(map.channels[9] & 0x80) && used >= 20);
}

void bt_test(const struct bt_controller *controller) {
	bt_test_link(controller, NULL, 0, bt_remote);
}
