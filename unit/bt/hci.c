#include "hci.h"

#include <string.h>

struct command_complete {
	uint8_t credits;
	uint16_t opcode;
	uint8_t status;
	uint8_t result[];
} __attribute__((packed));

_Static_assert(sizeof(struct command_complete) == 4, "HCI Command Complete header");

struct command_status {
	uint8_t status;
	uint8_t credits;
	uint16_t opcode;
} __attribute__((packed));

_Static_assert(sizeof(struct command_status) == 4, "HCI Command Status");

bool hci_receive(struct hci_event *event, stopwatch_t deadline) {
	return hci_receive_packet(event, NULL, deadline) == HCI_EVENT;
}

bool hci_check_status(const struct hci_event *event, uint16_t opcode, uint8_t expected) {
	const struct command_status *status = (const void *) event->data;
	if (event->code != HCI_COMMAND_STATUS || event->length != sizeof(*status))
		return false;
	if (status->opcode != opcode || status->status != expected || status->credits != 1) {
		printf("# Command %04X received opcode %04X, status %02X, credits %u\n",
			opcode, status->opcode, status->status, status->credits);
		return false;
	}
	return true;
}

bool hci_expect_complete(uint16_t opcode, uint8_t status, void *reply, size_t size, uint32_t timeout_ms) {
	struct hci_event event;
	stopwatch_t deadline = stopwatch_get() + (stopwatch_t) timeout_ms * stopwatch_ticks_per_ms();
	if (!hci_receive(&event, deadline)) {
		printf("# No valid reply to HCI command %04X (timeout %lu ms)\n", opcode, timeout_ms);
		return false;
	}

	return hci_check_complete(&event, opcode, status, reply, size);
}

bool hci_check_complete(const struct hci_event *event, uint16_t opcode, uint8_t status, void *reply, size_t size) {
	const struct command_complete *complete = (const void *) event->data;
	if (event->code != HCI_COMMAND_COMPLETE || event->length < sizeof(*complete)) {
		printf("# Expected Command Complete for %04X, got event %02X (%u bytes)\n", opcode, event->code, event->length);
		return false;
	}
	if (complete->opcode != opcode || complete->status != status || complete->credits != 1) {
		printf("# Command %04X received opcode %04X, status %02X, credits %u\n",
			opcode, complete->opcode, complete->status, complete->credits);
		return false;
	}
	if (event->length != sizeof(*complete) + size) {
		printf("# Unexpected reply length %u for command %04X\n", event->length, opcode);
		return false;
	}
	if (size)
		memcpy(reply, complete->result, size);
	return true;
}

bool hci_command(uint16_t opcode, const void *params, uint8_t length, void *reply, size_t size, uint32_t timeout_ms) {
	if (!hci_send(opcode, params, length))
		return false;
	return hci_expect_complete(opcode, 0, reply, size, timeout_ms);
}

void bt_print_address(const struct bt_address *address) {
	const uint8_t *b = address->bytes;
	printf("%02X:%02X:%02X:%02X:%02X:%02X", b[5], b[4], b[3], b[2], b[1], b[0]);
}
