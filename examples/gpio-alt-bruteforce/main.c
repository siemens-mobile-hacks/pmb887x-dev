#include <pmb887x.h>
#include <pmic/D1094XX.h>
#include <sio.h>

enum output_pattern {
	NO_MATCH = 0,
	CMD = 0x00A0,
	DAT0 = 0x0802,
	DAT1 = 0x0404,
	DAT2 = 0x0208,
	DAT3 = 0x0110,
};

static const struct mci_line {
	const char *name;
	uint32_t pin;
	uint32_t monitor;
	enum output_pattern alt0;
	enum output_pattern alt5;
} LINES[] = {
	{ "CMD", GPIO_MMCI_CMD, 0x0B72, CMD, NO_MATCH },
	{ "DAT0", GPIO_MMCI_DAT0, 0x0B73, DAT0, NO_MATCH },
	{ "DAT1", GPIO_MMCI_DAT1, 0x0B27, DAT1, NO_MATCH },
	{ "DAT2", GPIO_MMCI_DAT2, 0x0B28, DAT2, DAT0 },
	{ "DAT3", GPIO_MMCI_DAT3, 0x0B29, DAT3, CMD },
	{ "CLK", GPIO_MMCI_CLK, 0x0B74, NO_MATCH, NO_MATCH },
};

static const uint32_t OUTPUTS[] = {
	0,
	BIT(MCI_ITOP_DATOUT_SHIFT),
	BIT(MCI_ITOP_DATOUT_SHIFT + 1),
	BIT(MCI_ITOP_DATOUT_SHIFT + 2),
	BIT(MCI_ITOP_DATOUT_SHIFT + 3),
	MCI_ITOP_CMDOUT,
	0,
	MCI_ITOP_CMDOUT,
	BIT(MCI_ITOP_DATOUT_SHIFT + 3),
	BIT(MCI_ITOP_DATOUT_SHIFT + 2),
	BIT(MCI_ITOP_DATOUT_SHIFT + 1),
	BIT(MCI_ITOP_DATOUT_SHIFT),
	0,
};

static uint32_t mismatches;

static void report_mismatch(const char *name) {
	printf("Unexpected output on %s\n", name);
	mismatches++;
}

static uint32_t select_monitor(const struct mci_line *line) {
	if (line->pin == GPIO_MMCI_DAT3) {
		GPIO_MON_CR3 = line->monitor;
		return GPIO_KP_IN3;
	}
	GPIO_MON_CR4 = line->monitor;
	return GPIO_KP_OUT0;
}

static void probe_line(const struct mci_line *line) {
	uint32_t receiver = select_monitor(line);

	uint32_t os_step = 1 << GPIO_OS_SHIFT;
	for (uint32_t os = GPIO_OS_NONE; os <= GPIO_OS_ALT6; os += os_step) {
		char name[64];
		uint32_t expected = NO_MATCH;
		if (os == GPIO_OS_NONE) {
			sprintf(name, "%s manual", line->name);
			expected = 0x0AAA;
		} else {
			sprintf(name, "%s ALT%d", line->name, (int) (os >> GPIO_OS_SHIFT) - 1);
			GPIO_PIN(line->pin) = GPIO_PS_ALT | os;
			if (os == GPIO_OS_ALT0) {
				expected = line->alt0;
			} else if (os == GPIO_OS_ALT5) {
				expected = line->alt5;
			}
		}

		uint32_t direct = 0;
		uint32_t monitor = 0;
		for (size_t i = 0; i < ARRAY_SIZE(OUTPUTS); i++) {
			if (os == GPIO_OS_NONE) {
				GPIO_PIN(line->pin) = GPIO_PS_MANUAL | GPIO_DIR_OUT | ((i & 1) ? GPIO_DATA_HIGH : GPIO_DATA_LOW);
			} else {
				MCI_ITOP = OUTPUTS[i];
			}
			stopwatch_usleep(10);
			direct |= gpio_get(line->pin) << i;
			monitor |= gpio_get(receiver) << i;
		}

		printf("# %s pin=%04X mon=%04X\n", name, (unsigned int) direct, (unsigned int) monitor);
		if (expected != NO_MATCH) {
			if (direct != expected || monitor != expected)
				report_mismatch(name);
			continue;
		}

		bool matched = false;
		for (size_t i = 0; i < ARRAY_SIZE(LINES); i++) {
			enum output_pattern pattern = LINES[i].alt0;
			if (pattern != NO_MATCH && (direct == pattern || monitor == pattern))
				matched = true;
		}
		if (matched)
			report_mismatch(name);
	}
	if (line->pin == GPIO_MMCI_CLK) {
		GPIO_PIN(line->pin) = GPIO_PS_MANUAL | GPIO_DIR_OUT;
	} else {
		GPIO_PIN(line->pin) = GPIO_PS_MANUAL | GPIO_DIR_IN | GPIO_PDPU_PULLUP;
	}
}

