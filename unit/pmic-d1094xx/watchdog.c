#include <pmb887x.h>
#include <pmic/D1094XX.h>

#include "i2c.h"
#include "test.h"

#define ALLOWED_INTERVAL_MS 400
#define EARLY_INTERVAL_MS 330
#define EARLY_SHUTDOWN_MS 10
#define ALLOWED_TRANSITIONS 10
#define PERIOD_MIN_MS 2700U
#define PERIOD_MAX_MS 3200U

enum shutdown_reason {
	WATCHDOG_LATE = 0x02,
	WATCHDOG_EARLY = 0x04,
};

static void wait_until(stopwatch_t start, uint32_t ms) {
	printf("# ");
	while (stopwatch_elapsed_ms(start) < ms)
		test_heartbeat();
	test_heartbeat_end();
}

static bool set_period(uint8_t power, uint8_t code) {
	uint8_t value = (power & ~D1094XX_POWER_WDT_TIME) | code;
	uint8_t readback;
	if (!i2c_smbus_write_byte(D1094XX_I2C_ADDR, D1094XX_POWER, value))
		return false;
	if (!i2c_smbus_read_byte(D1094XX_I2C_ADDR, D1094XX_POWER, &readback))
		return false;
	printf("# POWER=%02X expected=%02X\n", readback, value);
	return readback == value;
}

static int verify_shutdown(void) {
	i2c_init();
	uint8_t reason;
	if (!test_check("read TURNOFF_REASON after power cycle",
		i2c_smbus_read_byte(D1094XX_I2C_ADDR, D1094XX_TURNOFF_REASON, &reason))) {
		return test_finish();
	}

#ifdef EARLY_EDGE
	test_id_u32("early PM_WADOG edge cut power", WATCHDOG_EARLY, reason);
#else
	test_id_u32("PM_WADOG timeout cut power", WATCHDOG_LATE, reason);
#endif
	return test_finish();
}

int main(void) {
	wdt_init();
	printf("# HOST-CMD: BOOT_STAGE\n");
	stopwatch_t request = stopwatch_get();
	while (!usart_get_rx_fifo_level(USART0) && stopwatch_elapsed_ms(request) < 500)
		wdt_serve();
	if (!usart_get_rx_fifo_level(USART0)) {
		test_check("receive boot stage", false);
		return test_finish();
	}
	uint8_t stage = USART_RXB(USART0);
	if (stage == '2')
		return verify_shutdown();

	test_start("Dialog PM_WADOG window");
	if (stage != '1') {
		test_check("valid boot stage", false);
		return test_finish();
	}
	i2c_init();
	uint8_t previous;
	uint8_t cleared;
	if (!i2c_smbus_read_byte(D1094XX_I2C_ADDR, D1094XX_TURNOFF_REASON, &previous) ||
		!i2c_smbus_read_byte(D1094XX_I2C_ADDR, D1094XX_TURNOFF_REASON, &cleared)) {
		test_check("read previous shutdown reason", false);
		return test_finish();
	}
	printf("# previous reason=%02X second read=%02X\n", previous, cleared);
	if (cleared != 0) {
		test_check("TURNOFF_REASON clears on read", false);
		return test_finish();
	}

	uint8_t power;
	if (!i2c_smbus_read_byte(D1094XX_I2C_ADDR, D1094XX_POWER, &power)) {
		test_check("read POWER", false);
		return test_finish();
	}
	if (!set_period(power, TIMEOUT_CODE)) {
		test_check("initialize watchdog period", false);
		return test_finish();
	}

	wdt_set_interval(60000);
	stopwatch_msleep(550);
	gpio_toggle(GPIO_PM_WADOG);
	stopwatch_t edge = stopwatch_get();

#ifdef EARLY_EDGE
	for (uint32_t i = 0; i < ALLOWED_TRANSITIONS; i++) {
		wait_until(edge, ALLOWED_INTERVAL_MS);
		gpio_toggle(GPIO_PM_WADOG);
		edge = stopwatch_get();
	}
	printf("# HOST-CMD: EXPECT_REBOOT\n");
	while (stopwatch_elapsed_ms(edge) < EARLY_INTERVAL_MS)
		;
	gpio_toggle(GPIO_PM_WADOG);
	stopwatch_msleep(EARLY_SHUTDOWN_MS);
	printf("# ERROR: execution continued after an edge in %u ms\n", EARLY_INTERVAL_MS);
#else
	uint32_t code = TIMEOUT_CODE;
#ifdef CHANGE_PERIOD
	wait_until(edge, 800);
	code ^= 1;
	if (!set_period(power, code)) {
		test_check("change watchdog period", false);
		return test_finish();
	}
#endif
	wait_until(edge, (PERIOD_MIN_MS << code) / 2);
	gpio_set(GPIO_PM_WADOG, gpio_get(GPIO_PM_WADOG));
	wait_until(edge, PERIOD_MIN_MS << code);
	printf("# HOST-CMD: EXPECT_REBOOT\n");
	while (stopwatch_elapsed_ms(edge) < (PERIOD_MAX_MS << code))
		;
	printf("# ERROR: execution continued after %u ms\n", PERIOD_MAX_MS << code);
#endif
	test_check("Dialog cut power", false);
	return test_finish();
}
