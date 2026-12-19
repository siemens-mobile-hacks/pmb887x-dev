#pragma once

#include "acl.h"

bool bt_check_frames(const uint8_t *data, size_t length, size_t offset, size_t frame_size);
void bt_fill_frames(uint8_t *data, size_t length, size_t offset, size_t frame_size);
enum bt_host_transfer {
	BT_HOST_SENDS,
	BT_HOST_RECEIVES,
};

bool bt_host_transfer(enum bt_host_transfer transfer, const char *protocol, uint16_t channel, size_t size, size_t count);
bool bt_host_check_received(void);
bool bt_wait_host(uint8_t expected);

void bt_test_link(
	const struct bt_controller *controller,
	const char *protocol,
	uint16_t channel,
	void (*run_test)(struct acl_link *)
);