static uint32_t count_edges(uint32_t receiver) {
	stopwatch_usleep(50);
	bool previous = gpio_get(receiver);
	uint32_t edges = 0;
	for (int i = 0; i < 1024; i++) {
		bool level = gpio_get(receiver);
		edges += previous != level;
		previous = level;
	}
	return edges;
}

struct clock_edges {
	uint32_t stopped;
	uint32_t slow;
	uint32_t fast;
};

static struct clock_edges measure_clock(uint32_t receiver) {
	struct clock_edges edges;
	edges.stopped = count_edges(receiver);
	MCI_CLOCK = MCI_CLOCK_ENABLE | (255 << MCI_CLOCK_CLKDIV_SHIFT);
	edges.slow = count_edges(receiver);
	MCI_CLOCK = MCI_CLOCK_ENABLE | (127 << MCI_CLOCK_CLKDIV_SHIFT);
	edges.fast = count_edges(receiver);
	MCI_CLOCK = 0;
	return edges;
}

static bool follows_clock(struct clock_edges edges) {
	return edges.stopped == 0 && edges.slow >= 8 &&
		edges.fast >= 2 * edges.slow - 3 && edges.fast <= 2 * edges.slow + 3;
}

#ifdef MMCI_GPIO_SCAN
#define GPIO_COUNT 114
#define ALT_COUNT 7

struct pin_scan {
	uint32_t pattern[ALT_COUNT];
	struct clock_edges clock[ALT_COUNT];
};

/* Holding GPIO60 reconfigured shuts down the E71. Restore it immediately after each read. */
static bool sample_pin60(uint32_t config, uint32_t saved) {
	GPIO_PIN(GPIO_PIN60) = config;
	bool level = gpio_get(GPIO_PIN60);
	GPIO_PIN(GPIO_PIN60) = saved;
	return level;
}

static uint32_t count_pin60_edges(uint32_t config, uint32_t saved) {
	stopwatch_usleep(50);
	bool previous = sample_pin60(config, saved);
	uint32_t edges = 0;
	for (int i = 0; i < 256; i++) {
		stopwatch_usleep(4);
		bool level = sample_pin60(config, saved);
		edges += previous != level;
		previous = level;
	}
	return edges;
}

static void scan_pin(uint32_t pin, struct pin_scan *scan) {
	uint32_t saved = GPIO_PIN(pin);
	uint32_t mode = GPIO_PPEN_OPENDRAIN | GPIO_PDPU_PULLUP;
	if ((pin >= GPIO_AC_RX && pin <= GPIO_AC_DCD) || (pin >= GPIO_PIN64 && pin <= GPIO_PIN76) ||
		pin == GPIO_PIN60 || pin == GPIO_DIF_CS1 || pin == GPIO_DIF_RESET2 || pin == GPIO_HW_DET_FM_RADIO ||
		(pin >= GPIO_MMCI_DAT1 && pin <= GPIO_MMCI_DAT3) || (pin >= GPIO_MMCI_CMD && pin <= GPIO_MMCI_CLK)) {
		mode = GPIO_PPEN_PUSHPULL;
	}

	for (int alt = 0; alt < ALT_COUNT; alt++) {
		uint32_t config = GPIO_PS_ALT | mode | ((alt + 1) << GPIO_OS_SHIFT);
		if (pin != GPIO_PIN60)
			GPIO_PIN(pin) = config;
		uint32_t pattern = 0;
		for (size_t i = 0; i < ARRAY_SIZE(OUTPUTS); i++) {
			MCI_ITOP = OUTPUTS[i];
			stopwatch_usleep(20);
			bool level = pin == GPIO_PIN60 ? sample_pin60(config, saved) : gpio_get(pin);
			pattern |= level << i;
		}
		scan->pattern[alt] = pattern;

		if (pin == GPIO_PIN60) {
			scan->clock[alt].stopped = count_pin60_edges(config, saved);
			MCI_CLOCK = MCI_CLOCK_ENABLE | (255 << MCI_CLOCK_CLKDIV_SHIFT);
			scan->clock[alt].slow = count_pin60_edges(config, saved);
			MCI_CLOCK = MCI_CLOCK_ENABLE | (127 << MCI_CLOCK_CLKDIV_SHIFT);
			scan->clock[alt].fast = count_pin60_edges(config, saved);
			MCI_CLOCK = 0;
		} else {
			scan->clock[alt] = measure_clock(pin);
			GPIO_PIN(pin) = saved;
		}
	}
}

