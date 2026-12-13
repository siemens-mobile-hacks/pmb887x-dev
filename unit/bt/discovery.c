#include <string.h>

#include "inquiry.h"
#include "test.h"

#define INQUIRY_LENGTH 8
#define INQUIRY_TIMEOUT_MS (INQUIRY_LENGTH * 1280 + 1000)

struct inquiry_result {
	struct bt_address address;
	uint8_t repetition;
	uint8_t reserved;
	union inquiry_data {
		struct inquiry_plain {
			uint8_t scan_mode;
			uint8_t device_class[3];
			uint8_t clock[2];
		} plain;
		struct inquiry_rssi {
			uint8_t device_class[3];
			uint8_t clock[2];
			int8_t rssi;
		} with_rssi;
	} data;
};

_Static_assert(sizeof(struct inquiry_result) == 14, "HCI Inquiry Result");

#ifdef BT_HOST
static bool inquiry_check_filter(const struct bt_address *local) {
	if (!test_check("Start inquiry before cancellation", inquiry_start(local, INQUIRY_LENGTH)))
		return false;
	if (!test_check("Cancel active inquiry", hci_command(HCI_OP_INQUIRY_CANCEL, NULL, 0, NULL, 0, 500)))
		return false;
	if (!test_check("Restart inquiry with a nonmatching address", inquiry_start(local, 1)))
		return false;

	struct hci_event event;
	stopwatch_t start = stopwatch_get();
	if (!hci_receive(&event, start + 2300 * stopwatch_ticks_per_ms()))
		return test_check("Filtered inquiry completes before the deadline", false);
	uint32_t elapsed_ms = stopwatch_elapsed_ms(start);
	printf("# Filtered inquiry duration %lu ms\n", elapsed_ms);
	if (event.code != HCI_EV_INQUIRY_COMPLETE || event.length != 1 || event.data[0])
		return test_check("Inquiry excludes the visible host", false);
	return test_check("Unmatched inquiry lasts 1.28 s", elapsed_ms >= 1260 && elapsed_ms <= 1300);
}
#endif

static void inquiry_check_result(const struct bt_address *local, const struct bt_address *host, uint8_t expected) {
	if (!test_check("Start filtered general inquiry", inquiry_start(host, INQUIRY_LENGTH)))
		return;

	stopwatch_t deadline = stopwatch_get() + (stopwatch_t) INQUIRY_TIMEOUT_MS * stopwatch_ticks_per_ms();
	struct hci_event event;
	bool found = false;
	while (hci_receive(&event, deadline)) {
		if (event.code == HCI_EV_INQUIRY_COMPLETE) {
			if (!test_check("Inquiry completes successfully", event.length == 1 && event.data[0] == 0))
				return;
			if (!found)
				test_check("No matching device found", false);
			return;
		}

		bool rssi = event.code == HCI_EV_INQUIRY_RESULT_WITH_RSSI;
		if (event.code != expected) {
			printf("# Unexpected event %02X during inquiry\n", event.code);
			test_check("Inquiry result format matches the selected mode", false);
			return;
		}

		const struct inquiry_result *result = (const void *) &event.data[1];
		bool single = !found && event.length == 1 + sizeof(*result) && event.data[0] == 1;
		if (!test_check("Single inquiry response", single))
			return;
		if (!test_check("Inquiry excludes the local controller", memcmp(local, &result->address, sizeof(*local)) != 0))
			return;
		const uint8_t *cod = rssi ? result->data.with_rssi.device_class : result->data.plain.device_class;
		printf("# Found ");
		bt_print_address(&result->address);
		printf(", class %02X%02X%02X", cod[2], cod[1], cod[0]);
		if (rssi)
			printf(", RSSI %d dBm", result->data.with_rssi.rssi);
		printf("\n");
		if (host) {
			if (!test_eq_memory("Inquiry returns the host address", host, &result->address, sizeof(*host)))
				return;
		} else if (!test_check("Device advertises Object Transfer", cod[2] & OBJECT_TRANSFER)) {
			return;
		}
		found = true;
	}
	test_check("Inquiry completes before the deadline", false);
}

void bt_test(const struct bt_controller *controller) {
	const struct bt_address *local = &controller->local;
#ifdef BT_HOST
	struct bt_address address;
	USART_RXFCON(USART0) |= USART_RXFCON_RXFFLU;
	printf("# HOST-CMD: BEGIN\n# HOST-CMD: BT_DISCOVERABLE\n# HOST-CMD: END\n");
	if (!test_check("Host reports its discoverable Bluetooth address", bt_read_host_address(&address)))
		return;
	if (!inquiry_check_filter(local))
		return;
	inquiry_check_result(local, &address, HCI_EV_INQUIRY_RESULT);
	uint8_t mode = HCI_INQUIRY_RSSI;
	if (!test_check("Select inquiry with RSSI", hci_command(HCI_OP_WRITE_INQUIRY_MODE, &mode, 1, NULL, 0, 500)))
		return;
	inquiry_check_result(local, &address, HCI_EV_INQUIRY_RESULT_WITH_RSSI);
#else
	inquiry_check_result(local, NULL, HCI_EV_INQUIRY_RESULT);
#endif
}
