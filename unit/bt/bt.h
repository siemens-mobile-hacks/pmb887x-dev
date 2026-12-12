#pragma once

#include "hci.h"

struct bt_controller {
	struct hci_version version;
	struct buffer_size buffers;
	uint8_t features[8];
	struct bt_address local;
};

bool bt_board_power_on(void);
bool bt_board_disable_vrf3(void);
bool bt_board_set_reset(bool asserted);
bool bt_controller_init(struct bt_controller *controller);
void bt_controller_check(const struct bt_controller *controller);
void bt_test(const struct bt_controller *controller);
bool bt_read_host_address(struct bt_address *address);
