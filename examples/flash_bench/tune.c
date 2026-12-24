#include <pmb887x.h>

#include "cgu/clock.h"
#include "ebu-clock.h"
#include "flash.h"
#include "temperature.h"
#include "test.h"

#define REMEASURE_SECONDS 300
#define REPORT_SECONDS 30

#define SLOWEST_CYCLE_DIVIDER 24
#define SLOWEST_ACCESS_NS 125
#define PROBED_ACCESS_CLOCKS 6
#define GUARD_PERCENT 15

/* Reads of one chip cannot show a bus conflict with another one, so these come from the firmware. */
#define ADDRESS_CLOCKS 2
#define RECOVERY_CLOCKS 2
#define WRITE_WAIT_CLOCKS 6

#define MIN_LATENCY 3
#define L18_MAX_LATENCY 7
#define M18_MAX_LATENCY 15
#define L18_RCR 0x00CF
#define M18_RCR 0x0003
#define BURST_BFCON ( \
	(4 << EBU_BFCON_DTALTNCY_SHIFT) | EBU_BFCON_FDBKEN | EBU_BFCON_BFCMSEL | EBU_BFCON_FETBLEN0_8 \
)
#define L18_BFCON (BURST_BFCON | EBU_BFCON_EBSE0)
#define M18_BFCON (BURST_BFCON | EBU_BFCON_DBA0)

struct read_phases {
	uint32_t command_delay;
	uint32_t wait;
};

struct flash_timings {
	uint32_t ebu_clocks_per_cycle;
	uint32_t latency;
	struct read_phases phases;
};

struct soak {
	struct flash_timings timings;
	uint32_t passes;
	uint32_t backoffs;
	uint32_t stable_ms;
};

/*
 * WAIT ends an access, so phases shorter than the latency cost nothing and longer ones miss the first words.
 * The preferred phases go first.
 */
static const struct read_phases PHASES[] = { { 0, 2 }, { 0, 1 }, { 1, 2 }, { 1, 1 }, { 1, 4 } };

static struct flash_chip chip;

static uint32_t max_latency(void) {
	return chip.family == FLASH_FAMILY_M18 ? M18_MAX_LATENCY : L18_MAX_LATENCY;
}

static struct flash_settings timings_to_settings(const struct flash_timings *timings) {
	uint32_t bfcon = chip.family == FLASH_FAMILY_M18 ? M18_BFCON : L18_BFCON;
	uint32_t rcr = chip.family == FLASH_FAMILY_M18 ? M18_RCR : L18_RCR;
	return (struct flash_settings) {
		.buscon = FLASH_BURST_BUSCON,
		.busap = (
			(ADDRESS_CLOCKS << EBU_BUSAP_ADDRC_SHIFT) |
			(timings->phases.command_delay << EBU_BUSAP_CMDDELAY_SHIFT) |
			(timings->phases.wait << EBU_BUSAP_WAITRDC_SHIFT) |
			(WRITE_WAIT_CLOCKS << EBU_BUSAP_WAITWRC_SHIFT) |
			(timings->ebu_clocks_per_cycle << EBU_BUSAP_BURSTC_SHIFT) |
			(RECOVERY_CLOCKS << EBU_BUSAP_RDRECOVC_SHIFT) |
			(RECOVERY_CLOCKS << EBU_BUSAP_WRRECOVC_SHIFT) |
			(RECOVERY_CLOCKS << EBU_BUSAP_DTARDWR_SHIFT) |
			(RECOVERY_CLOCKS << EBU_BUSAP_DTACS_SHIFT)
		),
		.bfcon = bfcon | ((timings->ebu_clocks_per_cycle - 1) << EBU_BFCON_EXTCLOCK_SHIFT),
		.rcr = rcr | (timings->latency << FLASH_RCR_LATENCY_SHIFT),
	};
}

static void timings_apply(const struct flash_timings *timings, uint32_t divider) {
	flash_set_settings(&FLASH_SLOWEST_SETTINGS);
	ebu_clock_set_divider(divider);
	struct flash_settings settings = timings_to_settings(timings);
	flash_set_settings(&settings);
}

