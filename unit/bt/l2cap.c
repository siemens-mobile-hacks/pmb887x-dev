#include "l2cap.h"
#include "test.h"

#include <string.h>

enum l2cap_cid {
	SIGNAL_CID = 1,
	LOCAL_CID = 0x40,
};

enum l2cap_code {
	CONNECTION_REQUEST = 2,
	CONNECTION_RESPONSE = 3,
	CONFIG_REQUEST = 4,
	CONFIG_RESPONSE = 5,
	DISCONNECT_REQUEST = 6,
	DISCONNECT_RESPONSE = 7,
	ECHO_REQUEST = 8,
	ECHO_RESPONSE = 9,
	INFO_REQUEST = 10,
	INFO_RESPONSE = 11,
};

struct signal_header {
	uint8_t code;
	uint8_t id;
	uint16_t length;
	uint8_t data[];
} __attribute__((packed));

struct connection_request {
	uint16_t psm;
	uint16_t source;
};

enum l2cap_signal_id {
	CONNECT_ID = 1,
	CONFIG_ID = 2,
	DISCONNECT_ID = 3,
};

enum l2cap_connection_result {
	CONNECTION_SUCCESS = 0,
	CONNECTION_PENDING = 1,
	CONNECTION_PSM_UNSUPPORTED = 2,
};

struct disconnect_request {
	uint16_t destination;
	uint16_t source;
};

struct connection_response {
	uint16_t destination;
	uint16_t source;
	uint16_t result;
	uint16_t status;
} __attribute__((packed));

struct config_request {
	uint16_t destination;
	uint16_t flags;
} __attribute__((packed));

struct config_option {
	uint8_t type;
	uint8_t length;
	uint8_t data[];
};

enum config_type {
	CONFIG_MTU = 1,
	CONFIG_FLUSH_TIMEOUT = 2,
};

#define CONFIG_HINT 0x80

struct config_mtu {
	struct config_request request;
	uint8_t type;
	uint8_t length;
	uint16_t mtu;
} __attribute__((packed));

struct info_response {
	uint16_t type;
	uint16_t result;
	uint32_t features;
};

struct config_response {
	uint16_t source;
	uint16_t flags;
	uint16_t result;
} __attribute__((packed));

#define L2CAP_HEADER_SIZE offsetof(struct l2cap_frame, data)

_Static_assert(L2CAP_HEADER_SIZE == 4, "L2CAP header");
_Static_assert(sizeof(struct signal_header) == 4, "L2CAP signaling header");
_Static_assert(sizeof(struct connection_request) == 4, "L2CAP connection request");
_Static_assert(sizeof(struct config_request) == 4, "L2CAP configuration request");
_Static_assert(sizeof(struct config_mtu) == 8, "L2CAP MTU configuration");
_Static_assert(sizeof(struct info_response) == 8, "L2CAP extended features");
_Static_assert(sizeof(struct connection_response) == 8, "L2CAP connection response");
_Static_assert(sizeof(struct disconnect_request) == 4, "L2CAP disconnection request");
_Static_assert(sizeof(struct config_response) == 6, "L2CAP configuration response");

static struct hci_acl packet;
static struct l2cap_frame outgoing;

static bool l2cap_write(struct acl_link *link, uint16_t cid, size_t size) {
	outgoing.cid = cid;
	outgoing.length = size;
	const uint8_t *bytes = (const void *) &outgoing;
	size_t left = L2CAP_HEADER_SIZE + size;
	uint16_t flags = HCI_ACL_START;
	while (left) {
		uint16_t count = MIN(link->mtu, left);
		if (!acl_send(link, flags, bytes, count))
			return false;
		flags = HCI_ACL_CONTINUATION;
		bytes += count;
		left -= count;
	}
	return true;
}

bool l2cap_send(struct l2cap_channel *channel, const void *data, size_t size) {
	if (size > sizeof(outgoing.data) || size > channel->peer_mtu)
		return false;
	memcpy(outgoing.data, data, size);
	return l2cap_write(channel->link, channel->remote, size);
}

