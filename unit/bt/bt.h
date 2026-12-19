#pragma once

#include "hci.h"

#define BT_HOST_REPLY_SIZE 6

_Static_assert(sizeof(struct bt_address) == BT_HOST_REPLY_SIZE, "Host address reply");

struct bt_controller {
	struct hci_version version;
	struct buffer_size buffers;
	uint8_t features[8];
	struct bt_address local;
};

bool bt_board_power_on(void);
bool bt_board_disable_vrf3(void);
bool bt_board_set_reset(bool asserted);
void bt_board_configure_pcm_pins(void);
bool bt_controller_init(struct bt_controller *controller);
void bt_controller_check(const struct bt_controller *controller);
void bt_test(const struct bt_controller *controller);
bool bt_read_host_reply(void *bytes);
bool bt_read_host_address(struct bt_address *address);
