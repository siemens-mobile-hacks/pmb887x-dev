#include <pmb887x.h>
#include <sio.h>

#include "cgu/clock.h"
#include "test.h"

#if defined(BOARD_PMIC_TYPE_D1094XX)
#include <gen/peripheral/pmic/D1094XX.h>
#elif defined(BOARD_PMIC_TYPE_PMB6812)
#include <gen/peripheral/pmic/PMB6812.h>
#include <pmb681x.h>
#endif

#define USB_SUSPEND_CYCLES 144000
#define USB_IDLE_EVENT_CYCLES 240000
#define USB_REMOTE_WAKEUP_K_CYCLES 256000
#define USB_TIMING_TIMEOUT_MS 200

/*
 * HW: the largest timer deviation measured is 1.8 % on PMB8876 and 4.1 % on PMB8875.
 * PMB8875 raises the suspend event 2-13 % late with run-to-run variance, so only its earliest time is checked.
 */
#define USB_TIMING_TOLERANCE_PERCENT 5

static const struct usb_clock_case {
	const char *name;
	uint32_t source;
	uint32_t phase_k1;
	uint32_t phase_k2;
	uint32_t divider;
	uint32_t frequency_hz;
} CLOCKS[] = {
#ifdef PMB8876
	{ "PHASE4/2", CGU_CON2_CLK48M_CLKSEL_PHASE4, 2, 1, CGU_CON3_CLK48M_CLKDIV_DIV2, 48000000 },
	{ "PHASE4/4", CGU_CON2_CLK48M_CLKSEL_PHASE4, 2, 1, CGU_CON3_CLK48M_CLKDIV_DIV4, 24000000 },
	{ "PHASE4/8", CGU_CON2_CLK48M_CLKSEL_PHASE4, 2, 1, CGU_CON3_CLK48M_CLKDIV_DIV8, 12000000 },
	{ "OSC/1", CGU_CON2_CLK48M_CLKSEL_OSC, 2, 1, CGU_CON3_CLK48M_CLKDIV_DIV1, CPU_OSC_FREQ },
	{ "OSC/2", CGU_CON2_CLK48M_CLKSEL_OSC, 2, 1, CGU_CON3_CLK48M_CLKDIV_DIV2, CPU_OSC_FREQ / 2 },
	{ "OSC/4", CGU_CON2_CLK48M_CLKSEL_OSC, 2, 1, CGU_CON3_CLK48M_CLKDIV_DIV4, CPU_OSC_FREQ / 4 },
	{ "OSC/8", CGU_CON2_CLK48M_CLKSEL_OSC, 2, 1, CGU_CON3_CLK48M_CLKDIV_DIV8, CPU_OSC_FREQ / 8 },
#else
	{ "PHASE4 4/2", CGU_CON2_CLK48M_CLKSEL_PHASE4, 4, 2, CGU_CON3_CLK48M_CLKDIV_DIV1, 48000000 },
	{ "PHASE4 8/4", CGU_CON2_CLK48M_CLKSEL_PHASE4, 8, 4, CGU_CON3_CLK48M_CLKDIV_DIV1, 24000000 },
	{ "PHASE4 13/0", CGU_CON2_CLK48M_CLKSEL_PHASE4, 13, 0, CGU_CON3_CLK48M_CLKDIV_DIV1, 16000000 },
	{ "OSC", CGU_CON2_CLK48M_CLKSEL_OSC, 4, 2, CGU_CON3_CLK48M_CLKDIV_DIV1, CPU_OSC_FREQ },
#endif
};

struct usb_timing {
	uint32_t suspend_us;
	uint32_t idle_us;
	uint32_t k_duration_us;
	uint32_t line;
};

static void usb_start(void) {
	SCU_RST_REQ |= SCU_RST_REQ_USB;
	SCU_RST_REQ &= ~SCU_RST_REQ_USB;
	USB_CLC = 1 << MOD_CLC_RMC_SHIFT;
	stopwatch_usleep_wd(100);
	USB_EVENT_INT_STATUS = UINT8_MAX;
}

static void clk48m_select(uint32_t source) {
	CGU_CON2 = (CGU_CON2 & ~CGU_CON2_CLK48M_CLKSEL) | source;
}

#ifdef PMB8876
static void clk48m_set_divider(uint32_t divider) {
	CGU_CON3 = (CGU_CON3 & ~CGU_CON3_CLK48M_CLKDIV) | divider;
}
#endif

