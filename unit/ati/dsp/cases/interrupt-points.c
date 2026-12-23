#include <pmb887x.h>
#include <string.h>

#include "ati/dsp/cases/case-runner.h"
#include "test.h"

#include "ati/dsp/cases/interrupt-points-cases.inc"

#define BOUNDARY_LIMIT 128U
#define TIMER_CYCLES_LIMIT 800U
/* Shorter than one instruction of uncached code. */
#define TIMER_CYCLES_STEP 5U
/* All runs share the data of one slot, so the data words are not compared. */
#define COMPARED_BYTES (DSP_CASE_DATA_WORD * 4U)

enum stop_event {
	STOP_BOUNDARY,
	STOP_TIMER,
};

struct interrupt_search {
	size_t boundary_count;
	/* Boundary of the last interrupt. */
	size_t boundary;
	uint32_t interrupts;
	uint32_t points;
	uint32_t wrong_boundaries;
};

static struct dsp_case program;
static struct dsp_case resumed[DSP_CASES_PER_SHARD];
static uint32_t boundaries[BOUNDARY_LIMIT][DSP_CASE_WORDS];
static uint32_t final_state[DSP_CASE_WORDS];
static uint32_t results[DSP_CASES_PER_SHARD][DSP_CASE_WORDS];

/* Words that show how the program was stopped, not what it computed. */
static void state_mask_event(uint32_t *words, enum stop_event event) {
	words[DSP_CASE_WORD(DSP_STATE_PC)] = words[DSP_CASE_WORD(event == STOP_TIMER ? DSP_STATE_EPC1 : DSP_STATE_EPC3)];
	words[DSP_CASE_WORD(DSP_STATE_EPC1)] = 0;
	words[DSP_CASE_WORD(DSP_STATE_EPC3)] = 0;
	words[DSP_CASE_WORD(DSP_STATE_EPS3)] = 0;
	words[DSP_CASE_WORD(DSP_STATE_PS)] &= ~(DSP_PS_EXCM | DSP_PS_INTLEVEL);
	words[DSP_CASE_WORD(DSP_STATE_EXCCAUSE)] = 0;
	words[DSP_CASE_WORD(DSP_STATE_INTENABLE)] = 0;
	words[DSP_CASE_WORD(DSP_STATE_ICOUNT)] = 0;
	words[DSP_CASE_WORD(DSP_STATE_ICOUNTLEVEL)] = 0;
	words[DSP_CASE_WORD(DSP_STATE_DEBUGCAUSE)] = 0;
	words[DSP_CASE_WORD(DSP_STATE_TIMER)] = 0;
}

static bool batch_run(const struct dsp_core *core, const char *name, size_t count) {
	size_t stopped = 0;
	return test_check_invariant(name, case_run(core, count, &stopped));
}

/* ICOUNT stops the program before each of its instructions; returns their number. */
static size_t boundaries_read(const struct dsp_core *core) {
	for (size_t first = 0; first < BOUNDARY_LIMIT; first += DSP_CASES_PER_SHARD) {
		struct dsp_case test = program;
		test.words[DSP_CASE_WORD(DSP_STATE_ICOUNTLEVEL)] = 1;
		for (size_t slot = 0; slot < DSP_CASES_PER_SHARD; slot++) {
			test.words[DSP_CASE_WORD(DSP_STATE_ICOUNT)] = -(first + slot) - 1;
			case_write(core, slot, &test);
		}
		if (!batch_run(core, "the program stops at ICOUNT", DSP_CASES_PER_SHARD))
			return 0;
		for (size_t slot = 0; slot < DSP_CASES_PER_SHARD; slot++) {
			uint32_t *words = boundaries[first + slot];
			case_read_result(core, slot, &program, words);
			if (words[DSP_CASE_WORD(DSP_STATE_PC)] != DSP_STATE_DEBUG)
				return first + slot;
			state_mask_event(words, STOP_BOUNDARY);
		}
	}
	return 0;
}

/* Boundaries never go back while the timer grows. */
static bool boundary_find(const uint32_t *words, size_t count, size_t *boundary) {
	for (size_t i = *boundary; i < count; i++) {
		if (memcmp(words, boundaries[i], COMPARED_BYTES) == 0) {
			*boundary = i;
			return true;
		}
	}
	return false;
}

static void resumed_prepare(size_t slot) {
	struct dsp_case *test = &resumed[slot];
	*test = program;
	memcpy(test->words, results[slot], sizeof(test->words));
	test->words[DSP_CASE_WORD(DSP_STATE_PC)] = results[slot][DSP_CASE_WORD(DSP_STATE_EPC1)];
	test->words[DSP_CASE_WORD(DSP_STATE_PS)] &= ~DSP_PS_EXCM;
	test->words[DSP_CASE_WORD(DSP_STATE_EPC1)] = program.words[DSP_CASE_WORD(DSP_STATE_EPC1)];
	test->words[DSP_CASE_WORD(DSP_STATE_EXCCAUSE)] = program.words[DSP_CASE_WORD(DSP_STATE_EXCCAUSE)];
	test->words[DSP_CASE_WORD(DSP_STATE_INTENABLE)] = 0;
	test->words[DSP_CASE_WORD(DSP_STATE_TIMER)] = 0;
}

