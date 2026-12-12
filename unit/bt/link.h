#pragma once

#include "acl.h"

struct bt_exchange {
	uint32_t rx_state;
	uint32_t tx_state;
};

void bt_start_exchange(struct bt_exchange *exchange, size_t size, size_t count);
bool bt_check_data(struct bt_exchange *exchange, const uint8_t *data, size_t length);
void bt_fill_data(struct bt_exchange *exchange, uint8_t *data, size_t length);
bool bt_wait_exchange(void);

void bt_test_link(
	const struct bt_controller *controller,
	const char *protocol,
	uint16_t channel,
	void (*run_test)(struct acl_link *)
);
