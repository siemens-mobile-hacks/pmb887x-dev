#include <pmb887x.h>

#include "cgu/clock.h"
#include "ebu-clock.h"
#include "memory.h"
#include "mmu.h"
#include "sdram.h"
#include "temperature.h"
#include "test.h"
#include "timings.h"

#define REMEASURE_SECONDS 300
#define REPORT_SECONDS 30

#define PROBE_REPEATS 2
/* tRAS is not probed: on hardware it changes nothing, a line access keeps the row open longer than its maximum. */
#define PROBED_TIMING_COUNT TIMING_RAS
#define GUARD_PERCENT 30

#define BURSTS_PER_LINE 2
#define WORDS_PER_BURST 4

/* The data sheet guarantees 64 ms. The long pause makes the weakest cells fail to show how they are restored. */
#define REQUIRED_PAUSE_MS 1024
#define COMPARED_PAUSE_MS 8192
#define COMPARED_ROUNDS 2

/* The probed timing stays at a fixed number of clocks while the clock speeds up from the slowest divider. */
struct probe {
	uint32_t clocks;
	uint32_t slowest_divider;
	void (*run)(struct memory_errors *errors);
};

struct soak {
	struct timings timings;
	uint32_t passes;
	uint32_t backoffs;
	uint32_t stable_ms;
};

static struct sdram sdram;

static void sdram_set_clock(uint32_t divider) {
	mmu_flush_dcache();
	ebu_clock_set_divider(divider);
	sdram.hz = cpu_get_ebu_freq();
}

static void print_error(const char *test, const struct memory_errors *errors) {
	printf("#   %s: %lu bad words, first at %08lX: expected %08lX, flipped %08lX\n",
		test, errors->count, errors->address, errors->expected, errors->expected ^ errors->actual);
}

static void print_timings(const struct timings *timings) {
	for (enum timing timing = 0; timing < TIMING_COUNT; timing++)
		printf(" %s %lu", TIMING_RANGES[timing].name, timings->clocks[timing]);
}

static void stripes_run(struct memory_errors *errors) {
	for (uint32_t polarity = 0; polarity < 2 && errors->count == 0; polarity++) {
		memory_write_stripes(sdram.bytes, sdram.page_bytes, polarity != 0);
		for (uint32_t burst = 0; burst < BURSTS_PER_LINE; burst++)
			memory_verify_stripes(sdram.bytes, sdram.page_bytes, polarity != 0, burst * WORDS_PER_BURST, errors);
	}
}

/* Copying keeps a request pending all the time, so some of them follow a refresh at the shortest distance. */
static void frequent_refresh_run(struct memory_errors *errors) {
	sdram_set_refresh(&sdram, REFRESH_FREQUENT);
	memory_test_row_conflicts(sdram.bytes, sdram.bank_bytes, errors);
	sdram_set_refresh(&sdram, REFRESH_NORMAL);
}

/* Every probe starts above the data sheet value: 27 ns for tRCD and tRP, 80 ns for tRFC. */
static const struct probe PROBES[PROBED_TIMING_COUNT] = {
	[TIMING_CL] = { 2, 18, stripes_run },
	[TIMING_RCD] = { 2, 18, stripes_run },
	[TIMING_RP] = { 2, 18, stripes_run },
	[TIMING_RFC] = { 6, 18, frequent_refresh_run },
};

static bool probe_passes(
	const struct timings *timings,
	uint32_t divider,
	void (*run)(struct memory_errors *errors),
	struct memory_errors *errors
) {
	sdram_set_clock(divider);
	printf("# %lu MHz:", sdram.hz / 1000000);
	print_timings(timings);
	sdram_set_timings(&sdram, timings);
	for (uint32_t i = 0; i < PROBE_REPEATS && errors->count == 0; i++)
		run(errors);
	printf(" %s\n", errors->count == 0 ? "ok" : "FAIL");
	return errors->count == 0;
}

