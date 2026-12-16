#include <pmb887x.h>

#include "sccu/sccu-hw.h"
#include "test.h"

#define SLEEP_FRAMES 10
#define CAPCOM_DIVIDER 1024
#define MAX_STOPPED_TICKS 1000

#ifdef PMB8876
#define STOPS_MODULES true
#else
#define STOPS_MODULES false
#endif

struct sleep_request_case {
	const char *name;
	uint32_t sleep_request;
	uint32_t edis;
	bool wait_for_interrupt;
	bool modules_stop;
};

static const struct sleep_request_case CASES[] = {
	{ "No sleep request", 0, 0, true, false },
	{ "Sleep request, EDIS=0", SCU_SLEEP_REQ_REQ, 0, true, STOPS_MODULES },
	{ "Sleep request, EDIS=1", SCU_SLEEP_REQ_REQ, MOD_CLC_EDIS, true, false },
	{ "Sleep request without WFI", SCU_SLEEP_REQ_REQ, 0, false, false },
};

static void test_sleep_request(const struct sleep_request_case *test_case) {
	test_category(test_case->name);
	GPTU_CLC(GPTU0) = (1 << MOD_CLC_RMC_SHIFT) | test_case->edis;
	GPTU_T2CON(GPTU0) = 0;
	GPTU_T2RCCON(GPTU0) = 0;
	GPTU_T2(GPTU0) = 0;
	GPTU_T012RUN(GPTU0) = GPTU_T012RUN_T2ASETR;
	CAPCOM_CLC(CAPCOM0) = (1 << MOD_CLC_RMC_SHIFT) | test_case->edis;
	CAPCOM_T0(CAPCOM0) = 0;
	CAPCOM_T01CON(CAPCOM0) = CAPCOM_T01CON_T0R_ENABLED | (7 << CAPCOM_T01CON_T0I_SHIFT);
	VIC_CON(VIC_SCCU_WAKE_IRQ) = 1;
	sccu_hw_drain_console();

	sccu_hw_start_timer(SLEEP_FRAMES);
	SCCU_WAKE_SRC = MOD_SRC_SRE;
	uint32_t stm = STM_TIM0;
	uint32_t gptu = GPTU_T2(GPTU0);
	uint32_t capcom = CAPCOM_T0(CAPCOM0) & CAPCOM_T0_T0;
	SCU_SLEEP_REQ = test_case->sleep_request;
	uint32_t sleep_request = SCU_SLEEP_REQ;
	if (test_case->wait_for_interrupt) {
		sccu_hw_wait_for_interrupt();
	} else {
		test_wait_for_flag(&SCCU_WAKE_SRC, MOD_SRC_SRR, 100);
	}
	uint32_t request = SCCU_WAKE_SRC & MOD_SRC_SRR;
	uint32_t remaining_sleep_request = SCU_SLEEP_REQ;
	SCU_SLEEP_REQ = 0;
	stm = STM_TIM0 - stm;
	gptu = GPTU_T2(GPTU0) - gptu;
	capcom = ((CAPCOM_T0(CAPCOM0) & CAPCOM_T0_T0) - capcom) & CAPCOM_T0_T0;
	VIC_CON(VIC_SCCU_WAKE_IRQ) = 0;
	SCCU_WAKE_SRC = MOD_SRC_CLRR;
	sccu_hw_wait_timer_end();

	printf("# STM %lu, GPTU %lu, CAPCOM %lu\n", stm, gptu, capcom);
	test_eq_u32("SLEEP_REQ readback", test_case->sleep_request, sleep_request);
	test_eq_u32("CPU sleeps until the SCCU interrupt", MOD_SRC_SRR, request);
	test_check("STM keeps counting", stm > (SLEEP_FRAMES - 3) * SCCU_HW_STM_TICKS_PER_FRAME);
	if (test_case->modules_stop) {
		test_check("GPTU stops during WFI", gptu < MAX_STOPPED_TICKS);
		test_check("CAPCOM stops during WFI", capcom <= 1);
	} else {
		test_check("GPTU keeps counting", test_u32_in_interval(gptu, stm - MAX_STOPPED_TICKS, stm + MAX_STOPPED_TICKS));
		test_check(
			"CAPCOM keeps counting",
			test_u32_in_interval(capcom, stm / CAPCOM_DIVIDER - 2, stm / CAPCOM_DIVIDER + 2)
		);
	}
	test_eq_u32(
		"wakeup clears SLEEP_REQ only on PMB8876",
		test_case->wait_for_interrupt && STOPS_MODULES ? 0 : test_case->sleep_request,
		remaining_sleep_request
	);
	GPTU_T012RUN(GPTU0) = 0;
	CAPCOM_T01CON(CAPCOM0) = 0;
	test_watchdog_reset();
}

int main(void) {
	test_start("Module clocks and the SCU sleep request");
	sccu_hw_init();
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++)
		test_sleep_request(&CASES[i]);
	return test_finish();
}
