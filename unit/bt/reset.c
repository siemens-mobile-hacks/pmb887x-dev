#include "acl.h"
#include "test.h"

#define HOST_LINK_TIMEOUT_MS 30000

static bool wait_host_link(const struct bt_address *local, bool connected) {
	USART_RXFCON(USART0) |= USART_RXFCON_RXFFLU;
	printf("# HOST-CMD: BEGIN\n# HOST-CMD: BT_ACL %s ", connected ? "CONNECTED" : "DISCONNECTED");
	bt_print_address(local);
	printf("\n# HOST-CMD: END\n");
	stopwatch_t start = stopwatch_get();
	stopwatch_t next_check = start + 1000 * stopwatch_ticks_per_ms();
	while (!usart_get_rx_fifo_level(USART0)) {
		stopwatch_t now = stopwatch_get();
		if (now >= next_check) {
			uint32_t errors = USART_CON(USART1) & (USART_CON_FE | USART_CON_OE);
			if (!connected && !test_check_invariant("CTS stays inactive during reset",
				!(USART_FCSTAT(USART1) & USART_FCSTAT_CTS))) {
				return false;
			}
			if (!test_check_invariant("USART1 stays free of framing errors and overruns", !errors))
				return false;
			next_check = now + 1000 * stopwatch_ticks_per_ms();
		}
		if (stopwatch_elapsed_ms(start) >= HOST_LINK_TIMEOUT_MS)
			return false;
		test_watchdog_serve();
	}
	return USART_RXB(USART0) == 'K';
}

void bt_test(const struct bt_controller *controller) {
	USART_RXFCON(USART0) |= USART_RXFCON_RXFFLU;
	printf("# HOST-CMD: BEGIN\n# HOST-CMD: BT_DISCOVERABLE\n# HOST-CMD: END\n");
	struct bt_address peer;
	if (!test_check("Read host adapter address", bt_read_host_address(&peer)))
		return;

	static struct acl_link link;
	if (!test_check("Open ACL before reset", acl_connect(&link, &peer)))
		return;
	if (!test_check("Host sees the active ACL", wait_host_link(&controller->local, true)))
		return;
	if (!test_check("Assert reset during ACL", bt_board_set_reset(true)))
		return;
	test_check("Host loses the ACL while reset remains asserted", wait_host_link(&controller->local, false));
}