static bool l2cap_read(struct acl_link *link, struct l2cap_frame *frame, stopwatch_t deadline) {
	size_t received = 0;
	size_t total = sizeof(*frame);
	while (received < total) {
		if (!acl_receive(link, &packet, deadline))
			return false;
		uint16_t boundary = packet.handle_flags & HCI_ACL_BOUNDARY_MASK;
		if (boundary != (received ? HCI_ACL_CONTINUATION : HCI_ACL_START))
			return false;
		if (!received && packet.length < L2CAP_HEADER_SIZE)
			return false;
		if (!packet.length || packet.length > link->mtu || packet.length > total - received)
			return false;

		memcpy((uint8_t *) frame + received, packet.data, packet.length);
		received += packet.length;
		total = L2CAP_HEADER_SIZE + frame->length;
		if (total > sizeof(*frame) || received > total)
			return false;
		if (frame->cid == LOCAL_CID && received < total && packet.length != link->mtu) {
			printf("# Short non-final ACL fragment, %u of %u bytes\n", packet.length, link->mtu);
			return false;
		}
	}
	return true;
}

static bool l2cap_signal(struct acl_link *link, uint8_t code, uint8_t id, const void *data, size_t length) {
	struct signal_header *signal = (void *) outgoing.data;
	if (sizeof(*signal) + length > sizeof(outgoing.data))
		return false;
	signal->code = code;
	signal->id = id;
	signal->length = length;
	memcpy(signal->data, data, length);
	return l2cap_write(link, SIGNAL_CID, sizeof(*signal) + length);
}

static bool l2cap_configure(struct l2cap_channel *channel, const struct signal_header *signal) {
	const struct config_request *request = (const void *) signal->data;
	if (signal->length < sizeof(*request) || !channel->remote)
		return false;
	if (request->destination != LOCAL_CID || request->flags)
		return false;

	uint16_t mtu = L2CAP_MTU;
	size_t offset = sizeof(*request);
	while (offset < signal->length) {
		const struct config_option *option = (const void *) (signal->data + offset);
		if (signal->length - offset < sizeof(*option))
			return false;
		offset += sizeof(*option);
		if (option->length > signal->length - offset)
			return false;
		switch (option->type & ~CONFIG_HINT) {
			case CONFIG_MTU:
				if (option->length != sizeof(mtu))
					return false;
				memcpy(&mtu, option->data, sizeof(mtu));
				if (mtu < 48)
					return false;
				break;
			case CONFIG_FLUSH_TIMEOUT:
				if (option->length != sizeof(uint16_t))
					return false;
				break;
			default:
				if (!(option->type & CONFIG_HINT)) {
					printf("# Unsupported L2CAP option %02X\n", option->type);
					return false;
				}
		}
		offset += option->length;
	}
	struct config_response reply = { .source = channel->remote };
	if (!l2cap_signal(channel->link, CONFIG_RESPONSE, signal->id, &reply, sizeof(reply)))
		return false;
	channel->peer_mtu = mtu;
	channel->configured_out = true;
	printf("# Peer L2CAP MTU %u bytes\n", mtu);
	return true;
}

static bool l2cap_handle_signal(struct l2cap_channel *channel, const struct signal_header *signal) {
	struct acl_link *link = channel->link;
	switch (signal->code) {
		case CONNECTION_REQUEST: {
			const struct connection_request *request = (const void *) signal->data;
			if (signal->length != sizeof(*request))
				return false;
			printf("# Refuse L2CAP connection to PSM %04X\n", request->psm);
			struct connection_response reply = { .source = request->source, .result = CONNECTION_PSM_UNSUPPORTED };
			return l2cap_signal(link, CONNECTION_RESPONSE, signal->id, &reply, sizeof(reply));
		}
		case CONNECTION_RESPONSE: {
			const struct connection_response *reply = (const void *) signal->data;
			if (signal->length != sizeof(*reply) || signal->id != CONNECT_ID || reply->source != LOCAL_CID)
				return false;
			if (reply->result == CONNECTION_PENDING)
				return true;
			if (reply->result != CONNECTION_SUCCESS || reply->destination < 0x40) {
				printf("# L2CAP connection refused, result %u\n", reply->result);
				return false;
			}
			channel->remote = reply->destination;
			struct config_mtu config = {
				.request.destination = channel->remote,
				.type = CONFIG_MTU,
				.length = sizeof(config.mtu),
				.mtu = L2CAP_MTU,
			};
			return l2cap_signal(link, CONFIG_REQUEST, CONFIG_ID, &config, sizeof(config));
		}
		case CONFIG_REQUEST:
			return l2cap_configure(channel, signal);
		case CONFIG_RESPONSE: {
			const struct config_response *reply = (const void *) signal->data;
			if (signal->length < sizeof(*reply) || signal->id != CONFIG_ID || reply->source != LOCAL_CID)
				return false;
			channel->configured_in = !reply->flags && !reply->result;
			return channel->configured_in;
		}
		case INFO_REQUEST: {
			uint16_t info;
			if (signal->length != sizeof(info))
				return false;
			memcpy(&info, signal->data, sizeof(info));
			struct info_response reply = { .type = info, .result = info == 2 ? 0 : 1 };
			size_t size = reply.result ? offsetof(struct info_response, features) : sizeof(reply);
			return l2cap_signal(link, INFO_RESPONSE, signal->id, &reply, size);
		}
		case ECHO_REQUEST:
			return l2cap_signal(link, ECHO_RESPONSE, signal->id, signal->data, signal->length);
		case DISCONNECT_REQUEST: {
			const struct disconnect_request *request = (const void *) signal->data;
			if (signal->length != sizeof(*request) || request->destination != LOCAL_CID)
				return false;
			if (!l2cap_signal(link, DISCONNECT_RESPONSE, signal->id, signal->data, signal->length))
				return false;
			channel->remote = 0;
			return true;
		}
		case DISCONNECT_RESPONSE: {
			const struct disconnect_request *reply = (const void *) signal->data;
			if (signal->length != sizeof(*reply) || signal->id != DISCONNECT_ID)
				return false;
			if (reply->destination != channel->remote || reply->source != LOCAL_CID)
				return false;
			channel->remote = 0;
			return true;
		}
		default:
			return false;
	}
}

