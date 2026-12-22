#include <pmb887x.h>

#include "test.h"

#define TPU_TIMEOUT_MS 100
#define TPU_TIMER_RAM_BASE 512
#define TPU_EVENT_WORDS 3
#define TPU_EVENT_GROUP(group) ((group) << 9)
#define TPU_EVENT_TIMING_ADVANCE 0xC000
#define TPU_EVENT_GP(index) ((10 + (index)) << 6)
#define TPU_GP_COUNT 3
#define TPU_EVENT_LATENCY_TICKS 20
#define TPU_MAX_EVENTS 4
#define TPU_MAX_SAMPLES 4

struct timer_event {
	uint16_t control;
	uint16_t value;
	uint16_t timer_bits;
};

struct pointer_sample {
	uint16_t tick;
	uint16_t ceap;
};

struct event_case {
	const char *name;
	uint32_t eapb;
	uint32_t event_count;
	struct timer_event events[TPU_MAX_EVENTS];
	uint32_t sample_count;
	struct pointer_sample samples[TPU_MAX_SAMPLES];
	uint16_t gp_ticks[TPU_GP_COUNT];
};

/* A GP tick of 0 means that the event does not run in the frame. */
static const struct event_case EVENT_CASES[] = {
	{
		"three events", 0, 3,
		{ { 0, 100, TPU_EVENT_GP(0) }, { 0, 300, TPU_EVENT_GP(1) }, { 0, 500, TPU_EVENT_GP(2) } },
		4, { { 50, 3 }, { 200, 6 }, { 400, 0 }, { 600, 3 } },
		{ 100, 300, 500 },
	},
	{
		"table at EAPB", 6, 4,
		{ { 0, 100, TPU_EVENT_GP(0) }, { 0, 200, 0 }, { 0, 300, TPU_EVENT_GP(1) }, { 0, 500, TPU_EVENT_GP(2) } },
		3, { { 50, 9 }, { 400, 6 }, { 600, 9 } },
		{ 0, 300, 500 },
	},
	{
		"disabled group", 0, 3,
		{ { 0, 100, TPU_EVENT_GP(0) }, { TPU_EVENT_GROUP(1), 300, TPU_EVENT_GP(1) }, { 0, 500, TPU_EVENT_GP(2) } },
		3, { { 50, 3 }, { 200, 0 }, { 600, 3 } },
		{ 100, 0, 500 },
	},
	{
		"disabled timing advance", 0, 3,
		{
			{ 0, 100, TPU_EVENT_GP(0) },
			{ TPU_EVENT_TIMING_ADVANCE | TPU_EVENT_GROUP(1), 100, 0 },
			{ 0, 300, TPU_EVENT_GP(1) },
		},
		2, { { 50, 3 }, { 200, 0 } },
		{ 100, 300, 0 },
	},
	{
		"expired event", 0, 3,
		{ { 0, 300, TPU_EVENT_GP(0) }, { 0, 100, TPU_EVENT_GP(1) }, { 0, 500, TPU_EVENT_GP(2) } },
		3, { { 200, 3 }, { 400, 6 }, { 900, 6 } },
		{ 300, 0, 0 },
	},
	{
		"equal compares", 0, 3,
		{ { 0, 100, TPU_EVENT_GP(0) }, { 0, 100, TPU_EVENT_GP(1) }, { 0, 500, TPU_EVENT_GP(2) } },
		3, { { 50, 3 }, { 200, 0 }, { 600, 3 } },
		{ 100, 100, 500 },
	},
	{
		"timing advance", 0, 3,
		{ { 0, 100, TPU_EVENT_GP(0) }, { TPU_EVENT_TIMING_ADVANCE, 100, 0 }, { 0, 300, TPU_EVENT_GP(1) } },
		2, { { 50, 3 }, { 300, 0 } },
		{ 100, 400, 0 },
	},
};

static bool wait_counter_at_least(uint32_t value) {
	stopwatch_t start = stopwatch_get();

	while (TPU_COUNTER < value && stopwatch_elapsed_ms(start) < TPU_TIMEOUT_MS)
		test_watchdog_serve();

	return TPU_COUNTER >= value;
}

static void test_ram_widths(void) {
	test_category("RAM partitioning and widths");
	TPU_PARAM = 0;
	TPU_RFCON1 = TPU_RFCON1_RAMTYPE_1;
	TPU_RAM(511) = 0x55AA33CC;
	TPU_RAM(TPU_TIMER_RAM_BASE) = 0xA5C35A3C;
	TPU_RAM(1023) = 0x55AAAA55;
	test_eq_u32("last RF RAM word is 11 bit", 0x03CC, TPU_RAM(511));
	test_eq_u32("first Timer RAM word is 16 bit", 0x5A3C, TPU_RAM(TPU_TIMER_RAM_BASE));
	test_eq_u32("last Timer RAM word is 16 bit", 0xAA55, TPU_RAM(1023));

	TPU_RFCON1 = TPU_RFCON1_RAMTYPE_2;
	TPU_RAM(511) = 0x12345678;
	TPU_RAM(TPU_TIMER_RAM_BASE) = 0x89ABCDEF;
	test_eq_u32("Type 2 keeps RF RAM width", 0x0678, TPU_RAM(511));
	test_eq_u32("Type 2 keeps Timer RAM width", 0xCDEF, TPU_RAM(TPU_TIMER_RAM_BASE));
}

