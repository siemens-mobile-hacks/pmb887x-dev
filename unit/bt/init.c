#include "bt.h"
#include "test.h"

static bool bt_check_mode(uint16_t command, uint8_t expected) {
	uint8_t mode;
	if (!hci_command(command, NULL, 0, &mode, sizeof(mode), 500))
		return false;
	printf("# HCI command %04X returned mode %u\n", command, mode);
	return mode == expected;
}

void bt_test(const struct bt_controller *controller) {
	bt_controller_check(controller);
	uint8_t assessment = HCI_AFH_DISABLED;
	if (!test_check("Initial AFH assessment is enabled", bt_check_mode(HCI_OP_READ_AFH_ASSESSMENT, HCI_AFH_ENABLED)))
		return;
	if (!test_check("Disable AFH assessment", hci_command(HCI_OP_WRITE_AFH_ASSESSMENT, &assessment, 1, NULL, 0, 500)))
		return;
	if (!test_check("AFH assessment is disabled", bt_check_mode(HCI_OP_READ_AFH_ASSESSMENT, HCI_AFH_DISABLED)))
		return;
	uint8_t rssi = HCI_INQUIRY_RSSI;
	if (!test_check("Enable inquiry with RSSI", hci_command(HCI_OP_WRITE_INQUIRY_MODE, &rssi, 1, NULL, 0, 500)))
		return;
	if (!test_check("Read back RSSI inquiry mode before reset",
		bt_check_mode(HCI_OP_READ_INQUIRY_MODE, HCI_INQUIRY_RSSI))) {
		return;
	}
	if (!test_check("HCI Reset completes at the patched baud rate", hci_command(HCI_OP_RESET, NULL, 0, NULL, 0, 500)))
		return;
	if (!test_check("HCI Reset restores AFH assessment", bt_check_mode(HCI_OP_READ_AFH_ASSESSMENT, HCI_AFH_ENABLED)))
		return;
	if (!test_check("Inquiry Cancel succeeds while idle", hci_command(HCI_OP_INQUIRY_CANCEL, NULL, 0, NULL, 0, 500)))
		return;

	if (!test_check("HCI Reset selects plain inquiry results",
		bt_check_mode(HCI_OP_READ_INQUIRY_MODE, HCI_INQUIRY_STANDARD))) {
		return;
	}
	uint8_t invalid = 0xFF;
	if (!test_check("Reject invalid inquiry mode",
		hci_send(HCI_OP_WRITE_INQUIRY_MODE, &invalid, sizeof(invalid)) &&
		hci_expect_complete(HCI_OP_WRITE_INQUIRY_MODE, HCI_ERROR_INVALID_PARAMETERS, NULL, 0, 500))) {
		return;
	}
	test_check("Rejected write preserves plain inquiry mode",
		bt_check_mode(HCI_OP_READ_INQUIRY_MODE, HCI_INQUIRY_STANDARD));
}
