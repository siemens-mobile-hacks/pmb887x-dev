#include <pmb887x.h>
#include <gen/dsp.h>

#ifdef PMB8875
#include "baseband-window-8875.inc"
#define DSP_BASEBAND_WINDOW DSP_BASEBAND_WINDOW_8875
#endif
#ifdef PMB8876
#include "baseband-window-8876.inc"
#define DSP_BASEBAND_WINDOW DSP_BASEBAND_WINDOW_8876
#endif
#include "dsp/dsp-hw.h"
#include "test.h"

#define TPU_TIMER_RAM_BASE 512
#define TPU_DECODER_SHIFT 6
#define TIMEOUT_MS 100
#define RUN_TIME_MS 5
#define RESET_DELAY_MS 3
#define READY_MARKER 0xA55A
#define COMPLETE_MARKER 0x5AA5
#define COMPLETE_OFFSET 0x0000
#define READY_OFFSET 0x000F
#define COMMAND_OFFSET 0x0010
#define INT_POINTER_OFFSET 0x0011
#define IMMEDIATE_ACK_OFFSET 0x0012
#define LATE_ACK_STATUS_OFFSET 0x0013
#define CONFIGURED_OFFSET 0x0014
#define RECORD_END_OFFSET 0x0015
#define CONTROL_AND_OFFSET 0x0016
#define BRFILTER_CTRL_OFFSET 0x0017
#define RECORDS_OFFSET 0x0100

// One TPU tick is 6 MS clock cycles per unit of GSMCLK2.L; the receiver takes one sample per 192 cycles.
#define TICK_PER_SAMPLE_L 32
#define TICK_6_CYCLES_L 1
#define TICKS_PER_SAMPLE 32
#define GRID_START 104
#define GRID_WINDOW_START (GRID_START + 12 * TICKS_PER_SAMPLE)
#define GRID_WINDOW_END (GRID_WINDOW_START + 4 * TICKS_PER_SAMPLE)

// The DSP is reset 3 ms after the TPU start, at tick 406, and loads the recorder for up to 1 ms.
#define RESET_WINDOW_START 200
#define RESET_WINDOW_END 650
#define RESET_MAX_WORDS ((RESET_WINDOW_END - 406) * 2)
#define RESET_MIN_WORDS (RESET_MAX_WORDS / 2)

#define WINDOW_STATUS (TEAK_BB_STATUS_EQON | TEAK_BB_STATUS_FCON | TEAK_BB_STATUS_MONON | TEAK_BB_STATUS_SCON)
#define WINDOW_FLAGS (TEAK_INT_FINTA0_BBHI | TEAK_INT_FINTA0_BBLO | TEAK_INT_FINTA0_BB_FULL)
#define MAX_EVENTS 6
#define MAX_WINDOWS 2

enum tpu_decoder {
	EQON_SET = 1,
	MONON_SET = 2,
	WINDOW_CLEAR = 5,
	RXON_SET = 6,
	RXON_CLEAR = 7,
};

struct tpu_event {
	uint16_t time;
	enum tpu_decoder decoder;
};

struct receiver_setup {
	uint16_t brfilter;
	uint16_t interrupt_pointer;
	uint16_t immediate_ack;
	uint16_t late_ack_status;
};

struct record {
	uint16_t flags;
	uint16_t status;
	uint16_t pointer;
};

struct window_result {
	uint16_t first_status;
	uint16_t high_count;
	uint16_t low_count;
	uint16_t full_count;
	uint16_t full_pointer;
	uint16_t window_count;
	uint16_t window_words[MAX_WINDOWS];
};

struct window_scenario {
	const char *name;
	struct tpu_event events[MAX_EVENTS];
	size_t event_count;
	struct receiver_setup setup;
	struct window_result expected;
};

struct window_edges {
	uint16_t brfilter;
	uint16_t start_delay;
	uint16_t end_delay;
	uint16_t words;
};

#define TWO_WINDOWS .events = { { 100, RXON_SET }, { 400, EQON_SET }, { 410, WINDOW_CLEAR }, { 415, MONON_SET }, \
	{ 425, WINDOW_CLEAR }, { 500, RXON_CLEAR } }, .event_count = 6