static void print_scan(uint32_t pin, const struct pin_scan *scan) {
	char name[64];
	sprintf(name, "GPIO%lu MCI outputs", pin);
	printf("# pin %lu", pin);
	bool correct = true;
	for (int alt = 0; alt < ALT_COUNT; alt++) {
		uint32_t pattern = scan->pattern[alt];
		struct clock_edges edges = scan->clock[alt];
		printf(" %04lX", pattern);
		if (edges.stopped || edges.slow || edges.fast)
			printf("/%lu:%lu:%lu", edges.stopped, edges.slow, edges.fast);

		enum output_pattern expected = NO_MATCH;
		const char *signal = NULL;
		enum output_pattern found = NO_MATCH;
		for (size_t i = 0; i < ARRAY_SIZE(LINES); i++) {
			if (pattern != NO_MATCH && pattern == LINES[i].alt0) {
				found = LINES[i].alt0;
				signal = LINES[i].name;
			}
			if (pin != LINES[i].pin)
				continue;
			if (alt == 0) {
				expected = LINES[i].alt0;
			} else if (alt == 5) {
				expected = LINES[i].alt5;
			}
		}
		if (pin == GPIO_USART0_TXD && alt == 4)
			expected = CMD;
		if (pin == GPIO_USART0_RTS && alt == 4)
			expected = DAT0;

		bool clock = (pin == GPIO_MMCI_CLK && alt == 0) ||
			(pin == GPIO_MMCI_DAT1 && alt == 5) ||
			(pin == GPIO_USART0_RXD && alt == 4);
		if (signal)
			printf("=%s", signal);
		if (follows_clock(edges))
			printf("=CLK");
		if (found != expected || clock != follows_clock(edges))
			correct = false;
	}
	printf("\n");
	if (!correct)
		report_mismatch(name);
}

#ifdef MMCI_GPIO_CABLE
static bool wait_serial(bool connected, uint32_t timeout_ms) {
	stopwatch_t start = stopwatch_get();
	int matches = 0;
	while (stopwatch_elapsed_ms(start) < timeout_ms) {
		USART_WHBCON(USART0) = USART_WHBCON_CLRFE | USART_WHBCON_CLROE | USART_WHBCON_SETREN;
		USART_RXFCON(USART0) |= USART_RXFCON_RXFFLU;
		sio_putc('?');
		stopwatch_msleep_wd(200);

		bool reply = false;
		uint32_t count = usart_get_rx_fifo_level(USART0);
		for (uint32_t i = 0; i < count; i++)
			reply |= USART_RXB(USART0) == '!';
		matches = reply == connected ? matches + 1 : 0;
		if (matches == 2)
			return true;
	}
	return false;
}
#endif

static bool scan_outputs(void) {
	i2c_init();
	uint8_t rail;
	if (!i2c_smbus_read_byte(D1094XX_I2C_ADDR, D1094XX_SUPPLY_ENABLE_3, &rail)) {
		printf("Cannot read Bluetooth supply\n");
		return false;
	}
	if (rail & D1094XX_SUPPLY_ENABLE_3_VRF3_EN) {
		printf("Bluetooth supply must be off\n");
		return false;
	}

	printf("GPIO scan excluding PM_WADOG. Columns ALT0 through ALT6 show pattern and edges (off:slow:fast).\n");
	struct pin_scan scan;
	for (uint32_t pin = 0; pin < GPIO_COUNT; pin++) {
		if (pin == GPIO_PM_WADOG || (pin >= GPIO_AC_RX && pin <= GPIO_AC_DCD))
			continue;

		if (pin == GPIO_SERIAL_EN) {
			printf("# HOST-CMD: WAIT_SERIAL 5000\n");
			sio_flush();
			stopwatch_msleep_wd(50);
		}
		scan_pin(pin, &scan);
		if (pin == GPIO_SERIAL_EN) {
			stopwatch_msleep_wd(5);
			printf("READY\n");
		}
		print_scan(pin, &scan);
		wdt_serve();
	}

#ifdef MMCI_GPIO_CABLE
	struct pin_scan cable[GPIO_AC_DCD - GPIO_AC_RX + 1];
	printf("Unplug the cable from the phone for 5 seconds, then reconnect it.\n");
	printf("# HOST-CMD: WAIT_SERIAL 185000\n");
	sio_flush();
	stopwatch_msleep_wd(100);
	if (!wait_serial(true, 2000) || !wait_serial(false, 120000)) {
		printf("READY\nCable disconnect not detected\n");
		return false;
	}
	for (size_t i = 0; i < ARRAY_SIZE(cable); i++)
		scan_pin(GPIO_AC_RX + i, &cable[i]);
	bool connected = wait_serial(true, 60000);
	printf("READY\n");
	if (!connected) {
		printf("Cable reconnect not detected\n");
		return false;
	}
	for (size_t i = 0; i < ARRAY_SIZE(cable); i++)
		print_scan(GPIO_AC_RX + i, &cable[i]);
#else
	printf("GPIO11-15 skipped. Use --cable to include them.\n");
#endif
	return true;
}
#endif

