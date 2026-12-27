#include <pmb887x.h>

#include "test.h"

#define RTC_INTERRUPT_ENABLES \
	(RTC_ISNC_T14IE | RTC_ISNC_RTC0IE | RTC_ISNC_RTC1IE | RTC_ISNC_RTC2IE | RTC_ISNC_RTC3IE | RTC_ISNC_ALARMIE)
#define RTC_INTERRUPT_FLAGS \
	(RTC_ISNC_T14IR | RTC_ISNC_RTC0IR | RTC_ISNC_RTC1IR | RTC_ISNC_RTC2IR | RTC_ISNC_RTC3IR | RTC_ISNC_ALARMIR)
#define RTC_CLEAR_REQUESTS \
	(RTC_ISNRC_T14 | RTC_ISNRC_RTC0 | RTC_ISNRC_RTC1 | RTC_ISNRC_RTC2 | RTC_ISNRC_RTC3 | RTC_ISNRC_ALARM)
#define RTC_SET_REQUESTS \
	(RTC_ISNRC_T14_SET | RTC_ISNRC_RTC0_SET | RTC_ISNRC_RTC1_SET | RTC_ISNRC_RTC2_SET | RTC_ISNRC_RTC3_SET | \
	RTC_ISNRC_ALARM_SET)
#define RTC_REQUEST_SETTLE_US 200
#define RTC_OSCILLATOR_START_MS 800
/* 512 ticks with PRE give enough time to enter WFI before the 125 ms deadline. */
#define RTC_WFI_T14_RELOAD 0xFE00
/* SL98 encodes day/hour/minute/second reloads in the 10/6/6/10-bit counter sections. */
#define RTC_CALENDAR_365_REL 0xA4E813C4
#define RTC_CALENDAR_366_REL 0xA4A813C4
#define RTC_T14_MEASUREMENT_STM_TICKS (CPU_OSC_FREQ / 10)
#define RTC_CLOCK_CONTROL \
	(RTC_CTRL_RTCOUTEN | RTC_CTRL_PU32K | RTC_CTRL_CLK32KEN)
#define RTC_SYNC_CONTROL \
	(RTC_CLOCK_CONTROL | RTC_CTRL_CLK_SEL)

static volatile uint32_t irq_count;
static volatile uint32_t irq_number;
static volatile uint32_t irq_isnc;
static volatile uint32_t irq_ctrl;
static volatile uint32_t irq_src;
static volatile uint32_t irq_cnt;
static volatile bool keep_irq_requests;

static bool wait_for_access(void) {
	stopwatch_t start = stopwatch_get();

	while ((RTC_CON & RTC_CON_ACCPOS) == 0 && stopwatch_elapsed_ms(start) < 100)
		test_watchdog_serve();

	return (RTC_CON & RTC_CON_ACCPOS) != 0;
}

static bool wait_for_irq(void) {
	stopwatch_t start = stopwatch_get();

	while (irq_count == 0 && stopwatch_elapsed_ms(start) < 500)
		test_watchdog_serve();

	return irq_count != 0;
}

static void cpu_wait_for_interrupt(void) {
	uint32_t value = 0;

	__asm__ volatile("mcr p15, 0, %0, c7, c0, 4" : : "r" (value) : "memory");
}

static void stop_and_clear(void) {
	RTC_CTRL = RTC_SYNC_CONTROL | RTC_CTRL_CLR_RTCINT | RTC_CTRL_CLR_RTCBAD;
	wait_for_access();
	RTC_CON = RTC_CON_PRE;
	stopwatch_usleep_wd(100);
	RTC_ISNC = 0;
	RTC_ISNRC = RTC_CLEAR_REQUESTS;
	RTC_SRC = MOD_SRC_CLRR;
	RTC_CTRL = RTC_SYNC_CONTROL | RTC_CTRL_CLR_RTCINT | RTC_CTRL_CLR_RTCBAD;
	stopwatch_usleep_wd(100);
	RTC_ISNC = 0;
	RTC_ISNRC = RTC_CLEAR_REQUESTS;
}

static void test_reset_values(void) {
	test_category("Reset values");
	/* RTC software reset reaches the retained domain only while isolation is disabled. */
	SCU_RTCIF = 0xAA;
	SCU_RST_REQ |= SCU_RST_REQ_RTC;
	uint32_t asserted_requests = SCU_RST_REQ;
	SCU_RST_REQ &= ~SCU_RST_REQ_RTC;

	test_eq_u32("RTC reset request asserts", SCU_RST_REQ_RTC, asserted_requests & SCU_RST_REQ_RTC);
	test_eq_u32("CLC reset value", MOD_CLC_DISR | MOD_CLC_DISS, RTC_CLC);
	RTC_CLC = 1 << MOD_CLC_RMC_SHIFT;
	/* CTRL through ALARM belong to the retained RTC domain and do not have system-reset values. */
	test_eq_u32(
		"SRC routing reset value",
		0,
		RTC_SRC & (MOD_SRC_SRPN | MOD_SRC_TOS | MOD_SRC_SRE)
	);
}

