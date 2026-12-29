#include <pmb887x.h>
#include <printf.h>
#include <string.h>

#include "cpu/interrupt-timer.h"
#include "cpu/jazelle-patterns.h"
#include "cpu/jazelle-unit.h"
#include "cpu/mmu.h"
#include "test.h"

#define RUNS 600
#define STACK_WORDS 3
#define RESULT_WORDS 32
#define MINIMUM_POSITIONS 12
#define FIRST_DELAY_TICKS 100
#define PATTERN_RUNS 8000
#define PATTERN_DELAYS 64
#define PATTERN_PHASES 8
#define NOP 0x00
#define PATTERN_HITS 2
#define ENDLESS_STACK_WORDS 8192
#define ENDLESS_TICKS 40
#define PATTERN_CODE_BYTES 120

/* Straight code of loads, stores, arithmetic and stack operations; every prefix is a valid program. */
static const uint8_t CODE[] = {
	0x1B, 0x06, 0x60, 0x3C, 0x1E, 0x5C, 0x61, 0x40, 0x10, 0x7F, 0x59, 0x68, 0x11, 0x12, 0x34, 0x5F,
	0x64, 0x84, 0x03, 0x05, 0x1D, 0x82, 0x85, 0x04, 0x57, 0x57, 0x58, 0x1C, 0x15, 0x05, 0x5A, 0x80,
	0x3E, 0x91, 0x92, 0x74, 0x20, 0x69, 0x88, 0x60, 0x1B, 0x1C, 0x5B, 0x7E, 0x64, 0x05, 0x78, 0x43,
};
static const uint32_t STACK[STACK_WORDS] = { 0x11111111, 0x22222222, 0x33333333 };

static const struct interrupt {
	const char *name;
	enum cpu_exit exit;
	uint32_t cpsr;
} INTERRUPTS[] = {
	{ "IRQ, System mode", CPU_EXIT_IRQ, CPU_MODE_SYSTEM | CPU_FIQ_MASKED },
	{ "IRQ, User mode", CPU_EXIT_IRQ, CPU_MODE_USER | CPU_FIQ_MASKED },
	{ "FIQ, System mode", CPU_EXIT_FIQ, CPU_MODE_SYSTEM | CPU_IRQ_MASKED },
};

struct result {
	uint32_t count;
	uint32_t stack[RESULT_WORDS];
	uint32_t locals[8];
};

static struct result prefixes[sizeof(CODE) + 1];

static void result_capture(struct result *result) {
	result->count = jazelle_stack_count();
	for (uint32_t i = 0; i < result->count && i < RESULT_WORDS; i++)
		result->stack[i] = jazelle_stack_get(i);
	for (uint32_t i = 0; i < ARRAY_SIZE(result->locals); i++)
		result->locals[i] = jazelle.locals[i];
}

static uint32_t bytecode_size(uint8_t opcode) {
	switch (opcode) {
		case 0x10:
		case 0x15:
			return 2;
		case 0x11:
		case 0x84:
			return 3;
	}
	return 1;
}

static bool result_matches(const struct result *expected) {
	struct result actual;

	result_capture(&actual);
	if (actual.count != expected->count)
		return false;
	for (uint32_t i = 0; i < actual.count; i++) {
		if (actual.stack[i] != expected->stack[i])
			return false;
	}
	for (uint32_t i = 0; i < ARRAY_SIZE(actual.locals); i++) {
		if (actual.locals[i] != expected->locals[i])
			return false;
	}
	return true;
}

/* An interrupted long store may have written one of its words. */
static bool state_is_restartable(uint32_t position) {
	const struct result *before = &prefixes[position];
	const struct result *after = position < sizeof(CODE) ? &prefixes[position + bytecode_size(CODE[position])] : before;
	struct result actual;

	result_capture(&actual);
	if (actual.count != before->count)
		return false;
	for (uint32_t i = 0; i < actual.count; i++) {
		if (actual.stack[i] != before->stack[i])
			return false;
	}
	for (uint32_t i = 0; i < ARRAY_SIZE(actual.locals); i++) {
		if (actual.locals[i] != before->locals[i] && actual.locals[i] != after->locals[i])
			return false;
	}
	return true;
}

static void prepare(size_t size) {
	jazelle_prepare(CODE, size);
	jazelle_stack_set(STACK, STACK_WORDS, STACK_WORDS, 1);
}

