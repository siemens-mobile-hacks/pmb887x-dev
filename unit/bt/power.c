#include <string.h>

#include "bt.h"
#include "h4.h"
#include "test.h"

static bool bt_boot_rom(const struct hci_version *expected) {
	h4_init(115200);
	stopwatch_msleep_wd(10);
	if (USART_FCSTAT(USART1) & USART_FCSTAT_CTS)
		return false;
	if (!bt_board_set_reset(false))
		return false;
	if (!test_wait_for_flag(&USART_FCSTAT(USART1), USART_FCSTAT_CTS, 200))
		return false;
	struct hci_version version;
	if (!hci_command(HCI_OP_READ_LOCAL_VERSION, NULL, 0, &version, sizeof(version), 500))
		return false;
	return memcmp(expected, &version, sizeof(version)) == 0;
}

void bt_test(const struct bt_controller *controller) {
	if (!test_check("Assert controller reset", bt_board_set_reset(true)))
		return;
	if (!test_check("Hardware reset restores 115200 baud", bt_boot_rom(&controller->version)))
		return;
	if (!test_check("Clear VRF3_EN with reset released", bt_board_disable_vrf3()))
		return;
	if (!test_check("CTS remains asserted with VRF3_EN clear", USART_FCSTAT(USART1) & USART_FCSTAT_CTS))
		return;
	struct hci_version version;
	if (!test_check("Controller responds with VRF3_EN clear",
		hci_command(HCI_OP_READ_LOCAL_VERSION, NULL, 0, &version, sizeof(version), 200))) {
		return;
	}
	if (!test_eq_memory("Controller version is unchanged", &controller->version, &version, sizeof(version)))
		return;
	if (!test_check("Assert reset with VRF3_EN clear", bt_board_set_reset(true)))
		return;
	if (!test_check("Controller boots at 115200 baud with VRF3_EN clear", bt_boot_rom(&controller->version)))
		return;
	struct bt_address local;
	if (test_check("Read controller address after reset",
		hci_command(HCI_OP_READ_BD_ADDR, NULL, 0, &local, sizeof(local), 500))) {
		test_eq_memory("Address survives reset", &controller->local, &local, sizeof(local));
	}
}
