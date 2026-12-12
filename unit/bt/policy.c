#include "link.h"
#include "test.h"

#define LINK_POLICY_SNIFF (1 << 2)

enum link_mode {
	MODE_ACTIVE = 0,
	MODE_SNIFF = 2,
};

struct link_setting {
	uint16_t handle;
	uint16_t value;
};

struct sniff_request {
	uint16_t handle;
	uint16_t max_interval;
	uint16_t min_interval;
	uint16_t attempt;
	uint16_t timeout;
};

struct mode_change {
	uint8_t status;
	uint16_t handle;
	uint8_t mode;
	uint16_t interval;
} __attribute__((packed));

_Static_assert(sizeof(struct link_setting) == 4, "HCI link setting");
_Static_assert(sizeof(struct sniff_request) == 10, "Sniff Mode");
_Static_assert(sizeof(struct mode_change) == 6, "Mode Change");

static bool set_link_parameter(struct acl_link *link, uint16_t write, uint16_t read, uint16_t value) {
	struct link_setting setting = { link->handle, value };
	uint16_t handle;
	if (!acl_execute(link, write, &setting, sizeof(setting), HCI_COMMAND_COMPLETE, &handle, sizeof(handle)))
		return false;
	if (handle != link->handle)
		return false;
	struct link_setting reply;
	if (!acl_execute(link, read, &handle, sizeof(handle), HCI_COMMAND_COMPLETE, &reply, sizeof(reply)))
		return false;
	return reply.handle == handle && reply.value == value;
}

static void bt_policy(struct acl_link *link) {
	if (!test_check("Set and read a ten-second link supervision timeout",
		set_link_parameter(link, HCI_WRITE_SUPERVISION_TIMEOUT, HCI_READ_SUPERVISION_TIMEOUT, 16000))) {
		return;
	}
	if (!test_check("Allow sniff mode for this ACL handle",
		set_link_parameter(link, HCI_WRITE_LINK_POLICY, HCI_READ_LINK_POLICY, LINK_POLICY_SNIFF))) {
		return;
	}

	struct sniff_request request = { link->handle, 160, 80, 4, 1 };
	struct mode_change mode;
	if (!test_check("Sniff request produces a mode change",
		acl_execute(link, HCI_SNIFF_MODE, &request, sizeof(request), HCI_MODE_CHANGE, &mode, sizeof(mode)))) {
		return;
	}
	printf("# Sniff status %02X, mode %u, interval %u slots\n", mode.status, mode.mode, mode.interval);
	if (!test_check("Sniff interval is within the requested range",
		!mode.status && mode.handle == link->handle && mode.mode == MODE_SNIFF &&
		mode.interval >= request.min_interval && mode.interval <= request.max_interval && !(mode.interval & 1))) {
		return;
	}
	test_check("Return to active mode on the same handle",
		acl_execute(link, HCI_EXIT_SNIFF_MODE, &link->handle, sizeof(link->handle),
			HCI_MODE_CHANGE, &mode, sizeof(mode)) &&
		!mode.status && mode.handle == link->handle && mode.mode == MODE_ACTIVE);
}

void bt_test(const struct bt_controller *controller) {
	bt_test_link(controller, NULL, 0, bt_policy);
}
