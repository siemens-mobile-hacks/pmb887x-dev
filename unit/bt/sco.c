#include <string.h>

#include "link.h"
#include "test.h"

#define SCO_HV3 0x0080

struct add_sco {
	uint16_t acl_handle;
	uint16_t packet_types;
};

_Static_assert(sizeof(struct add_sco) == 4, "Add SCO Connection");

static void bt_sco(struct acl_link *link) {
	struct add_sco request = { link->handle, SCO_HV3 };
	struct connection_complete result;
	if (!test_check("Add SCO connection completes",
		acl_execute(link, HCI_ADD_SCO, &request, sizeof(request), HCI_CONNECTION_COMPLETE, &result, sizeof(result)))) {
		return;
	}
	printf("# SCO status %02X, type %u, handle %04X\n", result.status, result.type, result.handle);
	if (!test_check("SCO has a separate handle for the connected peer",
		!result.status && !result.type && result.handle != link->handle &&
		!memcmp(&result.peer, &link->peer, sizeof(link->peer)))) {
		return;
	}
	USART_RXFCON(USART0) |= USART_RXFCON_RXFFLU;
	printf("# HOST-CMD: BEGIN\n# HOST-CMD: BT_SCO\n# HOST-CMD: END\n");
	test_check("Host receives twelve SCO audio packets", bt_wait_exchange());
	test_check("Release the SCO handle before the ACL link", acl_disconnect(link, result.handle));
}

void bt_test(const struct bt_controller *controller) {
	bt_test_link(controller, "SCO", 0, bt_sco);
}