static void test_registers(void) {
	test_module_id("module ID", 0xF049C000, RTC_ID);
	test_module_clock("module clock", RTC_CLC);
	test_check("synchronous registers are accessible", wait_for_access());

	stop_and_clear();
	RTC_T14 = (0xA55A << RTC_T14_CNT_SHIFT) | (0x5AA5 << RTC_T14_REL_SHIFT);
	RTC_CNT = 0x12345678;
	RTC_REL = 0x89ABCDEF;
	RTC_ALARM = 0x13579BDF;
	test_eq_u32("T14 count and reload read back", 0xA55A5AA5, RTC_T14);
	test_eq_u32("counter reads back while stopped", 0x12345678, RTC_CNT);
	test_eq_u32("counter reload reads back", 0x89ABCDEF, RTC_REL);
	test_eq_u32("alarm reads back", 0x13579BDF, RTC_ALARM);

	RTC_ISNC = RTC_INTERRUPT_ENABLES;
	stopwatch_usleep_wd(100);
	RTC_ISNC = RTC_INTERRUPT_ENABLES;
	RTC_ISNRC = RTC_CLEAR_REQUESTS;
	test_eq_u32("interrupt enables read back", RTC_INTERRUPT_ENABLES, RTC_ISNC & RTC_INTERRUPT_ENABLES);
	test_eq_u32("interrupt requests start inactive", 0, RTC_ISNC & RTC_INTERRUPT_FLAGS);
	stop_and_clear();
}

static void test_counter(void) {
	stop_and_clear();
	RTC_T14 = (0xFFFF << RTC_T14_CNT_SHIFT) | (0xFFFF << RTC_T14_REL_SHIFT);
	RTC_CNT = 0x12340000;
	RTC_REL = 0;
	RTC_CON = RTC_CON_RUN;
	RTC_CTRL = RTC_CLOCK_CONTROL;
	stopwatch_usleep_wd(1000);
	RTC_CTRL = RTC_SYNC_CONTROL;
	test_check("counter is accessible after returning to synchronous mode", wait_for_access());
	test_check("counter advances while running", RTC_CNT != 0x12340000);

	RTC_CON = RTC_CON_PRE;
	uint32_t stopped = RTC_CNT;
	stopwatch_usleep_wd(1000);
	test_eq_u32("counter stops when RUN is clear", stopped, RTC_CNT);
}

static uint32_t rtc_t14_adjustment_execute(uint32_t command, uint32_t *elapsed_us) {
	stop_and_clear();
	RTC_T14 = (0x4000 << RTC_T14_CNT_SHIFT) | (0x8000 << RTC_T14_REL_SHIFT);
	RTC_CON = RTC_CON_RUN | RTC_CON_PRE;
	stopwatch_t start = stopwatch_get();
	uint32_t count;
	do {
		count = (RTC_T14 & RTC_T14_CNT) >> RTC_T14_CNT_SHIFT;
		test_watchdog_serve();
	} while (count == 0x4000 && stopwatch_elapsed_ms(start) < 100);

	RTC_CON = RTC_CON_RUN | RTC_CON_PRE | command;
	start = stopwatch_get();
	uint32_t previous = count;
	do {
		count = (RTC_T14 & RTC_T14_CNT) >> RTC_T14_CNT_SHIFT;
		test_watchdog_serve();
	} while (count == previous && stopwatch_elapsed_ms(start) < 100);
	*elapsed_us = stopwatch_elapsed_us(start);
	RTC_CON = RTC_CON_PRE;

	return count;
}

static void test_t14_adjustment(void) {
	uint32_t increment_elapsed_us;
	uint32_t incremented = rtc_t14_adjustment_execute(RTC_CON_T14INC, &increment_elapsed_us);
	test_eq_u32("T14INC adds an extra count at the next count event", 0x4003, incremented);

	uint32_t decrement_elapsed_us;
	uint32_t decremented = rtc_t14_adjustment_execute(RTC_CON_T14DEC, &decrement_elapsed_us);
	test_eq_u32("T14DEC cancels the next count event", 0x4002, decremented);
	printf("# T14 adjustment: increment=%lu us decrement=%lu us\n", increment_elapsed_us, decrement_elapsed_us);
	test_check("T14DEC delays the next visible count by one event", decrement_elapsed_us > increment_elapsed_us);
}

