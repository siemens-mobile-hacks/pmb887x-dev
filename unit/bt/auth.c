#include <string.h>

#include "link.h"
#include "test.h"

static bool decline_request(struct acl_link *link, uint16_t opcode) {
	struct bt_address peer;
	if (!acl_execute(link, opcode, &link->peer, sizeof(link->peer), HCI_EV_CMD_COMPLETE, &peer, sizeof(peer)))
		return false;
	return !memcmp(&link->peer, &peer, sizeof(peer));
}

static void bt_auth(struct acl_link *link) {
	struct bt_address peer;
	if (!test_check("Authentication requests a link key for the connected host",
		acl_execute(link, HCI_OP_AUTH_REQUESTED, &link->handle, sizeof(link->handle),
			HCI_EV_LINK_KEY_REQ, &peer, sizeof(peer)) &&
		!memcmp(&link->peer, &peer, sizeof(peer)))) {
		return;
	}
	if (!test_check("Report that no link key is available", decline_request(link, HCI_OP_LINK_KEY_NEG_REPLY)))
		return;

	struct hci_event event;
	if (!test_check("Missing key triggers a PIN request for the same host",
		acl_wait_event(link, HCI_EV_PIN_CODE_REQ, &event, 2000) && event.length == sizeof(peer) &&
		!memcmp(&link->peer, event.data, sizeof(peer)))) {
		return;
	}
	if (!test_check("Decline the PIN request", decline_request(link, HCI_OP_PIN_CODE_NEG_REPLY)))
		return;
	const struct authentication_complete *result = (const void *) event.data;
	if (!test_check("Authentication completes on the requested ACL handle",
		acl_wait_event(link, HCI_EV_AUTH_COMPLETE, &event, 2000) &&
		event.length == sizeof(*result) && result->handle == link->handle)) {
		return;
	}
	printf("# Authentication status %02X\n", result->status);
	test_eq_u32("A declined PIN reports Pairing Not Allowed", HCI_ERROR_PAIRING_NOT_ALLOWED, result->status);
}

void bt_test(const struct bt_controller *controller) {
	bt_test_link(controller, NULL, 0, bt_auth);
}
