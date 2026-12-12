#include "l2cap.h"
#include "link.h"
#include "test.h"

static bool receive_data(struct l2cap_channel *channel, struct bt_exchange *exchange, size_t size) {
	struct l2cap_frame frame;
	stopwatch_t deadline = stopwatch_get() + 2000 * stopwatch_ticks_per_ms();
	if (!l2cap_receive(channel, &frame, deadline) || frame.length != size)
		return false;
	return bt_check_data(exchange, frame.data, frame.length);
}

static bool send_data(struct l2cap_channel *channel, struct bt_exchange *exchange, size_t size, size_t count) {
	uint8_t data[L2CAP_MTU];
	for (size_t i = 0; i < count; i++) {
		bt_fill_data(exchange, data, size);
		if (!l2cap_send(channel, data, size))
			return false;
	}
	return acl_wait_complete(channel->link) && bt_wait_exchange();
}

#ifndef BT_HOST_FLOW_CONTROL
static bool exchange_data(struct l2cap_channel *channel, size_t size, size_t count) {
	if (size > L2CAP_MTU || size > channel->peer_mtu)
		return false;
	struct bt_exchange exchange;
	bt_start_exchange(&exchange, size, count);
	for (size_t i = 0; i < count; i++) {
		if (!receive_data(channel, &exchange, size))
			return false;
	}
	return send_data(channel, &exchange, size, count);
}
#endif

static void bt_transfer(struct acl_link *link) {
	struct l2cap_channel channel = { .link = link };
	if (!test_check("Configure L2CAP data channel", l2cap_connect(&channel, L2CAP_TEST_PSM)))
		return;
#if defined(BT_HOST_FLOW_CONTROL)
	struct bt_exchange exchange;
	size_t count = HOST_ACL_COUNT + 2;
	size_t size = 64;
	bt_start_exchange(&exchange, size, count);
	if (!test_check("Receive a full window without host acknowledgments", acl_wait_full(link)))
		return;
	if (!test_check("Controller pauses at five outstanding host packets", acl_check_paused(link)))
		return;
	if (!test_check("Release one host buffer", receive_data(&channel, &exchange, size)))
		return;
	if (!test_check("One host credit allows exactly one further packet", acl_wait_full(link) && acl_check_paused(link)))
		return;
	for (size_t i = 1; i < count; i++) {
		if (!receive_data(&channel, &exchange, size)) {
			test_check("Receive remaining host packets in order", false);
			return;
		}
	}
	test_check("Resume traffic after host acknowledgments", send_data(&channel, &exchange, size, count));
#elif defined(BT_FLOW_CONTROL)
	if (!test_check("Return all setup credits", acl_wait_complete(link)))
		return;

	if (!test_check("Eight fragments exceed the controller window", link->capacity < 8))
		return;
	size_t sent = link->sent;
	if (!test_check("Transfer four full SDUs across the controller window", exchange_data(&channel, L2CAP_MTU, 4)))
		return;
	test_eq_u32("Eight ACL fragments completed", 8, link->sent - sent);
#else
	size_t limit = link->mtu - offsetof(struct l2cap_frame, data);
	if (!test_check("Transfer at the ACL payload limit", exchange_data(&channel, limit, 1)))
		return;
	if (!test_check("Transfer with a one-byte ACL continuation", exchange_data(&channel, limit + 1, 1)))
		return;
	test_check("Transfer a full L2CAP payload", exchange_data(&channel, L2CAP_MTU, 1));
#endif
}

void bt_test(const struct bt_controller *controller) {
	bt_test_link(controller, "L2CAP", L2CAP_TEST_PSM, bt_transfer);
}
