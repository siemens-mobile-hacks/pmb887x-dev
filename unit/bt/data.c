#include "l2cap.h"
#include "link.h"
#include "test.h"

#define FRAME_TIMEOUT_MS 2000
#define CLOSE_TIMEOUT_MS 2000

static bool receive_frame(struct l2cap_channel *channel, size_t size, size_t index) {
	struct l2cap_frame frame;
	stopwatch_t deadline = stopwatch_get() + (stopwatch_t) FRAME_TIMEOUT_MS * NS_PER_MS;
	if (!l2cap_receive(channel, &frame, deadline) || frame.length != size)
		return false;
	return bt_check_frames(frame.data, frame.length, index * size, size);
}

static bool open_channel(struct l2cap_channel *channel, struct acl_link *link, enum bt_host_transfer transfer,
	size_t size, size_t count) {
	*channel = (struct l2cap_channel) { .link = link };
	return bt_host_transfer(transfer, "L2CAP", L2CAP_TEST_PSM, size, count) &&
		l2cap_connect(channel, L2CAP_TEST_PSM);
}

#ifndef BT_HOST_FLOW_CONTROL
/* The host sends count frames and closes the channel. */
static bool receive_from_host(struct acl_link *link, size_t size, size_t count) {
	struct l2cap_channel channel;
	if (!open_channel(&channel, link, BT_HOST_SENDS, size, count))
		return false;
	for (size_t i = 0; i < count; i++) {
		if (!receive_frame(&channel, size, i))
			return false;
	}
	return l2cap_wait_closed(&channel, CLOSE_TIMEOUT_MS);
}
#endif

/* Counts the ACL fragments of the data frames alone, without the channel signaling. */
static bool send_to_host(struct acl_link *link, size_t size, size_t count, size_t *fragments) {
	struct l2cap_channel channel;
	if (!open_channel(&channel, link, BT_HOST_RECEIVES, size, count) || size > channel.peer_mtu)
		return false;
	size_t sent = link->sent;
	uint8_t data[L2CAP_MTU];
	for (size_t i = 0; i < count; i++) {
		bt_fill_frames(data, size, i * size, size);
		if (!l2cap_send(&channel, data, size))
			return false;
	}
	if (!acl_wait_complete(link))
		return false;
	*fragments = link->sent - sent;
	return bt_host_check_received() && l2cap_disconnect(&channel);
}

#if !defined(BT_HOST_FLOW_CONTROL) && !defined(BT_FLOW_CONTROL)
static bool exchange_data(struct acl_link *link, size_t size, size_t count) {
	size_t fragments;
	return size <= L2CAP_MTU && receive_from_host(link, size, count) && send_to_host(link, size, count, &fragments);
}
#endif

static void bt_transfer(struct acl_link *link) {
#if defined(BT_HOST_FLOW_CONTROL)
	size_t count = HOST_ACL_COUNT + 2;
	size_t size = 64;
	struct l2cap_channel channel;
	if (!test_check("Configure L2CAP data channel", open_channel(&channel, link, BT_HOST_SENDS, size, count)))
		return;
	if (!test_check("Receive a full window without host acknowledgments", acl_wait_full(link)))
		return;
	if (!test_check("Controller pauses at five outstanding host packets", acl_check_paused(link)))
		return;
	if (!test_check("Release one host buffer", receive_frame(&channel, size, 0)))
		return;
	if (!test_check("One host credit allows exactly one further packet", acl_wait_full(link) && acl_check_paused(link)))
		return;
	for (size_t i = 1; i < count; i++) {
		if (!receive_frame(&channel, size, i)) {
			test_check("Receive remaining host packets in order", false);
			return;
		}
	}
	if (!test_check("Host closes the channel after its packets", l2cap_wait_closed(&channel, CLOSE_TIMEOUT_MS)))
		return;
	size_t fragments;
	test_check("Resume traffic after host acknowledgments", send_to_host(link, size, count, &fragments));
#elif defined(BT_FLOW_CONTROL)
	if (!test_check("Return all setup credits", acl_wait_complete(link)))
		return;

	if (!test_check("Eight fragments exceed the controller window", link->capacity < 8))
		return;
	if (!test_check("Receive four full SDUs from the host", receive_from_host(link, L2CAP_MTU, 4)))
		return;
	size_t fragments;
	if (!test_check("Send four full SDUs across the controller window", send_to_host(link, L2CAP_MTU, 4, &fragments)))
		return;
	test_eq_u32("Eight ACL fragments completed", 8, fragments);
#else
	size_t limit = link->mtu - offsetof(struct l2cap_frame, data);
	if (!test_check("Transfer at the ACL payload limit", exchange_data(link, limit, 1)))
		return;
	if (!test_check("Transfer with a one-byte ACL continuation", exchange_data(link, limit + 1, 1)))
		return;
	test_check("Transfer a full L2CAP payload", exchange_data(link, L2CAP_MTU, 1));
#endif
}

void bt_test(const struct bt_controller *controller) {
	bt_test_link(controller, NULL, 0, bt_transfer);
}