static const struct window_scenario SCENARIOS[] = {
	{
		.name = "Acknowledged flags",
		TWO_WINDOWS,
		.setup = { .interrupt_pointer = 4, .immediate_ack = WINDOW_FLAGS },
		.expected = { .high_count = 2, .low_count = 2, .full_count = 2, .full_pointer = 4,
			.window_count = 2, .window_words = { 20, 20 } },
	},
	{
		.name = "Flags never acknowledged",
		TWO_WINDOWS,
		.setup = { .interrupt_pointer = 4 },
		.expected = { .high_count = 1, .low_count = 1, .full_count = 1, .full_pointer = 4,
			.window_count = 2, .window_words = { 20, 20 } },
	},
	{
		.name = "Flags acknowledged in the next window",
		TWO_WINDOWS,
		.setup = { .interrupt_pointer = 4, .late_ack_status = TEAK_BB_STATUS_MONON },
		.expected = { .high_count = 1, .low_count = 2, .full_count = 2, .full_pointer = 4,
			.window_count = 2, .window_words = { 20, 20 } },
	},
	{
		.name = "Interrupt pointer 0",
		TWO_WINDOWS,
		.setup = { .interrupt_pointer = 0, .immediate_ack = WINDOW_FLAGS },
		.expected = { .high_count = 2, .low_count = 2, .full_count = 2, .full_pointer = 0,
			.window_count = 2, .window_words = { 20, 20 } },
	},
	{
		.name = "Odd interrupt pointer",
		TWO_WINDOWS,
		.setup = { .interrupt_pointer = 5, .immediate_ack = WINDOW_FLAGS },
		.expected = { .high_count = 2, .low_count = 2, .full_count = 2, .full_pointer = 5,
			.window_count = 2, .window_words = { 20, 20 } },
	},
	{
		.name = "Interrupt pointer at the last word",
		TWO_WINDOWS,
		.setup = { .interrupt_pointer = 20, .immediate_ack = WINDOW_FLAGS },
		.expected = { .high_count = 2, .low_count = 2, .full_count = 2, .full_pointer = 20,
			.window_count = 2, .window_words = { 20, 20 } },
	},
	{
		.name = "Interrupt pointer after the last word",
		TWO_WINDOWS,
		.setup = { .interrupt_pointer = 21, .immediate_ack = WINDOW_FLAGS },
		.expected = { .high_count = 2, .low_count = 2,
			.window_count = 2, .window_words = { 20, 20 } },
	},
	{
		.name = "Decimation starts a window with an I word of an even sample",
		TWO_WINDOWS,
		.setup = { .brfilter = TEAK_BB_BRFILTER_CTRL_DECIMATION, .interrupt_pointer = 4, .immediate_ack = WINDOW_FLAGS },
		.expected = { .high_count = 2, .low_count = 2, .full_count = 2, .full_pointer = 4,
			.window_count = 2, .window_words = { 10, 9 } },
	},
	{
		.name = "Overlapping windows",
		.events = { { 100, RXON_SET }, { 400, EQON_SET }, { 410, MONON_SET }, { 420, WINDOW_CLEAR }, { 500, RXON_CLEAR } },
		.event_count = 5,
		.setup = { .interrupt_pointer = 4, .immediate_ack = WINDOW_FLAGS },
		.expected = { .high_count = 2, .low_count = 1, .full_count = 1, .full_pointer = 4,
			.window_count = 1, .window_words = { 40 } },
	},
	{
		.name = "RXON after the window start",
		.events = { { 400, EQON_SET }, { 410, RXON_SET }, { 420, WINDOW_CLEAR }, { 500, RXON_CLEAR } },
		.event_count = 4,
		.setup = { .interrupt_pointer = 0, .immediate_ack = WINDOW_FLAGS },
		.expected = { .high_count = 1, .low_count = 1, .full_count = 1, .full_pointer = 0,
			.window_count = 1, .window_words = { 20 } },
	},
	{
		.name = "RXON pause inside a window",
		.events = { { 100, RXON_SET }, { 400, EQON_SET }, { 405, RXON_CLEAR }, { 415, RXON_SET }, { 420, WINDOW_CLEAR },
			{ 500, RXON_CLEAR } },
		.event_count = 6,
		.setup = { .interrupt_pointer = 4, .immediate_ack = WINDOW_FLAGS },
		.expected = { .high_count = 1, .low_count = 1, .full_count = 1, .full_pointer = 4,
			.window_count = 1, .window_words = { 20 } },
	},
	{
		.name = "RXON off before the window end",
		.events = { { 100, RXON_SET }, { 400, EQON_SET }, { 410, RXON_CLEAR }, { 420, WINDOW_CLEAR } },
		.event_count = 4,
		.setup = { .interrupt_pointer = 4, .immediate_ack = WINDOW_FLAGS },
		.expected = { .high_count = 1, .low_count = 1, .full_count = 1, .full_pointer = 4,
			.window_count = 1, .window_words = { 20 } },
	},
	{
		.name = "Window without RXON",
		.events = { { 400, EQON_SET }, { 420, WINDOW_CLEAR }, { 500, RXON_CLEAR } },
		.event_count = 3,
		.setup = { .interrupt_pointer = 0, .immediate_ack = WINDOW_FLAGS },
		.expected = { .high_count = 1, .low_count = 1,
			.window_count = 1, .window_words = { 0 } },
	},
};