static uint32_t rtc_t14_measure(bool prescaler, uint32_t *stm_ticks) {
	stop_and_clear();
	RTC_T14 = 0;
	RTC_CON = RTC_CON_RUN | (prescaler ? RTC_CON_PRE : 0);
	RTC_CTRL = RTC_CLOCK_CONTROL;
	uint32_t first_t14 = (RTC_T14 & RTC_T14_CNT) >> RTC_T14_CNT_SHIFT;
	uint32_t first_stm = STM_TIM0;
	while (STM_TIM0 - first_stm < RTC_T14_MEASUREMENT_STM_TICKS)
		test_watchdog_serve();
	uint32_t last_t14 = (RTC_T14 & RTC_T14_CNT) >> RTC_T14_CNT_SHIFT;
	*stm_ticks = STM_TIM0 - first_stm;
	RTC_CTRL = RTC_SYNC_CONTROL;
	wait_for_access();
	RTC_CON = RTC_CON_PRE;

	return (last_t14 - first_t14) & 0xFFFF;
}

static void test_prescaler(void) {
	uint32_t direct_stm_ticks;
	uint32_t direct = rtc_t14_measure(false, &direct_stm_ticks);
	uint32_t direct_expected = (uint64_t) direct_stm_ticks * CPU_CLK32K_FREQ / CPU_OSC_FREQ;
	printf("# T14 without PRE: %lu/%lu ticks\n", direct, direct_expected);
	test_check(
		"T14 uses the 32768 Hz clock without PRE",
		test_u32_in_interval(direct, direct_expected * 98 / 100, direct_expected * 102 / 100)
	);

	uint32_t divided_stm_ticks;
	uint32_t divided = rtc_t14_measure(true, &divided_stm_ticks);
	uint32_t divided_expected = (uint64_t) divided_stm_ticks * CPU_CLK32K_FREQ / CPU_OSC_FREQ / 8;
	printf("# T14 with PRE: %lu/%lu ticks\n", divided, divided_expected);
	test_check(
		"PRE divides the T14 clock by eight",
		test_u32_in_interval(divided, divided_expected * 98 / 100, divided_expected * 102 / 100)
	);
}

static uint32_t rtc_section_reload_execute(uint32_t count, uint32_t reload) {
	stop_and_clear();
	RTC_T14 = 0xFFFF << RTC_T14_CNT_SHIFT;
	RTC_CNT = count;
	RTC_REL = reload;
	RTC_CON = RTC_CON_RUN;
	RTC_CTRL = RTC_CLOCK_CONTROL;
	stopwatch_t start = stopwatch_get();
	while (RTC_CNT == count && stopwatch_elapsed_ms(start) < 100)
		test_watchdog_serve();
	RTC_CTRL = RTC_SYNC_CONTROL;
	wait_for_access();
	RTC_CON = RTC_CON_PRE;

	return RTC_CNT;
}

static void test_section_reload(void) {
	static const struct {
		const char *name;
		uint32_t count;
		uint32_t reload;
		uint32_t expected;
	} cases[] = {
		{
			"calendar minute rollover reloads seconds and minutes before carrying hours",
			0x1928FFFF,
			RTC_CALENDAR_365_REL,
			0x192913C4,
		},
		{
			"365-day calendar reloads all counter sections",
			0xFFFFFFFF,
			RTC_CALENDAR_365_REL,
			RTC_CALENDAR_365_REL,
		},
		{
			"366-day calendar reloads all counter sections",
			0xFFFFFFFF,
			RTC_CALENDAR_366_REL,
			RTC_CALENDAR_366_REL,
		},
	};

	for (size_t i = 0; i < ARRAY_SIZE(cases); i++)
		test_eq_u32(cases[i].name, cases[i].expected, rtc_section_reload_execute(cases[i].count, cases[i].reload));
}