static bool wait_frame_end(void) {
	stopwatch_t start = stopwatch_get();
	uint32_t previous = TPU_COUNTER;

	while (stopwatch_elapsed_ms(start) < TPU_TIMEOUT_MS) {
		uint32_t current = TPU_COUNTER;
		if (current < previous)
			return true;
		previous = current;
		test_watchdog_serve();
	}

	return false;
}

static void configure_timer(void) {
	TPU_PARAM = 0;
	TPU_GSMCLK1 = 1 << TPU_GSMCLK1_K_SHIFT;
	TPU_GSMCLK2 = 32 << TPU_GSMCLK2_L_SHIFT;
	TPU_GSMCLK3 = TPU_GSMCLK3_LOAD | TPU_GSMCLK3_INIT;
	TPU_OVERFLOW = 999;
	TPU_OFFSET = 0;
	TPU_TGER = BIT(0);
}

static void write_event(uint32_t index, const struct timer_event *event) {
	uint32_t word = TPU_TIMER_RAM_BASE + index * TPU_EVENT_WORDS;

	TPU_RAM(word) = event->control;
	TPU_RAM(word + 1) = event->value;
	TPU_RAM(word + 2) = event->timer_bits;
}

static void start_events(uint32_t eapb, const struct timer_event *events, uint32_t count) {
	TPU_PARAM = 0;
	TPU_EAPB = eapb;
	TPU_EAPT = count * TPU_EVENT_WORDS;
	for (uint32_t i = 0; i < count; i++)
		write_event(i, &events[i]);
	for (uint32_t i = 0; i < TPU_GP_COUNT; i++)
		TPU_GP_SRC(i) = MOD_SRC_CLRR;
	TPU_PARAM = TPU_PARAM_TINI | TPU_PARAM_FDIS;
}

static void clear_timing_advance(void) {
	static const struct timer_event EVENTS[] = { { TPU_EVENT_TIMING_ADVANCE, 0, 0 }, { 0, 100, 0 } };

	start_events(0, EVENTS, ARRAY_SIZE(EVENTS));
	wait_counter_at_least(200);
	TPU_PARAM = 0;
}

static uint32_t wait_gp_tick(uint32_t index) {
	stopwatch_t start = stopwatch_get();

	while (stopwatch_elapsed_ms(start) < TPU_TIMEOUT_MS) {
		if (TPU_GP_SRC(index) & MOD_SRC_SRR)
			return TPU_COUNTER;
		test_watchdog_serve();
	}

	return 0;
}

static bool is_event_tick(uint32_t expected, uint32_t actual) {
	return actual >= expected && actual <= expected + TPU_EVENT_LATENCY_TICKS;
}

/* Results are collected without printing: one line takes longer than the gap between two events. */
static void run_event_case(const struct event_case *event_case) {
	uint32_t ceap[TPU_MAX_SAMPLES] = { 0 };
	uint32_t gp_ticks[TPU_GP_COUNT] = { 0 };
	uint32_t sample = 0;
	uint32_t counter = 0;

	start_events(event_case->eapb, event_case->events, event_case->event_count);
	stopwatch_t start = stopwatch_get();
	while (counter < 950 && stopwatch_elapsed_ms(start) < TPU_TIMEOUT_MS) {
		counter = TPU_COUNTER;
		if (sample < event_case->sample_count && counter >= event_case->samples[sample].tick)
			ceap[sample++] = TPU_CEAP;
		for (uint32_t i = 0; i < TPU_GP_COUNT; i++) {
			if (gp_ticks[i] == 0 && (TPU_GP_SRC(i) & MOD_SRC_SRR))
				gp_ticks[i] = TPU_COUNTER;
		}
		test_watchdog_serve();
	}
	TPU_PARAM = 0;

	printf("# %s\n", event_case->name);
	test_eq_u32("all pointer samples are taken", event_case->sample_count, sample);
	for (uint32_t i = 0; i < event_case->sample_count; i++) {
		printf("# CEAP at tick %u\n", event_case->samples[i].tick);
		test_eq_u32("CEAP points past the pending event", event_case->samples[i].ceap, ceap[i]);
	}
	for (uint32_t i = 0; i < TPU_GP_COUNT; i++) {
		uint32_t expected = event_case->gp_ticks[i];

		printf("# GP%u: expected tick %u, seen at %u\n", (unsigned int) i, (unsigned int) expected,
			(unsigned int) gp_ticks[i]);
		if (expected != 0) {
			test_check("event runs at its tick", is_event_tick(expected, gp_ticks[i]));
		} else {
			test_eq_u32("event does not run", 0, gp_ticks[i]);
		}
	}
}

