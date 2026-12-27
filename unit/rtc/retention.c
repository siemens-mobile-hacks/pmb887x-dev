#include <pmb887x.h>

#include "test.h"

#define RTC_ENABLED (1 << MOD_CLC_RMC_SHIFT)
#define RTCIF_OPEN 0xAA
#define ASYNC_CONTROL (RTC_CTRL_PU32K | RTC_CTRL_CLK32KEN)
#define SYNC_CONTROL (ASYNC_CONTROL | RTC_CTRL_CLK_SEL)
#define OSCILLATOR_START_MS 800
#define START_COUNT 0x1000
#define MEASUREMENT_MS 100
#define MEASUREMENT_TICKS (CPU_CLK32K_FREQ / 8 * MEASUREMENT_MS / 1000)

#define TEST_T14 0x23456789
#define TEST_CNT 0x12345678
#define TEST_REL 0x89ABCDEF
#define TEST_ALARM 0x13579BDF

struct isolation_case {
	const char *name;
	uint32_t control;
	uint32_t clc;
	uint32_t rtcif;
	bool counts;
};

static void open_interface(void) {
	SCU_RTCIF = RTCIF_OPEN;
	RTC_CLC = RTC_ENABLED;
}

static void stop_counter(void) {
	RTC_CTRL = SYNC_CONTROL | RTC_CTRL_CLR_RTCINT | RTC_CTRL_CLR_RTCBAD;
	while ((RTC_CON & RTC_CON_ACCPOS) == 0)
		test_watchdog_serve();
	RTC_CON = RTC_CON_PRE;
	stopwatch_usleep_wd(500);
}

static uint32_t get_t14_count(void) {
	return (RTC_T14 & RTC_T14_CNT) >> RTC_T14_CNT_SHIFT;
}

static void test_counting(void) {
	static const struct isolation_case cases[] = {
		{ "asynchronous RTC counts while enabled", ASYNC_CONTROL, RTC_ENABLED, RTCIF_OPEN, true },
		{ "asynchronous RTC stops with CLC off", ASYNC_CONTROL, MOD_CLC_DISR, RTCIF_OPEN, false },
		{ "asynchronous RTC counts with the interface closed", ASYNC_CONTROL, RTC_ENABLED, 0, true },
		{ "asynchronous RTC counts with the interface closed and CLC off", ASYNC_CONTROL, MOD_CLC_DISR, 0, true },
		{ "synchronous RTC counts while enabled", SYNC_CONTROL, RTC_ENABLED, RTCIF_OPEN, true },
		{ "synchronous RTC stops with CLC off", SYNC_CONTROL, MOD_CLC_DISR, RTCIF_OPEN, false },
		{ "synchronous RTC stops with the interface closed", SYNC_CONTROL, RTC_ENABLED, 0, false },
	};

	test_category("Counting");
	for (size_t i = 0; i < ARRAY_SIZE(cases); i++) {
		stop_counter();
		RTC_T14 = START_COUNT << RTC_T14_CNT_SHIFT;
		RTC_CON = RTC_CON_PRE | RTC_CON_RUN;
		RTC_CTRL = cases[i].control;
		stopwatch_msleep_wd(1);

		uint32_t first = get_t14_count();
		SCU_RTCIF = cases[i].rtcif;
		RTC_CLC = cases[i].clc;
		stopwatch_msleep_wd(MEASUREMENT_MS);
		open_interface();
		uint32_t ticks = get_t14_count() - first;

		printf("# %lu ticks in %u ms\n", ticks, MEASUREMENT_MS);
		uint32_t expected = cases[i].counts ? MEASUREMENT_TICKS : 0;
		test_check(cases[i].name, test_u32_in_interval(ticks, expected - expected / 50, expected + expected / 50 + 2));
	}
}

static void write_retained_registers(void) {
	stop_counter();
	RTC_T14 = TEST_T14;
	RTC_CNT = TEST_CNT;
	RTC_REL = TEST_REL;
	RTC_ISNC = RTC_ISNC_ALARMIE;
	RTC_ALARM = TEST_ALARM;
	stopwatch_usleep_wd(500);
}

static void test_closed_interface(void) {
	static const struct retained_register {
		const char *name;
		volatile uint32_t *address;
	} REGISTERS[] = {
		{ "CTRL", &RTC_CTRL },
		{ "CON", &RTC_CON },
		{ "T14", &RTC_T14 },
		{ "CNT", &RTC_CNT },
		{ "REL", &RTC_REL },
		{ "ISNC", &RTC_ISNC },
		{ "ALARM", &RTC_ALARM },
	};
	uint32_t open_values[ARRAY_SIZE(REGISTERS)];

	test_category("Closed interface");
	write_retained_registers();
	for (size_t i = 0; i < ARRAY_SIZE(REGISTERS); i++)
		open_values[i] = *REGISTERS[i].address;

	SCU_RTCIF = 0;
	for (size_t i = 0; i < ARRAY_SIZE(REGISTERS); i++) {
		printf("# %s\n", REGISTERS[i].name);
		test_eq_u32("closed register reads zero", 0, *REGISTERS[i].address);
		*REGISTERS[i].address = ~open_values[i];
	}
	test_eq_u32("ID reads zero", 0, RTC_ID);
	test_eq_u32("CLC stays readable", RTC_ENABLED, RTC_CLC);
	RTC_SRC = MOD_SRC_SETR;
	test_eq_u32("SRC stays writable", MOD_SRC_SRR, RTC_SRC & MOD_SRC_SRR);
	RTC_SRC = MOD_SRC_CLRR;

	SCU_RTCIF = RTCIF_OPEN;
	for (size_t i = 0; i < ARRAY_SIZE(REGISTERS); i++) {
		printf("# %s\n", REGISTERS[i].name);
		test_eq_u32("closed register ignores the write", open_values[i], *REGISTERS[i].address);
	}
}

