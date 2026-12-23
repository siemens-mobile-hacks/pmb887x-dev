#include <pmb887x.h>

#include "ati/dsp/monitor.h"
#include "test.h"

#include "ati/dsp/boot-code.inc"

#define RESET_VECTOR 0x60000180U
#define COUNTER_CHIP_ADDRESS DSP_SCRATCH_CHIP_ADDRESS
#define COUNTER_ADDRESS DSP_NCW1_BASE
#define SETTLE_US 1000U
#define RESET_PS (DSP_PS_EXCM | DSP_PS_INTLEVEL)
#define REGION_COUNT 8U
#define REGION_ATTRIBUTE_BYPASS 2U
#define REGION_ATTRIBUTE_MASK 0xFU

static bool counter_is_running(void) {
	uint32_t before = ati_read(COUNTER_CHIP_ADDRESS);
	stopwatch_usleep_wd(SETTLE_US);
	return ati_read(COUNTER_CHIP_ADDRESS) != before;
}

static bool core_is_released(const struct dsp_core *core) {
	return (ati_mm_read(dsp_register(core, W218X_DSP0_CTRL_UNK18)) & W218X_DSP0_CTRL_UNK18_RELEASED) != 0;
}

static void test_reset_release(const struct dsp_core *core) {
	uint32_t run = dsp_register(core, W218X_DSP0_CTRL_RUN);
	dsp_monitor_load(core);
	test_eq_u32("PC_FETCH is 0 in reset", 0, ati_mm_read(dsp_register(core, W218X_DSP0_DEBUG_PC_FETCH)));
	ati_mm_write(run, W218X_DSP0_CTRL_RUN_RUN);
	stopwatch_usleep_wd(SETTLE_US);
	test_eq_u32("RUN does not start a core held in reset", 0, dsp_monitor_get_boots(core));

	test_check("RELEASED is 0 in reset", !core_is_released(core));

	ati_mm_write(run, 0);
	dsp_reset_release(core);
	stopwatch_usleep_wd(SETTLE_US);
	test_eq_u32("a released core without RUN executes nothing", 0, dsp_monitor_get_boots(core));
	test_eq_u32("and waits at the reset vector", RESET_VECTOR,
		ati_mm_read(dsp_register(core, W218X_DSP0_DEBUG_PC_FETCH)));

	test_check("RELEASED is 1 after the reset", core_is_released(core));

	ati_mm_write(run, W218X_DSP0_CTRL_RUN_HALT);
	stopwatch_usleep_wd(SETTLE_US);
	test_check("RELEASED is 0 while halted", !core_is_released(core));
	ati_mm_write(run, W218X_DSP0_CTRL_RUN_RUN);
	stopwatch_usleep_wd(SETTLE_US);
	test_eq_u32("RUN boots it once", 1, dsp_monitor_get_boots(core));
}

static void test_reset_state(const struct dsp_core *core) {
	test_eq_u32("PS: EXCM set, INTLEVEL 15", RESET_PS, dsp_monitor_get_boot_state(core, DSP_BOOT_PS));
	test_eq_u32("WINDOWBASE", 0, dsp_monitor_get_boot_state(core, DSP_BOOT_WINDOWBASE));
	test_eq_u32("LCOUNT", 0, dsp_monitor_get_boot_state(core, DSP_BOOT_LCOUNT));
	test_eq_u32("INTENABLE", 0, dsp_monitor_get_boot_state(core, DSP_BOOT_INTENABLE));
	test_eq_u32("INTERRUPT", 0, dsp_monitor_get_boot_state(core, DSP_BOOT_INTERRUPT));
	test_eq_u32("ICOUNTLEVEL", 0xF, dsp_monitor_get_boot_state(core, DSP_BOOT_ICOUNTLEVEL));
	test_eq_u32("IBREAKENABLE", 0, dsp_monitor_get_boot_state(core, DSP_BOOT_IBREAKENABLE));
	test_eq_u32("PRID", 0, dsp_monitor_get_boot_state(core, DSP_BOOT_PRID));
	uint32_t cached_regions = 0;
	for (uint32_t region = 0; region < REGION_COUNT; region++) {
		uint32_t data = dsp_monitor_get_boot_state(core, DSP_BOOT_DTLB + region * 4) & REGION_ATTRIBUTE_MASK;
		uint32_t code = dsp_monitor_get_boot_state(core, DSP_BOOT_ITLB + region * 4) & REGION_ATTRIBUTE_MASK;
		if (data != REGION_ATTRIBUTE_BYPASS || code != REGION_ATTRIBUTE_BYPASS)
			cached_regions |= BIT(region);
	}
	test_eq_u32("all eight regions bypass the caches", 0, cached_regions);
}

static void test_run_control(const struct dsp_core *core) {
	uint32_t run = dsp_register(core, W218X_DSP0_CTRL_RUN);
	struct dsp_input input = { .ar[2] = COUNTER_ADDRESS };
	dsp_window_set(core, DSP_WINDOW_NCW1, COUNTER_CHIP_ADDRESS);
	ati_write32(COUNTER_CHIP_ADDRESS, 0);
	dsp_code_write(core, DSP_CODE(COUNT_FOREVER));
	dsp_run_start(core, &input, 1, false);
	if (!test_check("the core counts", counter_is_running()))
		return;

	ati_mm_write(run, 0);
	test_check("clearing RUN freezes it", !counter_is_running());
	uint32_t frozen = ati_read(COUNTER_CHIP_ADDRESS);
	ati_mm_write(run, W218X_DSP0_CTRL_RUN_RUN);
	test_check("setting RUN resumes it", counter_is_running());
	test_check("the count goes on from the frozen value", ati_read(COUNTER_CHIP_ADDRESS) > frozen);

	ati_mm_write(run, W218X_DSP0_CTRL_RUN_HALT);
	test_check("HALT without RUN freezes it", !counter_is_running());
	frozen = ati_read(COUNTER_CHIP_ADDRESS);
	ati_mm_write(run, W218X_DSP0_CTRL_RUN_RUN);
	test_check("RUN resumes it", counter_is_running());
	test_check("the count goes on from the halted value", ati_read(COUNTER_CHIP_ADDRESS) > frozen);

	ati_mm_write(run, W218X_DSP0_CTRL_RUN_RUN | W218X_DSP0_CTRL_RUN_HALT);
	test_check("HALT stops it with RUN set", !counter_is_running());
	ati_mm_write(run, W218X_DSP0_CTRL_RUN_RUN);
	test_check("the lost bus access hangs it after HALT is cleared", !counter_is_running());
	test_eq_u32("no restart so far", 1, dsp_monitor_get_boots(core));

	dsp_reset_assert(core);
	test_check("the counter stands still in reset", !counter_is_running());
	dsp_reset_release(core);
	stopwatch_usleep_wd(SETTLE_US);
	test_eq_u32("a reset recovers it and restarts from the reset vector", 2, dsp_monitor_get_boots(core));
	test_eq_u32("PS after the second reset", RESET_PS, dsp_monitor_get_boot_state(core, DSP_BOOT_PS));
}

int main(void) {
	test_start("ATI media DSP boot and run control");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	for (size_t i = 0; i < ARRAY_SIZE(DSP_CORES); i++) {
		const struct dsp_core *core = &DSP_CORES[i];
		test_category(core->name);
		test_reset_release(core);
		test_reset_state(core);
		test_run_control(core);
		dsp_reset_assert(core);
	}
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