static void test_section_flags(void) {
	stop_and_clear();
	RTC_T14 = (0xFFF0 << RTC_T14_CNT_SHIFT) | (0xFFF0 << RTC_T14_REL_SHIFT);
	RTC_CNT = 0xFFFFFFFF;
	RTC_REL = 0;
	uint32_t enables = (
		RTC_ISNC_T14IE | RTC_ISNC_RTC0IE | RTC_ISNC_RTC1IE | RTC_ISNC_RTC2IE | RTC_ISNC_RTC3IE
	);
	RTC_ISNRC = (
		RTC_ISNRC_T14 | RTC_ISNRC_RTC0 | RTC_ISNRC_RTC1 | RTC_ISNRC_RTC2 | RTC_ISNRC_RTC3
	);
	RTC_CTRL = RTC_SYNC_CONTROL | RTC_CTRL_RTCOUTEN | RTC_CTRL_CLR_RTCINT;
	RTC_CTRL = RTC_SYNC_CONTROL | RTC_CTRL_RTCOUTEN | RTC_CTRL_CLR_RTCINT;
	RTC_ISNC = enables;
	RTC_SRC = MOD_SRC_CLRR | MOD_SRC_SRE;
	VIC_CON(VIC_RTC_IRQ) = 1;
	irq_count = 0;
	irq_number = 0;
	irq_isnc = 0;
	irq_ctrl = 0;
	irq_src = 0;
	keep_irq_requests = true;
	cpu_enable_irq(true);
	RTC_CON = RTC_CON_RUN;
	RTC_CTRL = RTC_CLOCK_CONTROL;
	stopwatch_t start = stopwatch_get();
	while (irq_count == 0 && stopwatch_elapsed_ms(start) < 500)
		test_watchdog_serve();
	cpu_enable_irq(false);
	test_check("counter section overflow raises an IRQ", irq_count != 0);
	test_eq_u32("counter section IRQ is routed to VIC", VIC_RTC_IRQ, irq_number);
	uint32_t request_mask = (
		RTC_ISNC_T14IR | RTC_ISNC_RTC0IR | RTC_ISNC_RTC1IR | RTC_ISNC_RTC2IR | RTC_ISNC_RTC3IR
	);
	uint32_t requests = request_mask;
	test_eq_u32(
		"timer and all counter section requests are pending",
		requests,
		irq_isnc & request_mask
	);

	RTC_CTRL = RTC_SYNC_CONTROL;
	wait_for_access();
	RTC_CON = RTC_CON_PRE;
	test_check("counter wraps after all sections overflow", RTC_CNT < 0x10000);
	keep_irq_requests = false;
	test_eq_u32("hardware request flags remain pending", request_mask, RTC_ISNC & request_mask);
	RTC_ISNC = enables | request_mask;
	test_eq_u32("interrupt enables are restored with requests pending", enables, RTC_ISNC & RTC_INTERRUPT_ENABLES);
	RTC_ISNRC = RTC_SET_REQUESTS;
	test_eq_u32("ISNRC set commands keep pending requests", requests, RTC_ISNC & request_mask);
	test_eq_u32("ISNRC set commands preserve interrupt enables", enables, RTC_ISNC & RTC_INTERRUPT_ENABLES);

	RTC_ISNRC = RTC_ISNRC_T14;
	requests &= ~RTC_ISNC_T14IR;
	test_eq_u32("T14 clear command clears only T14IR", requests, RTC_ISNC & request_mask);
	RTC_ISNRC = RTC_ISNRC_RTC0;
	requests &= ~RTC_ISNC_RTC0IR;
	test_eq_u32("RTC0 clear command clears only RTC0IR", requests, RTC_ISNC & request_mask);
	RTC_ISNRC = RTC_ISNRC_RTC1;
	requests &= ~RTC_ISNC_RTC1IR;
	test_eq_u32("RTC1 clear command clears only RTC1IR", requests, RTC_ISNC & request_mask);
	RTC_ISNRC = RTC_ISNRC_RTC2;
	requests &= ~RTC_ISNC_RTC2IR;
	test_eq_u32("RTC2 clear command clears only RTC2IR", requests, RTC_ISNC & request_mask);
	RTC_ISNRC = RTC_ISNRC_RTC3;
	test_eq_u32("RTC3 clear command clears RTC3IR", 0, RTC_ISNC & request_mask);
	test_eq_u32("request clear commands preserve interrupt enables", enables, RTC_ISNC & RTC_INTERRUPT_ENABLES);
	VIC_CON(VIC_RTC_IRQ) = 0;
	stop_and_clear();
}

