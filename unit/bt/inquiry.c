#include "inquiry.h"
#include "test.h"

struct inquiry_command {
	uint8_t lap[3];
	uint8_t duration;
	uint8_t responses;
};

struct address_filter {
	uint8_t type;
	uint8_t condition;
	struct bt_address address;
};

struct class_filter {
	uint8_t type;
	uint8_t condition;
	uint8_t device_class[3];
	uint8_t mask[3];
};

_Static_assert(sizeof(struct inquiry_command) == 5, "Inquiry command");
_Static_assert(sizeof(struct address_filter) == 8, "Inquiry address filter");
_Static_assert(sizeof(struct class_filter) == 8, "Inquiry class filter");

bool inquiry_start(const struct bt_address *host, uint8_t duration) {
	static const uint8_t CLEAR_FILTERS[] = { HCI_FLT_CLEAR_ALL };
	static const struct class_filter CLASS_FILTER = {
		.type = HCI_FLT_INQ_RESULT,
		.condition = HCI_INQ_RESULT_RETURN_CLASS,
		.device_class = { 0, 0, OBJECT_TRANSFER },
		.mask = { 0, 0, OBJECT_TRANSFER },
	};
	struct inquiry_command giac = {
		.lap = { HCI_GIAC & 0xFF, (HCI_GIAC >> 8) & 0xFF, HCI_GIAC >> 16 },
		.duration = duration,
		.responses = 1,
	};

	if (!hci_command(HCI_OP_SET_EVENT_FLT, CLEAR_FILTERS, sizeof(CLEAR_FILTERS), NULL, 0, 500))
		return false;
	if (host) {
		struct address_filter filter = {
			.type = HCI_FLT_INQ_RESULT,
			.condition = HCI_INQ_RESULT_RETURN_BDADDR,
			.address = *host,
		};
		if (!hci_command(HCI_OP_SET_EVENT_FLT, &filter, sizeof(filter), NULL, 0, 500))
			return false;
	} else if (!hci_command(HCI_OP_SET_EVENT_FLT, &CLASS_FILTER, sizeof(CLASS_FILTER), NULL, 0, 500)) {
		return false;
	}
	if (!hci_send(HCI_OP_INQUIRY, &giac, sizeof(giac)))
		return false;

	struct hci_event event;
	if (!hci_receive(&event, stopwatch_get() + 500 * stopwatch_ticks_per_ms()))
		return false;
	return hci_check_status(&event, HCI_OP_INQUIRY, 0);
}
