#include <pmb887x.h>
#include <sio.h>
#include <stopwatch.h>

#include "test.h"

#define FAST_RELOAD 27
#define CHARACTER_US 400
#define HOST_WINDOW_MS 200
#define TRIGGER_TIMEOUT_MS 1500
#define HOST_TRIGGER '!'
#define HOST_READY '?'
#define ERROR_FLAGS (USART_CON_PE | USART_CON_FE | USART_CON_OE)
#define ERROR_CLEARS (USART_WHBCON_CLRPE | USART_WHBCON_CLRFE | USART_WHBCON_CLROE)
#define RX_FIFO_CONTROL (USART_RXFCON_RXFEN | (1 << USART_RXFCON_RXFITL_SHIFT))
#define TX_FIFO_CONTROL (USART_TXFCON_TXFEN | (1 << USART_TXFCON_TXFITL_SHIFT))

struct console_configuration {
	uint32_t control;
	uint32_t baud_reload;
	uint32_t fractional_divider;
	uint32_t rx_fifo_control;
	uint32_t tx_fifo_control;
};

struct error_case {
	const char *name;
	const char *command;
	uint32_t baud_rate;
	uint32_t control;
	uint32_t flags;
	uint32_t data;
};

struct reception {
	uint32_t flags;
	uint32_t requests;
	uint32_t level;
	uint32_t data;
};

static void start_loopback(uint32_t control, uint32_t rx_fifo_control, uint32_t tx_fifo_control) {
	SCU_RST_REQ |= SCU_RST_REQ_USART1;
	SCU_RST_REQ &= ~SCU_RST_REQ_USART1;
	USART_CLC(USART1) = 1 << MOD_CLC_RMC_SHIFT;
	USART_BG(USART1) = FAST_RELOAD;
	USART_RXFCON(USART1) = rx_fifo_control;
	USART_TXFCON(USART1) = tx_fifo_control;
	USART_CON(USART1) = control | USART_CON_M_ASYNC_8BIT | USART_CON_LB | USART_CON_CON_R;
	USART_WHBCON(USART1) = USART_WHBCON_SETREN;
	USART_ICR(USART1) = 0xFF;
}

static void check_overflow(const char *name, bool is_enabled) {
	uint32_t flag = is_enabled ? USART_CON_OE : 0;
	uint32_t request = is_enabled ? USART_RIS_ERR : 0;

	printf("# %s, OEN %s\n", name, is_enabled ? "set" : "clear");
	test_eq_u32("OE flag follows OEN", flag, USART_CON(USART1) & USART_CON_OE);
	test_eq_u32("ERR request follows OEN", request, USART_RIS(USART1) & USART_RIS_ERR);
	for (uint32_t i = 0; i < USART_FIFO_SIZE - 1; i++)
		test_eq_u32("older characters stay in FIFO", 0x40 + i, USART_RXB(USART1));
	test_eq_u32("the last character is replaced", 0x40 + USART_FIFO_SIZE, USART_RXB(USART1));
}

static void test_rx_overflow(bool is_enabled) {
	start_loopback(is_enabled ? USART_CON_OEN : 0, RX_FIFO_CONTROL, 0);
	for (uint32_t i = 0; i <= USART_FIFO_SIZE; i++) {
		USART_TXB(USART1) = 0x40 + i;
		stopwatch_usleep_wd(2 * CHARACTER_US);
	}
	check_overflow("RX FIFO overflow", is_enabled);
}

static void test_tx_overflow(bool is_enabled) {
	start_loopback(is_enabled ? USART_CON_OEN : 0, RX_FIFO_CONTROL, TX_FIFO_CONTROL);
	USART_CON(USART1) &= ~USART_CON_CON_R;
	for (uint32_t i = 0; i <= USART_FIFO_SIZE; i++)
		USART_TXB(USART1) = 0x40 + i;
	USART_CON(USART1) |= USART_CON_CON_R;
	stopwatch_usleep_wd((USART_FIFO_SIZE + 2) * CHARACTER_US);
	check_overflow("TX FIFO overflow", is_enabled);
}