/* The fastest clock at which nothing but the probed timing can fail. */
static uint32_t find_fastest_divider(void) {
	uint32_t divider = EBU_CLOCK_FASTEST_DIVIDER;
	while (divider <= EBU_CLOCK_PLL_DIVIDER) {
		struct memory_errors errors = { 0 };
		if (
			probe_passes(&SLOWEST_TIMINGS, divider, stripes_run, &errors) &&
			probe_passes(&SLOWEST_TIMINGS, divider, frequent_refresh_run, &errors)
		) {
			break;
		}
		divider++;
	}
	return divider;
}

/*
 * Returns the shortest interval above the longest failing one, in clocks of the phase parent.
 * The search goes down from the slow side: on a C81 refreshes fail at 56-67 ns, pass at 38-53 ns and fail again.
 */
static uint32_t find_threshold(enum timing timing, uint32_t fastest_divider) {
	const struct probe *probe = &PROBES[timing];
	struct timings timings = SLOWEST_TIMINGS;
	timings.clocks[timing] = probe->clocks;

	struct memory_errors errors = { 0 };
	uint32_t divider = probe->slowest_divider;
	while (divider >= fastest_divider && probe_passes(&timings, divider, probe->run, &errors))
		divider--;

	uint32_t threshold = (divider + 1) * probe->clocks;
	uint32_t ps = threshold * 1000000 / EBU_CLOCK_PARENT_MHZ;
	const char *relation = "=";
	if (errors.count == 0)
		relation = "<=";
	if (divider == probe->slowest_divider) {
		relation = ">=";
		test_check("the slowest probed interval passes", false);
	}
	printf("# threshold %s %s %lu.%lu ns\n", TIMING_RANGES[timing].name, relation, ps / 1000, ps % 1000 / 100);
	if (errors.count != 0)
		print_error("one step faster", &errors);
	return threshold;
}

static uint32_t threshold_to_clocks(enum timing timing, uint32_t threshold) {
	uint32_t scaled = threshold * (100 + GUARD_PERCENT);
	uint32_t scale = EBU_CLOCK_PLL_DIVIDER * 100;
	uint32_t clocks = (scaled + scale - 1) / scale;
	return MIN(MAX(clocks, TIMING_RANGES[timing].min), TIMING_RANGES[timing].max);
}

/* Raises the timings that the measured thresholds with the guard band do not fit into. */
static bool timings_raise_to_thresholds(struct timings *timings, uint32_t fastest_divider) {
	bool is_raised = false;
	for (enum timing timing = 0; timing < PROBED_TIMING_COUNT; timing++) {
		uint32_t clocks = threshold_to_clocks(timing, find_threshold(timing, fastest_divider));
		if (clocks > timings->clocks[timing]) {
			timings->clocks[timing] = clocks;
			is_raised = true;
		}
	}
	temperature_print();
	return is_raised;
}

static uint32_t count_lost_words(const struct timings *timings, uint32_t pause_ms) {
	sdram_set_timings(&sdram, timings);
	struct memory_errors errors = { 0 };
	for (uint32_t polarity = 0; polarity < 2; polarity++) {
		memory_write_stripes(sdram.bytes, sdram.page_bytes, polarity != 0);
		sdram_set_refresh(&sdram, REFRESH_OFF);
		stopwatch_t start = stopwatch_get();
		while (stopwatch_elapsed_ms(start) < pause_ms)
			test_watchdog_reset();
		sdram_set_refresh(&sdram, REFRESH_NORMAL);
		memory_verify_stripes(sdram.bytes, sdram.page_bytes, polarity != 0, 0, &errors);
	}
	return errors.count;
}

/* Cells that were not restored completely lose their data earlier than cells written with the slowest timings. */
static void retention_run(const struct timings *tuned) {
	test_check("tuned timings keep the data without refresh", count_lost_words(tuned, REQUIRED_PAUSE_MS) == 0);
	for (uint32_t round = 0; round < COMPARED_ROUNDS; round++) {
		uint32_t slowest_lost = count_lost_words(&SLOWEST_TIMINGS, COMPARED_PAUSE_MS);
		uint32_t tuned_lost = count_lost_words(tuned, COMPARED_PAUSE_MS);
		printf("# %u ms without refresh: slowest timings lose %lu words, tuned %lu\n",
			COMPARED_PAUSE_MS, slowest_lost, tuned_lost);
	}
}