static void probe_clock(const struct mci_line *line) {
	uint32_t receiver = select_monitor(line);
	uint32_t pin = line->pin;
	for (int alt = 0; alt <= 6; alt++) {
		GPIO_PIN(pin) = GPIO_PS_ALT | ((alt + 1) << GPIO_OS_SHIFT);
		struct clock_edges edges = measure_clock(receiver);
		char name[64];
		sprintf(name, "GPIO%u ALT%d MCI clock", (unsigned int) pin, alt);
		bool expected = (pin == GPIO_MMCI_CLK && alt == 0) || (pin == GPIO_MMCI_DAT1 && alt == 5);
		printf("# %s stopped=%lu slow=%lu fast=%lu\n", name, edges.stopped, edges.slow, edges.fast);
		if (follows_clock(edges) != expected)
			report_mismatch(name);
	}
}

static bool probe_mci(void) {
	if (SCU_EMU_ID == SCU_EMU_ID_VALUE_QEMU || sio_is_usb()) {
		printf("Use a real E71 with a serial cable\n");
		return false;
	}

	uint32_t con3 = CGU_CON3;
	CGU_CON3 = (con3 & ~(CGU_CON3_MMCI_CLKSEL | CGU_CON3_MMCI_CLKDIV)) |
		CGU_CON3_MMCI_CLKSEL_OSC | CGU_CON3_MMCI_CLKDIV_DIV1;
	GPIO_CLC = 1 << MOD_CLC_RMC_SHIFT;
	uint32_t kp_out = GPIO_PIN(GPIO_KP_OUT0);
	uint32_t kp_in = GPIO_PIN(GPIO_KP_IN3);
	uint32_t mon3 = GPIO_MON_CR3;
	uint32_t mon4 = GPIO_MON_CR4;
	GPIO_PIN(GPIO_MMC_VCC_EN) = GPIO_PS_MANUAL | GPIO_DIR_OUT | GPIO_DATA_HIGH;
	stopwatch_msleep_wd(10);
	GPIO_PIN(GPIO_MMCI_CLK) = GPIO_PS_MANUAL | GPIO_DIR_OUT;
	MMCI_CLC = 1 << MOD_CLC_RMC_SHIFT;
	MCI_POWER = MCI_POWER_CTRL_POWER_UP;
	stopwatch_msleep_wd(10);
	MCI_POWER = MCI_POWER_CTRL_POWER_ON;
	MCI_CLOCK = 0;
	MCI_TCR = MCI_TCR_ITEN;
	bool complete = true;
#ifdef MMCI_GPIO_SCAN
	complete = scan_outputs();
#endif
	printf("MCI pad readback through GPIO MON\n");
	GPIO_PIN(GPIO_KP_OUT0) = GPIO_PS_ALT | GPIO_OS_ALT1;
	GPIO_PIN(GPIO_KP_IN3) = GPIO_PS_ALT | GPIO_OS_ALT1;
	for (size_t i = 0; i < ARRAY_SIZE(LINES); i++)
		probe_line(&LINES[i]);

	MCI_TCR = 0;
	for (size_t i = 0; i < ARRAY_SIZE(LINES); i++) {
		probe_clock(&LINES[i]);
		GPIO_PIN(LINES[i].pin) = GPIO_PS_MANUAL | GPIO_DIR_IN | GPIO_PDPU_PULLUP;
	}
	for (size_t i = 0; i < ARRAY_SIZE(LINES); i++)
		GPIO_PIN(LINES[i].pin) = GPIO_PS_MANUAL | GPIO_DIR_IN;
	MCI_POWER = MCI_POWER_CTRL_POWER_OFF;
	gpio_set(GPIO_MMC_VCC_EN, false);
	GPIO_PIN(GPIO_KP_OUT0) = kp_out;
	GPIO_PIN(GPIO_KP_IN3) = kp_in;
	GPIO_MON_CR3 = mon3;
	GPIO_MON_CR4 = mon4;
	CGU_CON3 = con3;
	return complete;
}

int main(void) {
	wdt_init();
	printf("E71 MCI output scan\n");
	bool complete = probe_mci();
	printf("Scan %s, %lu unexpected results\n", complete ? "complete" : "incomplete", mismatches);
	sio_putc(0);
	sio_flush();
	return !complete || mismatches != 0;
}
