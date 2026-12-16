#include <pmb887x.h>
#include <sio.h>

#include "sccu/sccu-hw.h"
#include "test.h"

#define TIMEOUT_MS 1000
#define CONSOLE_SHIFT_MS 2
#define GSM_CLOCK_POLLS 10000
#define TPU_FRAME_TICKS 10000
#define RTC_CLOCK_ENABLE (RTC_CTRL_PU32K | RTC_CTRL_CLK32KEN)

static bool wait_mask(volatile uint32_t *reg, uint32_t mask, uint32_t expected) {
	stopwatch_t start = stopwatch_get();
	while ((*reg & mask) != expected && stopwatch_elapsed_ms(start) < TIMEOUT_MS)
		test_watchdog_serve();
	return (*reg & mask) == expected;
}

void sccu_hw_start_rtc(uint16_t count, bool overflow_interrupt) {
	RTC_CTRL = RTC_CLOCK_ENABLE | RTC_CTRL_CLK_SEL;
	wait_mask(&RTC_CON, RTC_CON_ACCPOS, RTC_CON_ACCPOS);
	RTC_CON = RTC_CON_PRE;
	RTC_T14 = count << RTC_T14_CNT_SHIFT;
	RTC_ISNRC = RTC_ISNRC_T14;
	RTC_ISNC = overflow_interrupt ? RTC_ISNC_T14IE : 0;
	RTC_CON = RTC_CON_PRE | RTC_CON_RUN;
	RTC_CTRL = RTC_CLOCK_ENABLE | RTC_CTRL_CLR_RTCINT;
}

void sccu_hw_init(void) {
	test_rtc_init();
	test_rtc_wait_second();
	sccu_hw_start_rtc(0, false);
	SCU_CLC = 2 << MOD_CLC_RMC_SHIFT;
	SCCU_NQTZ = SCCU_HW_NQTZ;
	SCCU_HWWAKEUP = 0;
	SCCU_WAIT = 1 << SCCU_WAIT_PREWUP_SHIFT;
	sccu_hw_reset_timer();
}

void sccu_hw_drain_console(void) {
	sio_flush();
	stopwatch_msleep(CONSOLE_SHIFT_MS);
}

void sccu_hw_wait_for_interrupt(void) {
	__asm__ volatile("mcr p15, 0, %0, c7, c10, 4\n\tmcr p15, 0, %0, c7, c0, 4" : : "r" (0) : "memory");
}

void sccu_hw_reset_timer(void) {
	SCCU_SLPCTRL = SCCU_SLPCTRL_HWACTDI | SCCU_SLPCTRL_SLPRST;
	wait_mask(&SCCU_TDMOUT, SCCU_TDMOUT_TDMAOUT, 0);
	SCCU_SLPCTRL = SCCU_SLPCTRL_HWACTDI;
}

bool sccu_hw_calibrate(void) {
	SCCU_SLPCTRL = SCCU_SLPCTRL_HWACTDI | SCCU_SLPCTRL_REFEN;
	return wait_mask(&SCCU_SLPCTRL, SCCU_SLPCTRL_REFEN, 0) && (SCCU_SLPCTRL & SCCU_SLPCTRL_REFERR) == 0;
}

bool sccu_hw_start_timer(uint32_t frames) {
	SCCU_WAKE_SRC = MOD_SRC_CLRR;
	SCCU_HWWUP_SRC = MOD_SRC_CLRR;
	SCCU_TDMINI = frames - 1;
	SCCU_SLPCTRL = SCCU_SLPCTRL_HWACTDI | SCCU_SLPCTRL_SLPEN;
	for (uint32_t poll = 0; poll < GSM_CLOCK_POLLS; poll++) {
		if ((SCCU_SCCUCLKSTA & SCCU_SCCUCLKSTA_GSMCLK) == 0)
			return true;
	}
	return false;
}

bool sccu_hw_wait_timer_end(void) {
	return wait_mask(&SCCU_SLPCTRL, SCCU_SLPCTRL_SLPEN, 0);
}

bool sccu_hw_wait_state(uint32_t state) {
	return wait_mask(&SCCU_SCCUMSTA, state, state);
}

void sccu_hw_enter_standby(uint32_t frames) {
	sccu_hw_drain_console();
	sccu_hw_start_timer(frames);
	SCCU_SCCTRL = SCCU_SCCTRL_UCSLP;
}

uint32_t sccu_hw_rtc_ticks(void) {
	return (RTC_T14 & RTC_T14_CNT) >> RTC_T14_CNT_SHIFT;
}

void sccu_hw_start_tpu(void) {
	TPU_CLC = 1 << MOD_CLC_RMC_SHIFT;
	TPU_PARAM = 0;
	TPU_TGER = 0;
	TPU_GSMCLK1 = 1 << TPU_GSMCLK1_K_SHIFT;
	TPU_GSMCLK2 = 2 << TPU_GSMCLK2_L_SHIFT;
	TPU_GSMCLK3 = TPU_GSMCLK3_LOAD | TPU_GSMCLK3_INIT;
	TPU_OVERFLOW = TPU_FRAME_TICKS - 1;
	TPU_OFFSET = 0;
	TPU_INT(0) = 0;
	TPU_INT(1) = TPU_FRAME_TICKS / 2;
	TPU_PARAM = TPU_PARAM_TINI | TPU_PARAM_FDIS;
}

void sccu_hw_wait_tpu_counter(uint32_t value) {
	uint32_t counter;
	do {
		counter = TPU_COUNTER & TPU_COUNTER_VALUE;
	} while (counter < value || counter >= value + 100);
}
