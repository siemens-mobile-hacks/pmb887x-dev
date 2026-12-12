#include "l2cap.h"
#include "link.h"
#include "test.h"

#include <string.h>

#define RFCOMM_CHANNEL 29
#define RFCOMM_PSM 3
#define DLCI (RFCOMM_CHANNEL << 1)
#define FRAME_MTU 96
#define TRANSFER_SIZE 2048
#define CREDIT_GRANT 4
#define POLL_FINAL 0x10

enum rfcomm_control {
	SABM = 0x3F,
	UA = 0x73,
	DISC = 0x53,
	UIH = 0xEF,
};

enum rfcomm_command {
	PN_COMMAND = 0x83,
	PN_RESPONSE = 0x81,
	MSC_COMMAND = 0xE3,
	MSC_RESPONSE = 0xE1,
};

struct rfcomm_header {
	uint8_t address;
	uint8_t control;
	uint8_t length;
	uint8_t data[];
};

struct rfcomm_pn {
	uint8_t type;
	uint8_t length;
	uint8_t dlci;
	uint8_t flow;
	uint8_t priority;
	uint8_t timer;
	uint16_t mtu;
	uint8_t retries;
	uint8_t credits;
} __attribute__((packed));

struct rfcomm_msc {
	uint8_t type;
	uint8_t length;
	uint8_t address;
	uint8_t signals;
};

struct rfcomm_session {
	struct l2cap_channel channel;
	uint16_t credits;
	uint16_t mtu;
	bool peer_status;
	bool local_status;
};

_Static_assert(sizeof(struct rfcomm_header) == 3, "Short RFCOMM header");
_Static_assert(sizeof(struct rfcomm_pn) == 10, "RFCOMM parameter negotiation");
_Static_assert(sizeof(struct rfcomm_msc) == 4, "RFCOMM modem status");

static const struct rfcomm_msc MSC = { MSC_COMMAND, 5, (DLCI << 2) | 3, 0x8D };

static uint8_t rfcomm_fcs(const struct rfcomm_header *frame) {
	size_t length = (frame->control & ~POLL_FINAL) == UIH ? 2 : 3;
	const uint8_t *bytes = (const void *) frame;
	uint8_t crc = 0xFF;
	for (size_t i = 0; i < length; i++) {
		crc ^= bytes[i];
		for (size_t bit = 0; bit < 8; bit++)
			crc = (crc >> 1) ^ ((crc & 1) ? 0xE0 : 0);
	}
	return ~crc;
}

static bool rfcomm_send(struct rfcomm_session *session, uint8_t dlci, uint8_t control, const void *data, size_t size) {
	uint8_t bytes[sizeof(struct rfcomm_header) + FRAME_MTU + 1];
	struct rfcomm_header *frame = (void *) bytes;
	if (size > FRAME_MTU)
		return false;
	frame->address = (dlci << 2) | 3;
	frame->control = control;
	bool credit = control == (UIH | POLL_FINAL);
	if (credit && size != 1)
		return false;
	frame->length = ((size - credit) << 1) | 1;
	if (size)
		memcpy(frame->data, data, size);
	frame->data[size] = rfcomm_fcs(frame);
	return l2cap_send(&session->channel, frame, sizeof(*frame) + size + 1);
}

static bool rfcomm_status(struct rfcomm_session *session, const struct rfcomm_msc *msc) {
	if ((msc->address >> 2) != DLCI || msc->length != MSC.length)
		return false;
	if (msc->type == MSC_RESPONSE) {
		if (msc->address != MSC.address || msc->signals != MSC.signals) {
			printf("# Unexpected MSC response address %02X, signals %02X\n", msc->address, msc->signals);
			return false;
		}
		session->local_status = true;
		return true;
	}
	if (msc->type != MSC_COMMAND)
		return false;
	struct rfcomm_msc reply = *msc;
	reply.type = MSC_RESPONSE;
	session->peer_status = true;
	return rfcomm_send(session, 0, UIH, &reply, sizeof(reply));
}

static bool rfcomm_receive(
	struct rfcomm_session *session,
	uint8_t dlci,
	uint8_t control,
	void *data,
	size_t capacity,
	size_t *received
) {
	stopwatch_t deadline = stopwatch_get() + (stopwatch_t) 4000 * stopwatch_ticks_per_ms();
	struct l2cap_frame packet;
	while (l2cap_receive(&session->channel, &packet, deadline)) {
		const struct rfcomm_header *frame = (const void *) packet.data;
		if (packet.length < sizeof(*frame) + 1 || !(frame->length & 1))
			return false;
		size_t length = frame->length >> 1;
		uint8_t channel = frame->address >> 2;
		bool credit = frame->control == (UIH | POLL_FINAL);
		if (packet.length != sizeof(*frame) + credit + length + 1)
			return false;
		if (frame->data[credit + length] != rfcomm_fcs(frame))
			return false;

		if (credit) {
			if (channel != DLCI)
				return false;
			session->credits += frame->data[0];
			if (!length) {
				if (dlci == DLCI && control == UIH && !capacity && session->credits)
					return true;
				continue;
			}
		}
		if (!channel && frame->control == UIH && length == sizeof(struct rfcomm_msc)) {
			if (!rfcomm_status(session, (const void *) frame->data))
				return false;
			if (!dlci && control == UIH && !capacity && session->local_status && session->peer_status)
				return true;
			continue;
		}
		if (control == UIH && !capacity)
			return false;
		uint8_t actual = credit ? UIH : frame->control;
		if (channel != dlci || actual != control || length > capacity) {
			printf("# Unexpected RFCOMM DLCI %u, control %02X, length %u\n", channel, actual, length);
			return false;
		}
		if (length)
			memcpy(data, frame->data + credit, length);
		if (received)
			*received = length;
		return true;
	}
	return false;
}

