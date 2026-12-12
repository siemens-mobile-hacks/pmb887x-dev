#include <string.h>

#include "acl.h"
#include "h4.h"
#include "test.h"

struct connection_request {
	struct bt_address peer;
	uint8_t device_class[3];
	uint8_t type;
};

struct connection_decision {
	struct bt_address peer;
	uint8_t parameter;
};

struct role_discovery {
	uint16_t handle;
	uint8_t role;
} __attribute__((packed));

_Static_assert(sizeof(struct connection_request) == 10, "HCI Connection Request");
_Static_assert(sizeof(struct connection_decision) == 7, "HCI Accept or Reject Connection Request");
_Static_assert(sizeof(struct role_discovery) == 3, "HCI Role Discovery");

void bt_test(const struct bt_controller *controller) {
	if (!test_check("Controller requests HCILL sleep after initialization", h4_wait_sleep()))
		return;
	stopwatch_msleep_wd(30);
	if (!test_check("CTS remains asserted in HCILL sleep", USART_FCSTAT(USART1) & USART_FCSTAT_CTS))
		return;

	if (!test_check("Host wake indication receives a wake acknowledgment", h4_request_wake(false)))
		return;
	struct bt_address local;
	if (!test_check("Read controller address after host wake",
		hci_command(HCI_READ_BD_ADDR, NULL, 0, &local, sizeof(local), 500))) {
		return;
	}
	if (!test_eq_memory("Address survives HCILL sleep", &controller->local, &local, sizeof(local)))
		return;
	uint8_t page_scan = 2;
	if (!test_check("Enable page scan", hci_command(HCI_WRITE_SCAN_ENABLE, &page_scan, 1, NULL, 0, 500)))
		return;
	if (!test_check("Controller requests HCILL sleep during page scan", h4_wait_sleep()))
		return;

	USART_RXFCON(USART0) |= USART_RXFCON_RXFFLU;
#ifdef BT_INCOMING
	printf("# HOST-CMD: BEGIN\n# HOST-CMD: BT_PAGE DISCONNECT ");
#else
	printf("# HOST-CMD: BEGIN\n# HOST-CMD: BT_PAGE REJECT ");
#endif
	bt_print_address(&local);
	printf("\n# HOST-CMD: END\n");
	struct bt_address peer;
	if (!test_check("Host starts paging the controller", bt_read_host_address(&peer)))
		return;
	if (!test_check("Incoming connection wakes the UART", h4_wait_peer_wake()))
		return;

	struct hci_event event;
	if (!test_check("Read event after wake", hci_receive(&event, stopwatch_get() + 500 * stopwatch_ticks_per_ms())))
		return;
	const struct connection_request *request = (const void *) event.data;
	if (!test_check("Receive ACL connection request",
		event.code == HCI_CONNECTION_REQUEST && event.length == sizeof(*request) && request->type == 1)) {
		return;
	}
	if (!test_eq_memory("Incoming address matches the paging host", &peer, &request->peer, sizeof(peer)))
		return;

	static struct acl_link link;
	struct connection_complete reply;
#ifdef BT_INCOMING
	struct connection_decision accept = { peer, HCI_ROLE_PERIPHERAL };
	if (!test_check("Accept the incoming ACL link without a role switch",
		acl_execute(&link, HCI_ACCEPT_CONNECTION_REQUEST, &accept, sizeof(accept),
			HCI_CONNECTION_COMPLETE, &reply, sizeof(reply)) &&
		!reply.status && reply.type == 1 && !reply.encryption && !memcmp(&reply.peer, &peer, sizeof(peer)))) {
		return;
	}
	link.handle = reply.handle;
	struct role_discovery role;
	test_check("Controller remains the peripheral on the incoming link",
		acl_execute(&link, HCI_ROLE_DISCOVERY, &link.handle, sizeof(link.handle),
			HCI_COMMAND_COMPLETE, &role, sizeof(role)) &&
		role.handle == link.handle && role.role == HCI_ROLE_PERIPHERAL);
	test_check("Disconnect the incoming ACL handle", acl_disconnect(&link, link.handle));
#else
	struct connection_decision reject = { peer, HCI_REJECTED_ADDRESS };
	test_check("Connection Complete reports rejection",
		acl_execute(&link, HCI_REJECT_CONNECTION_REQUEST, &reject, sizeof(reject),
			HCI_CONNECTION_COMPLETE, &reply, sizeof(reply)) &&
		reply.status == HCI_REJECTED_ADDRESS && !memcmp(&reply.peer, &peer, sizeof(peer)));
#endif
}
