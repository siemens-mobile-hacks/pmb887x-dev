#include <string.h>

#include "hfp.h"
#include "link.h"
#include "test.h"

#define HOST_RECORD_MS 500

static void bt_sco(struct acl_link *link) {
	struct rfcomm_session session;
	if (!hfp_hf_open(link, &session))
		return;
	struct add_sco request = { link->handle, HCI_HV3 };
	struct connection_complete result;
	if (!test_check("Add SCO connection completes",
		acl_execute(link, HCI_OP_ADD_SCO, &request, sizeof(request), HCI_EV_CONN_COMPLETE, &result, sizeof(result)))) {
		return;
	}
	printf("# SCO status %02X, type %u, handle %04X\n", result.status, result.type, result.handle);
	if (!test_check("SCO has a separate handle for the connected peer",
		!result.status && result.type == SCO_LINK && result.handle != link->handle &&
		!memcmp(&result.peer, &link->peer, sizeof(link->peer)))) {
		return;
	}
	USART_RXFCON(USART0) |= USART_RXFCON_RXFFLU;
	printf("# HOST-CMD: BEGIN\n# HOST-CMD: BT_HFP_AUDIO %u\n# HOST-CMD: END\n", HOST_RECORD_MS);
	test_check("Host records SCO audio from the headset", bt_wait_host('K'));
	test_check("Release the SCO handle", acl_disconnect(link, result.handle));
	test_check("Close the RFCOMM channel", rfcomm_close_channel(&session));
}

void bt_test(const struct bt_controller *controller) {
	bt_test_link(controller, "HFP", 0, bt_sco);
}