static void test_interrupts(const struct interrupt *interrupt) {
	uint32_t hits[sizeof(CODE) + 1] = { 0 };
	uint32_t interrupted = 0;
	uint32_t positions = 0;
	bool state_is_saved = true;
	bool prefix_matches = true;
	bool results_match = true;

	test_category(interrupt->name);
	interrupt_timer_route(interrupt->exit);
	for (uint32_t run = 0; run < RUNS; run++) {
		prepare(sizeof(CODE));
		jazelle.context.cpsr = interrupt->cpsr;
		interrupt_timer_start(FIRST_DELAY_TICKS + run / 2);
		test_spin(run % 13);
		jazelle_run();
		interrupt_timer_stop();
		bool is_interrupted = jazelle.context.exit == interrupt->exit;
		if (is_interrupted)
			interrupt_timer_acknowledge(interrupt->exit);
		if (is_interrupted && (jazelle.context.cpsr & CPU_STATE_JAZELLE)) {
			uint32_t position = jazelle.context.r[15] - (uint32_t) jazelle.code;

			interrupted++;
			if (position > sizeof(CODE)) {
				state_is_saved = false;
				continue;
			}
			positions += hits[position]++ == 0;
			prefix_matches &= state_is_restartable(position);
			jazelle.context.cpsr |= CPU_INTERRUPTS_MASKED;
			jazelle_resume();
			results_match &= jazelle_exit() == JAZELLE_HANDLER(JAZELLE_STOP);
			results_match &= jazelle_pc() == sizeof(CODE);
			results_match &= result_matches(&prefixes[sizeof(CODE)]);
		}
		test_watchdog_reset();
	}
	printf("# %u interrupts at %u positions:", (unsigned int) interrupted, (unsigned int) positions);
	for (uint32_t i = 0; i <= sizeof(CODE); i++) {
		if (hits[i])
			printf(" %u:%u", (unsigned int) i, (unsigned int) hits[i]);
	}
	printf("\n");
	test_check("Interrupts hit many bytecodes", positions >= MINIMUM_POSITIONS);
	test_check("LR is a bytecode address + 4", state_is_saved);
	test_check("The interrupted bytecode can start again", prefix_matches);
	test_check("The resumed code completes with the same result", results_match);
}

static void pattern_prepare(const struct jazelle_pattern *pattern, uint32_t phase) {
	jazelle_pattern_prepare();
	memset(jazelle.code, NOP, phase);
	jazelle_pattern_repeat(pattern, jazelle.code + phase, PATTERN_CODE_BYTES / pattern->size);
}

static uint32_t entry_delay_find(void) {
	uint32_t ticks = FIRST_DELAY_TICKS;

	do {
		pattern_prepare(&JAZELLE_PATTERNS[0], 0);
		jazelle.context.cpsr = CPU_MODE_SYSTEM | CPU_FIQ_MASKED;
		interrupt_timer_start(++ticks);
		jazelle_run();
		interrupt_timer_stop();
		if (jazelle.context.exit == CPU_EXIT_IRQ)
			interrupt_timer_acknowledge(CPU_EXIT_IRQ);
	} while (jazelle.context.exit == CPU_EXIT_IRQ && !(jazelle.context.cpsr & CPU_STATE_JAZELLE));
	return ticks;
}

/* A return to Jazelle state loads r4 from local 0, which a long store to local 0 does not do. */
static bool machine_matches(const struct jazelle_machine *expected) {
	const uint32_t *registers = jazelle.context.r;
	const uint32_t *expected_registers = expected->context.r;

	if (memcmp(&jazelle, expected, offsetof(struct jazelle_machine, context)) != 0)
		return false;
	for (uint32_t i = 0; i < 16; i++) {
		bool is_reloaded = i == 4 && registers[i] == jazelle.locals[0];

		if (registers[i] != expected_registers[i] && !is_reloaded)
			return false;
	}
	return true;
}

/*
 * The leading nops move the code by single cycles.
 * Every named opcode is interrupted itself; the registers and memory match a run without interrupts.
 */
