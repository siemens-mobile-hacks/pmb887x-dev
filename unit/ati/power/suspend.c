#include <pmb887x.h>
#include <stdlib.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "test.h"

#define SLEEP_US 10000U
#define SLEEP_CLOCKS (SLEEP_US * (ATI_BOARD_REFERENCE_KHZ / 1000U))
#define WAKE_CLOCKS_MAX (SLEEP_CLOCKS / 20)
#define WAKE_CONDITIONS 4U
#define IGNORE_STATUS_PORT BIT(0)
#define NAP_US 700U
#define NAP_CLOCKS (NAP_US * (ATI_BOARD_REFERENCE_KHZ / 1000U))
#define NAP_COUNT 16U
#define DELAY_BASE_TIMER 128U
#define DELAY_TOLERANCE_CLOCKS 60

struct wake_access {
	const char *name;
	void (*run)(void);
};

struct delay_case {
	const char *name;
	uint32_t busy_timer;
	uint32_t extension;
};

static const struct delay_case DELAY_CASES[] = {
	{ "one clock per step of PWM_BUSY_SUSPEND_TIMER", 255, 0 },
	{ "PWM_TIMER_EXTENDED 1: 3 clocks per step", 255, 1 },
	{ "PWM_TIMER_EXTENDED 4: 9 clocks per step", 255, 4 },
	{ "PWM_TIMER_EXTENDED 8: 17 clocks per step", 255, 8 },
	{ "half the timer, half the delay", 128, 8 },
	{ "PWM_TIMER_EXTENDED 15: 31 clocks per step", 128, 15 },
};

static uint32_t get_mode(void) {
	return ati_cfg_read(W218X_CFG_STATUS) & W218X_CFG_STATUS_SYSTEM_PWM_MODE;
}

static void sleep_without_access(void) {
	for (uint32_t us = 0; us < SLEEP_US; us += 1000)
		stopwatch_usleep_wd(1000);
}

static void start_timer(void) {
	ati_soft_reset();
	ati_mm_write(W218X_TIMER_PERIOD, 0);
	ati_mm_update(W218X_TIMER_CNTL, 0, W218X_TIMER_CNTL_TIMER_EN);
}

static void request_mode(uint32_t mode, uint32_t condition) {
	ati_mm_update(W218X_PWRMGT_CNTL, W218X_PWRMGT_CNTL_PWM_MODE_REQ | W218X_PWRMGT_CNTL_PWM_WAKEUP_COND,
		W218X_PWRMGT_CNTL_PWM_ENABLE | mode | (condition << W218X_PWRMGT_CNTL_PWM_WAKEUP_COND_SHIFT));
}

static uint32_t count_sleep_clocks(void) {
	uint32_t before = ati_mm_read(W218X_TIMER_COUNT);
	sleep_without_access();
	return ati_mm_read(W218X_TIMER_COUNT) - before;
}

static void read_status_port(void) {
	ati_status_read();
}

static void write_index(void) {
	ati_select(W218X_CFG_IND_DATA_A_0, W218X_HOST_INDEX_BAM_DWORD);
}

static void read_configuration(void) {
	ati_cfg_read(W218X_CFG_REG_BASE);
}

static void write_configuration(void) {
	ati_cfg_write(W218X_CFG_SCRATCH, 0);
}

static void write_register(void) {
	ati_mm_write(W218X_CHIP_ID, 0);
}

static bool does_access_wake(void (*run)(void), uint32_t condition, uint32_t extension) {
	start_timer();
	ati_mm_update(W218X_PWRMGT_CNTL_2, 0, extension);
	request_mode(W218X_PWRMGT_CNTL_PWM_MODE_REQ_SUSPEND, condition);
	sleep_without_access();
	if (run != NULL)
		run();
	sleep_without_access();
	return get_mode() == W218X_CFG_STATUS_SYSTEM_PWM_MODE_NORMAL;
}

static void test_wake(void) {
	test_category("Accesses that wake the chip");
	static const struct wake_access ACCESSES[] = {
		{ "an index write", write_index },
		{ "a configuration read", read_configuration },
		{ "a configuration write", write_configuration },
		{ "a register write", write_register },
	};
	for (uint32_t i = 0; i < WAKE_CONDITIONS * 2; i++) {
		uint32_t condition = i % WAKE_CONDITIONS;
		uint32_t extension = i >= WAKE_CONDITIONS ? W218X_PWRMGT_CNTL_2_PWM_WAKEUP_COND_EXT : 0;
		printf("# PWM_WAKEUP_COND %lu, PWM_WAKEUP_COND_EXT %u\n", condition, extension != 0);
		test_check("without an access the chip stays in Suspend", !does_access_wake(NULL, condition, extension));
		test_eq_u32("a status port read wakes it only while bit 0 is clear", (condition & IGNORE_STATUS_PORT) == 0,
			does_access_wake(read_status_port, condition, extension));
		for (uint32_t access = 0; access < ARRAY_SIZE(ACCESSES); access++)
			test_check(ACCESSES[access].name, does_access_wake(ACCESSES[access].run, condition, extension));
	}
}

static void check_sleep_clocks(const char *name, bool is_asleep) {
	uint32_t clocks = count_sleep_clocks();
	printf("# %lu of %u timer clocks\n", clocks, SLEEP_CLOCKS);
	test_check(name, is_asleep ? clocks < WAKE_CLOCKS_MAX : clocks >= SLEEP_CLOCKS);
}

