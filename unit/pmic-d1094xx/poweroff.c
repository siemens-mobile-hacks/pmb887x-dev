#include <pmb887x.h>
#include <pmic/D1094XX.h>

#include "i2c.h"
#include "test.h"

#define POWEROFF_TIMEOUT_MS 500
#define RTC_TEST_CNT 0x12345600
#define RTC_TEST_ALARM 0x13579BDF
#define RTC_MAX_OFF_SECONDS 100

static void start_rtc(void) {
	test_rtc_init();
	RTC_CTRL = RTC_CTRL_PU32K | RTC_CTRL_CLK32KEN | RTC_CTRL_CLK_SEL;
	while ((RTC_CON & RTC_CON_ACCPOS) == 0)
		wdt_serve();
	RTC_CON = RTC_CON_PRE;
	stopwatch_usleep_wd(500);
	RTC_CNT = RTC_TEST_CNT;
	RTC_REL = 0;
	RTC_ALARM = RTC_TEST_ALARM;
	RTC_CON = RTC_CON_PRE | RTC_CON_RUN;
	RTC_CTRL = RTC_CTRL_PU32K | RTC_CTRL_CLK32KEN;
	stopwatch_usleep_wd(500);
}

static int verify_poweroff(void) {
	SCU_RTCIF = 0xAA;
	RTC_CLC = 1 << MOD_CLC_RMC_SHIFT;
	uint32_t count = RTC_CNT;
	uint32_t alarm = RTC_ALARM;
	printf("# RTC after power-off: CTRL=%08lX CON=%08lX CNT=%08lX ALARM=%08lX\n", RTC_CTRL, RTC_CON, count, alarm);

	i2c_init();
	uint8_t reason;
	if (!test_check("read TURNOFF_REASON after power cycle",
		i2c_smbus_read_byte(D1094XX_I2C_ADDR, D1094XX_TURNOFF_REASON, &reason))) {
		return test_finish();
	}
	test_id_u32("POWEROFF cut power", D1094XX_TURNOFF_REASON_POWEROFF, reason);
	test_eq_u32("RTC_ALARM survives the power-off", RTC_TEST_ALARM, alarm);
	test_check("RTC counts while the phone is off",
		test_u32_in_interval(count, RTC_TEST_CNT + 1, RTC_TEST_CNT + RTC_MAX_OFF_SECONDS));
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
	if (USART_RXB(USART0) == '2')
		return verify_poweroff();

	test_start("Dialog POWEROFF request");
	i2c_init();
	uint8_t previous;
	uint8_t cleared;
	uint8_t power;
	if (!i2c_smbus_read_byte(D1094XX_I2C_ADDR, D1094XX_TURNOFF_REASON, &previous) ||
		!i2c_smbus_read_byte(D1094XX_I2C_ADDR, D1094XX_TURNOFF_REASON, &cleared) ||
		!i2c_smbus_read_byte(D1094XX_I2C_ADDR, D1094XX_POWER, &power)) {
		test_check("read PMIC state", false);
		return test_finish();
	}
	printf("# previous reason=%02X second read=%02X POWER=%02X\n", previous, cleared, power);

	start_rtc();
	printf("# HOST-CMD: EXPECT_REBOOT\n");
	stopwatch_t start = stopwatch_get();
	bool written = i2c_smbus_write_byte(D1094XX_I2C_ADDR, D1094XX_POWER, power | D1094XX_POWER_POWEROFF);
	while (stopwatch_elapsed_ms(start) < POWEROFF_TIMEOUT_MS)
		wdt_serve();
	printf("# ERROR: execution continued %u ms after POWEROFF, write %d\n", POWEROFF_TIMEOUT_MS, written);
	test_check("Dialog cut power", false);
	return test_finish();
}