static void test_alarm_irq(void) {
	stop_and_clear();
	RTC_T14 = (0xFFF0 << RTC_T14_CNT_SHIFT) | (0xFFF0 << RTC_T14_REL_SHIFT);
	RTC_CNT = 0x10203040;
	RTC_REL = 0;
	RTC_ALARM = 0x10203041;
	RTC_ISNRC = RTC_ISNRC_ALARM;
	RTC_CTRL = RTC_SYNC_CONTROL | RTC_CTRL_RTCOUTEN | RTC_CTRL_CLR_RTCINT;
	RTC_CTRL = RTC_SYNC_CONTROL | RTC_CTRL_RTCOUTEN | RTC_CTRL_CLR_RTCINT;
	RTC_ISNC = RTC_ISNC_ALARMIE;
	RTC_SRC = MOD_SRC_CLRR | MOD_SRC_SRE;
	VIC_CON(VIC_RTC_IRQ) = 1;
	irq_count = 0;
	irq_number = 0;
	irq_isnc = 0;
	irq_ctrl = 0;
	irq_src = 0;
	keep_irq_requests = true;
	cpu_enable_irq(true);
	RTC_CON = RTC_CON_RUN;
	RTC_CTRL = RTC_CLOCK_CONTROL;
	test_check("alarm raises an IRQ", wait_for_irq());
	cpu_enable_irq(false);
	test_eq_u32("alarm IRQ is routed to VIC", VIC_RTC_IRQ, irq_number);
	test_check("alarm IRQ sets ALARMIR", (irq_isnc & RTC_ISNC_ALARMIR) != 0);
	test_check("alarm IRQ sets shell RTCINT", (irq_ctrl & RTC_CTRL_RTCINT) != 0);
	test_check("alarm IRQ sets SRC request", (irq_src & MOD_SRC_SRR) != 0);

	RTC_CTRL = RTC_SYNC_CONTROL;
	wait_for_access();
	RTC_CON = RTC_CON_PRE;
	keep_irq_requests = false;
	RTC_ISNC |= RTC_ISNC_ALARMIE;
	test_check("hardware ALARMIR remains pending", (RTC_ISNC & RTC_ISNC_ALARMIR) != 0);
	RTC_ISNRC = RTC_ISNRC_ALARM;
	test_check("alarm clear command clears ALARMIR", (RTC_ISNC & RTC_ISNC_ALARMIR) == 0);
	test_check("alarm clear command preserves ALARMIE", (RTC_ISNC & RTC_ISNC_ALARMIE) != 0);
	VIC_CON(VIC_RTC_IRQ) = 0;
	stop_and_clear();
}

static void test_repeated_irq(void) {
	stop_and_clear();
	RTC_T14 = (0xFFF0 << RTC_T14_CNT_SHIFT) | (0xFFF0 << RTC_T14_REL_SHIFT);
	RTC_CNT = 0x3FF;
	RTC_REL = 0;
	RTC_ISNRC = RTC_ISNRC_RTC0;
	RTC_ISNC = RTC_ISNC_RTC0IE;
	RTC_SRC = MOD_SRC_CLRR | MOD_SRC_SRE;
	VIC_CON(VIC_RTC_IRQ) = 1;
	irq_count = 0;
	cpu_enable_irq(true);
	RTC_CON = RTC_CON_RUN;
	RTC_CTRL = RTC_CLOCK_CONTROL;
	test_check("first RTC0 overflow raises an IRQ", wait_for_irq());
	cpu_enable_irq(false);

	RTC_CTRL = RTC_SYNC_CONTROL;
	wait_for_access();
	RTC_CON = RTC_CON_PRE;
	RTC_CNT = 0x3FF;
	RTC_ISNRC = RTC_ISNRC_RTC0;
	RTC_ISNC = RTC_ISNC_RTC0IE;
	RTC_SRC = MOD_SRC_CLRR | MOD_SRC_SRE;
	cpu_enable_irq(true);
	RTC_CON = RTC_CON_RUN;
	RTC_CTRL = RTC_CLOCK_CONTROL;
	stopwatch_t start = stopwatch_get();
	while (irq_count < 2 && stopwatch_elapsed_ms(start) < 500)
		test_watchdog_serve();
	cpu_enable_irq(false);
	test_eq_u32("RTC0 request rearms after ISNRC clear", 2, irq_count);

	RTC_CTRL = RTC_SYNC_CONTROL;
	wait_for_access();
	RTC_CON = RTC_CON_PRE;
	VIC_CON(VIC_RTC_IRQ) = 0;
	stop_and_clear();
}

static uint32_t get_settled_flags(void) {
	stopwatch_usleep_wd(RTC_REQUEST_SETTLE_US);
	return RTC_ISNC & RTC_INTERRUPT_FLAGS;
}

