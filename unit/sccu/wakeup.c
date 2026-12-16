#include <pmb887x.h>

#include "sccu/sccu-hw.h"
#include "test.h"

#define SLEEP_FRAMES 40
#define EVENT_FRAME 5
#define EARLY_WAKEUP_FRAMES 15
#define RTC_ALARM_TICKS 128

#define ALL_SOURCES ( \
	SCCU_HWWAKEUP_RTC_EN | SCCU_HWWAKEUP_KPD_EN | SCCU_HWWAKEUP_SIM_EN | \
	SCCU_HWWAKEUP_EXT_EN | SCCU_HWWAKEUP_ICU_EN \
)

enum wakeup_event {
	EVENT_NONE,
	EVENT_RTC,
	EVENT_RTC_DISABLED,
	EVENT_ICU,
	EVENT_ICU_PRIORITY_0,
	EVENT_KEYPAD,
	EVENT_EXTI,
	EVENT_EXTI_NO_EDGE,
};

struct wakeup_case {
	const char *name;
	enum wakeup_event event;
	uint32_t sources;
	bool event_before_sleep;
	bool wakes_early;
};

static const struct wakeup_case CASES[] = {
	{ "No event", EVENT_NONE, ALL_SOURCES, false, false },
	{ "RTC", EVENT_RTC, SCCU_HWWAKEUP_RTC_EN, false, true },
	{ "RTC, source disabled", EVENT_RTC, ALL_SOURCES & ~SCCU_HWWAKEUP_RTC_EN, false, false },
	{ "RTC, T14 interrupt disabled", EVENT_RTC_DISABLED, ALL_SOURCES, false, false },
	{ "Interrupt controller", EVENT_ICU, SCCU_HWWAKEUP_ICU_EN, false, true },
	{ "Interrupt controller, source disabled", EVENT_ICU, ALL_SOURCES & ~SCCU_HWWAKEUP_ICU_EN, false, false },
	{ "Interrupt controller, priority 0", EVENT_ICU_PRIORITY_0, ALL_SOURCES, false, false },
	{ "Interrupt controller, pending before the sleep", EVENT_ICU, SCCU_HWWAKEUP_ICU_EN, true, false },
	{ "Keypad", EVENT_KEYPAD, SCCU_HWWAKEUP_KPD_EN, false, true },
	{ "Keypad, source disabled", EVENT_KEYPAD, ALL_SOURCES & ~SCCU_HWWAKEUP_KPD_EN, false, false },
	{ "External interrupt", EVENT_EXTI, SCCU_HWWAKEUP_EXT_EN, false, true },
	{ "External interrupt, source disabled", EVENT_EXTI, ALL_SOURCES & ~SCCU_HWWAKEUP_EXT_EN, false, false },
	{ "External interrupt, edge disabled", EVENT_EXTI_NO_EDGE, ALL_SOURCES, false, false },
	{ "External interrupt, pending before the sleep", EVENT_EXTI, SCCU_HWWAKEUP_EXT_EN, true, false },
};

static void set_event(enum wakeup_event event, bool active) {
	uint32_t pull = active ? GPIO_PDPU_PULLDOWN : GPIO_PDPU_PULLUP;

	switch (event) {
		case EVENT_KEYPAD:
			GPIO_PIN(GPIO_KP_IN0) = GPIO_IS_ALT0 | pull;
			break;

		case EVENT_EXTI:
		case EVENT_EXTI_NO_EDGE:
			GPIO_PIN(GPIO_KP_IN0) = GPIO_IS_ALT2 | pull;
			break;

		case EVENT_ICU:
		case EVENT_ICU_PRIORITY_0:
			SCU_UNK0_SRC = active ? MOD_SRC_SRE | MOD_SRC_SETR : MOD_SRC_CLRR;
			break;

		case EVENT_NONE:
		case EVENT_RTC:
		case EVENT_RTC_DISABLED:
			break;
	}
}

static void test_wakeup(const struct wakeup_case *test_case) {
	test_category(test_case->name);
	set_event(test_case->event, false);
	SCU_EXTI_EDGE = test_case->event == EVENT_EXTI ? SCU_EXTI_EDGE_EXT0 : 0;
	VIC_CON(VIC_SCU_UNK0_IRQ) = test_case->event == EVENT_ICU ? 1 : 0;
	SCCU_HWWAKEUP = test_case->sources;
	sccu_hw_drain_console();
	if (test_case->event_before_sleep) {
		set_event(test_case->event, true);
		stopwatch_usleep(200);
	}
	if (test_case->event == EVENT_RTC || test_case->event == EVENT_RTC_DISABLED)
		sccu_hw_start_rtc(0x10000 - RTC_ALARM_TICKS, test_case->event == EVENT_RTC);

	sccu_hw_start_timer(SLEEP_FRAMES);
	SCCU_SCCTRL = SCCU_SCCTRL_UCSLP;
	bool standby = sccu_hw_wait_state(SCCU_SCCUMSTA_TCXO_OFF);
	bool event_set = test_case->event_before_sleep;
	uint32_t wakeup_frame;
	do {
		wakeup_frame = SCCU_TDMOUT & SCCU_TDMOUT_TDMAOUT;
		if (!event_set && wakeup_frame >= EVENT_FRAME) {
			set_event(test_case->event, true);
			event_set = true;
		}
	} while ((SCCU_SCCUMSTA & SCCU_SCCUMSTA_UC_ON) == 0);
	uint32_t hardware_request = SCCU_HWWUP_SRC & MOD_SRC_SRR;
	uint32_t timer_request = SCCU_WAKE_SRC & MOD_SRC_SRR;
	uint32_t slpctrl = SCCU_SLPCTRL;
	sccu_hw_wait_timer_end();

	printf("# CPU returns in frame %lu\n", wakeup_frame);
	test_check("system enters standby", standby);
	if (test_case->wakes_early) {
		test_check("event ends the standby", test_u32_in_interval(wakeup_frame, EVENT_FRAME, EARLY_WAKEUP_FRAMES));
	} else {
		test_check("sleep timer ends the standby", wakeup_frame >= SLEEP_FRAMES - 3);
	}
	test_eq_u32("hardware wakeup request", test_case->wakes_early ? MOD_SRC_SRR : 0, hardware_request);
	test_eq_u32("sleep timer request at the wakeup", test_case->wakes_early ? 0 : MOD_SRC_SRR, timer_request);
	test_check("sleep timer keeps running", (slpctrl & SCCU_SLPCTRL_SLPEN) != 0);
	test_eq_u32("sleep timer request at the end", MOD_SRC_SRR, SCCU_WAKE_SRC & MOD_SRC_SRR);
	test_eq_u32("sleep timer runs to its end", SLEEP_FRAMES - 1, SCCU_TDMOUT & SCCU_TDMOUT_TDMAOUT);

	set_event(test_case->event, false);
	VIC_CON(VIC_SCU_UNK0_IRQ) = 0;
	SCU_EXTI0_SRC = MOD_SRC_CLRR;
	test_watchdog_reset();
}

int main(void) {
	test_start("SCCU hardware wakeup");
	sccu_hw_init();
	sccu_hw_start_tpu();
	test_check("calibration succeeds", sccu_hw_calibrate());
	SCCU_WAIT = (1 << SCCU_WAIT_PREWUP_SHIFT) | SCCU_WAIT_WAIT;
	SCU_EXTI_FILTER = 0;

	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++)
		test_wakeup(&CASES[i]);

	SCCU_HWWAKEUP = 0;
	TPU_PARAM = 0;
	return test_finish();
}
