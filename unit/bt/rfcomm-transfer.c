#include "link.h"
#include "rfcomm.h"
#include "test.h"

#define RFCOMM_CHANNEL 29
#define TRANSFER_SIZE 2048
#define FRAME_TIMEOUT_MS 4000
#define CLOSE_TIMEOUT_MS 4000

/* rctest sends the transfer as one frame and closes the session. */
static bool receive_from_host(struct rfcomm_session *session) {
	uint8_t bytes[RFCOMM_FRAME_MTU];
	size_t offset = 0;
	size_t frames = 0;
	while (offset < TRANSFER_SIZE) {
		size_t count;
		if (!rfcomm_read(session, bytes, sizeof(bytes), &count, FRAME_TIMEOUT_MS))
			return false;
		if (!count || count > TRANSFER_SIZE - offset || !bt_check_frames(bytes, count, offset, TRANSFER_SIZE))
			return false;
		offset += count;
		frames++;
	}
	printf("# RFCOMM received %u bytes in %u frames\n", offset, frames);
	return rfcomm_wait_closed(session, CLOSE_TIMEOUT_MS);
}

static bool send_to_host(struct rfcomm_session *session, struct acl_link *link) {
	if (!bt_host_transfer(BT_HOST_RECEIVES, "RFCOMM", RFCOMM_CHANNEL, TRANSFER_SIZE, 1))
		return false;
	if (!rfcomm_connect(session, link, RFCOMM_CHANNEL))
		return false;
	uint8_t bytes[RFCOMM_FRAME_MTU];
	for (size_t offset = 0; offset < TRANSFER_SIZE; offset += session->mtu) {
		size_t count = MIN(session->mtu, TRANSFER_SIZE - offset);
		bt_fill_frames(bytes, count, offset, TRANSFER_SIZE);
		if (!rfcomm_write(session, bytes, count))
			return false;
	}
	return acl_wait_complete(link) && bt_host_check_received();
}

static void bt_rfcomm(struct acl_link *link) {
	struct rfcomm_session session;
	if (!test_check("Host listens to send 2048 bytes",
		bt_host_transfer(BT_HOST_SENDS, "RFCOMM", RFCOMM_CHANNEL, TRANSFER_SIZE, 1))) {
		return;
	}
	if (!test_check("Open RFCOMM multiplexer over L2CAP", rfcomm_start(&session, link)))
		return;
	if (!test_check("Negotiate RFCOMM frame size and credits", rfcomm_negotiate(&session, RFCOMM_CHANNEL)))
		return;
	if (!test_check("Open RFCOMM data channel", rfcomm_open_channel(&session)))
		return;
	if (!test_check("Exchange modem signals", rfcomm_exchange_status(&session)))
		return;
	if (!test_check("Receive 2048 bytes across RFCOMM credit windows", receive_from_host(&session)))
		return;
	if (!test_check("Send 2048 bytes across RFCOMM credit windows", send_to_host(&session, link)))
		return;
	if (!test_check("Controller returns all ACL transmit credits", acl_wait_complete(link)))
		return;
	test_check("Close the RFCOMM session", rfcomm_disconnect(&session));
}

void bt_test(const struct bt_controller *controller) {
	bt_test_link(controller, NULL, 0, bt_rfcomm);
}
