#include <string.h>

#include "rfcomm.h"

#define RFCOMM_PSM 3
#define CREDIT_GRANT 4
#define POLL_FINAL 0x10
#define RESPONSE_TIMEOUT_MS 4000
#define ADDRESS_EA 0x01
#define ADDRESS_COMMAND (ADDRESS_EA | 0x02)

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

_Static_assert(sizeof(struct rfcomm_header) == 3, "Short RFCOMM header");
_Static_assert(sizeof(struct rfcomm_pn) == 10, "RFCOMM parameter negotiation");
_Static_assert(sizeof(struct rfcomm_msc) == 4, "RFCOMM modem status");

static struct rfcomm_msc rfcomm_local_status(const struct rfcomm_session *session) {
	return (struct rfcomm_msc) { MSC_COMMAND, 5, (session->dlci << 2) | 3, 0x8D };
}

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

static bool rfcomm_send_frame(
	struct rfcomm_session *session,
	uint8_t address,
	uint8_t control,
	const void *data,
	size_t size
) {
	uint8_t bytes[sizeof(struct rfcomm_header) + RFCOMM_FRAME_MTU + 1];
	struct rfcomm_header *frame = (void *) bytes;
	if (size > RFCOMM_FRAME_MTU)
		return false;
	frame->address = address;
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

/* The phone opens the multiplexer, so its commands carry C/R = 1 and its responses C/R = 0 (TS 07.10). */
static bool rfcomm_send(struct rfcomm_session *session, uint8_t dlci, uint8_t control, const void *data, size_t size) {
	return rfcomm_send_frame(session, (dlci << 2) | ADDRESS_COMMAND, control, data, size);
}

static bool rfcomm_status(struct rfcomm_session *session, const struct rfcomm_msc *msc) {
	struct rfcomm_msc local = rfcomm_local_status(session);
	if ((msc->address >> 2) != session->dlci || msc->length != local.length)
		return false;
	if (msc->type == MSC_RESPONSE) {
		if (msc->address != local.address || msc->signals != local.signals) {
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

/*
 * Receives the next frame for dlci with the given control. With UIH and no capacity it waits for a condition instead:
 * transmit credits on the data channel, or both modem status exchanges on the control channel.
 */
static bool rfcomm_receive(
	struct rfcomm_session *session,
	uint8_t dlci,
	uint8_t control,
	void *data,
	size_t capacity,
	size_t *received,
	uint32_t timeout_ms
) {
	stopwatch_t deadline = stopwatch_get() + (stopwatch_t) timeout_ms * NS_PER_MS;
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
			if (channel != session->dlci)
				return false;
			session->credits += frame->data[0];
			if (!length) {
				if (dlci == session->dlci && control == UIH && !capacity && session->credits)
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
		if (control != UIH && channel == session->dlci && actual == UIH) {
			printf("# Discard %u bytes of RFCOMM data before the control response\n", length);
			continue;
		}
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
	return rfcomm_send(session, dlci, control, NULL, 0) &&
		rfcomm_receive(session, dlci, UA, NULL, 0, NULL, RESPONSE_TIMEOUT_MS);
}

bool rfcomm_start(struct rfcomm_session *session, struct acl_link *link) {
	memset(session, 0, sizeof(*session));
	session->channel.link = link;
	return l2cap_connect(&session->channel, RFCOMM_PSM) && rfcomm_control(session, 0, SABM);
}

bool rfcomm_negotiate(struct rfcomm_session *session, uint8_t channel) {
	session->dlci = channel << 1;
	struct rfcomm_pn request = {
		.type = PN_COMMAND, .length = 17, .dlci = session->dlci, .flow = 0xF0, .priority = 7,
		.mtu = RFCOMM_FRAME_MTU, .credits = 7,
	};
	if (!rfcomm_send(session, 0, UIH, &request, sizeof(request)))
		return false;
	struct rfcomm_pn reply;
	size_t size;
	if (!rfcomm_receive(session, 0, UIH, &reply, sizeof(reply), &size, RESPONSE_TIMEOUT_MS))
		return false;
	if (size != sizeof(reply) || reply.type != PN_RESPONSE || reply.dlci != session->dlci)
		return false;
	if (reply.length != request.length)
		return false;
	printf("# RFCOMM negotiated MTU %u, flow %02X, credits %u\n", reply.mtu, reply.flow, reply.credits);
	if (reply.flow != 0xE0 || !reply.mtu || reply.mtu > RFCOMM_FRAME_MTU || reply.mtu + 4 > session->channel.peer_mtu)
		return false;
	session->credits = reply.credits;
	session->mtu = reply.mtu;
	return true;
}

bool rfcomm_open_channel(struct rfcomm_session *session) {
	return rfcomm_control(session, session->dlci, SABM);
}

bool rfcomm_exchange_status(struct rfcomm_session *session) {
	struct rfcomm_msc local = rfcomm_local_status(session);
	return rfcomm_send(session, 0, UIH, &local, sizeof(local)) &&
		rfcomm_receive(session, 0, UIH, NULL, 0, NULL, RESPONSE_TIMEOUT_MS);
}

bool rfcomm_connect(struct rfcomm_session *session, struct acl_link *link, uint8_t channel) {
	return rfcomm_start(session, link) && rfcomm_negotiate(session, channel) && rfcomm_open_channel(session) &&
		rfcomm_exchange_status(session);
}

static bool rfcomm_wait_credits(struct rfcomm_session *session) {
	return session->credits || rfcomm_receive(session, session->dlci, UIH, NULL, 0, NULL, RESPONSE_TIMEOUT_MS);
}

bool rfcomm_write(struct rfcomm_session *session, const void *data, size_t size) {
	if (size > session->mtu || !rfcomm_wait_credits(session))
		return false;
	if (!rfcomm_send(session, session->dlci, UIH, data, size))
		return false;
	session->credits--;
	return true;
}

/* Returns one data frame and gives the peer new credits after every CREDIT_GRANT frames. */
bool rfcomm_read(struct rfcomm_session *session, void *data, size_t capacity, size_t *received, uint32_t timeout_ms) {
	if (!rfcomm_receive(session, session->dlci, UIH, data, MIN(capacity, session->mtu), received, timeout_ms))
		return false;
	if (++session->received_frames % CREDIT_GRANT)
		return true;
	uint8_t credits = CREDIT_GRANT;
	return rfcomm_send(session, session->dlci, UIH | POLL_FINAL, &credits, 1);
}

bool rfcomm_close_channel(struct rfcomm_session *session) {
	return rfcomm_control(session, session->dlci, DISC);
}

bool rfcomm_disconnect(struct rfcomm_session *session) {
	return rfcomm_close_channel(session) && rfcomm_control(session, 0, DISC) && l2cap_disconnect(&session->channel);
}

/* Answers the peer's DISC frames until it closes the L2CAP channel. */
bool rfcomm_wait_closed(struct rfcomm_session *session, uint32_t timeout_ms) {
	stopwatch_t deadline = stopwatch_get() + (stopwatch_t) timeout_ms * NS_PER_MS;
	struct l2cap_frame packet;
	while (l2cap_receive(&session->channel, &packet, deadline)) {
		const struct rfcomm_header *frame = (const void *) packet.data;
		if (packet.length < sizeof(*frame) + 1)
			return false;
		if (frame->control != DISC)
			continue;
		uint8_t response = (frame->address & ~ADDRESS_COMMAND) | ADDRESS_EA;
		if (!rfcomm_send_frame(session, response, UA, NULL, 0))
			return false;
	}
	return !session->channel.remote;
}
