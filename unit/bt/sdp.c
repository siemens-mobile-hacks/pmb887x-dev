#include <string.h>

#include "sdp.h"

#define SDP_PSM 1
#define SDP_TRANSACTION 1
#define SDP_RESPONSE_TIMEOUT_MS 3000
#define SDP_MAX_ATTRIBUTE_BYTES 256
#define PROTOCOL_DESCRIPTOR_LIST 0x0004
#define RFCOMM_PROTOCOL 0x0003

enum sdp_pdu {
	SERVICE_SEARCH_ATTRIBUTE_REQUEST = 0x06,
	SERVICE_SEARCH_ATTRIBUTE_RESPONSE = 0x07,
};

/* Data element type descriptors: type in bits 7:3, size index in bits 2:0. */
enum sdp_element_type {
	ELEMENT_NIL = 0,
	ELEMENT_UINT = 1,
	ELEMENT_UUID = 3,
	ELEMENT_SEQUENCE = 6,
};

enum sdp_element_header {
	SEQUENCE_8 = (ELEMENT_SEQUENCE << 3) | 5,
	UUID_16 = (ELEMENT_UUID << 3) | 1,
	UINT_16 = (ELEMENT_UINT << 3) | 1,
};

/* PDU fields are big-endian. */
struct sdp_header {
	uint8_t pdu;
	uint8_t transaction[2];
	uint8_t length[2];
};

struct sdp_search_attribute_request {
	struct sdp_header header;
	uint8_t pattern[5];
	uint8_t max_bytes[2];
	uint8_t attributes[5];
	uint8_t continuation;
};

struct sdp_search_attribute_response {
	struct sdp_header header;
	uint8_t lists_size[2];
	uint8_t lists[];
};

_Static_assert(sizeof(struct sdp_header) == 5, "SDP PDU header");
_Static_assert(sizeof(struct sdp_search_attribute_response) == 7, "SDP ServiceSearchAttributeResponse");
_Static_assert(sizeof(struct sdp_search_attribute_request) == 18, "SDP ServiceSearchAttributeRequest");

static uint16_t sdp_be16(const uint8_t *bytes) {
	return (bytes[0] << 8) | bytes[1];
}

static bool sdp_element_decode(const uint8_t *data, size_t length, uint8_t *type, size_t *header, size_t *size) {
	if (!length)
		return false;
	*type = data[0] >> 3;
	uint8_t index = data[0] & 7;
	if (index < 5) {
		*header = 1;
		*size = *type == ELEMENT_NIL ? 0 : 1 << index;
	} else {
		*header = 1 + (1 << (index - 5));
		if (*header > length)
			return false;
		*size = 0;
		for (size_t i = 1; i < *header; i++)
			*size = (*size << 8) | data[i];
	}
	return *header <= length && *size <= length - *header;
}

/* In a protocol descriptor the RFCOMM UUID is followed by the server channel number. */
static bool sdp_find_channel(const uint8_t *data, size_t length, uint8_t *channel) {
	bool after_rfcomm = false;
	for (size_t offset = 0; offset < length;) {
		uint8_t type;
		size_t header;
		size_t size;
		if (!sdp_element_decode(data + offset, length - offset, &type, &header, &size))
			return false;
		const uint8_t *contents = data + offset + header;
		if (type == ELEMENT_SEQUENCE && sdp_find_channel(contents, size, channel))
			return true;
		if (after_rfcomm && type == ELEMENT_UINT && size == 1) {
			*channel = contents[0];
			return true;
		}
		after_rfcomm = type == ELEMENT_UUID && size == 2 && sdp_be16(contents) == RFCOMM_PROTOCOL;
		offset += header + size;
	}
	return false;
}

static bool sdp_query(struct l2cap_channel *channel, uint16_t service_class, uint8_t *rfcomm_channel) {
	struct sdp_search_attribute_request request = {
		.header = {
			.pdu = SERVICE_SEARCH_ATTRIBUTE_REQUEST,
			.transaction = { 0, SDP_TRANSACTION },
			.length = { 0, sizeof(request) - sizeof(request.header) },
		},
		.pattern = { SEQUENCE_8, 3, UUID_16, service_class >> 8, service_class & 0xFF },
		.max_bytes = { SDP_MAX_ATTRIBUTE_BYTES >> 8, SDP_MAX_ATTRIBUTE_BYTES & 0xFF },
		.attributes = { SEQUENCE_8, 3, UINT_16, PROTOCOL_DESCRIPTOR_LIST >> 8, PROTOCOL_DESCRIPTOR_LIST & 0xFF },
	};
	if (!l2cap_send(channel, &request, sizeof(request)))
		return false;

	struct l2cap_frame reply;
	stopwatch_t deadline = stopwatch_get() + (stopwatch_t) SDP_RESPONSE_TIMEOUT_MS * NS_PER_MS;
	if (!l2cap_receive(channel, &reply, deadline))
		return false;
	const struct sdp_search_attribute_response *response = (const void *) reply.data;
	if (reply.length < sizeof(*response) || response->header.pdu != SERVICE_SEARCH_ATTRIBUTE_RESPONSE)
		return false;
	if (sdp_be16(response->header.transaction) != SDP_TRANSACTION)
		return false;
	if (sdp_be16(response->header.length) != reply.length - sizeof(response->header))
		return false;
	size_t lists_size = sdp_be16(response->lists_size);
	if (lists_size >= reply.length - sizeof(*response))
		return false;
	uint8_t continuation_size = response->lists[lists_size];
	if (continuation_size) {
		printf("# SDP response needs continuation\n");
		return false;
	}
	return sdp_find_channel(response->lists, lists_size, rfcomm_channel);
}

bool sdp_find_rfcomm_channel(struct acl_link *link, uint16_t service_class, uint8_t *channel) {
	struct l2cap_channel sdp = { .link = link };
	if (!l2cap_connect(&sdp, SDP_PSM))
		return false;
	bool found = sdp_query(&sdp, service_class, channel);
	return l2cap_disconnect(&sdp) && found;
}
