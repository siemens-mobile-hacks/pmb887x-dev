#include <pmb887x.h>

#include "cgu/clock.h"
#include "test.h"

#define SHORT_BURST_WORDS 2
#define LONG_BURST_WORDS 10
#define TRANSFER_TIMEOUT_MS 100
#define POLL_TICKS 300

struct ssc_clock_case {
	const char *name;
	enum cgu_fpi1_source source;
	uint32_t divider;
	enum cgu_fsys_source fsys;
	uint32_t rmc;
	uint32_t br;
	uint32_t bits;
};

static const struct ssc_clock_case CASES[] = {
	{ "BR=0xFF", CGU_FPI1_OSC, 0, CGU_FSYS_OSC, 1, 0xFF, 16 },
	{ "BR=0x1F", CGU_FPI1_OSC, 0, CGU_FSYS_OSC, 1, 0x1F, 16 },
	{ "BR=0x3FF", CGU_FPI1_OSC, 0, CGU_FSYS_OSC, 1, 0x3FF, 16 },
	{ "8-bit words", CGU_FPI1_OSC, 0, CGU_FSYS_OSC, 1, 0xFF, 8 },
	{ "2-bit words", CGU_FPI1_OSC, 0, CGU_FSYS_OSC, 1, 0xFF, 2 },
	{ "RMC=3", CGU_FPI1_OSC, 0, CGU_FSYS_OSC, 3, 0xFF, 16 },
	{ "FPI1 PLL/2", CGU_FPI1_PLL_DIV_2, 0, CGU_FSYS_OSC, 1, 0xFF, 16 },
	{ "FPI1 PLL/2 with the divider", CGU_FPI1_PLL_DIV_2, 2, CGU_FSYS_OSC, 1, 0xFF, 16 },
	{ "fSYS PLL", CGU_FPI1_PLL_DIV_2, 0, CGU_FSYS_PLL, 1, 0xFF, 16 },
};

static uint32_t get_rx_level(void) {
	return (SSC_FSTAT & SSC_FSTAT_RXFFL) >> SSC_FSTAT_RXFFL_SHIFT;
}

static void configure_ssc(const struct ssc_clock_case *clock) {
	SSC_CLC = clock->rmc << MOD_CLC_RMC_SHIFT;
	SSC_CON = 0;
	SSC_BR = clock->br;
	SSC_IMSC = 0;
	SSC_RXFCON = SSC_RXFCON_RXFEN | SSC_RXFCON_RXFLU;
	SSC_TXFCON = SSC_TXFCON_TXFEN | SSC_TXFCON_TXFLU;
	SSC_CON = SSC_CON_LB | SSC_CON_MS_MASTER | ((clock->bits - 1) << SSC_CON_BM_SHIFT);
	SSC_CON |= SSC_CON_EN;
}

static uint32_t measure_burst(uint32_t words) {
	SSC_RXFCON |= SSC_RXFCON_RXFLU;
	stopwatch_t timeout = (stopwatch_t) TRANSFER_TIMEOUT_MS * stopwatch_ticks_per_ms();
	stopwatch_t start = stopwatch_get();
	for (uint32_t word = 0; word < words; word++)
		SSC_TB = 0xA55A;
	while (get_rx_level() < words) {
		if (stopwatch_elapsed(start) > timeout)
			return 0;
	}
	return (uint32_t) stopwatch_elapsed(start);
}

static void test_clock_case(const struct ssc_clock_case *clock) {
	test_category(clock->name);
	cgu_fpi1_select(clock->source, clock->divider);
	cgu_fsys_select(clock->fsys);
	uint32_t module_hz = cpu_get_fpi1_freq() / clock->rmc;
	configure_ssc(clock);
	uint32_t one_word = measure_burst(1);
	uint32_t short_burst = measure_burst(SHORT_BURST_WORDS);
	uint32_t long_burst = measure_burst(LONG_BURST_WORDS);
	cgu_fsys_select(CGU_FSYS_OSC);
	cgu_fpi1_select(CGU_FPI1_OSC, 0);
	test_watchdog_serve();

	uint64_t ticks_per_s = stopwatch_ticks_per_s();
	uint32_t half_bit = (clock->br + 1) * ticks_per_s / module_hz;
	uint32_t word = clock->bits * 2 * (clock->br + 1) * ticks_per_s / module_hz;
	uint32_t measured_word = (long_burst - short_burst) / (LONG_BURST_WORDS - SHORT_BURST_WORDS);
	printf("# one word %lu STM ticks, next words %lu, expected %lu and %lu\n",
		one_word, measured_word, word + half_bit, word);
	test_check("transfers complete", one_word != 0 && short_burst != 0 && long_burst != 0);
	test_check("word time follows the bit count and the baud rate",
		test_u32_in_interval(measured_word, word * 98 / 100, word * 102 / 100));
	test_check("a word after an idle line takes half a bit more",
		test_u32_in_interval(one_word, word + half_bit, word + half_bit + POLL_TICKS));
}

int main(void) {
	test_start("SSC clock");
	cpu_enable_irq(false);
	cgu_fpi1_select(CGU_FPI1_DISABLED, 0);
	cgu_pll_enable();
	cgu_fpi1_select(CGU_FPI1_OSC, 0);
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++)
		test_clock_case(&CASES[i]);
	return test_finish();
}