static void test_request_flag_writes(void) {
	stop_and_clear();
	test_eq_u32("requests start clear", 0, get_settled_flags());
	RTC_ISNRC = RTC_SET_REQUESTS | RTC_CLEAR_REQUESTS;
	test_eq_u32("simultaneous set and clear commands keep clear flags", 0, get_settled_flags());
	RTC_ISNRC = RTC_SET_REQUESTS;
	test_eq_u32("ISNRC set commands set every flag", RTC_INTERRUPT_FLAGS, get_settled_flags());
	RTC_ISNRC = RTC_SET_REQUESTS | RTC_CLEAR_REQUESTS;
	test_eq_u32("simultaneous set and clear commands keep set flags", RTC_INTERRUPT_FLAGS, get_settled_flags());
	RTC_ISNC = 0;
	test_eq_u32("writing zero to ISNC flags does not clear them", RTC_INTERRUPT_FLAGS, get_settled_flags());
	RTC_ISNRC = RTC_CLEAR_REQUESTS;
	test_eq_u32("ISNRC clear commands clear every flag", 0, get_settled_flags());

	RTC_ISNC = RTC_ISNC_T14IE;
	stopwatch_usleep_wd(RTC_REQUEST_SETTLE_US);
	RTC_SRC = MOD_SRC_CLRR;
	RTC_ISNRC = RTC_ISNRC_T14_SET;
	test_eq_u32("software sets an enabled T14 flag", RTC_ISNC_T14IR, get_settled_flags());
	test_eq_u32("setting an enabled flag raises the RTC request", MOD_SRC_SRR, RTC_SRC & MOD_SRC_SRR);
	stop_and_clear();
}

static uint32_t take_settled_request(void) {
	stopwatch_usleep_wd(RTC_REQUEST_SETTLE_US);
	uint32_t request = RTC_SRC & MOD_SRC_SRR;
	RTC_SRC = MOD_SRC_CLRR;
	return request;
}

static void test_software_requests(void) {
	stop_and_clear();
	RTC_ISNRC = RTC_ISNRC_T14_SET;
	test_eq_u32("setting a masked flag raises no request", 0, take_settled_request());
	RTC_ISNC = RTC_ISNC_T14IE | RTC_ISNC_RTC0IE;
	test_eq_u32("enabling a pending flag raises no request", 0, take_settled_request());
	RTC_ISNRC = RTC_ISNRC_RTC0_SET;
	test_eq_u32("a flag enabled while pending blocks other requests", 0, take_settled_request());

	RTC_ISNRC = RTC_CLEAR_REQUESTS;
	stopwatch_usleep_wd(RTC_REQUEST_SETTLE_US);
	RTC_ISNRC = RTC_ISNRC_RTC0_SET;
	test_eq_u32("the first enabled flag raises a request", MOD_SRC_SRR, take_settled_request());
	RTC_ISNRC = RTC_ISNRC_T14_SET;
	test_eq_u32("a second enabled flag raises no request", 0, take_settled_request());
	RTC_ISNRC = RTC_ISNRC_RTC0;
	test_eq_u32("clearing one of two flags raises no request", 0, take_settled_request());
	RTC_ISNRC = RTC_ISNRC_RTC0_SET;
	test_eq_u32("the remaining flag still blocks requests", 0, take_settled_request());
	RTC_ISNRC = RTC_CLEAR_REQUESTS;
	stopwatch_usleep_wd(RTC_REQUEST_SETTLE_US);
	RTC_ISNRC = RTC_ISNRC_T14_SET;
	test_eq_u32("requests resume after all flags are cleared", MOD_SRC_SRR, take_settled_request());
	stop_and_clear();
}

static uint32_t count_requests_until_section_overflow(uint32_t enables, uint32_t *flags) {
	stop_and_clear();
	RTC_T14 = (0xFFC0 << RTC_T14_CNT_SHIFT) | (0xFFC0 << RTC_T14_REL_SHIFT);
	RTC_CNT = 0x3FC;
	RTC_REL = 0;
	RTC_ISNC = enables;
	RTC_SRC = MOD_SRC_CLRR;
	RTC_CON = RTC_CON_RUN;

	uint32_t requests = 0;
	stopwatch_t start = stopwatch_get();
	while (stopwatch_elapsed_ms(start) < 20) {
		if ((RTC_SRC & MOD_SRC_SRR) == 0)
			continue;
		requests++;
		RTC_ISNRC = RTC_ISNRC_T14;
		RTC_SRC = MOD_SRC_CLRR;
	}
	*flags = RTC_ISNC & RTC_INTERRUPT_FLAGS;
	stop_and_clear();
	return requests;
}

static void test_pending_flag_blocks_requests(void) {
	uint32_t flags;
	uint32_t blocked = count_requests_until_section_overflow(RTC_ISNC_T14IE | RTC_ISNC_RTC0IE, &flags);
	test_check("RTC0 flag stays pending", (flags & RTC_ISNC_RTC0IR) != 0);
	test_eq_u32("a pending enabled RTC0 flag blocks later T14 requests", 4, blocked);

	uint32_t repeated = count_requests_until_section_overflow(RTC_ISNC_T14IE, &flags);
	printf("# T14 requests in 20 ms: %lu with RTC0 enabled, %lu with RTC0 masked\n", blocked, repeated);
	test_check("masked RTC0 flag stays pending", (flags & RTC_ISNC_RTC0IR) != 0);
	test_check("a pending masked RTC0 flag does not block T14 requests", repeated > blocked);
}

