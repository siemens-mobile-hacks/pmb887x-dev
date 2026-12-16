#include <pmb887x.h>
#include <sio.h>
#include <stopwatch.h>

#include "test.h"

#define FLOW_TIMEOUT_MS 100
#define RTS_TRIGGER_LEVEL 4
#define HOST_TIMEOUT_MS 2500
#define HOST_READY '!'

static volatile uint32_t irq_port;
static volatile uint32_t irq_number;
static volatile uint32_t irq_status;
static volatile uint32_t irq_cts;

__IRQ void irq_handler(void) {
	irq_cts = USART_FCSTAT(irq_port) & USART_FCSTAT_CTS;
	irq_status = USART_MIS(irq_port);
	irq_number = VIC_IRQ_CURRENT;
	USART_IMSC(irq_port) = 0;
	USART_ICR(irq_port) = USART_ICR_CTS;
	VIC_IRQ_ACK = 1;
}

static void test_cts_irq(uint32_t port, uint32_t vector, uint32_t expected_irq) {
	test_category(port == USART0 ? "USART0 CTS interrupts" : "USART1 CTS interrupts");
	irq_port = port;

	for (uint32_t edge = 0; edge < 2; edge++) {
		bool assert_cts = edge == 0;
		sio_flush();
		stopwatch_msleep_wd(2);
		USART_CLC(port) = 1 << MOD_CLC_RMC_SHIFT;
		uint32_t control = USART_CON(port);
		uint32_t flow = USART_FCCON(port);
		uint32_t mask = USART_IMSC(port);
		USART_IMSC(port) = 0;
		USART_CON(port) = USART_CON_M_ASYNC_8BIT | USART_CON_LB | USART_CON_CON_R;
		USART_FCCON(port) = assert_cts ? 0 : USART_FCCON_RTS;
		stopwatch_usleep_wd(100);
		USART_ICR(port) = USART_ICR_CTS;

		irq_number = 0;
		irq_status = 0;
		irq_cts = 0;
		VIC_CON(vector) = 1;
		USART_IMSC(port) = USART_IMSC_CTS;
		cpu_enable_irq(true);

		USART_FCCON(port) = assert_cts ? USART_FCCON_RTS : 0;
		stopwatch_t start = stopwatch_get();
		while (!irq_number && stopwatch_elapsed_ms(start) < FLOW_TIMEOUT_MS)
			test_watchdog_serve();

		cpu_enable_irq(false);
		VIC_CON(vector) = 0;
		USART_IMSC(port) = 0;
		USART_FCCON(port) = flow;
		USART_CON(port) = control;
		USART_ICR(port) = USART_ICR_CTS;
		USART_IMSC(port) = mask;

		printf("# CTS %s: IRQ %lu, MIS 0x%02lx\n", assert_cts ? "asserted" : "deasserted", irq_number, irq_status);
		test_eq_u32("CTS change reaches the USART vector", expected_irq, irq_number);
		test_eq_u32("CTS level at interrupt matches RTS", assert_cts ? USART_FCSTAT_CTS : 0, irq_cts);
		test_eq_u32("CTS change sets only MIS bit 6", BIT(6), irq_status);
	}
}

static bool wait_for_status(uint32_t mask) {
	stopwatch_t start = stopwatch_get();

	while ((USART_RIS(USART1) & mask) != mask && stopwatch_elapsed_ms(start) < FLOW_TIMEOUT_MS)
		test_watchdog_serve();
	return (USART_RIS(USART1) & mask) == mask;
}

static bool wait_for_rx_level(uint32_t level) {
	stopwatch_t start = stopwatch_get();

	while (usart_get_rx_fifo_level(USART1) != level && stopwatch_elapsed_ms(start) < FLOW_TIMEOUT_MS)
		test_watchdog_serve();
	return usart_get_rx_fifo_level(USART1) == level;
}

static void configure_loopback(void) {
	USART_CLC(USART1) = 1 << MOD_CLC_RMC_SHIFT;
	usart_set_speed(USART1, 115200);
	USART_CON(USART1) = (
		USART_CON_M_ASYNC_8BIT | USART_CON_FDE | USART_CON_LB |
		USART_CON_REN | USART_CON_CON_R
	);
	USART_WHBCON(USART1) = USART_WHBCON_SETREN;
	USART_RXFCON(USART1) = (
		USART_RXFCON_RXFEN | USART_RXFCON_RXFFLU |
		(1 << USART_RXFCON_RXFITL_SHIFT)
	);
	USART_TXFCON(USART1) = 0;
	USART_ICR(USART1) = 0xFF;

	if (!test_is_qemu()) {
		GPIO_PIN(GPIO_USART1_RTS) = GPIO_OS_ALT0 | GPIO_PS_ALT | GPIO_DIR_IN;
		GPIO_PIN(GPIO_USART1_CTS) = GPIO_IS_ALT0 | GPIO_PS_ALT | GPIO_DIR_IN;
	}
}

static void test_cts(void) {
	test_category("CTS transmission gating and status");
	USART_FCCON(USART1) = USART_FCCON_CTSEN;
	stopwatch_usleep_wd(1000);
	if (!test_is_qemu())
		test_eq_u32("software RTS inactive drives RTS_N high", GPIO_DATA, GPIO_PIN(GPIO_USART1_RTS) & GPIO_DATA);
	test_eq_u32("looped-back inactive CTS is reported", 0, USART_FCSTAT(USART1) & USART_FCSTAT_CTS);

	USART_TXB(USART1) = 0x5A;
	stopwatch_usleep_wd(1000);
	test_eq_u32("inactive CTS holds queued frame", 0, USART_RIS(USART1) & USART_RIS_TX);
	test_eq_u32("inactive CTS produces no loopback byte", 0, usart_get_rx_fifo_level(USART1));

	USART_FCCON(USART1) = USART_FCCON_CTSEN | USART_FCCON_RTS;
	test_check("active CTS releases queued frame", wait_for_status(USART_RIS_TX));
	test_check("released frame reaches receiver", wait_for_rx_level(1));
	test_eq_u32("released frame data", 0x5A, USART_RXB(USART1));
	if (!test_is_qemu())
		test_eq_u32("software RTS active drives RTS_N low", 0, GPIO_PIN(GPIO_USART1_RTS) & GPIO_DATA);
	test_eq_u32("looped-back active CTS is reported", USART_FCSTAT_CTS, USART_FCSTAT(USART1) & USART_FCSTAT_CTS);
}