static void test_auto_suspend(void) {
	test_category("PWM_AUTO_SUSPEND_EN");
	start_timer();
	request_mode(W218X_PWRMGT_CNTL_PWM_MODE_REQ_NORMAL, 0);
	check_sleep_clocks("in Normal mode the timer runs without accesses", false);
	ati_mm_update(W218X_PWRMGT_CNTL_2, 0, W218X_PWRMGT_CNTL_2_PWM_AUTO_SUSPEND_EN);
	for (uint32_t i = 0; i < 3; i++) {
		check_sleep_clocks("the chip suspends itself after every access and stops the timer", true);
		sleep_without_access();
		test_eq_u32("it reports Suspend", W218X_CFG_STATUS_SYSTEM_PWM_MODE_SUSPEND, get_mode());
	}
	ati_mm_update(W218X_PWRMGT_CNTL_2, W218X_PWRMGT_CNTL_2_PWM_AUTO_SUSPEND_EN, 0);
	check_sleep_clocks("without the bit the chip stays awake again", false);
}

static uint32_t get_awake_clocks(uint32_t busy_timer, uint32_t extension) {
	ati_mm_update(W218X_PWRMGT_CNTL_2, W218X_PWRMGT_CNTL_2_PWM_BUSY_SUSPEND_TIMER |
		W218X_PWRMGT_CNTL_2_PWM_TIMER_EXTENDED,
		(busy_timer << W218X_PWRMGT_CNTL_2_PWM_BUSY_SUSPEND_TIMER_SHIFT) |
			(extension << W218X_PWRMGT_CNTL_2_PWM_TIMER_EXTENDED_SHIFT));
	uint32_t clocks = 0;
	for (uint32_t i = 0; i < NAP_COUNT; i++) {
		uint32_t before = ati_mm_read(W218X_TIMER_COUNT);
		stopwatch_usleep(NAP_US);
		clocks += ati_mm_read(W218X_TIMER_COUNT) - before;
	}
	return clocks / NAP_COUNT;
}

static void test_suspend_delay(void) {
	test_category("Delay of the automatic Suspend");
	start_timer();
	request_mode(W218X_PWRMGT_CNTL_PWM_MODE_REQ_NORMAL, 0);
	ati_mm_update(W218X_PWRMGT_CNTL_2, 0, W218X_PWRMGT_CNTL_2_PWM_AUTO_SUSPEND_EN);
	uint32_t base = get_awake_clocks(DELAY_BASE_TIMER, 0) - DELAY_BASE_TIMER;
	for (uint32_t i = 0; i < ARRAY_SIZE(DELAY_CASES); i++) {
		const struct delay_case *delay = &DELAY_CASES[i];
		int32_t clocks = (int32_t) (get_awake_clocks(delay->busy_timer, delay->extension) - base);
		int32_t expected = (int32_t) (delay->busy_timer * (2 * delay->extension + 1));
		printf("# %ld clocks, expected %ld\n", clocks, expected);
		test_check(delay->name, abs(clocks - expected) <= DELAY_TOLERANCE_CLOCKS);
	}
	ati_mm_update(W218X_PWRMGT_CNTL_2, 0, W218X_PWRMGT_CNTL_2_KEEP_AWAKE);
	test_check("KEEP_AWAKE stops the automatic Suspend", get_awake_clocks(DELAY_BASE_TIMER, 0) >= NAP_CLOCKS);
	ati_mm_update(W218X_PWRMGT_CNTL_2, W218X_PWRMGT_CNTL_2_KEEP_AWAKE, 0);
}

static bool has_vblank_after_sleep(void) {
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_CRTC_VBLANK_STAT);
	sleep_without_access();
	return (ati_mm_read(W218X_GEN_INT_STATUS) & W218X_GEN_INT_STATUS_CRTC_VBLANK_STAT) != 0;
}

static void test_display_in_suspend(void) {
	test_category("CRTC in automatic Suspend");
	start_timer();
	ati_crtc_start(W218X_GRAPHIC_CNTL_EN_CRTC | W218X_GRAPHIC_CNTL_UNK1);
	ati_mm_write(W218X_GEN_INT_CNTL, W218X_GEN_INT_CNTL_CRTC_VBLANK_INT_EN);
	request_mode(W218X_PWRMGT_CNTL_PWM_MODE_REQ_NORMAL, 0);
	test_check("the running CRTC reaches the vertical blank", has_vblank_after_sleep());
	ati_mm_update(W218X_PWRMGT_CNTL_2, 0, W218X_PWRMGT_CNTL_2_PWM_AUTO_SUSPEND_EN);
	check_sleep_clocks("a running CRTC does not keep the chip awake", true);
	test_check("in Suspend the vertical blank does not come", !has_vblank_after_sleep());
}

int main(void) {
	test_start("ATI Suspend mode");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	test_wake();
	test_auto_suspend();
	test_suspend_delay();
	test_display_in_suspend();
	test_check("no read timed out", ati_read_timeouts == 0);
	ati_soft_reset();
	test_eq_u32("the chip answers after a soft reset", ATI_CHIP_ID, ati_mm_read(W218X_CHIP_ID));
	return test_finish();
}