static const struct window_scenario FAST_MS_SCENARIO = {
	.name = "MS clock at 104 MHz",
	TWO_WINDOWS,
	.setup = { .interrupt_pointer = 4, .immediate_ack = WINDOW_FLAGS },
	.expected = { .high_count = 2, .low_count = 2, .full_count = 2, .full_pointer = 4,
		.window_count = 2, .window_words = { 80, 80 } },
};

// The delays are in units of 6 MS clock cycles from a sample time. The PMB8875 stores every word 4 cycles later.
#ifdef PMB8875
static const struct window_edges EDGES[] = {
	{ 0, 0, 0, 8 },
	{ 0, 1, 0, 8 },
	{ 0, 2, 0, 6 },
	{ 0, 0, 1, 8 },
	{ 0, 0, 2, 9 },
	{ 0, 0, 3, 9 },
	{ 0, 0, 4, 10 },
	{ 16, 6, 0, 8 },
	{ 16, 7, 0, 6 },
	{ 16, 0, 7, 8 },
	{ 16, 0, 8, 9 },
	{ 16, 0, 14, 9 },
	{ 16, 0, 15, 10 },
	{ 32, 12, 0, 8 },
	{ 32, 13, 0, 6 },
	{ 32, 0, 12, 8 },
	{ 32, 0, 13, 9 },
	{ 32, 0, 24, 9 },
	{ 32, 0, 25, 10 },
	{ TEAK_BB_BRFILTER_CTRL_DECIMATION | 16, 6, 0, 4 },
	{ TEAK_BB_BRFILTER_CTRL_DECIMATION | 16, 7, 0, 2 },
	{ TEAK_BB_BRFILTER_CTRL_DECIMATION | 16, 0, 7, 4 },
	{ TEAK_BB_BRFILTER_CTRL_DECIMATION | 16, 0, 8, 5 },
};
#endif
#ifdef PMB8876
static const struct window_edges EDGES[] = {
	{ 0, 0, 0, 8 },
	{ 0, 1, 0, 6 },
	{ 0, 0, 1, 8 },
	{ 0, 0, 3, 10 },
	{ 16, 6, 0, 8 },
	{ 16, 7, 0, 6 },
	{ 16, 0, 6, 8 },
	{ 16, 0, 7, 9 },
	{ 16, 0, 13, 9 },
	{ 16, 0, 14, 10 },
	{ 32, 11, 0, 8 },
	{ 32, 12, 0, 6 },
	{ 32, 0, 11, 8 },
	{ 32, 0, 12, 9 },
	{ 32, 0, 24, 9 },
	{ 32, 0, 25, 10 },
	{ TEAK_BB_BRFILTER_CTRL_DECIMATION | 32, 11, 0, 4 },
	{ TEAK_BB_BRFILTER_CTRL_DECIMATION | 32, 12, 0, 2 },
	{ TEAK_BB_BRFILTER_CTRL_DECIMATION | 32, 0, 11, 4 },
	{ TEAK_BB_BRFILTER_CTRL_DECIMATION | 32, 0, 12, 5 },
};
#endif

