#include <string.h>

#include "bt.h"
#include "h4.h"
#include "test.h"

static volatile uint32_t boot_irq;
static volatile uint32_t boot_mis;
static volatile uint32_t boot_us;
static stopwatch_t released;

__IRQ void irq_handler(void) {
	boot_us = stopwatch_elapsed_us(released);
	boot_mis = USART_MIS(USART1);
	boot_irq = VIC_IRQ_CURRENT;
	USART_ICR(USART1) = USART_ICR_CTS;
	VIC_IRQ_ACK = 1;
}

static bool bt_boot_rom(const struct hci_version *expected) {
	h4_init(115200);
	stopwatch_msleep_wd(10);
	if (USART_FCSTAT(USART1) & USART_FCSTAT_CTS)
		return false;

	boot_irq = 0;
	USART_ICR(USART1) = USART_ICR_CTS;
	USART_IMSC(USART1) = USART_IMSC_CTS;
	VIC_CON(VIC_USART1_CTS_IRQ) = 1;
	released = stopwatch_get();
	cpu_enable_irq(true);
	bool started = bt_board_set_reset(false);
	while (started && !boot_irq && stopwatch_elapsed_ms(released) < 200)
		test_watchdog_serve();
	cpu_enable_irq(false);
	USART_IMSC(USART1) = 0;
	VIC_CON(VIC_USART1_CTS_IRQ) = 0;
	if (!started || !test_eq_u32("USART1 CTS interrupt after reset release", 32, boot_irq))
		return false;
	if (!test_eq_u32("CTS change sets masked status bit 6", BIT(6), boot_mis))
		return false;
	printf("# CTS asserted after %lu us\n", boot_us);
	if (!test_check("Controller takes 50 to 200 ms to boot", test_u32_in_interval(boot_us, 50000, 200000)))
		return false;
	if (!(USART_FCSTAT(USART1) & USART_FCSTAT_CTS))
		return false;

	struct hci_version version;
	if (!hci_command(HCI_OP_READ_LOCAL_VERSION, NULL, 0, &version, sizeof(version), 500))
		return false;
	return memcmp(expected, &version, sizeof(version)) == 0;
}

static void bt_test_sleep_wake(const struct hci_version *expected) {
	struct bt_address address;
	if (!test_check("Read address before HCILL sleep",
		hci_command(HCI_OP_READ_BD_ADDR, NULL, 0, &address, sizeof(address), 500))) {
		return;
	}
	stopwatch_t idle = stopwatch_get();
	while (!usart_get_rx_fifo_level(USART1) && stopwatch_elapsed_ms(idle) < 200)
		test_watchdog_serve();
	uint32_t idle_us = stopwatch_elapsed_us(idle);
	if (!test_check("Receive HCILL sleep indication", usart_get_rx_fifo_level(USART1) &&
		USART_RXB(USART1) == HCILL_SLEEP_IND)) {
		return;
	}
	printf("# HCILL sleep after %lu us\n", idle_us);
	test_check("Sleep indication within eight milliseconds of command completion", idle_us < 8000);

	USART_FCCON(USART1) = USART_FCCON_CTSEN;
	stopwatch_usleep_wd(2000);
	if (!test_check("Queue a command before sleep acknowledgment", hci_send(HCI_OP_READ_LOCAL_VERSION, NULL, 0)))
		return;
	stopwatch_usleep_wd(100);
	USART_TXB(USART1) = HCILL_SLEEP_ACK;
	stopwatch_usleep_wd(30);

	GPIO_PIN(GPIO_BT_RX) = GPIO_IS_ALT3 | GPIO_PS_ALT;
	SCU_EXTI_EDGE = (SCU_EXTI_EDGE & ~SCU_EXTI_EDGE_EXT3) | SCU_EXTI_EDGE_EXT3_FALLING;
	SCU_EXTI3_SRC = MOD_SRC_CLRR;
	USART_FCCON(USART1) |= USART_FCCON_RTS;
	USART_CLC(USART1) = 0;
	stopwatch_t start = stopwatch_get();
	bool wake = test_wait_for_flag(&SCU_EXTI3_SRC, MOD_SRC_SRR, 50);
	uint32_t wake_us = stopwatch_elapsed_us(start);
	stopwatch_usleep_wd(200);
	USART_CLC(USART1) = 1 << MOD_CLC_RMC_SHIFT;
	GPIO_PIN(GPIO_BT_RX) = GPIO_IS_ALT0 | GPIO_PS_ALT;
	if (!test_check("Controller wakes the stopped USART through EXTI3", wake))
		return;
	printf("# HCILL wake after %lu us\n", wake_us);
	test_check("Wake follows the sleep acknowledgment", test_u32_in_interval(wake_us, 100, 10000));
	USART_TXB(USART1) = HCILL_WAKE_ACK;
	struct hci_version version;
	if (test_check("Pending command completes after wake",
		hci_expect_complete(HCI_OP_READ_LOCAL_VERSION, 0, &version, sizeof(version), 500))) {
		test_eq_memory("Version survives the sleep transition", expected, &version, sizeof(version));
	}
}

static bool bt_test_uart_rate(void) {
	static const uint8_t HEADER[] = {
		HCI_EVENT_PKT, HCI_EV_CMD_COMPLETE, 4 + HCI_MAX_NAME_LENGTH, 1,
		HCI_OP_READ_LOCAL_NAME & 0xFF, HCI_OP_READ_LOCAL_NAME >> 8, 0,
	};
	uint8_t packet[sizeof(HEADER) + HCI_MAX_NAME_LENGTH];
	if (!hci_send(HCI_OP_READ_LOCAL_NAME, NULL, 0))
		return false;
	stopwatch_t start = stopwatch_get();
	while (!usart_get_rx_fifo_level(USART1)) {
		if (stopwatch_elapsed_ms(start) >= 200)
			return false;
	}
	start = stopwatch_get();
	size_t count = 0;
	while (count < sizeof(packet)) {
		while (count < sizeof(packet) && usart_get_rx_fifo_level(USART1))
			packet[count++] = USART_RXB(USART1);
		if (stopwatch_elapsed_ms(start) >= 10)
			return false;
		__asm__ volatile(".rept 320\n nop\n .endr");
	}
	uint32_t duration_us = stopwatch_elapsed_us(start);
	printf("# Local name transfer took %lu us\n", duration_us);
	return !memcmp(packet, HEADER, sizeof(HEADER)) && test_u32_in_interval(duration_us, 2700, 3100);
}

void bt_test(const struct bt_controller *controller) {
	test_check("254 UART frame intervals at 921600 baud with intermittent FIFO reads", bt_test_uart_rate());

	static const uint8_t COMPLETED[] = { 1, 1, 0, 1, 0 };
	static const uint8_t PAYLOAD[] = { 0, 0, 1, 0 };
	if (!test_check("Send ACL data for an unallocated handle",
		hci_send_acl(HCI_ACL_START | 1, PAYLOAD, sizeof(PAYLOAD)))) {
		return;
	}
	struct hci_event event;
	if (!test_check("Return the ACL credit for the unallocated handle",
		hci_receive(&event, stopwatch_get() + 200 * stopwatch_ticks_per_ms()) &&
		event.code == HCI_EV_NUM_COMP_PKTS && event.length == sizeof(COMPLETED) &&
		!memcmp(event.data, COMPLETED, sizeof(COMPLETED)))) {
		return;
	}
	test_check("HCILL sleeps after unconnected ACL data", h4_wait_sleep());
	bt_test_sleep_wake(&controller->version);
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
