#include <pmb887x.h>
#include <printf.h>
#include <stopwatch.h>
#include <string.h>

#include "cpu/jazelle-patterns.h"
#include "cpu/jazelle-unit.h"
#include "cpu/mmu.h"
#include "test.h"

#define CODE_BYTES 2048
#define CODE_PADDING 32
#define CACHE_LINE_WORDS 8
#define RUNS 16

static uint8_t code[CODE_BYTES + CODE_PADDING] __attribute__((aligned(CODE_PADDING)));

static void line_allocate(const uint32_t *words, uint32_t count) {
	for (uint32_t i = 0; i < count; i += CACHE_LINE_WORDS)
		(void) ((const volatile uint32_t *) words)[i];
}

static uint32_t run_ns(void) {
	uint32_t total = 0;

	for (uint32_t run = 0; run <= RUNS; run++) {
		jazelle_pattern_prepare();
		jazelle.context.r[14] = (uint32_t) code;
		line_allocate(jazelle.stack, JAZELLE_WORDS);
		line_allocate(jazelle.locals, JAZELLE_WORDS);
		line_allocate(jazelle.pool, JAZELLE_WORDS);
		line_allocate(jazelle.objects[0], JAZELLE_OBJECTS * JAZELLE_OBJECT_WORDS);
		if (run == 0) {
			jazelle_run();
			continue;
		}
		bool irq_was_disabled = cpu_enable_irq(false);
		stopwatch_t start = stopwatch_get();
		jazelle_run_cached();
		total += stopwatch_elapsed_ns(start);
		cpu_enable_irq(!irq_was_disabled);
	}
	test_watchdog_serve();
	return total / RUNS;
}

static uint32_t pattern_mcycles(const struct jazelle_pattern *pattern) {
	uint32_t repeats = CODE_BYTES / pattern->size;

	memset(code, JAZELLE_STOP, sizeof(code));
	uint32_t empty = run_ns();
	jazelle_pattern_repeat(pattern, code, repeats);
	uint32_t full = run_ns();
	test_eq_u32("The whole code runs", (uint32_t) code + repeats * pattern->size, jazelle.context.r[14]);
	return (uint32_t) ((uint64_t) (full - empty) * (cpu_get_freq() / 1000) / 1000 / repeats);
}

int main(void) {
	test_start("Jazelle cycles");
	cpu_mmu_enable(true);
	jazelle_patterns_configure();
	for (size_t i = 0; i < JAZELLE_PATTERNS_COUNT; i++) {
		const struct jazelle_pattern *pattern = &JAZELLE_PATTERNS[i];
		uint32_t mcycles = pattern_mcycles(pattern);
		uint32_t tolerance = pattern->mcycles / 40 + 30;

		printf("# %s: %u mcycles, expected %u\n", pattern->name, (unsigned int) mcycles,
			(unsigned int) pattern->mcycles);
		test_check(pattern->name, test_u32_in_interval(mcycles, pattern->mcycles - tolerance,
			pattern->mcycles + tolerance));
	}
	return test_finish();
}