static void test_empty_read(void) {
	static const struct {
		const char *name;
		uint32_t control;
		uint32_t rx_fifo_control;
		uint32_t flag;
		uint32_t request;
	} CASES[] = {
		{ "FIFO off, OEN clear", 0, 0, 0, 0 },
		{ "FIFO off, OEN set", USART_CON_OEN, 0, 0, 0 },
		{ "FIFO on, OEN clear", 0, RX_FIFO_CONTROL, 0, 0 },
		{ "FIFO on, OEN set", USART_CON_OEN, RX_FIFO_CONTROL, USART_CON_OE, USART_RIS_ERR },
		{ "transparent FIFO, OEN clear", 0, RX_FIFO_CONTROL | USART_RXFCON_RXTMEN, 0, 0 },
		{
			"transparent FIFO, OEN set", USART_CON_OEN, RX_FIFO_CONTROL | USART_RXFCON_RXTMEN,
			USART_CON_OE, USART_RIS_ERR,
		},
	};

	test_category("Read of an empty RXB");
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		start_loopback(CASES[i].control, CASES[i].rx_fifo_control, 0);
		(void) USART_RXB(USART1);
		stopwatch_usleep_wd(10);
		printf("# %s\n", CASES[i].name);
		test_eq_u32("OE flag", CASES[i].flag, USART_CON(USART1) & USART_CON_OE);
		test_eq_u32("ERR request", CASES[i].request, USART_RIS(USART1) & USART_RIS_ERR);
	}
}

static void test_control_write(void) {
	test_category("Direct CON writes to hardware-modified bits");
	start_loopback(USART_CON_OEN, RX_FIFO_CONTROL, 0);
	(void) USART_RXB(USART1);
	USART_CON(USART1) &= ~(USART_CON_OE | USART_CON_REN);
	test_eq_u32("writing zero keeps OE and REN", USART_CON_OE | USART_CON_REN,
		USART_CON(USART1) & (USART_CON_OE | USART_CON_REN));
}

static struct console_configuration get_console_configuration(void) {
	return (struct console_configuration) {
		.control = USART_CON(USART0),
		.baud_reload = USART_BG(USART0),
		.fractional_divider = USART_FDV(USART0),
		.rx_fifo_control = USART_RXFCON(USART0),
		.tx_fifo_control = USART_TXFCON(USART0),
	};
}

static void wait_for_host_trigger(void) {
	stopwatch_t start = stopwatch_get();

	while (usart_get_rx_fifo_level(USART0) == 0 && stopwatch_elapsed_ms(start) < TRIGGER_TIMEOUT_MS)
		test_watchdog_serve();
	while (usart_get_rx_fifo_level(USART0) != 0)
		(void) USART_RXB(USART0);
}

static void configure_receiver(uint32_t control) {
	usart_set_speed(USART0, 115200);
	USART_RXFCON(USART0) = RX_FIFO_CONTROL | USART_RXFCON_RXFFLU;
	USART_CON(USART0) = control | USART_CON_FDE | USART_CON_CON_R;
	USART_WHBCON(USART0) = USART_WHBCON_SETREN | ERROR_CLEARS;
	USART_ICR(USART0) = 0xFF;
}

static struct reception get_reception(void) {
	struct reception reception = {
		.flags = USART_CON(USART0) & ERROR_FLAGS,
		.requests = USART_RIS(USART0) & (USART_RIS_RX | USART_RIS_ERR),
		.level = usart_get_rx_fifo_level(USART0),
	};
	reception.data = reception.level != 0 ? USART_RXB(USART0) : 0;
	return reception;
}

static void restore_console(const struct console_configuration *console) {
	USART_CON(USART0) = 0;
	USART_BG(USART0) = console->baud_reload;
	USART_FDV(USART0) = console->fractional_divider;
	USART_RXFCON(USART0) = console->rx_fifo_control | USART_RXFCON_RXFFLU;
	USART_TXFCON(USART0) = console->tx_fifo_control;
	USART_CON(USART0) = console->control;
	USART_WHBCON(USART0) = USART_WHBCON_SETREN | ERROR_CLEARS;
}

static void check_reception(const char *name, const struct reception *reception, uint32_t flags, uint32_t data) {
	uint32_t error = flags != 0 ? USART_RIS_ERR : 0;

	printf(
		"# %s: flags%s%s%s, %lu character(s), first 0x%03lX\n",
		name,
		(reception->flags & USART_CON_PE) ? " PE" : "",
		(reception->flags & USART_CON_FE) ? " FE" : "",
		(reception->flags & USART_CON_OE) ? " OE" : "",
		reception->level,
		reception->data
	);
	test_eq_u32("error flags", flags, reception->flags);
	test_eq_u32("RX request and ERR request", USART_RIS_RX | error, reception->requests);
	test_check("the character is stored", reception->level != 0);
	test_eq_u32("stored data", data, reception->data);
}

