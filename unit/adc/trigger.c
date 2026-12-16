#include <pmb887x.h>

#include "adc/measure.h"
#include "tpu/tpu-hw.h"
#include "test.h"

#define TPU_DECODER_ADCTRIG 0x20
#define SEQUENCE_US 400
#define CONVERSION_CYCLES 449
#define PERIOD_CYCLES (80 * 32)
#define POLL_TICKS 150
#define TRACKED_SAMPLES 6
#define DATA_TOLERANCE 20
#define MODE_DISTANCE 500

#define REFERENCE (ADC_CTRL_MX_M9 | ADC_CTRL_TC_I_30)
#define PAIR (REFERENCE | ADC_CTRL_MXREF_M10)

enum start_source {
	START_BIT,
	TPU_EDGE,
};

enum measured_mode {
	MODE_M9,
	MODE_M9_INVERTED,
	MODE_M10,
	MODE_COUNT,
};

struct sequence_case {
	const char *name;
	uint32_t ctrl;
	uint32_t starts;
	uint32_t status;
	enum measured_mode data[4];
	uint32_t data_count;
};

static const struct sequence_case SEQUENCE_CASES[] = {
	{ "single shot", REFERENCE, 2, ADC_STAT_READY | 0, { MODE_M9 }, 1 },
	{
		"single shots fill the buffer", REFERENCE | ADC_CTRL_BUFSIZE_4, 3, 2,
		{ MODE_M9, MODE_M9, MODE_M9 }, 3,
	},
	{
		"full buffer", REFERENCE | ADC_CTRL_BUFSIZE_4, 4, ADC_STAT_READY | 3,
		{ MODE_M9, MODE_M9, MODE_M9, MODE_M9 }, 4,
	},
	{ "buffer wraps", REFERENCE | ADC_CTRL_BUFSIZE_4, 5, ADC_STAT_READY | 0, { MODE_M9 }, 1 },
	{ "single shot with ENSTOP", REFERENCE | ADC_CTRL_BUFSIZE_4 | ADC_CTRL_ENSTOP, 3, 0, { MODE_M9 }, 1 },
	{ "MXREF pair", PAIR | ADC_CTRL_BUFSIZE_2, 1, ADC_STAT_READY | 1, { MODE_M9, MODE_M10 }, 2 },
	{ "first of two MXREF pairs", PAIR | ADC_CTRL_BUFSIZE_4, 1, 1, { MODE_M9, MODE_M10 }, 2 },
	{
		"two MXREF pairs", PAIR | ADC_CTRL_BUFSIZE_4, 2, ADC_STAT_READY | 3,
		{ MODE_M9, MODE_M10, MODE_M9, MODE_M10 }, 4,
	},
	{
		"MXREF uses TC", ADC_CTRL_MX_M10 | ADC_CTRL_MXREF_M9 | ADC_CTRL_TC_I_30 | ADC_CTRL_BUFSIZE_2, 1,
		ADC_STAT_READY | 1, { MODE_M10, MODE_M9 }, 2,
	},
	{
		"MXREF uses INV", REFERENCE | ADC_CTRL_INV | ADC_CTRL_MXREF_M9 | ADC_CTRL_BUFSIZE_2, 1,
		ADC_STAT_READY | 1, { MODE_M9_INVERTED, MODE_M9_INVERTED }, 2,
	},
	{
		"repetitive mode", REFERENCE | ADC_CTRL_BUFSIZE_4 | ADC_CTRL_FREQ_DIV_15 | ADC_CTRL_ENSTOP, 1,
		ADC_STAT_READY | 3, { MODE_M9, MODE_M9, MODE_M9, MODE_M9 }, 4,
	},
	{
		"repetitive mode with MXREF", PAIR | ADC_CTRL_BUFSIZE_4 | ADC_CTRL_FREQ_DIV_15 | ADC_CTRL_ENSTOP, 1,
		ADC_STAT_READY | 3, { MODE_M9, MODE_M10, MODE_M9, MODE_M10 }, 4,
	},
};

static const uint32_t MODE_CTRL[MODE_COUNT] = {
	[MODE_M9] = REFERENCE,
	[MODE_M9_INVERTED] = REFERENCE | ADC_CTRL_INV,
	[MODE_M10] = ADC_CTRL_MX_M10,
};

static int32_t mode_values[MODE_COUNT];

static const uint16_t HELD_LEVEL[] = { TPU_DECODER_ADCTRIG, TPU_DECODER_ADCTRIG };
static const uint16_t TWO_EDGES[] = { TPU_DECODER_ADCTRIG, 0, TPU_DECODER_ADCTRIG };

static uint32_t cycles_to_ticks(uint32_t cycles) {
	return (uint64_t) cycles * 13 * cpu_get_stm_freq() / 4 / cpu_get_fpi2_freq();
}

static void measure_modes(void) {
	for (uint32_t i = 0; i < MODE_COUNT; i++)
		mode_values[i] = adc_measure(MODE_CTRL[i]);

	printf("# M9 %ld, inverted %ld, M10 %ld\n", mode_values[MODE_M9], mode_values[MODE_M9_INVERTED],
		mode_values[MODE_M10]);
	test_check("the measured modes differ",
		mode_values[MODE_M10] - mode_values[MODE_M9] > MODE_DISTANCE &&
		mode_values[MODE_M9_INVERTED] - mode_values[MODE_M10] > MODE_DISTANCE);
}