static bool wait_bits(volatile uint32_t *reg, uint32_t mask, uint32_t value, stopwatch_t start, uint32_t *elapsed_us) {
	while ((*reg & mask) != value) {
		if (stopwatch_elapsed_ms(start) >= USB_TIMING_TIMEOUT_MS)
			return false;
		test_watchdog_serve();
	}
	*elapsed_us = stopwatch_elapsed_us(start);
	return true;
}

static uint32_t cycles_to_us(uint32_t cycles, uint32_t frequency_hz) {
	return (uint64_t) cycles * 1000000 / frequency_hz;
}

static bool in_tolerance(uint32_t measured_us, uint32_t expected_us) {
	uint32_t margin_us = expected_us * USB_TIMING_TOLERANCE_PERCENT / 100;
	return test_u32_in_interval(measured_us, expected_us - margin_us, expected_us + margin_us);
}

static void test_clock_gating(void) {
	clk48m_select(CGU_CON2_CLK48M_CLKSEL_PHASE4);
	usb_start();
	USB_DEVICE_ADDRESS = USB_DEVICE_ADDRESS_ENABLE | 5;
	USB_CFG = USB_CFG_PHY_ENABLE;

	USB_CLC = MOD_CLC_DISR;
	USB_CLC = 1 << MOD_CLC_RMC_SHIFT;

	clk48m_select(CGU_CON2_CLK48M_CLKSEL_DISABLE);
	clk48m_select(CGU_CON2_CLK48M_CLKSEL_PHASE4);
	test_eq_u32("core registers keep their state without CLK48M", USB_DEVICE_ADDRESS_ENABLE | 5, USB_DEVICE_ADDRESS);
	test_eq_u32("wrapper keeps its state without CLK48M", USB_CFG_PHY_ENABLE, USB_CFG);
}

static void measure_bus_timers(const struct usb_clock_case *clock, struct usb_timing *timing) {
	cgu_phase_set_divider(4, clock->phase_k1, clock->phase_k2);
	clk48m_select(clock->source);
#ifdef PMB8876
	clk48m_set_divider(clock->divider);
#endif
	usb_start();
	USB_CFG = USB_CFG_PHY_ENABLE | USB_CFG_DRIVE_ENABLE;
	stopwatch_t start = stopwatch_get();
	if (!wait_bits(&USB_EVENT_INT_STATUS, USB_EVENT_INT_STATUS_SUSPEND, USB_EVENT_INT_STATUS_SUSPEND,
		start, &timing->suspend_us)) {
		timing->line = USB_PHY_CONTROL & USB_PHY_CONTROL_LINE_STATE;
		return;
	}
	if (!wait_bits(&USB_EVENT_INT_STATUS, USB_EVENT_INT_STATUS_IDLE, USB_EVENT_INT_STATUS_IDLE,
		start, &timing->idle_us)) {
		return;
	}

	uint32_t k_start_us;
	uint32_t k_end_us;
	USB_PHY_CONTROL = USB_PHY_CONTROL_RESUME;
	if (!wait_bits(&USB_PHY_CONTROL, USB_PHY_CONTROL_LINE_STATE, USB_PHY_CONTROL_LINE_STATE_K, start, &k_start_us))
		return;
	if (wait_bits(&USB_PHY_CONTROL, USB_PHY_CONTROL_LINE_STATE, USB_PHY_CONTROL_LINE_STATE_J, start, &k_end_us))
		timing->k_duration_us = k_end_us - k_start_us;
}

