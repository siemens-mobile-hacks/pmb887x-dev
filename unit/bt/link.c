#include <string.h>

#include "link.h"
#include "test.h"

/* Frames of the BlueZ l2test and rctest tools: sequence number and frame size, little-endian, then 0x7F. */
static uint8_t bt_frame_byte(size_t offset, size_t frame_size) {
	uint32_t seq = offset / frame_size;
	size_t position = offset % frame_size;
	if (position < 4)
		return seq >> (position * 8);
	if (position < 6)
		return frame_size >> ((position - 4) * 8);
	return 0x7F;
}

bool bt_check_frames(const uint8_t *data, size_t length, size_t offset, size_t frame_size) {
	for (size_t i = 0; i < length; i++) {
		uint8_t expected = bt_frame_byte(offset + i, frame_size);
		if (data[i] != expected) {
			printf("# Byte %u expected %02X, received %02X\n", offset + i, expected, data[i]);
			return false;
		}
	}
	return true;
}

void bt_fill_frames(uint8_t *data, size_t length, size_t offset, size_t frame_size) {
	for (size_t i = 0; i < length; i++)
		data[i] = bt_frame_byte(offset + i, frame_size);
}

/* Waits for the one-byte status the host sends after a host command. */
bool bt_wait_host(uint8_t expected) {
	stopwatch_t start = stopwatch_get();
	while (!usart_get_rx_fifo_level(USART0)) {
		if (stopwatch_elapsed_ms(start) >= 2500)
			return false;
		test_watchdog_serve();
	}
	return USART_RXB(USART0) == expected;
}

/* The host starts the BlueZ tool for the transfer and answers R once it listens. */
bool bt_host_transfer(enum bt_host_transfer transfer, const char *protocol, uint16_t channel, size_t size, size_t count) {
	static const char *const COMMANDS[] = {
		[BT_HOST_SENDS] = "BT_SEND",
		[BT_HOST_RECEIVES] = "BT_RECEIVE",
	};
	USART_RXFCON(USART0) |= USART_RXFCON_RXFFLU;
	printf("# HOST-CMD: BEGIN\n# HOST-CMD: %s %s %u %u %u\n# HOST-CMD: END\n", COMMANDS[transfer], protocol, channel,
		size, count);
	return bt_wait_host('R');
}

bool bt_host_check_received(void) {
	USART_RXFCON(USART0) |= USART_RXFCON_RXFFLU;
	printf("# HOST-CMD: BEGIN\n# HOST-CMD: BT_RECEIVED\n# HOST-CMD: END\n");
	return bt_wait_host('K');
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