static void test_interface_keys(void) {
	static const uint32_t WRONG_KEYS[] = { 0x55, 0xA8, 0xAB, 0x2A, 0xFF };

	test_category("Interface keys");
	write_retained_registers();
	for (size_t i = 0; i < ARRAY_SIZE(WRONG_KEYS); i++) {
		SCU_RTCIF = WRONG_KEYS[i];
		printf("# RTCIF %02lX\n", WRONG_KEYS[i]);
		test_eq_u32("a wrong key closes the interface", 0, RTC_CNT);
		SCU_RTCIF = RTCIF_OPEN;
		test_eq_u32("the right key opens the interface", TEST_CNT, RTC_CNT);
	}
}

static void test_closed_reset(void) {
	test_category("RTC software reset with the interface closed");
	write_retained_registers();
	SCU_RTCIF = 0;
	SCU_RST_REQ |= SCU_RST_REQ_RTC;
	SCU_RST_REQ &= ~SCU_RST_REQ_RTC;
	open_interface();
	test_eq_u32("T14 survives the reset", TEST_T14, RTC_T14);
	test_eq_u32("CNT survives the reset", TEST_CNT, RTC_CNT);
	test_eq_u32("ALARM survives the reset", TEST_ALARM, RTC_ALARM);
}

static void test_closed_alarm(void) {
	test_category("Alarm with the interface closed");
	stop_counter();
	RTC_T14 = (0xFF00 << RTC_T14_CNT_SHIFT) | (0xFF00 << RTC_T14_REL_SHIFT);
	RTC_CNT = TEST_CNT;
	RTC_REL = 0;
	RTC_ALARM = TEST_CNT + 1;
	RTC_ISNC = 0;
	RTC_ISNRC = RTC_ISNRC_T14 | RTC_ISNRC_ALARM;
	stopwatch_usleep_wd(500);
	RTC_ISNC = RTC_ISNC_ALARMIE;
	RTC_SRC = MOD_SRC_CLRR;
	RTC_CON = RTC_CON_PRE | RTC_CON_RUN;
	RTC_CTRL = ASYNC_CONTROL;

	SCU_RTCIF = 0;
	test_eq_u32("no request before the alarm", 0, RTC_SRC & MOD_SRC_SRR);
	stopwatch_msleep_wd(300);
	test_eq_u32("the alarm raises a request", MOD_SRC_SRR, RTC_SRC & MOD_SRC_SRR);
	test_eq_u32("ISNC stays closed", 0, RTC_ISNC);
	SCU_RTCIF = RTCIF_OPEN;
	test_eq_u32("ALARMIR is set after opening", RTC_ISNC_ALARMIR, RTC_ISNC & RTC_ISNC_ALARMIR);

	stop_counter();
	RTC_ISNC = 0;
	RTC_ISNRC = RTC_ISNRC_T14 | RTC_ISNRC_ALARM;
	RTC_SRC = MOD_SRC_CLRR;
}

static void test_software_reset(void) {
	test_category("RTC software reset");
	stop_counter();
	RTC_T14 = TEST_T14;
	RTC_CNT = TEST_CNT;
	RTC_REL = TEST_REL;
	RTC_ALARM = TEST_ALARM;

	SCU_RST_REQ |= SCU_RST_REQ_RTC;
	SCU_RST_REQ &= ~SCU_RST_REQ_RTC;
	RTC_CLC = RTC_ENABLED;

	test_eq_u32("CTRL reports lost contents and a stopped oscillator", RTC_CTRL_RTCBAD, RTC_CTRL);
	test_eq_u32("CON selects RUN and PRE", RTC_CON_RUN | RTC_CON_PRE, RTC_CON & (RTC_CON_RUN | RTC_CON_PRE));
	test_eq_u32("T14 is cleared", 0, RTC_T14);
	test_eq_u32("CNT is cleared", 0, RTC_CNT);
	test_eq_u32("REL is cleared", 0, RTC_REL);
	test_eq_u32("ALARM is set to all ones", 0xFFFFFFFF, RTC_ALARM);
}

int main(void) {
	test_start("RTC retention test");
	open_interface();
	RTC_CTRL = SYNC_CONTROL;
	stopwatch_msleep_wd(OSCILLATOR_START_MS);

	test_counting();
	test_closed_interface();
	test_interface_keys();
	test_closed_reset();
	test_closed_alarm();
	test_software_reset();

	return test_finish();
}