static void test_alarm_wrap(void) {
	stop_and_clear();
	RTC_T14 = (0xFFF0 << RTC_T14_CNT_SHIFT) | (0xFFF0 << RTC_T14_REL_SHIFT);
	RTC_CNT = 0xFFFFFFFE;
	RTC_REL = 0;
	RTC_ALARM = 0xFFFFFFFF;
	RTC_ISNRC = RTC_ISNRC_ALARM;
	RTC_ISNC = RTC_ISNC_ALARMIE;
	RTC_SRC = MOD_SRC_CLRR | MOD_SRC_SRE;
	VIC_CON(VIC_RTC_IRQ) = 1;
	irq_count = 0;
	irq_cnt = 0x12345678;
	cpu_enable_irq(true);
	RTC_CON = RTC_CON_RUN;
	RTC_CTRL = RTC_CLOCK_CONTROL;
	test_check("alarm raises an IRQ across counter wrap", wait_for_irq());
	cpu_enable_irq(false);
	if ((RTC_ID & MOD_ID_REV) == 0) {
		test_eq_u32("the alarm fires when CNT reaches ALARM", 0xFFFFFFFF, irq_cnt);
		test_eq_u32(
			"the counter sections are not pending yet",
			RTC_ISNC_T14IR | RTC_ISNC_ALARMIR,
			irq_isnc & RTC_INTERRUPT_FLAGS
		);
	} else {
		test_check("the alarm fires when CNT leaves ALARM", irq_cnt < 0x100);
		test_eq_u32(
			"the alarm and the counter sections become pending together",
			RTC_INTERRUPT_FLAGS,
			irq_isnc & RTC_INTERRUPT_FLAGS
		);
	}

	RTC_ISNRC = RTC_ISNRC_ALARM;
	RTC_ISNC = RTC_ISNC_ALARMIE;
	cpu_enable_irq(true);
	stopwatch_usleep_wd(100000);
	cpu_enable_irq(false);
	test_eq_u32("alarm does not repeat without another equality", 1, irq_count);

	RTC_CTRL = RTC_SYNC_CONTROL;
	wait_for_access();
	RTC_CON = RTC_CON_PRE;
	VIC_CON(VIC_RTC_IRQ) = 0;
	stop_and_clear();
}

static void test_masked_alarm(void) {
	stop_and_clear();
	RTC_T14 = (0xFFF0 << RTC_T14_CNT_SHIFT) | (0xFFF0 << RTC_T14_REL_SHIFT);
	RTC_CNT = 0x50607080;
	RTC_REL = 0;
	RTC_ALARM = 0x50607081;
	RTC_ISNRC = RTC_ISNRC_ALARM;
	RTC_ISNC = 0;
	RTC_SRC = MOD_SRC_CLRR | MOD_SRC_SRE;
	VIC_CON(VIC_RTC_IRQ) = 1;
	irq_count = 0;
	irq_number = 0;
	cpu_enable_irq(true);
	RTC_CON = RTC_CON_RUN;
	RTC_CTRL = RTC_CLOCK_CONTROL;
	stopwatch_usleep_wd(100000);
	cpu_enable_irq(false);

	RTC_CTRL = RTC_SYNC_CONTROL;
	wait_for_access();
	RTC_CON = RTC_CON_PRE;
	test_check("masked alarm keeps ALARMIR pending", (RTC_ISNC & RTC_ISNC_ALARMIR) != 0);
	test_eq_u32("masked alarm does not raise an IRQ", 0, irq_count);

	irq_isnc = 0;
	irq_ctrl = 0;
	irq_src = 0;
	cpu_enable_irq(true);
	RTC_ISNC |= RTC_ISNC_ALARMIE;
	stopwatch_usleep_wd(1000);
	cpu_enable_irq(false);
	test_eq_u32("enabling a pending alarm does not create a new edge", 0, irq_count);
	test_check("enabling a pending alarm keeps ALARMIR visible", (RTC_ISNC & RTC_ISNC_ALARMIR) != 0);

	VIC_CON(VIC_RTC_IRQ) = 0;
	stop_and_clear();
}

