#include <string.h>

#include "bt.h"
#include "test.h"

bool bt_read_host_reply(void *bytes) {
	stopwatch_t start = stopwatch_get();
	while (usart_get_rx_fifo_level(USART0) < BT_HOST_REPLY_SIZE) {
		if (stopwatch_elapsed_ms(start) >= 2500)
			return false;
		test_watchdog_serve();
	}
	usart_read(USART0, bytes, BT_HOST_REPLY_SIZE);
	static const uint8_t EMPTY[BT_HOST_REPLY_SIZE] = { 0 };
	return memcmp(EMPTY, bytes, BT_HOST_REPLY_SIZE) != 0;
}

bool bt_read_host_address(struct bt_address *address) {
	if (!bt_read_host_reply(address))
		return false;
	printf("# Host address ");
	bt_print_address(address);
	printf("\n");
	return true;
}

int main(void) {
	test_start("Bluetooth controller");
	struct bt_controller controller;
	if (!test_check("Power the controller in reset", bt_board_power_on()))
		return test_finish();
	if (!test_check("CTS is inactive during controller reset", !(USART_FCSTAT(USART1) & USART_FCSTAT_CTS)))
		return test_finish();
	if (test_check("Initialize Bluetooth controller", bt_controller_init(&controller))) {
		printf("# Local address ");
		bt_print_address(&controller.local);
		printf("\n");
		static const struct bt_address ZERO = { 0 };
		static const struct bt_address ONES = { { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF } };
		if (test_check("Local address is provisioned", memcmp(&controller.local, &ZERO, sizeof(ZERO)) &&
			memcmp(&controller.local, &ONES, sizeof(ONES)))) {
			bt_test(&controller);
		}
	}
	return test_finish();
}
