#include <string.h>

#include "link.h"
#include "test.h"

static uint8_t next_byte(uint32_t *state) {
	*state ^= *state << 13;
	*state ^= *state >> 17;
	*state ^= *state << 5;
	return *state;
}

void bt_start_exchange(struct bt_exchange *exchange, size_t size, size_t count) {
	exchange->rx_state = 0xD321CAFE ^ (size * count);
	exchange->tx_state = 0x4739ABCD ^ (size * count);
	USART_RXFCON(USART0) |= USART_RXFCON_RXFFLU;
	printf("# HOST-CMD: BEGIN\n# HOST-CMD: BT_EXCHANGE %u %u\n# HOST-CMD: END\n", size, count);
}

bool bt_check_data(struct bt_exchange *exchange, const uint8_t *data, size_t length) {
	for (size_t i = 0; i < length; i++) {
		uint8_t expected = next_byte(&exchange->rx_state);
		if (data[i] != expected) {
			printf("# Byte %u expected %02X, received %02X\n", i, expected, data[i]);
			return false;
		}
	}
	return true;
}

void bt_fill_data(struct bt_exchange *exchange, uint8_t *data, size_t length) {
	for (size_t i = 0; i < length; i++)
		data[i] = next_byte(&exchange->tx_state);
}

bool bt_wait_exchange(void) {
	stopwatch_t start = stopwatch_get();
	while (!usart_get_rx_fifo_level(USART0)) {
		if (stopwatch_elapsed_ms(start) >= 2500)
			return false;
		test_watchdog_serve();
	}
	return USART_RXB(USART0) == 'K';
}

void bt_test_link(
	const struct bt_controller *controller,
	const char *protocol,
	uint16_t channel,
	void (*run_test)(struct acl_link *)
) {
	USART_RXFCON(USART0) |= USART_RXFCON_RXFFLU;
	printf("# HOST-CMD: BEGIN\n");
	if (protocol) {
		printf("# HOST-CMD: BT_LISTEN %s ", protocol);
		bt_print_address(&controller->local);
		printf(" %u\n", channel);
	} else {
		printf("# HOST-CMD: BT_DISCOVERABLE\n");
	}
	printf("# HOST-CMD: END\n");

	struct bt_address peer;
	if (!test_check("Host adapter is ready", bt_read_host_address(&peer)))
		return;
	if (!test_check("Host and controller addresses differ", memcmp(&controller->local, &peer, sizeof(peer)) != 0))
		return;

	static struct acl_link link;
	link.mtu = controller->buffers.acl_size;
	link.credits = controller->buffers.acl_count;
	link.capacity = link.credits;
	printf("# Controller ACL buffers %u x %u bytes\n", link.capacity, link.mtu);
	if (!test_check("Controller advertises usable ACL buffers", link.mtu > 4 && link.capacity))
		return;
	if (!test_check("Establish an ACL link to the host", acl_connect(&link, &peer)))
		return;
	if (run_test)
		run_test(&link);
	if (!test_check("Disconnect the local ACL handle", acl_disconnect(&link, link.handle)))
		return;
	test_check("Reject a second disconnect for the released handle", acl_check_released(&link));
}