static void configure_tpu(uint16_t l, const struct tpu_event *events, size_t count) {
	TPU_PARAM = 0;
	TPU_GSMCLK1 = 1 << TPU_GSMCLK1_K_SHIFT;
	TPU_GSMCLK2 = l << TPU_GSMCLK2_L_SHIFT;
	TPU_GSMCLK3 = TPU_GSMCLK3_LOAD | TPU_GSMCLK3_INIT;
	TPU_OVERFLOW = 5999;
	TPU_OFFSET = 0;
	TPU_TGER = BIT(0);
	TPU_EAPB = 0;
	TPU_EAPT = count * 3;
	for (size_t i = 0; i < count; i++) {
		TPU_RAM(TPU_TIMER_RAM_BASE + i * 3) = 0;
		TPU_RAM(TPU_TIMER_RAM_BASE + i * 3 + 1) = events[i].time;
		TPU_RAM(TPU_TIMER_RAM_BASE + i * 3 + 2) = events[i].decoder << TPU_DECODER_SHIFT;
	}
}

static bool start_recorder(const struct receiver_setup *setup) {
	bool decimation = (setup->brfilter & TEAK_BB_BRFILTER_CTRL_DECIMATION) != 0;

	if (!dsp_hw_reset())
		return false;
	DSP_COM_CLEAR = 0xFFFF;
	if (!dsp_hw_load_image(DSP_BASEBAND_WINDOW, sizeof(DSP_BASEBAND_WINDOW)))
		return false;
	if (!dsp_hw_branch(DSP_HW_STARTUP_ADDRESS))
		return false;
	if (!dsp_hw_wait_shared(READY_OFFSET, READY_MARKER, TIMEOUT_MS))
		return false;

	dsp_hw_shared_memory[INT_POINTER_OFFSET] = setup->interrupt_pointer;
	dsp_hw_shared_memory[IMMEDIATE_ACK_OFFSET] = setup->immediate_ack;
	dsp_hw_shared_memory[LATE_ACK_STATUS_OFFSET] = setup->late_ack_status;
	dsp_hw_shared_memory[CONTROL_AND_OFFSET] = decimation ? ~TEAK_BB_CTRL_BBADAP_EN : 0xFFFF;
	dsp_hw_shared_memory[BRFILTER_CTRL_OFFSET] = setup->brfilter;
	dsp_hw_shared_memory[COMMAND_OFFSET] = 1;
	return dsp_hw_wait_shared(CONFIGURED_OFFSET, READY_MARKER, TIMEOUT_MS);
}

static void collect_result(struct window_result *result) {
	const volatile struct record *record = (const volatile struct record *) &dsp_hw_shared_memory[RECORDS_OFFSET];
	uint16_t end = dsp_hw_shared_memory[RECORD_END_OFFSET] - TEAK_SHARED_RAM_BASE;
	size_t count = (end - RECORDS_OFFSET) * sizeof(uint16_t) / sizeof(struct record);
	uint16_t old_flags = 0;
	uint16_t old_status = 0;

	*result = (struct window_result) { .first_status = record->status };
	for (size_t i = 0; i < count; i++, record++) {
		uint16_t raised_flags = record->flags & ~old_flags;
		bool window_ended = (old_status & WINDOW_STATUS) != 0 && (record->status & WINDOW_STATUS) == 0;

		result->high_count += (raised_flags & TEAK_INT_FINTA0_BBHI) != 0;
		result->low_count += (raised_flags & TEAK_INT_FINTA0_BBLO) != 0;
		if ((raised_flags & TEAK_INT_FINTA0_BB_FULL) != 0) {
			result->full_count++;
			result->full_pointer = record->pointer;
		}
		if (window_ended && result->window_count < MAX_WINDOWS)
			result->window_words[result->window_count++] = record->pointer;
		old_flags = record->flags;
		old_status = record->status;
	}
}

static bool stop_recorder(struct window_result *result) {
	dsp_hw_shared_memory[COMMAND_OFFSET] = 0;
	if (!dsp_hw_wait_shared(COMPLETE_OFFSET, COMPLETE_MARKER, TIMEOUT_MS))
		return false;
	collect_result(result);
	return true;
}

static bool run_receiver(
	const struct receiver_setup *setup,
	uint16_t l,
	const struct tpu_event *events,
	size_t event_count,
	struct window_result *result
) {
	if (!start_recorder(setup))
		return false;

	configure_tpu(l, events, event_count);
	TPU_PARAM = TPU_PARAM_TINI | TPU_PARAM_FDIS;
	stopwatch_msleep_wd(RUN_TIME_MS);
	TPU_PARAM = 0;
	return stop_recorder(result);
}