static bool l2cap_handle_signals(struct l2cap_channel *channel, const struct l2cap_frame *frame) {
	size_t offset = 0;
	while (offset < frame->length) {
		const struct signal_header *signal = (const void *) (frame->data + offset);
		if (frame->length - offset < sizeof(*signal))
			return false;
		offset += sizeof(*signal);
		if (signal->length > frame->length - offset)
			return false;
		if (!l2cap_handle_signal(channel, signal)) {
			printf("# L2CAP signal %02X failed, id %u, length %u\n", signal->code, signal->id, signal->length);
			return false;
		}
		offset += signal->length;
	}
	return true;
}

bool l2cap_connect(struct l2cap_channel *channel, uint16_t psm) {
	struct connection_request request = { psm, LOCAL_CID };
	if (!l2cap_signal(channel->link, CONNECTION_REQUEST, CONNECT_ID, &request, sizeof(request)))
		return false;
	stopwatch_t deadline = stopwatch_get() + (stopwatch_t) 5000 * NS_PER_MS;
	while (!channel->configured_in || !channel->configured_out) {
		struct l2cap_frame frame;
		if (!l2cap_read(channel->link, &frame, deadline) || frame.cid != SIGNAL_CID)
			return false;
		if (!l2cap_handle_signals(channel, &frame))
			return false;
	}
	return true;
}

/* Returns the next data frame; fails when the peer closes the channel. */
bool l2cap_receive(struct l2cap_channel *channel, struct l2cap_frame *frame, stopwatch_t deadline) {
	while (channel->remote && l2cap_read(channel->link, frame, deadline)) {
		if (frame->cid == LOCAL_CID)
			return true;
		if (frame->cid != SIGNAL_CID || !l2cap_handle_signals(channel, frame))
			return false;
	}
	return false;
}

/* Waits until the peer closes the channel, discarding data that arrives first. */
bool l2cap_wait_closed(struct l2cap_channel *channel, uint32_t timeout_ms) {
	stopwatch_t deadline = stopwatch_get() + (stopwatch_t) timeout_ms * NS_PER_MS;
	struct l2cap_frame frame;
	while (l2cap_receive(channel, &frame, deadline))
		continue;
	return !channel->remote;
}

bool l2cap_disconnect(struct l2cap_channel *channel) {
	struct disconnect_request request = { channel->remote, LOCAL_CID };
	if (!l2cap_signal(channel->link, DISCONNECT_REQUEST, DISCONNECT_ID, &request, sizeof(request)))
		return false;
	stopwatch_t deadline = stopwatch_get() + (stopwatch_t) 2000 * NS_PER_MS;
	while (channel->remote) {
		struct l2cap_frame frame;
		if (!l2cap_read(channel->link, &frame, deadline) || frame.cid != SIGNAL_CID)
			return false;
		if (!l2cap_handle_signals(channel, &frame))
			return false;
	}
	return true;
}
