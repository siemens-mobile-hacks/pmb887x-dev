#include <bt/BRF6150.h>
#include <string.h>

#include "acl.h"
#include "test.h"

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

static bool pairing_read(uint8_t *bytes) {
	stopwatch_t start = stopwatch_get();
	while (usart_get_rx_fifo_level(USART0) < 6) {
		if (stopwatch_elapsed_ms(start) >= 2400)
			return false;
		test_watchdog_serve();
	}
	usart_read(USART0, bytes, 6);
	static const uint8_t EMPTY[6] = { 0 };
	return memcmp(bytes, EMPTY, sizeof(EMPTY)) != 0;
}

static bool pairing_set_address(const struct bt_address *address) {
	struct bt_address reversed;
	for (size_t i = 0; i < sizeof(reversed.bytes); i++)
		reversed.bytes[i] = address->bytes[sizeof(reversed.bytes) - 1 - i];
	if (!hci_command(BRF6150_WRITE_BD_ADDR, &reversed, sizeof(reversed), NULL, 0, 50))
		return false;
	struct bt_address actual;
	if (!hci_command(HCI_OP_READ_BD_ADDR, NULL, 0, &actual, sizeof(actual), 500))
		return false;
	return !memcmp(&actual, address, sizeof(actual));
}

static bool pair(struct acl_link *link, struct link_key *saved) {
	struct pin_reply reply = { .peer = link->peer, .length = 6 };
	printf("# HOST-CMD: BEGIN\n# HOST-CMD: BT_PIN\n# HOST-CMD: END\n");
	if (!test_check("Start pairing with a one-time PIN", pairing_read(reply.pin)))
		return false;
	struct hci_event event;
	struct bt_address peer;
	if (!test_check("Receive PIN request from the connected host",
		acl_wait_event(link, HCI_EV_PIN_CODE_REQ, &event, 4000) && event.length == sizeof(peer) &&
		!memcmp(&link->peer, event.data, sizeof(peer)))) {
		return false;
	}
	if (!test_check("Supply the PIN for this peer",
		acl_execute(link, HCI_OP_PIN_CODE_REPLY, &reply, sizeof(reply), HCI_EV_CMD_COMPLETE, &peer, sizeof(peer)) &&
		!memcmp(&link->peer, &peer, sizeof(peer)))) {
		return false;
	}

	const struct key_notification *key = (const void *) event.data;
	if (!test_check("Receive a link key for the host",
		acl_wait_event(link, HCI_EV_LINK_KEY_NOTIFY, &event, 4000) && event.length == sizeof(*key) &&
		!memcmp(&link->peer, &key->link.peer, sizeof(key->link.peer)))) {
		return false;
	}
	if (!test_eq_u32("Legacy pairing produces a combination key", HCI_LK_COMBINATION, key->type))
		return false;
	*saved = key->link;
	const struct encryption_change *change = (const void *) event.data;
	return test_check("Host enables encryption on the paired ACL handle",
		acl_wait_event(link, HCI_EV_ENCRYPT_CHANGE, &event, 3000) && event.length == sizeof(*change) &&
		!change->status && change->handle == link->handle && change->enabled == HCI_ENCRYPTION_E0);
}

static void authenticate(struct acl_link *link, const struct link_key *saved) {
	struct bt_address peer;
	if (!test_check("Reconnected peer requests the saved key",
		acl_execute(link, HCI_OP_AUTH_REQUESTED, &link->handle, sizeof(link->handle),
			HCI_EV_LINK_KEY_REQ, &peer, sizeof(peer)) &&
		!memcmp(&peer, &saved->peer, sizeof(peer)))) {
		return;
	}
	if (!test_check("Supply the saved key for the same host",
		acl_execute(link, HCI_OP_LINK_KEY_REPLY, saved, sizeof(*saved), HCI_EV_CMD_COMPLETE, &peer, sizeof(peer)) &&
		!memcmp(&peer, &saved->peer, sizeof(peer)))) {
		return;
	}
	struct hci_event event;
	const struct authentication_complete *result = (const void *) event.data;
	if (!test_check("Authenticate without a second PIN",
		acl_wait_event(link, HCI_EV_AUTH_COMPLETE, &event, 4000) && event.length == sizeof(*result) &&
		!result->status && result->handle == link->handle)) {
		return;
	}
	struct encryption_request request = { link->handle, true };
	struct encryption_change change;
	test_check("Controller enables encryption after reconnecting",
		acl_execute(link, HCI_OP_SET_CONN_ENCRYPT, &request, sizeof(request),
			HCI_EV_ENCRYPT_CHANGE, &change, sizeof(change)) &&
		!change.status && change.handle == link->handle && change.enabled == HCI_ENCRYPTION_E0);
}

static void pairing_test_link(const struct bt_address *host) {
	static struct acl_link link;
	if (!test_check("Open a temporary ACL connection", acl_connect(&link, host)))
		return;
	struct link_key saved;
	bool paired = pair(&link, &saved);
	if (!test_check("Disconnect temporary link", acl_disconnect(&link, link.handle)) || !paired)
		return;

	memset(&link, 0, sizeof(link));
	stopwatch_msleep_wd(200);
	if (!test_check("Reopen the paired connection", acl_connect(&link, host)))
		return;
	authenticate(&link, &saved);
	test_check("Disconnect the encrypted link", acl_disconnect(&link, link.handle));
}

void bt_test(const struct bt_controller *controller) {
	USART_RXFCON(USART0) |= USART_RXFCON_RXFFLU;
	printf("# HOST-CMD: BEGIN\n# HOST-CMD: BT_DISCOVERABLE\n# HOST-CMD: END\n");
	struct bt_address host;
	if (!test_check("Read host adapter address", bt_read_host_address(&host)))
		return;
	printf("# HOST-CMD: BEGIN\n# HOST-CMD: BT_PAIR\n# HOST-CMD: END\n");
	struct bt_address local;
	if (!test_check("Allocate temporary controller address", pairing_read(local.bytes)))
		return;
	printf("# Temporary address ");
	bt_print_address(&local);
	printf("\n");
	uint8_t disabled = HCI_SCAN_DISABLED;
	if (!test_check("Stop scanning before pairing", hci_command(HCI_OP_WRITE_SCAN_ENABLE, &disabled, 1, NULL, 0, 500)))
		return;
	if (test_check("Use temporary controller address", pairing_set_address(&local)))
		pairing_test_link(&host);
	test_check("Restore the controller address", pairing_set_address(&controller->local));
}