static void test_scenario(const struct window_scenario *scenario) {
	const struct window_result *expected = &scenario->expected;
	struct window_result result;

	test_category(scenario->name);
	if (!test_check("the recorder completes",
		run_receiver(&scenario->setup, TICK_PER_SAMPLE_L, scenario->events, scenario->event_count, &result))) {
		return;
	}
	test_eq_u32("BBHI flags", expected->high_count, result.high_count);
	test_eq_u32("BBLO flags", expected->low_count, result.low_count);
	test_eq_u32("BB_FULL flags", expected->full_count, result.full_count);
	if (expected->full_count != 0) {
		// The recorder reads the pointer after the flags, when the second word of the pair can be stored already.
		test_check("BB_FULL comes at the interrupt pointer",
			test_u32_in_interval(result.full_pointer, expected->full_pointer, expected->full_pointer + 2));
	}
	test_eq_u32("windows", expected->window_count, result.window_count);
	for (size_t i = 0; i < expected->window_count; i++)
		test_eq_u32("words stored in the window", expected->window_words[i], result.window_words[i]);
}

static void test_edges(void) {
	test_category("Window edges between the words of one sample");
	for (size_t i = 0; i < ARRAY_SIZE(EDGES); i++) {
		const struct window_edges *edges = &EDGES[i];
		struct receiver_setup setup = {
			.brfilter = edges->brfilter, .interrupt_pointer = 4, .immediate_ack = WINDOW_FLAGS,
		};
		struct tpu_event events[] = {
			{ GRID_START, RXON_SET },
			{ GRID_WINDOW_START + edges->start_delay, EQON_SET },
			{ GRID_WINDOW_END + edges->end_delay, WINDOW_CLEAR },
			{ GRID_WINDOW_END + 4 * TICKS_PER_SAMPLE, RXON_CLEAR },
		};
		struct window_result result;
		char name[96];

		sprintf(name, "BRFILTER_CTRL %04lX, start +%lu, end +%lu", (uint32_t) edges->brfilter,
			(uint32_t) edges->start_delay, (uint32_t) edges->end_delay);
		if (!run_receiver(&setup, TICK_6_CYCLES_L, events, ARRAY_SIZE(events), &result)) {
			test_check(name, false);
			continue;
		}
		test_eq_u32(name, edges->words, result.window_words[0]);
	}
}

// The receiver starts again at the reset and still sees the levels of the TPU signals.
static void test_reset(void) {
	static const struct tpu_event EVENTS[] = {
		{ 100, RXON_SET }, { RESET_WINDOW_START, EQON_SET }, { RESET_WINDOW_END, WINDOW_CLEAR },
		{ RESET_WINDOW_END + 50, RXON_CLEAR },
	};
	const struct receiver_setup setup = { .interrupt_pointer = 900, .immediate_ack = WINDOW_FLAGS };
	struct window_result result;

	test_category("DSP reset inside a window");
	configure_tpu(TICK_PER_SAMPLE_L, EVENTS, ARRAY_SIZE(EVENTS));
	TPU_PARAM = TPU_PARAM_TINI | TPU_PARAM_FDIS;
	stopwatch_msleep_wd(RESET_DELAY_MS);
	bool started = start_recorder(&setup);
	stopwatch_msleep_wd(RUN_TIME_MS);
	TPU_PARAM = 0;
	if (!test_check("the recorder completes", started && stop_recorder(&result)))
		return;

	test_eq_u32("STATUS after the reset", TEAK_BB_STATUS_RXON | TEAK_BB_STATUS_EQON, result.first_status);
	test_eq_u32("BBHI flags", 0, result.high_count);
	test_eq_u32("BBLO flags", 1, result.low_count);
	test_eq_u32("windows", 1, result.window_count);
	test_check("the window holds the words stored since the reset",
		test_u32_in_interval(result.window_words[0], RESET_MIN_WORDS, RESET_MAX_WORDS));
}

int main(void) {
	test_start("DSP baseband receive windows");
	DSP_CLC = 1 << MOD_CLC_RMC_SHIFT;
	TPU_CLC = 1 << MOD_CLC_RMC_SHIFT;

	for (size_t i = 0; i < ARRAY_SIZE(SCENARIOS); i++)
		test_scenario(&SCENARIOS[i]);
	test_edges();
	test_reset();

	if (test_check("DSP and MS clocks switch to the PLL", dsp_hw_clocks_select_pll()))
		test_scenario(&FAST_MS_SCENARIO);

	DSP_COM_CLEAR = 0xFFFF;
	(void) dsp_hw_reset();
	return test_finish();
}