static void test_host_errors(const struct console_configuration *console) {
	static const struct error_case CASES[] = {
		{ "break, FEN set", "BREAK 20", 115200, USART_CON_M_ASYNC_8BIT | USART_CON_FEN, USART_CON_FE, 0 },
		{ "break, FEN clear", "BREAK 20", 115200, USART_CON_M_ASYNC_8BIT, 0, 0 },
		{ "9600 baud character, FEN set", "SEND \"A\"", 9600, USART_CON_M_ASYNC_8BIT | USART_CON_FEN, USART_CON_FE, 0 },
		{ "9600 baud character, FEN clear", "SEND \"A\"", 9600, USART_CON_M_ASYNC_8BIT, 0, 0 },
		{
			"good parity, PEN set", "SEND \"C\"", 115200,
			USART_CON_M_ASYNC_PARITY_8BIT | USART_CON_PEN, 0, 0x143,
		},
		{
			"bad parity, PEN set", "SEND \"A\"", 115200,
			USART_CON_M_ASYNC_PARITY_8BIT | USART_CON_PEN, USART_CON_PE, 0x141,
		},
		{ "bad parity, PEN clear", "SEND \"A\"", 115200, USART_CON_M_ASYNC_PARITY_8BIT, 0, 0x141 },
	};

	test_category("Framing and parity errors from the host");
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		sio_flush();
		USART_RXFCON(USART0) |= USART_RXFCON_RXFFLU;
		printf("# HOST-CMD: BEGIN\n");
		printf("# HOST-CMD: SEND \"%c\"\n", HOST_TRIGGER);
		printf("# HOST-CMD: EXPECT \"%c\"\n", HOST_READY);
		printf("# HOST-CMD: FORMAT 8N1\n");
		printf("# HOST-CMD: BAUDRATE %lu\n", CASES[i].baud_rate);
		printf("# HOST-CMD: WAIT 10\n");
		printf("# HOST-CMD: %s\n", CASES[i].command);
		printf("# HOST-CMD: WAIT %d\n", HOST_WINDOW_MS + 50);
		printf("# HOST-CMD: RESTORE\n");
		printf("# HOST-CMD: WAIT 50\n");
		printf("# HOST-CMD: SEND \"%c\"\n", HOST_TRIGGER);
		printf("# HOST-CMD: END\n");
		sio_flush();
		wait_for_host_trigger();
		USART_TXB(USART0) = HOST_READY;
		usart_flush(USART0);

		stopwatch_usleep_wd(100);
		configure_receiver(CASES[i].control);
		stopwatch_msleep_wd(HOST_WINDOW_MS);
		struct reception reception = get_reception();
		restore_console(console);
		wait_for_host_trigger();
		check_reception(CASES[i].name, &reception, CASES[i].flags, CASES[i].data);
	}
}

static void test_inverted_idle_line(const struct console_configuration *console) {
	test_category("RXINV on an idle line");
	sio_flush();
	stopwatch_msleep_wd(5);
	configure_receiver(USART_CON_M_ASYNC_8BIT | USART_CON_FEN);
	USART_ABCON(USART0) = USART_ABCON_RXINV;
	stopwatch_msleep_wd(5);
	struct reception reception = get_reception();
	USART_ABCON(USART0) = 0;
	stopwatch_msleep_wd(5);
	restore_console(console);
	check_reception("inverted idle line", &reception, USART_CON_FE, 0);
	test_eq_u32("inverted idle line is one break", 1, reception.level);
}

int main(void) {
	test_start("USART error test");
	test_category("FIFO overflow");
	test_rx_overflow(false);
	test_tx_overflow(false);
	test_rx_overflow(true);
	test_tx_overflow(true);
	test_empty_read();
	test_control_write();

	if (sio_is_usb()) {
		test_skip("host errors", "host commands reach the USB console, not USART0");
		return test_finish();
	}
	struct console_configuration console = get_console_configuration();
	test_host_errors(&console);
	test_inverted_idle_line(&console);
	return test_finish();
}