static void test_bus_timers(const struct usb_timing *timings) {
	bool suspend_matches = true;
	bool idle_matches = true;
	bool remote_wakeup_matches = true;
	for (size_t index = 0; index < ARRAY_SIZE(CLOCKS); index++) {
		uint32_t suspend_us = timings[index].suspend_us;
		uint32_t idle_us = timings[index].idle_us;
		uint32_t k_duration_us = timings[index].k_duration_us;
		if (!suspend_us) {
			printf("# CLK48M %s, no suspend within %u ms\n", CLOCKS[index].name, USB_TIMING_TIMEOUT_MS);
			if (timings[index].line == USB_PHY_CONTROL_LINE_STATE_SE0)
				printf("# USB line state is SE0, expected idle J\n");
			test_check("Idle bus raises the suspend event", false);
			return;
		}
		uint32_t suspend_expected_us = cycles_to_us(USB_SUSPEND_CYCLES, CLOCKS[index].frequency_hz);
		uint32_t idle_expected_us = cycles_to_us(USB_IDLE_EVENT_CYCLES, CLOCKS[index].frequency_hz);
		uint32_t k_expected_us = cycles_to_us(USB_REMOTE_WAKEUP_K_CYCLES, CLOCKS[index].frequency_hz);
		printf("# CLK48M %s (%lu kHz): ", CLOCKS[index].name, CLOCKS[index].frequency_hz / 1000);
		printf("suspend after %lu us (expected %lu), ", suspend_us, suspend_expected_us);
		printf("idle event after %lu us (%lu), ", idle_us, idle_expected_us);
		printf("remote wakeup K %lu us (%lu)\n", k_duration_us, k_expected_us);
		uint32_t suspend_earliest_us = suspend_expected_us - suspend_expected_us * USB_TIMING_TOLERANCE_PERCENT / 100;
		suspend_matches = suspend_matches && suspend_us >= suspend_earliest_us && suspend_us <= idle_us;
		idle_matches = idle_matches && in_tolerance(idle_us, idle_expected_us);
		remote_wakeup_matches = remote_wakeup_matches && in_tolerance(k_duration_us, k_expected_us);
	}
	test_check("suspend event comes after 144000 CLK48M cycles, before the idle event", suspend_matches);
	test_check("idle event comes after 240000 CLK48M cycles of bus idle", idle_matches);
	test_check("remote wakeup K lasts 256000 CLK48M cycles", remote_wakeup_matches);
}

static bool enable_usb_supply(void) {
#if defined(BOARD_PMIC_TYPE_D1094XX)
	i2c_init();
	uint8_t supply;
	if (!i2c_smbus_read_byte(D1094XX_I2C_ADDR, D1094XX_SUPPLY_ENABLE_2, &supply))
		return false;
	supply |= D1094XX_SUPPLY_ENABLE_2_VREGUSB_EN;
	return i2c_smbus_write_byte(D1094XX_I2C_ADDR, D1094XX_SUPPLY_ENABLE_2, supply);
#elif defined(BOARD_PMIC_TYPE_PMB6812)
	i2c_init();
	return pmb681x_reg_write(PMB6812_USBCTRL, PMB6812_USBCTRL_LUSBMD_ON | PMB6812_USBCTRL_PULLUP_PULLUP);
#else
	return true;
#endif
}

static bool capture_bus_timers(struct usb_timing *timings) {
	cgu_pll_set(7, 1);
	cgu_phases_enable(CGU_PHASE4);
#ifdef BOARD_PMIC_TYPE_D1094XX
	uint32_t cts = GPIO_PIN(GPIO_USART0_RTS);
	GPIO_PIN(GPIO_USART0_RTS) = GPIO_PS_MANUAL | GPIO_DIR_IN | GPIO_PDPU_PULLDOWN;
	usb_start();
	USB_CFG = USB_CFG_PHY_ENABLE;
	stopwatch_msleep_wd(2);
	bool unplug = (USB_PHY_CONTROL & USB_PHY_CONTROL_LINE_STATE) == USB_PHY_CONTROL_LINE_STATE_SE0;
	if (unplug && !test_wait_serial_disconnect()) {
		GPIO_PIN(GPIO_USART0_RTS) = cts;
		return false;
	}
#endif
	for (size_t i = 0; i < ARRAY_SIZE(CLOCKS); i++) {
		measure_bus_timers(&CLOCKS[i], &timings[i]);
		if (!timings[i].suspend_us)
			break;
	}
	USB_CFG = 0;
#ifdef BOARD_PMIC_TYPE_D1094XX
	GPIO_PIN(GPIO_USART0_RTS) = cts;
	if (unplug)
		return test_wait_serial_reconnect();
#endif
	return true;
}

int main(void) {
	test_prepare();
	bool usb_console = sio_is_usb();
	struct usb_timing timings[ARRAY_SIZE(CLOCKS)] = { 0 };
	bool powered = !usb_console && enable_usb_supply();
	bool captured = powered && capture_bus_timers(timings);

	test_start("USB clock test");
	if (usb_console) {
		test_skip("USB clock test", "reprograms the clock of the USB controller that carries the console");
		return test_finish();
	}
	if (!powered) {
		test_check("PMIC enables the USB transceiver supply", false);
		return test_finish();
	}

	test_category("Bus timers");
	if (captured) {
		test_bus_timers(timings);
	} else {
		test_check("Disconnect and reconnect the serial cable for the idle bus measurements", false);
	}
	test_category("Clock gating");
	cgu_phase_set_divider(4, 2, 1);
#ifdef PMB8876
	clk48m_set_divider(CGU_CON3_CLK48M_CLKDIV_DIV2);
#endif
	test_clock_gating();
	return test_finish();
}
