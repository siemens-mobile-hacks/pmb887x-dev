#include <pmb887x.h>
#include <stopwatch.h>

#include "dsp/dsp-hw.h"
#include "test.h"

#ifdef PMB8875
#include "core-time-8875.inc"
#define DSP_CORE_TIME_IMAGE DSP_CORE_TIME_8875
#else
#include "core-time-8876.inc"
#define DSP_CORE_TIME_IMAGE DSP_CORE_TIME_8876
#endif

#define TURNS_OFFSET 0x0400
#define FLAGS_OFFSET 0x0401
#define TEST_FLAG BIT(15)
#define WINDOW_US 20000
#define POLL_COUNT 2000

static uint16_t count_turns(uint16_t flags) {
	dsp_hw_shared_memory[FLAGS_OFFSET] = flags;
	stopwatch_usleep_wd(WINDOW_US / 10);

	uint16_t start = dsp_hw_shared_memory[TURNS_OFFSET];
	stopwatch_usleep_wd(WINDOW_US);
	return dsp_hw_shared_memory[TURNS_OFFSET] - start;
}

static void test_unread_flags(void) {
	uint32_t quiet = count_turns(0);
	uint32_t flagged = count_turns(TEST_FLAG);

	test_category("Flags that the MCU does not read");
	printf("# turns without a flag: %lu, with a flag: %lu\n", quiet, flagged);
	test_check("the program runs", quiet > 100);
	test_check("a flag does not slow the program", flagged * 100 >= quiet * 99 && flagged * 100 <= quiet * 101);
}

static void test_polled_flags(void) {
	uint32_t pulses = 0;
	bool was_set = false;

	test_category("Flags that the MCU polls");
	dsp_hw_shared_memory[FLAGS_OFFSET] = TEST_FLAG;
	stopwatch_usleep_wd(WINDOW_US / 10);

	uint16_t start_turns = dsp_hw_shared_memory[TURNS_OFFSET];
	for (size_t i = 0; i < POLL_COUNT; i++) {
		bool is_set = (DSP_COM_STATUS & TEST_FLAG) != 0;
		if (is_set && !was_set)
			pulses++;
		was_set = is_set;
	}
	uint32_t turns = (uint16_t) (dsp_hw_shared_memory[TURNS_OFFSET] - start_turns);

	printf("# turns: %lu, pulses: %lu\n", turns, pulses);
	test_check("the MCU sees every pulse of the flag", turns > 10 && pulses + 1 >= turns && pulses <= turns + 1);
}

int main(void) {
	test_start("DSP core time");
	DSP_CLC = 1 << MOD_CLC_RMC_SHIFT;
	if (!test_check("Mask ROM boot dispatcher becomes ready", dsp_hw_reset()))
		return test_finish();
	if (!test_check("the program starts", dsp_hw_load_container(DSP_CORE_TIME_IMAGE, sizeof(DSP_CORE_TIME_IMAGE))))
		return test_finish();
	test_unread_flags();
	test_polled_flags();
	return test_finish();
}