static bool rfcomm_control(struct rfcomm_session *session, uint8_t dlci, uint8_t control) {
	return rfcomm_send(session, dlci, control, NULL, 0) && rfcomm_receive(session, dlci, UA, NULL, 0, NULL);
}

static bool rfcomm_negotiate(struct rfcomm_session *session) {
	static const struct rfcomm_pn REQUEST = {
		.type = PN_COMMAND, .length = 17, .dlci = DLCI, .flow = 0xF0, .priority = 7, .mtu = FRAME_MTU, .credits = 7,
	};
	if (!rfcomm_send(session, 0, UIH, &REQUEST, sizeof(REQUEST)))
		return false;
	struct rfcomm_pn reply;
	size_t size;
	if (!rfcomm_receive(session, 0, UIH, &reply, sizeof(reply), &size))
		return false;
	if (size != sizeof(reply) || reply.type != PN_RESPONSE || reply.dlci != DLCI || reply.length != REQUEST.length)
		return false;
	printf("# RFCOMM negotiated MTU %u, flow %02X, credits %u\n", reply.mtu, reply.flow, reply.credits);
	if (reply.flow != 0xE0 || !reply.mtu || reply.mtu > FRAME_MTU || reply.mtu + 4 > session->channel.peer_mtu)
		return false;
	session->credits = reply.credits;
	session->mtu = reply.mtu;
	return true;
}

static bool rfcomm_exchange(struct rfcomm_session *session) {
	struct bt_exchange exchange;
	bt_start_exchange(&exchange, TRANSFER_SIZE, 1);
	uint8_t bytes[FRAME_MTU];
	size_t offset = 0;
	size_t frames = 0;
	while (offset < TRANSFER_SIZE) {
		size_t count;
		if (!rfcomm_receive(session, DLCI, UIH, bytes, session->mtu, &count))
			return false;
		if (!count || count > TRANSFER_SIZE - offset || !bt_check_data(&exchange, bytes, count))
			return false;
		offset += count;
		frames++;
		if (frames % CREDIT_GRANT == 0 && offset < TRANSFER_SIZE) {
			uint8_t credits = CREDIT_GRANT;
			if (!rfcomm_send(session, DLCI, UIH | POLL_FINAL, &credits, 1))
				return false;
		}
	}
	if (!acl_wait_complete(session->channel.link))
		return false;

	printf("# RFCOMM received %u bytes in %u frames\n", offset, frames);
	for (offset = 0; offset < TRANSFER_SIZE; offset += session->mtu) {
		if (!session->credits && !rfcomm_receive(session, DLCI, UIH, NULL, 0, NULL))
			return false;
		size_t count = MIN(session->mtu, TRANSFER_SIZE - offset);
		bt_fill_data(&exchange, bytes, count);
		if (!rfcomm_send(session, DLCI, UIH, bytes, count))
			return false;
		session->credits--;
	}
	return bt_wait_exchange();
}

static void bt_rfcomm(struct acl_link *link) {
	struct rfcomm_session session = { .channel.link = link };
	if (!test_check("Configure L2CAP channel for RFCOMM", l2cap_connect(&session.channel, RFCOMM_PSM)))
		return;
	if (!test_check("Open RFCOMM multiplexer", rfcomm_control(&session, 0, SABM)))
		return;
	if (!test_check("Negotiate RFCOMM frame size and credits", rfcomm_negotiate(&session)))
		return;
	if (!test_check("Open RFCOMM data channel", rfcomm_control(&session, DLCI, SABM)))
		return;
	bool sent = rfcomm_send(&session, 0, UIH, &MSC, sizeof(MSC));
	if (!test_check("Exchange modem signals", sent && rfcomm_receive(&session, 0, UIH, NULL, 0, NULL)))
		return;
	if (!test_check("Transfer 2048 bytes each way across RFCOMM credit windows", rfcomm_exchange(&session)))
		return;
	if (!test_check("Controller returns all ACL transmit credits", acl_wait_complete(link)))
		return;
	test_check("Close RFCOMM data channel", rfcomm_control(&session, DLCI, DISC));
}

void bt_test(const struct bt_controller *controller) {
	bt_test_link(controller, "RFCOMM", RFCOMM_CHANNEL, bt_rfcomm);
}