static void print_timings(const struct flash_timings *timings) {
	printf(" chip clock 1/%lu, latency %lu, command delay %lu, read wait %lu", timings->ebu_clocks_per_cycle,
		timings->latency, timings->phases.command_delay, timings->phases.wait);
}

static bool timings_pass(const struct flash_timings *timings, uint32_t divider) {
	timings_apply(timings, divider);
	struct flash_errors errors = { 0 };
	flash_test(&chip, &errors);
	printf("# EBU %lu MHz:", EBU_CLOCK_PARENT_MHZ / divider);
	print_timings(timings);
	printf(" %s\n", errors.count == 0 ? "ok" : "FAIL");
	return errors.count == 0;
}

/*
 * Speeds the EBU up while the probed interval keeps its number of clocks.
 * The threshold is the shortest passing interval in clocks of the EBU clock parent.
 */
static bool find_threshold(
	const char *name,
	const struct flash_timings *timings,
	uint32_t clocks,
	uint32_t slowest_divider,
	uint32_t *threshold
) {
	uint32_t divider = slowest_divider;
	while (divider >= EBU_CLOCK_FASTEST_DIVIDER && timings_pass(timings, divider))
		divider--;
	if (divider == slowest_divider) {
		printf("# %s fails at the slowest clock\n", name);
		return false;
	}

	*threshold = (divider + 1) * clocks;
	uint32_t ps = *threshold * 1000000 / EBU_CLOCK_PARENT_MHZ;
	const char *relation = divider < EBU_CLOCK_FASTEST_DIVIDER ? "<=" : "=";
	printf("# threshold %s %s %lu.%lu ns\n", name, relation, ps / 1000, ps % 1000 / 100);
	return true;
}

static uint32_t threshold_to_clocks(uint32_t threshold, uint32_t clock) {
	uint32_t scale = clock * 100;
	return (threshold * (100 + GUARD_PERCENT) + scale - 1) / scale;
}

/* The clock-to-output time of the chip with the round trip to the EBU has to fit into one chip clock. */
static bool find_cycle(struct flash_timings *timings) {
	struct flash_timings probed = { 1, max_latency(), PHASES[0] };
	uint32_t threshold;
	if (!find_threshold("chip clock", &probed, probed.ebu_clocks_per_cycle, SLOWEST_CYCLE_DIVIDER, &threshold))
		return false;
	timings->ebu_clocks_per_cycle = threshold_to_clocks(threshold, EBU_CLOCK_PLL_DIVIDER);
	return true;
}

/* The array access has to end before the latency, which counts chip clocks. */
static bool find_latency(struct flash_timings *timings) {
	uint32_t cycle = timings->ebu_clocks_per_cycle;
	struct flash_timings probed = { cycle, MAX(PROBED_ACCESS_CLOCKS / cycle, MIN_LATENCY), PHASES[0] };
	uint32_t clocks = probed.latency * cycle;
	uint32_t slowest_divider = SLOWEST_ACCESS_NS * EBU_CLOCK_PARENT_MHZ / 1000 / clocks;
	uint32_t threshold;
	if (!find_threshold("array access", &probed, clocks, slowest_divider, &threshold))
		return false;
	timings->latency = MAX(threshold_to_clocks(threshold, cycle * EBU_CLOCK_PLL_DIVIDER), MIN_LATENCY);
	return timings->latency <= max_latency();
}

static bool find_phases(struct flash_timings *timings) {
	for (size_t i = 0; i < ARRAY_SIZE(PHASES); i++) {
		timings->phases = PHASES[i];
		if (timings_pass(timings, EBU_CLOCK_FASTEST_DIVIDER) && timings_pass(timings, EBU_CLOCK_PLL_DIVIDER))
			return true;
	}
	return false;
}

static void soak_restart(struct soak *soak) {
	timings_apply(&soak->timings, EBU_CLOCK_PLL_DIVIDER);
	soak->passes = 0;
	soak->stable_ms = 0;
	printf("# soak with");
	print_timings(&soak->timings);
	printf("\n");
}