static void test_event_table(void) {
	test_category("Timer event table");
	configure_timer();
	for (uint32_t i = 0; i < ARRAY_SIZE(EVENT_CASES); i++) {
		clear_timing_advance();
		run_event_case(&EVENT_CASES[i]);
	}
}

static void test_timing_advance_lifetime(void) {
	static const struct timer_event ADVANCE[] = { { TPU_EVENT_TIMING_ADVANCE, 50, 0 }, { 0, 100, 0 } };
	static const struct timer_event EVENTS[] = { { 0, 100, TPU_EVENT_GP(0) } };

	test_category("Timing advance lifetime");
	configure_timer();
	start_events(0, ADVANCE, ARRAY_SIZE(ADVANCE));
	wait_counter_at_least(200);
	start_events(0, EVENTS, ARRAY_SIZE(EVENTS));
	uint32_t kept = wait_gp_tick(0);
	clear_timing_advance();
	start_events(0, EVENTS, ARRAY_SIZE(EVENTS));
	uint32_t cleared = wait_gp_tick(0);
	TPU_PARAM = 0;

	printf("# event at tick 100: kept advance %u, cleared advance %u\n", (unsigned int) kept, (unsigned int) cleared);
	test_check("clearing TINI keeps the timing advance", is_event_tick(150, kept));
	test_check("a zero advance entry clears it", is_event_tick(100, cleared));
}

static void test_event_update(void) {
	static const struct timer_event EVENTS[] = {
		{ 0, 100, TPU_EVENT_GP(0) }, { 0, 300, TPU_EVENT_GP(1) }, { 0, 600, TPU_EVENT_GP(2) }
	};
	static const struct timer_event PENDING_UPDATE = { 0, 400, TPU_EVENT_GP(1) };
	static const struct timer_event QUEUED_UPDATE = { 0, 700, TPU_EVENT_GP(2) };

	test_category("Timer RAM update in a running frame");
	configure_timer();
	clear_timing_advance();
	start_events(0, EVENTS, ARRAY_SIZE(EVENTS));
	wait_counter_at_least(200);
	write_event(1, &PENDING_UPDATE);
	write_event(2, &QUEUED_UPDATE);
	uint32_t pending = wait_gp_tick(1);
	uint32_t queued = wait_gp_tick(2);
	bool is_next_frame = wait_frame_end();
	TPU_GP_SRC(1) = MOD_SRC_CLRR;
	uint32_t next_frame = wait_gp_tick(1);
	TPU_PARAM = 0;

	printf("# pending event at %u, queued event at %u, next frame at %u\n", (unsigned int) pending,
		(unsigned int) queued, (unsigned int) next_frame);
	test_check("the pending event keeps its old compare value", is_event_tick(300, pending));
	test_check("the queued event uses the new compare value", is_event_tick(700, queued));
	test_check("the next frame starts", is_next_frame);
	test_check("the next frame uses the updated event", is_event_tick(400, next_frame));
}

static void test_table_switch(void) {
	static const struct timer_event EVENTS[] = {
		{ 0, 100, 0 }, { 0, 300, 0 }, { 0, 100, 0 }, { 0, 300, 0 }
	};

	test_category("Timer event table switch");
	configure_timer();
	clear_timing_advance();
	start_events(0, EVENTS, 2);
	for (uint32_t i = 2; i < ARRAY_SIZE(EVENTS); i++)
		write_event(i, &EVENTS[i]);
	wait_counter_at_least(200);
	TPU_EAPB = 2 * TPU_EVENT_WORDS;
	TPU_EAPT = 4 * TPU_EVENT_WORDS;
	wait_counter_at_least(500);
	uint32_t current_frame = TPU_CEAP;
	bool is_next_frame = wait_frame_end();
	wait_counter_at_least(50);
	uint32_t next_frame = TPU_CEAP;
	TPU_PARAM = 0;

	test_eq_u32("the running frame keeps the old table", 3, current_frame);
	test_check("the next frame starts", is_next_frame);
	test_eq_u32("the next frame uses the new table", 9, next_frame);
}

int main(void) {
	test_start("TPU RAM test");
	TPU_CLC = 1 << MOD_CLC_RMC_SHIFT;
	test_module_id("module ID", 0xF021C000, TPU_ID);
	test_module_clock("module clock is enabled", TPU_CLC);
	test_ram_widths();
	test_event_table();
	test_timing_advance_lifetime();
	test_event_update();
	test_table_switch();

	return test_finish();
}
