#include <bt/BRF6150.h>
#include <string.h>

#include "bt.h"
#include "test.h"

struct bt_setting {
	const char *name;
	uint16_t read;
	uint16_t write;
	uint8_t size;
	uint8_t value[4];
};

static bool bt_read_setting(const struct bt_setting *setting) {
	uint8_t actual[sizeof(setting->value)];
	if (!hci_command(setting->read, NULL, 0, actual, setting->size, 500))
		return test_check(setting->name, false);
	return test_eq_memory(setting->name, setting->value, actual, setting->size);
}

void bt_test(const struct bt_controller *controller) {
	static const struct bt_setting PATCH[] = {
		{ "Device class from the patch", HCI_OP_READ_CLASS_OF_DEV, 0, 3, { 0x04, 0x02, 0x52 } },
		{ "Page timeout from the patch", HCI_OP_READ_PAGE_TIMEOUT, 0, 2, { 0x80, 0x3E } },
		{ "Page scan interval and window", HCI_OP_READ_PAGE_SCAN_ACTIVITY, 0, 4, { 0x00, 0x08, 0x12, 0x00 } },
		{ "Voice setting from the patch", HCI_OP_READ_VOICE_SETTING, 0, 2, { 0x60, 0x00 } },
	};
	static const struct bt_setting SETTINGS[] = {
		{ "Set page scan timing", HCI_OP_READ_PAGE_SCAN_ACTIVITY, HCI_OP_WRITE_PAGE_SCAN_ACTIVITY, 4,
			{ 0, 4, 0x12, 0 } },
		{ "Set inquiry scan timing", HCI_OP_READ_INQUIRY_SCAN_ACTIVITY, HCI_OP_WRITE_INQUIRY_SCAN_ACTIVITY, 4,
			{ 0, 4, 0x12, 0 } },
		{ "Interlaced inquiry scan", HCI_OP_READ_INQUIRY_SCAN_TYPE, HCI_OP_WRITE_INQUIRY_SCAN_TYPE, 1,
			{ HCI_SCAN_INTERLACED } },
		{ "Interlaced page scan", HCI_OP_READ_PAGE_SCAN_TYPE, HCI_OP_WRITE_PAGE_SCAN_TYPE, 1, { HCI_SCAN_INTERLACED } },
		{ "Enable authentication", HCI_OP_READ_AUTH_ENABLE, HCI_OP_WRITE_AUTH_ENABLE, 1, { HCI_AUTH_ENABLED } },
		{ "Enable encryption", HCI_OP_READ_ENCRYPT_MODE, HCI_OP_WRITE_ENCRYPT_MODE, 1, { HCI_ENCRYPT_P2P } },
		{ "Disable encryption", HCI_OP_READ_ENCRYPT_MODE, HCI_OP_WRITE_ENCRYPT_MODE, 1, { HCI_ENCRYPT_DISABLED } },
		{ "Disable authentication", HCI_OP_READ_AUTH_ENABLE, HCI_OP_WRITE_AUTH_ENABLE, 1, { HCI_AUTH_DISABLED } },
		{ "Change device class", HCI_OP_READ_CLASS_OF_DEV, HCI_OP_WRITE_CLASS_OF_DEV, 3, { 0x04, 0x02, 0x10 } },
		{ "Select limited inquiry access code", HCI_OP_READ_CURRENT_IAC_LAP, HCI_OP_WRITE_CURRENT_IAC_LAP, 4,
			{ 1, 0x00, 0x8B, 0x9E } },
		{ "Select general inquiry access code", HCI_OP_READ_CURRENT_IAC_LAP, HCI_OP_WRITE_CURRENT_IAC_LAP, 4,
			{ 1, 0x33, 0x8B, 0x9E } },
		{ "Enable inquiry and page scan", HCI_OP_READ_SCAN_ENABLE, HCI_OP_WRITE_SCAN_ENABLE, 1,
			{ HCI_SCAN_INQUIRY | HCI_SCAN_PAGE } },
		{ "Disable both scans", HCI_OP_READ_SCAN_ENABLE, HCI_OP_WRITE_SCAN_ENABLE, 1, { HCI_SCAN_DISABLED } },
	};
	for (size_t i = 0; i < ARRAY_SIZE(PATCH); i++)
		bt_read_setting(&PATCH[i]);

	for (size_t i = 0; i < ARRAY_SIZE(SETTINGS); i++) {
		const struct bt_setting *setting = &SETTINGS[i];
		if (!hci_command(setting->write, setting->value, setting->size, NULL, 0, 500)) {
			test_check(setting->name, false);
			return;
		}
		if (!bt_read_setting(setting))
			return;
	}

	static const char NAME[27] = "PMB887x Bluetooth";
	char name[HCI_MAX_NAME_LENGTH];
	if (!test_check("Set local name", hci_command(HCI_OP_WRITE_LOCAL_NAME, NAME, sizeof(NAME), NULL, 0, 500)))
		return;
	if (!test_check("Read local name", hci_command(HCI_OP_READ_LOCAL_NAME, NULL, 0, name, sizeof(name), 500)))
		return;
	test_eq_memory("Read back local name", NAME, name, strlen(NAME) + 1);

	struct bt_address reversed;
	for (size_t i = 0; i < sizeof(reversed.bytes); i++)
		reversed.bytes[i] = controller->local.bytes[sizeof(reversed.bytes) - 1 - i];
	if (!test_check("Write temporary address with scans disabled",
		hci_command(BRF6150_WRITE_BD_ADDR, &controller->local, sizeof(reversed), NULL, 0, 50))) {
		return;
	}
	struct bt_address local;
	if (test_check("Read the temporary address", hci_command(HCI_OP_READ_BD_ADDR, NULL, 0, &local, sizeof(local), 500)))
		test_eq_memory("TI and HCI use opposite address byte orders", &reversed, &local, sizeof(local));
	if (!test_check("Restore the controller address",
		hci_command(BRF6150_WRITE_BD_ADDR, &reversed, sizeof(reversed), NULL, 0, 50))) {
		return;
	}
	if (test_check("Read restored address", hci_command(HCI_OP_READ_BD_ADDR, NULL, 0, &local, sizeof(local), 500)))
		test_eq_memory("Original address restored", &controller->local, &local, sizeof(local));

	uint16_t slots = 320;
	if (!test_check("Set a 200 ms page timeout",
		hci_command(HCI_OP_WRITE_PG_TIMEOUT, &slots, sizeof(slots), NULL, 0, 500))) {
		return;
	}
	struct remote_name_request request = {
		.peer = { .bytes = { 1, 2, 3, 4, 5, 0x02 } },
		.repetition = HCI_PAGE_SCAN_R1,
	};
	struct hci_event event;
	stopwatch_t start = stopwatch_get();
	if (!test_check("Start remote name request for an absent peer",
		hci_send(HCI_OP_REMOTE_NAME_REQ, &request, sizeof(request)) &&
		hci_receive(&event, start + 500 * stopwatch_ticks_per_ms()) &&
		hci_check_status(&event, HCI_OP_REMOTE_NAME_REQ, 0))) {
		return;
	}
	if (!test_check("Remote name request completes within one second",
		hci_receive(&event, start + 1000 * stopwatch_ticks_per_ms()) &&
		event.code == HCI_EV_REMOTE_NAME && event.length == sizeof(struct remote_name_complete))) {
		return;
	}
	const struct remote_name_complete *reply = (const struct remote_name_complete *) event.data;
	test_check("Page timeout for the requested peer", reply->status == HCI_ERROR_PAGE_TIMEOUT &&
		!memcmp(&reply->peer, &request.peer, sizeof(request.peer)) &&
		stopwatch_get() - start >= slots * stopwatch_ticks_per_ms() * 5 / 8);
}