static void rtc_t14_irq_configure(void) {
	stop_and_clear();
	RTC_T14 = (RTC_WFI_T14_RELOAD << RTC_T14_CNT_SHIFT) |
		(RTC_WFI_T14_RELOAD << RTC_T14_REL_SHIFT);
	RTC_ISNRC = RTC_ISNRC_T14;
	RTC_ISNC = RTC_ISNC_T14IE;
	RTC_SRC = MOD_SRC_CLRR | MOD_SRC_SRE;
	irq_count = 0;
	irq_number = 0;
	irq_isnc = 0;
	irq_ctrl = 0;
	irq_src = 0;
	keep_irq_requests = false;
}

static void rtc_t14_irq_start(void) {
	RTC_CON = RTC_CON_RUN | RTC_CON_PRE;
	RTC_CTRL = RTC_CLOCK_CONTROL;
}

static void test_wfi_wakeup(void) {
	test_category("WFI wakeup");

	VIC_CON(VIC_RTC_IRQ) = 1;
	rtc_t14_irq_configure();
	cpu_enable_irq(true);
	rtc_t14_irq_start();
	bool source_ready = wait_for_irq() && irq_number == VIC_RTC_IRQ;
	cpu_enable_irq(false);
	test_check("T14 IRQ reaches the core before testing WFI", source_ready);
	if (!source_ready) {
		VIC_CON(VIC_RTC_IRQ) = 0;
		stop_and_clear();
		return;
	}

	rtc_t14_irq_configure();
	uint32_t requests_before = (RTC_ISNC & RTC_INTERRUPT_FLAGS) | (RTC_SRC & MOD_SRC_SRR);
	cpu_enable_irq(true);
	rtc_t14_irq_start();
	cpu_wait_for_interrupt();
	cpu_enable_irq(false);

	test_eq_u32("RTC requests are clear before entering WFI", 0, requests_before);
	test_eq_u32("WFI returns after exactly one RTC IRQ", 1, irq_count);
	test_eq_u32("WFI wake IRQ is routed from RTC", VIC_RTC_IRQ, irq_number);
	test_check("WFI wake handler observes the T14 request", (irq_isnc & RTC_ISNC_T14IR) != 0);
	test_check("WFI wake handler observes the RTC SRC request", (irq_src & MOD_SRC_SRR) != 0);
	test_eq_u32("WFI wake handler clears the T14 request", 0, RTC_ISNC & RTC_ISNC_T14IR);
	test_eq_u32("WFI wake handler clears the RTC SRC request", 0, RTC_SRC & MOD_SRC_SRR);

	VIC_CON(VIC_RTC_IRQ) = 0;
	stop_and_clear();
}

int main(void) {
	test_start("RTC peripheral test");
	test_reset_values();
	SCU_RTCIF = 0xAA;
	RTC_CLC = 1 << MOD_CLC_RMC_SHIFT;
	RTC_CTRL = RTC_SYNC_CONTROL | RTC_CTRL_CLR_RTCINT | RTC_CTRL_CLR_RTCBAD;
	stopwatch_msleep_wd(RTC_OSCILLATOR_START_MS);

	test_category("Registers");
	test_registers();

	test_category("Counter");
	test_counter();
	test_t14_adjustment();
	test_prescaler();
	test_section_reload();

	test_category("Interrupts");
	test_section_flags();
	test_alarm_irq();
	test_repeated_irq();
	test_request_flag_writes();
	test_software_requests();
	test_pending_flag_blocks_requests();
	test_alarm_wrap();
	test_masked_alarm();
	test_wfi_wakeup();

	return test_finish();
}

__IRQ void irq_handler(void) {
	irq_number = VIC_IRQ_CURRENT;
	irq_isnc = RTC_ISNC;
	irq_ctrl = RTC_CTRL;
	irq_src = RTC_SRC;
	irq_cnt = RTC_CNT;
	irq_count++;
	RTC_CTRL = RTC_SYNC_CONTROL | RTC_CTRL_CLR_RTCINT;
	for (unsigned int i = 0; i < 1000 && (RTC_CON & RTC_CON_ACCPOS) == 0; i++) {
	}
	if (keep_irq_requests) {
		RTC_ISNC = irq_isnc & RTC_INTERRUPT_FLAGS;
	} else {
		RTC_ISNC = 0;
		RTC_ISNRC = RTC_CLEAR_REQUESTS;
	}
	RTC_SRC = MOD_SRC_CLRR;
	for (unsigned int i = 0; i < 1000; i++) {
		if ((RTC_ISNC & RTC_INTERRUPT_FLAGS) == 0 && (RTC_SRC & MOD_SRC_SRR) == 0)
			break;
	}
	RTC_CTRL = RTC_CLOCK_CONTROL | RTC_CTRL_CLR_RTCINT;
	VIC_IRQ_ACK = 1;
}