static bool timer_run(const struct dsp_core *core, const char *name, uint32_t first_cycles) {
	struct dsp_case test = program;
	test.words[DSP_CASE_WORD(DSP_STATE_INTENABLE)] = DSP_INTERRUPT_TIMER0;
	for (size_t slot = 0; slot < DSP_CASES_PER_SHARD; slot++) {
		test.words[DSP_CASE_WORD(DSP_STATE_TIMER)] = first_cycles + slot * TIMER_CYCLES_STEP;
		case_write(core, slot, &test);
	}
	return batch_run(core, name, DSP_CASES_PER_SHARD);
}

static void interrupt_check(const uint32_t *words, uint32_t cycles, const char *name, struct interrupt_search *search) {
	uint32_t masked[DSP_CASE_WORDS];
	memcpy(masked, words, sizeof(masked));
	state_mask_event(masked, STOP_TIMER);
	size_t previous = search->boundary;
	if (!boundary_find(masked, search->boundary_count, &search->boundary)) {
		if (search->wrong_boundaries++ == 0) {
			printf("# %s: no boundary for %lu cycles, EPC1 %08lX\n", name, cycles,
				words[DSP_CASE_WORD(DSP_STATE_EPC1)]);
		}
		return;
	}
	if (search->points == 0 || search->boundary != previous)
		search->points++;
}

/* Prepares the rest of every interrupted program; returns their number. */
static size_t interrupts_read(
	const struct dsp_core *core,
	const char *name,
	uint32_t first_cycles,
	struct interrupt_search *search
) {
	size_t interrupted = 0;
	for (size_t slot = 0; slot < DSP_CASES_PER_SHARD; slot++) {
		uint32_t *words = results[interrupted];
		case_read_result(core, slot, &program, words);
		if (words[DSP_CASE_WORD(DSP_STATE_EXCCAUSE)] != DSP_CAUSE_LEVEL1_INTERRUPT)
			continue;
		interrupt_check(words, first_cycles + slot * TIMER_CYCLES_STEP, name, search);
		resumed_prepare(interrupted++);
	}
	search->interrupts += interrupted;
	return interrupted;
}

static bool resumed_run(const struct dsp_core *core, const char *name, size_t count, uint32_t *wrong_results) {
	for (size_t slot = 0; slot < count; slot++)
		case_write(core, slot, &resumed[slot]);
	if (!batch_run(core, name, count))
		return false;
	for (size_t slot = 0; slot < count; slot++) {
		uint32_t words[DSP_CASE_WORDS];
		case_read_result(core, slot, &resumed[slot], words);
		words[DSP_CASE_WORD(DSP_STATE_TIMER)] = final_state[DSP_CASE_WORD(DSP_STATE_TIMER)];
		*wrong_results += memcmp(words, final_state, COMPARED_BYTES) != 0;
	}
	return true;
}

static void test_program(const struct dsp_core *core, const char *name) {
	struct interrupt_search search = { .boundary_count = boundaries_read(core) };
	if (!test_check_invariant(name, search.boundary_count != 0))
		return;
	case_write(core, 0, &program);
	if (!batch_run(core, name, 1))
		return;
	case_read_result(core, 0, &program, final_state);

	uint32_t wrong_results = 0;
	for (uint32_t cycles = 1; cycles < TIMER_CYCLES_LIMIT; cycles += DSP_CASES_PER_SHARD * TIMER_CYCLES_STEP) {
		if (!timer_run(core, name, cycles))
			return;
		size_t interrupted = interrupts_read(core, name, cycles, &search);
		if (interrupted == 0)
			break;
		if (!resumed_run(core, name, interrupted, &wrong_results))
			return;
		test_watchdog_reset();
	}
	printf("# %s: %u instructions, %lu interrupts at %lu points\n", name, (unsigned int) search.boundary_count,
		search.interrupts, search.points);
	test_check_invariant("the timer reaches the program", search.points > search.boundary_count / 4);
	test_eq_u32(name, 0, search.wrong_boundaries);
	test_eq_u32("resumed programs give the same result", 0, wrong_results);
}

int main(void) {
	test_start("ATI media DSP interrupts at instruction boundaries");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	for (size_t i = 0; i < ARRAY_SIZE(DSP_CORES); i++) {
		const struct dsp_core *core = &DSP_CORES[i];
		const uint8_t *input = DSP_CASE_INPUTS;
		test_category(core->name);
		if (!test_check("the monitor starts", case_monitor_start(core)))
			continue;
		for (size_t number = 0; number < DSP_CASE_COUNT; number++) {
			input = case_read_input(input, DSP_CASE_BASE, &program);
			test_program(core, DSP_CASE_NAMES[number]);
		}
		dsp_reset_assert(core);
	}
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
