#include <string.h>

#include "brf6150.h"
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
		{ "Device class from the patch", HCI_READ_CLASS, 0, 3, { 0x04, 0x02, 0x52 } },
		{ "Page timeout from the patch", HCI_READ_PAGE_TIMEOUT, 0, 2, { 0x80, 0x3E } },
		{ "Page scan interval and window", HCI_READ_PAGE_ACTIVITY, 0, 4, { 0x00, 0x08, 0x12, 0x00 } },
		{ "Voice setting from the patch", HCI_READ_VOICE_SETTING, 0, 2, { 0x60, 0x00 } },
	};
	static const struct bt_setting SETTINGS[] = {
		{ "Set page scan timing", HCI_READ_PAGE_ACTIVITY, HCI_WRITE_PAGE_ACTIVITY, 4, { 0, 4, 0x12, 0 } },
		{ "Set inquiry scan timing", HCI_READ_INQUIRY_ACTIVITY, HCI_WRITE_INQUIRY_ACTIVITY, 4, { 0, 4, 0x12, 0 } },
		{ "Interlaced inquiry scan", HCI_READ_INQUIRY_SCAN_TYPE, HCI_WRITE_INQUIRY_SCAN_TYPE, 1, { 1 } },
		{ "Interlaced page scan", HCI_READ_PAGE_SCAN_TYPE, HCI_WRITE_PAGE_SCAN_TYPE, 1, { 1 } },
		{ "Enable authentication", HCI_READ_AUTH_ENABLE, HCI_WRITE_AUTH_ENABLE, 1, { 1 } },
		{ "Enable encryption", HCI_READ_ENCRYPTION_MODE, HCI_WRITE_ENCRYPTION_MODE, 1, { 1 } },
		{ "Disable encryption", HCI_READ_ENCRYPTION_MODE, HCI_WRITE_ENCRYPTION_MODE, 1, { 0 } },
		{ "Disable authentication", HCI_READ_AUTH_ENABLE, HCI_WRITE_AUTH_ENABLE, 1, { 0 } },
		{ "Change device class", HCI_READ_CLASS, HCI_WRITE_CLASS, 3, { 0x04, 0x02, 0x10 } },
		{ "Select limited inquiry access code", HCI_READ_IAC, HCI_WRITE_IAC, 4, { 1, 0x00, 0x8B, 0x9E } },
		{ "Select general inquiry access code", HCI_READ_IAC, HCI_WRITE_IAC, 4, { 1, 0x33, 0x8B, 0x9E } },
		{ "Enable inquiry and page scan", HCI_READ_SCAN_ENABLE, HCI_WRITE_SCAN_ENABLE, 1, { 3 } },
		{ "Disable both scans", HCI_READ_SCAN_ENABLE, HCI_WRITE_SCAN_ENABLE, 1, { 0 } },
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
	char name[248];
	if (!test_check("Set local name", hci_command(HCI_WRITE_LOCAL_NAME, NAME, sizeof(NAME), NULL, 0, 500)))
		return;
	if (!test_check("Read local name", hci_command(HCI_READ_LOCAL_NAME, NULL, 0, name, sizeof(name), 500)))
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
	if (test_check("Read the temporary address", hci_command(HCI_READ_BD_ADDR, NULL, 0, &local, sizeof(local), 500)))
		test_eq_memory("TI and HCI use opposite address byte orders", &reversed, &local, sizeof(local));
	if (!test_check("Restore the controller address",
		hci_command(BRF6150_WRITE_BD_ADDR, &reversed, sizeof(reversed), NULL, 0, 50))) {
		return;
	}
	if (test_check("Read restored address", hci_command(HCI_READ_BD_ADDR, NULL, 0, &local, sizeof(local), 500)))
		test_eq_memory("Original address restored", &controller->local, &local, sizeof(local));
}