static void test_patterns(void) {
	static struct jazelle_machine expected[PATTERN_PHASES];

	test_category("IRQ in every hardware bytecode");
	cpu_mmu_enable(true);
	jazelle_patterns_configure();
	interrupt_timer_route(CPU_EXIT_IRQ);
	uint32_t entry_delay = entry_delay_find();

	for (size_t i = 0; i < JAZELLE_PATTERNS_COUNT; i++) {
		const struct jazelle_pattern *pattern = &JAZELLE_PATTERNS[i];
		uint32_t hits = 0;
		bool results_match = true;

		for (uint32_t phase = 0; phase < PATTERN_PHASES; phase++) {
			pattern_prepare(pattern, phase);
			jazelle_run();
			expected[phase] = jazelle;
		}
		for (uint32_t run = 0; run < PATTERN_RUNS && hits < PATTERN_HITS; run++) {
			uint32_t phase = run / PATTERN_DELAYS % PATTERN_PHASES;

			pattern_prepare(pattern, phase);
			jazelle.context.cpsr = CPU_MODE_SYSTEM | CPU_FIQ_MASKED;
			interrupt_timer_start(entry_delay + run % PATTERN_DELAYS);
			jazelle_run();
			interrupt_timer_stop();
			test_watchdog_serve();
			if (jazelle.context.exit != CPU_EXIT_IRQ)
				continue;
			interrupt_timer_acknowledge(CPU_EXIT_IRQ);
			if (!(jazelle.context.cpsr & CPU_STATE_JAZELLE))
				continue;
			uint32_t position = jazelle.context.r[15] - (uint32_t) jazelle.code - phase;
			hits += position < PATTERN_CODE_BYTES && position % pattern->size == pattern->opcode_offset;
			jazelle.context.cpsr |= CPU_INTERRUPTS_MASKED;
			jazelle_resume();
			results_match &= machine_matches(&expected[phase]);
		}
		if (hits < PATTERN_HITS || !results_match)
			printf("# %s: interrupted %u times\n", pattern->name, (unsigned int) hits);
		test_check(pattern->name, hits == PATTERN_HITS && results_match);
	}
}

static void test_endless_branches(void) {
	static const uint8_t GOTO[] = { 0xA7, 0, 0 };
	static const uint8_t JSR[] = { 0xA8, 0, 0 };
	static uint32_t return_addresses[ENDLESS_STACK_WORDS];

	test_category("Branches to themselves");
	jazelle_configure(JAZELLE_DEFAULT, JAZELLE_ARRAY_LAYOUT);
	interrupt_timer_route(CPU_EXIT_IRQ);
	uint32_t delay = entry_delay_find() + ENDLESS_TICKS;
	for (uint32_t is_jsr = 0; is_jsr < 2; is_jsr++) {
		jazelle_prepare(is_jsr ? JSR : GOTO, sizeof(GOTO));
		jazelle.context.r[6] = (uint32_t) return_addresses;
		jazelle.context.cpsr = CPU_MODE_SYSTEM | CPU_FIQ_MASKED;
		interrupt_timer_start(delay);
		jazelle_run();
		interrupt_timer_stop();
		test_eq_u32("IRQ", CPU_EXIT_IRQ, jazelle.context.exit);
		interrupt_timer_acknowledge(CPU_EXIT_IRQ);
		test_eq_u32("LR is the branch + 4", (uint32_t) jazelle.code, jazelle.context.r[15]);

		uint32_t spilled = (jazelle.context.r[6] - (uint32_t) return_addresses) / 4;
		printf("# %s: %u words in memory\n", is_jsr ? "jsr" : "goto", (unsigned int) spilled);
		if (!is_jsr) {
			test_eq_u32("goto pushes nothing", 0, spilled + jazelle_cached_count());
			continue;
		}
		bool addresses_match = spilled > 0;
		for (uint32_t i = 0; i < spilled; i++)
			addresses_match &= return_addresses[i] == (uint32_t) jazelle.code + sizeof(JSR);
		test_check("jsr pushes a return address every time", addresses_match);
	}
}

int main(void) {
	uint32_t saved_vic = VIC_CON(VIC_CAPCOM0_T0_IRQ);

	test_start("Jazelle interrupts");
	jazelle_configure(JAZELLE_DEFAULT, JAZELLE_ARRAY_LAYOUT);
	bool irq_was_disabled = cpu_enable_irq(false);
	for (size_t size = 0; size <= sizeof(CODE); size++) {
		prepare(size);
		jazelle_run();
		result_capture(&prefixes[size]);
	}
	for (size_t i = 0; i < ARRAY_SIZE(INTERRUPTS); i++)
		test_interrupts(&INTERRUPTS[i]);
	test_patterns();
	test_endless_branches();
	VIC_CON(VIC_CAPCOM0_T0_IRQ) = saved_vic;
	cpu_enable_irq(!irq_was_disabled);
	return test_finish();
}