static void start_measurement(enum start_source source) {
	if (source == TPU_EDGE) {
		tpu_hw_run_decoder(TPU_DECODER_ADCTRIG);
	} else {
		ADC_CTRL |= ADC_CTRL_START;
	}
	stopwatch_usleep(SEQUENCE_US);
}

static void test_sequence(const struct sequence_case *sequence, enum start_source source) {
	adc_select(sequence->ctrl | (source == TPU_EDGE ? ADC_CTRL_ENTRIG : 0));
	ADC_SRC(0) = MOD_SRC_CLRR;
	for (uint32_t i = 0; i < sequence->starts; i++)
		start_measurement(source);

	uint32_t status = ADC_STAT;
	uint32_t request = ADC_SRC(0) & MOD_SRC_SRR;
	bool data_matches = true;
	printf("# %s by %s: STAT=%08lX, DATA", sequence->name, source == TPU_EDGE ? "ADCTRIG" : "START", status);
	for (uint32_t i = 0; i < sequence->data_count; i++) {
		int32_t value = adc_data_to_signed(ADC_DATA(i));
		printf(" %ld", value);
		data_matches = data_matches && adc_is_near(value, mode_values[sequence->data[i]], DATA_TOLERANCE);
	}
	printf("\n");

	test_category(sequence->name);
	test_eq_u32("status", sequence->status, status);
	test_eq_u32("interrupt request follows READY", (status & ADC_STAT_READY) ? MOD_SRC_SRR : 0, request);
	test_check("data", data_matches);
	test_watchdog_serve();
}

static void test_edges(const char *name, uint32_t ctrl, const uint16_t *decoders, size_t count, uint32_t last_index) {
	adc_select(ctrl);
	tpu_hw_configure_decoders(decoders, count);
	tpu_hw_execute_decoders(count);
	stopwatch_usleep(SEQUENCE_US);
	test_eq_u32(name, last_index, ADC_STAT);
	test_watchdog_serve();
}

static void test_start_conditions(void) {
	test_category("Start conditions");
	adc_select(REFERENCE | ADC_CTRL_ENTRIG);
	start_measurement(START_BIT);
	test_eq_u32("START is ignored with ENTRIG", 0, ADC_STAT & ADC_STAT_READY);
	adc_select(REFERENCE);
	start_measurement(TPU_EDGE);
	test_eq_u32("ADCTRIG is ignored without ENTRIG", 0, ADC_STAT & ADC_STAT_READY);

	uint32_t ctrl = REFERENCE | ADC_CTRL_BUFSIZE_8 | ADC_CTRL_ENTRIG;
	test_edges("a held level starts one conversion", ctrl, HELD_LEVEL, ARRAY_SIZE(HELD_LEVEL), 0);
	test_edges("two edges start two conversions", ctrl, TWO_EDGES, ARRAY_SIZE(TWO_EDGES), 1);
}

static void test_pair_timing(void) {
	uint32_t conversion = cycles_to_ticks(CONVERSION_CYCLES);
	uint32_t period = cycles_to_ticks(PERIOD_CYCLES);
	bool times_match = true;
	adc_select(PAIR | ADC_CTRL_BUFSIZE_8 | ADC_CTRL_FREQ_DIV_80);

	uint32_t start = STM_TIM0;
	ADC_CTRL |= ADC_CTRL_START;
	uint32_t elapsed[TRACKED_SAMPLES];
	for (uint32_t sample = 0; sample < TRACKED_SAMPLES; sample++) {
		while ((ADC_STAT & ADC_STAT_WPTR) != sample && STM_TIM0 - start < period * TRACKED_SAMPLES)
			continue;
		elapsed[sample] = STM_TIM0 - start;
	}

	test_category("MXREF timing");
	for (uint32_t sample = 1; sample < TRACKED_SAMPLES; sample++) {
		uint32_t expected = sample / 2 * period + (sample % 2 + 1) * conversion;
		printf("# sample %lu is ready after %lu STM ticks, expected %lu\n", sample, elapsed[sample], expected);
		times_match = times_match &&
			test_u32_in_interval(elapsed[sample], expected * 98 / 100, expected * 102 / 100 + POLL_TICKS);
	}
	test_check("MXREF follows MX at once and FREQ counts pairs", times_match);
	test_watchdog_serve();
}

int main(void) {
	test_start("ADC triggers and measurement sequences");
	cpu_enable_irq(false);
	TPU_CLC = 1 << MOD_CLC_RMC_SHIFT;
	adc_power_up();
	measure_modes();
	for (uint32_t i = 0; i < ARRAY_SIZE(SEQUENCE_CASES); i++) {
		test_sequence(&SEQUENCE_CASES[i], START_BIT);
		test_sequence(&SEQUENCE_CASES[i], TPU_EDGE);
	}
	test_start_conditions();
	test_pair_timing();
	ADC_CTRL = 0;
	return test_finish();
}