static void test_rts_threshold(void) {
	test_category("Automatic RTS receive threshold");
	USART_RXFCON(USART1) |= USART_RXFCON_RXFFLU;
	USART_FCCON(USART1) = (
		USART_FCCON_RTSEN |
		(RTS_TRIGGER_LEVEL << USART_FCCON_RTS_TRIGGER_SHIFT)
	);
	stopwatch_usleep_wd(1000);
	if (!test_is_qemu())
		test_eq_u32("empty RX FIFO keeps RTS_N active", 0, GPIO_PIN(GPIO_USART1_RTS) & GPIO_DATA);
	test_eq_u32("empty RX FIFO reports looped-back active CTS", USART_FCSTAT_CTS,
		USART_FCSTAT(USART1) & USART_FCSTAT_CTS);

	for (uint32_t i = 0; i < RTS_TRIGGER_LEVEL; i++) {
		USART_ICR(USART1) = USART_ICR_TX | USART_ICR_TB;
		USART_TXB(USART1) = 0x40 + i;
		test_check("loopback frame transmits below RTS threshold", wait_for_status(USART_RIS_TX));
	}
	test_check("RX FIFO reaches RTS threshold", wait_for_rx_level(RTS_TRIGGER_LEVEL));
	if (!test_is_qemu())
		test_eq_u32("RTS_N becomes inactive at RX threshold", GPIO_DATA, GPIO_PIN(GPIO_USART1_RTS) & GPIO_DATA);
	test_eq_u32("RX threshold reports looped-back inactive CTS", 0,
		USART_FCSTAT(USART1) & USART_FCSTAT_CTS);

	test_eq_u32("first threshold byte", 0x40, USART_RXB(USART1));
	stopwatch_usleep_wd(1000);
	if (!test_is_qemu())
		test_eq_u32("RTS_N becomes active below RX threshold", 0, GPIO_PIN(GPIO_USART1_RTS) & GPIO_DATA);
	test_eq_u32("draining below threshold reports looped-back active CTS", USART_FCSTAT_CTS,
		USART_FCSTAT(USART1) & USART_FCSTAT_CTS);
}

static bool set_host_rts(bool active) {
	USART_RXFCON(USART0) |= USART_RXFCON_RXFFLU;
	printf("# HOST-CMD: BEGIN\n");
	printf("# HOST-CMD: RTS %u\n", active);
	printf("# HOST-CMD: WAIT 50\n");
	printf("# HOST-CMD: SEND \"%c\"\n", HOST_READY);
	printf("# HOST-CMD: END\n");
	sio_flush();

	stopwatch_t start = stopwatch_get();
	while (usart_get_rx_fifo_level(USART0) == 0 && stopwatch_elapsed_ms(start) < HOST_TIMEOUT_MS)
		test_watchdog_serve();
	return usart_get_rx_fifo_level(USART0) != 0 && USART_RXB(USART0) == HOST_READY;
}

static void test_cts_after_software_reset(bool active) {
	bool host_is_ready = set_host_rts(active);
	uint32_t divider = USART_BG(USART0);
	uint32_t fractional_divider = USART_FDV(USART0);
	uint32_t cts_before_reset = USART_FCSTAT(USART0) & USART_FCSTAT_CTS;
	SCU_RST_REQ |= SCU_RST_REQ_USART0;
	SCU_RST_REQ &= ~SCU_RST_REQ_USART0;
	USART_CLC(USART0) = 1 << MOD_CLC_RMC_SHIFT;
	stopwatch_usleep_wd(100);
	uint32_t cts_after_reset = USART_FCSTAT(USART0) & USART_FCSTAT_CTS;
	test_console_restore(divider, fractional_divider);

	printf("# Host RTS %s\n", active ? "active" : "inactive");
	test_check("host changes RTS", host_is_ready);
	test_eq_u32("CTS follows the host RTS", active ? USART_FCSTAT_CTS : 0, cts_before_reset);
	test_eq_u32("software reset keeps the CTS level", cts_before_reset, cts_after_reset);
}

static void test_host_cts(void) {
	test_category("CTS driven by the host");
	if (test_is_qemu() || sio_is_usb()) {
		test_skip("CTS driven by the host", "needs a serial cable with RTS and CTS");
		return;
	}
	uint32_t initial_pin = GPIO_PIN(GPIO_USART0_CTS);
	GPIO_PIN(GPIO_USART0_CTS) = GPIO_IS_ALT0 | GPIO_PS_ALT | GPIO_DIR_IN;
	test_cts_after_software_reset(false);
	test_cts_after_software_reset(true);
	GPIO_PIN(GPIO_USART0_CTS) = initial_pin;
}

int main(void) {
	test_start("USART flow-control loopback test");

	test_cts_irq(USART0, VIC_USART0_CTS_IRQ, 10);
	test_cts_irq(USART1, VIC_USART1_CTS_IRQ, 32);

	configure_loopback();
	test_cts();
	test_rts_threshold();
	test_host_cts();

	return test_finish();
}