static void soak_back_off(struct soak *soak, uint32_t latency) {
	soak->backoffs++;
	soak->timings.latency = MIN(latency, max_latency());
	soak_restart(soak);
}

static void soak_pass(struct soak *soak) {
	stopwatch_t start = stopwatch_get();
	struct flash_errors errors = { 0 };
	flash_test(&chip, &errors);
	if (errors.count == 0) {
		soak->passes++;
		soak->stable_ms += stopwatch_elapsed_ms(start);
		return;
	}
	printf("# unstable after %lu passes, %lu s: %lu bad chunks, first at %08lX\n",
		soak->passes, soak->stable_ms / 1000, errors.count, errors.address);
	soak_back_off(soak, soak->timings.latency + 1);
}

/* The chip gets slower when it warms up. */
static void soak_remeasure(struct soak *soak) {
	struct flash_timings measured = soak->timings;
	if (!find_latency(&measured) || measured.latency > soak->timings.latency) {
		soak_back_off(soak, MAX(measured.latency, soak->timings.latency + 1));
		return;
	}
	timings_apply(&soak->timings, EBU_CLOCK_PLL_DIVIDER);
}

static void soak_run(struct soak *soak) {
	stopwatch_t start = stopwatch_get();
	stopwatch_t last_report = start;
	stopwatch_t last_measurement = start;
	soak_restart(soak);
	while (stopwatch_elapsed_s(start) < SOAK_SECONDS) {
		soak_pass(soak);
		if (stopwatch_elapsed_s(last_report) >= REPORT_SECONDS) {
			printf("# %lu s: stable for %lu s, %lu passes, %lu back-offs\n", stopwatch_elapsed_s(start),
				soak->stable_ms / 1000, soak->passes, soak->backoffs);
			temperature_print();
			last_report = stopwatch_get();
		}
		if (stopwatch_elapsed_s(last_measurement) >= REMEASURE_SECONDS) {
			soak_remeasure(soak);
			last_measurement = stopwatch_get();
		}
	}
}

static void print_result(const struct soak *soak) {
	struct flash_settings settings = timings_to_settings(&soak->timings);
	printf("# result:");
	print_timings(&soak->timings);
	printf(", stable for %lu s\n", soak->stable_ms / 1000);
	printf("# BUSCON0 %08lX, BUSAP0 %08lX, BFCON %08lX, RCR %04X\n",
		settings.buscon, settings.busap, settings.bfcon, settings.rcr);
}

int main(void) {
	test_start("NOR flash timing tuner");
	cgu_pll_enable();
	cgu_ahb_select(CGU_AHB_PLL);
	ebu_clock_select_pll();
	cgu_phases_enable(CGU_PHASE1);
	stopwatch_update();
	flash_map_init();
	temperature_init();
	if (!flash_detect(&chip)) {
		test_skip("flash tuner", "no known chip with the Intel command set on CS0");
		return test_finish();
	}
	printf("# flash %04lX:%04lX, %lu MB\n", chip.manufacturer, chip.device, (uint32_t) (chip.bytes >> 20));
	if (!test_check("slowest settings read the same data twice", flash_read_reference(&chip)))
		return test_finish();
	temperature_print();

	struct soak soak = { 0 };
	test_category("Thresholds");
	if (!test_check("chip clock threshold is in the probed range", find_cycle(&soak.timings)))
		return test_finish();
	if (!test_check("array access fits into the latency", find_latency(&soak.timings)))
		return test_finish();

	test_category("Phases");
	if (!test_check("tuned timings pass with a margin", find_phases(&soak.timings)))
		return test_finish();
	struct flash_speed speed;
	flash_measure_speed(&chip, &speed);
	printf("# next line %lu ns, far line %lu ns, far code line %lu ns\n",
		speed.next_line_ns, speed.far_line_ns, speed.far_code_line_ns);

	test_category("Soak");
	soak_run(&soak);
	temperature_print();
	print_result(&soak);
	test_check("tuned timings needed no back-off", soak.backoffs == 0);
	return test_finish();
}