static void soak_restart(struct soak *soak) {
	sdram_set_clock(EBU_CLOCK_PLL_DIVIDER);
	sdram_set_timings(&sdram, &soak->timings);
	soak->passes = 0;
	soak->stable_ms = 0;
	printf("# soak with");
	print_timings(&soak->timings);
	printf("\n");
}

static void timing_back_off(struct timings *timings, enum timing timing) {
	timings->clocks[timing] = MIN(timings->clocks[timing] + 1, TIMING_RANGES[timing].max);
}

static void soak_pass(struct soak *soak) {
	stopwatch_t start = stopwatch_get();
	struct memory_errors errors = { 0 };
	stripes_run(&errors);
	if (errors.count == 0)
		memory_test_patterns(sdram.bytes, &errors);
	if (errors.count != 0) {
		print_error("normal refresh", &errors);
		timing_back_off(&soak->timings, TIMING_RCD);
		timing_back_off(&soak->timings, TIMING_RP);
	} else {
		frequent_refresh_run(&errors);
		if (errors.count != 0) {
			print_error("frequent refresh", &errors);
			timing_back_off(&soak->timings, TIMING_RFC);
		}
	}

	if (errors.count == 0) {
		soak->passes++;
		soak->stable_ms += stopwatch_elapsed_ms(start);
		return;
	}
	soak->backoffs++;
	printf("# unstable after %lu passes, %lu s\n", soak->passes, soak->stable_ms / 1000);
	soak_restart(soak);
}

static void soak_run(struct soak *soak, uint32_t fastest_divider) {
	stopwatch_t start = stopwatch_get();
	stopwatch_t last_measurement = start;
	stopwatch_t last_report = start;
	soak_restart(soak);
	while (stopwatch_elapsed_s(start) < SOAK_SECONDS) {
		soak_pass(soak);
		if (stopwatch_elapsed_s(last_report) >= REPORT_SECONDS) {
			printf("# %lu s: stable for %lu s, %lu passes, %lu back-offs\n", stopwatch_elapsed_s(start),
				soak->stable_ms / 1000, soak->passes, soak->backoffs);
			last_report = stopwatch_get();
		}
		if (stopwatch_elapsed_s(last_measurement) >= REMEASURE_SECONDS) {
			if (timings_raise_to_thresholds(&soak->timings, fastest_divider)) {
				soak->backoffs++;
				soak_restart(soak);
			} else {
				sdram_set_clock(EBU_CLOCK_PLL_DIVIDER);
				sdram_set_timings(&sdram, &soak->timings);
			}
			last_measurement = stopwatch_get();
		}
	}
}

int main(void) {
	test_start("SDRAM timing tuner");
	sdram_init();
	if (!test_check("SDRAM found", sdram_read_geometry(&sdram)))
		return test_finish();

	cgu_pll_enable();
	cgu_ahb_select(CGU_AHB_PLL);
	ebu_clock_select_pll();
	cgu_phases_enable(CGU_PHASE1);
	EBU_CON = 0;
	stopwatch_update();
	memory_map_init();
	temperature_init();

	test_category("Thresholds");
	uint32_t fastest_divider = find_fastest_divider();
	if (!test_check("slowest timings pass at the target clock", fastest_divider <= EBU_CLOCK_PLL_DIVIDER))
		return test_finish();
	printf("# SDRAM %lu MB, slowest timings pass at %lu MHz\n",
		(uint32_t) (sdram.bytes >> 20), EBU_CLOCK_PARENT_MHZ / fastest_divider);
	struct soak soak = { .timings = { { 2, 2, 2, 2, TIMING_RANGES[TIMING_RAS].max } } };
	timings_raise_to_thresholds(&soak.timings, fastest_divider);

	test_category("Retention");
	sdram_set_clock(EBU_CLOCK_PLL_DIVIDER);
	retention_run(&soak.timings);

	test_category("Soak");
	soak_run(&soak, fastest_divider);
	printf("# result:");
	print_timings(&soak.timings);
	printf(", stable for %lu s\n", soak.stable_ms / 1000);
	test_check("tuned timings needed no back-off", soak.backoffs == 0);
	return test_finish();
}
