#include <pmb887x.h>

#include "cgu/clock.h"
#include "ebu-clock.h"
#include "memory.h"
#include "mmu.h"
#include "sdram.h"
#include "test.h"
#include "timings.h"

#define CPU_FAST_HZ 208000000

struct profile {
	const char *name;
	struct timings timings;
};

struct clock_mode {
	const char *name;
	bool is_cpu_208;
	uint32_t ebu_con;
	uint32_t divider;
	uint32_t sdrmcon;
	const struct profile *profiles;
	size_t profile_count;
};

static const struct profile PROFILES_52[] = {
	{ "Siemens PMB8875", { { 2, 2, 2, 7, 1 } } },
	{ "Panasonic VS7", { { 2, 3, 2, 6, 4 } } },
};

static const struct profile PROFILES_104[] = {
	{ "Siemens PMB8876", { { 3, 4, 4, 9, 1 } } },
	{ "CL61 APOXI/LG/SL98", { { 3, 4, 4, 13, 7 } } },
	{ "Softbank 810P", { { 3, 4, 4, 12, 7 } } },
	{ "Panasonic 705P", { { 3, 2, 2, 8, 4 } } },
};

/* Modes with the CPU at 208 MHz go last: nothing switches it back. */
static const struct clock_mode CLOCK_MODES[] = {
	{
		"PMB8875 firmware: SDRAM 52 MHz, CPU 104 MHz, SDCMSEL", false, EBU_CON_BUSCLK_LMB_DIV2 | EBU_CON_SDCMSEL, 2,
		EBU_SDRMCON_DIV2RD, PROFILES_52, ARRAY_SIZE(PROFILES_52),
	},
	{
		"SDRAM 52 MHz, CPU 104 MHz", false, EBU_CON_BUSCLK_LMB_DIV2, 2, EBU_SDRMCON_DIV2RD,
		PROFILES_52, ARRAY_SIZE(PROFILES_52),
	},
	{ "SDRAM 104 MHz, CPU 104 MHz", false, 0, 1, 0, PROFILES_104, ARRAY_SIZE(PROFILES_104) },
	{
		"PMB8876 firmware: SDRAM 104 MHz, CPU 104 MHz, SDCMSEL", false, EBU_CON_SDCMSEL, 1, 0,
		PROFILES_104, ARRAY_SIZE(PROFILES_104),
	},
	{
		"SDRAM 52 MHz, CPU 208 MHz", true, EBU_CON_BUSCLK_LMB_DIV2, 2, EBU_SDRMCON_DIV2RD,
		PROFILES_52, ARRAY_SIZE(PROFILES_52),
	},
	{ "SDRAM 104 MHz, CPU 208 MHz", true, 0, 1, 0, PROFILES_104, ARRAY_SIZE(PROFILES_104) },
	{
		"SDRAM 104 MHz, CPU 208 MHz, SDCMSEL", true, EBU_CON_SDCMSEL, 1, 0,
		PROFILES_104, ARRAY_SIZE(PROFILES_104),
	},
};

static struct sdram sdram;

static void print_errors(const char *test, const struct memory_errors *errors) {
	if (errors->count == 0)
		return;
	printf("#   %s: %lu bad words, first at %08lX: expected %08lX, read %08lX\n",
		test, errors->count, errors->address, errors->expected, errors->actual);
}

static bool timings_run(const char *name, const struct timings *timings) {
	sdram_set_timings(&sdram, timings);

	struct memory_speed speed;
	memory_measure_speed(sdram.page_bytes, &speed);
	struct memory_errors patterns = { 0 };
	memory_test_patterns(sdram.bytes, &patterns);
	struct memory_errors rows = { 0 };
	memory_test_row_conflicts(sdram.bytes, sdram.bank_bytes, &rows);

	sdram_set_refresh(&sdram, REFRESH_FREQUENT);
	uint32_t refresh_mbps = memory_measure_read_mbps();
	struct memory_errors refresh = { 0 };
	memory_test_row_conflicts(sdram.bytes, sdram.bank_bytes, &refresh);
	sdram_set_refresh(&sdram, REFRESH_NORMAL);

	bool passed = patterns.count == 0 && rows.count == 0 && refresh.count == 0;
	const uint32_t *clocks = timings->clocks;
	printf("# %-20s %2lu %4lu %3lu %4lu %4lu | %4lu %5lu %4lu %4lu | %4lu %4lu | %s\n",
		name, clocks[TIMING_CL], clocks[TIMING_RCD], clocks[TIMING_RP], clocks[TIMING_RFC], clocks[TIMING_RAS],
		speed.read_mbps, speed.write_mbps, speed.copy_mbps, refresh_mbps, speed.page_hit_ns, speed.page_miss_ns,
		passed ? "ok" : "FAIL");
	print_errors("patterns", &patterns);
	print_errors("row conflicts", &rows);
	print_errors("frequent refresh", &refresh);
	return passed;
}

static void print_header(void) {
	printf("# %-20s %2s %4s %3s %4s %4s | %4s %5s %4s %4s | %4s %4s |\n",
		"clocks, MB/s, ns", "CL", "tRCD", "tRP", "tRFC", "tRAS", "read", "write", "copy", "rfsh", "hit", "miss");
}

/* AHB feeds the EBU too, so the EBU moves to the 104 MHz PLL output before AHB speeds up. */
static void cpu_208_select(void) {
	ebu_clock_select_pll();
	cgu_phase_set_divider(2, 1, 0);
	cgu_phases_enable(CGU_PHASE2);
	cgu_ahb_select(CGU_AHB_PHASE2);
	stopwatch_update();
}

static void clock_mode_run(const struct clock_mode *mode) {
	test_category(mode->name);
	mmu_flush_dcache();
	if (mode->is_cpu_208 && cpu_get_freq() != CPU_FAST_HZ)
		cpu_208_select();
	EBU_CON = mode->ebu_con;
	sdram.hz = cpu_get_ebu_freq() / mode->divider;
	sdram.clock_sdrmcon = mode->sdrmcon;
	printf("# CPU %lu Hz, SDRAM %lu Hz\n", cpu_get_freq(), sdram.hz);

	print_header();
	if (!test_check("slowest timings pass the whole memory", timings_run("slowest", &SLOWEST_TIMINGS)))
		return;
	for (size_t i = 0; i < mode->profile_count; i++)
		timings_run(mode->profiles[i].name, &mode->profiles[i].timings);
}

int main(void) {
	test_start("SDRAM timing benchmark and memory test");
	sdram_init();
	if (!test_check("SDRAM found", sdram_read_geometry(&sdram)))
		return test_finish();
	printf("# SDRAM %lu MB, %lu-byte pages\n", (uint32_t) (sdram.bytes >> 20), (uint32_t) sdram.page_bytes);

	cgu_pll_enable();
	cgu_ahb_select(CGU_AHB_PLL);
	CGU_CON2 = (CGU_CON2 & ~CGU_CON2_EBU_CLKSEL) | CGU_CON2_EBU_CLKSEL_AHB;
	stopwatch_update();
	memory_map_init();

	for (size_t i = 0; i < ARRAY_SIZE(CLOCK_MODES); i++)
		clock_mode_run(&CLOCK_MODES[i]);
	return test_finish();
}
