#include <pmb887x.h>

#include "adc/measure.h"
#include "test.h"

/* 30 uA and the fixed 60 uA on the 15 kOhm reference resistor of M9, in LSB at 2048 LSB/V */
#define REFERENCE_30UA 922
#define REFERENCE_60UA 1843
#define FULL_SCALE 2048
#define TOLERANCE_PERCENT 10
#define CLIPPING_TOLERANCE 2
#define GROUND_TOLERANCE 30
#define MATCH_TOLERANCE 40
#define OFFSET_TOLERANCE 41

struct mode_case {
	const char *name;
	uint32_t ctrl;
	int32_t expected;
};

static const struct mode_case MODE_CASES[] = {
	{ "M9 without current", ADC_CTRL_MX_M9, 0 },
	{ "M9 at 30 uA", ADC_CTRL_MX_M9 | ADC_CTRL_TC_I_30, -REFERENCE_30UA },
	{ "M9 at 60 uA", ADC_CTRL_MX_M9 | ADC_CTRL_TC_I_60, -REFERENCE_60UA },
	{ "M9 at 90 uA clips", ADC_CTRL_MX_M9 | ADC_CTRL_TC_I_90, -FULL_SCALE },
};

static int32_t measure_without_offset(uint32_t ctrl) {
	return (adc_measure(ctrl) - adc_measure(ctrl | ADC_CTRL_INV)) / 2;
}

static void test_mode(const struct mode_case *mode) {
	int32_t normal = adc_measure(mode->ctrl);
	int32_t inverted = adc_measure(mode->ctrl | ADC_CTRL_INV);
	int32_t value = (normal - inverted) / 2;
	int32_t magnitude = mode->expected < 0 ? -mode->expected : mode->expected;
	int32_t tolerance = magnitude * TOLERANCE_PERCENT / 100;
	if (magnitude == 0)
		tolerance = GROUND_TOLERANCE;
	if (magnitude == FULL_SCALE)
		tolerance = CLIPPING_TOLERANCE;

	printf("# %s: %ld, expected %ld, offset %ld\n", mode->name, value, mode->expected, (normal + inverted) / 2);
	test_check(mode->name, adc_is_near(value, mode->expected, tolerance));
	test_check("INV changes only the sign", adc_is_near((normal + inverted) / 2, 0, OFFSET_TOLERANCE));
	test_watchdog_serve();
}

static void test_differential_modes(uint32_t current) {
	int32_t single = measure_without_offset(ADC_CTRL_MX_M0 | current);
	int32_t differential_a = measure_without_offset(ADC_CTRL_MX_M0_M9_A | current);
	int32_t differential_b = measure_without_offset(ADC_CTRL_MX_M0_M9_B | current);
	int32_t expected_a = single - REFERENCE_60UA / 2;
	int32_t expected_b = single * 2 - REFERENCE_60UA;

	printf("# M0 %ld, M0-M9 A %ld, expected %ld, B %ld, expected %ld\n", single, differential_a, expected_a,
		differential_b, expected_b);
	test_check("M0 has a load", single > REFERENCE_30UA / 10);
	test_check("M0-M9 A has the gain of M0 and 60 uA on M9", adc_is_near(differential_a, expected_a, MATCH_TOLERANCE));
	test_check("M0-M9 B has twice the gain of M0", adc_is_near(differential_b, expected_b, MATCH_TOLERANCE * 2));
	test_watchdog_serve();
}

static void test_m10_current(void) {
	int32_t without_current = measure_without_offset(ADC_CTRL_MX_M10);
	int32_t with_current = measure_without_offset(ADC_CTRL_MX_M10 | ADC_CTRL_TC_I_210);

	test_category("M10");
	printf("# M10 %ld, at 210 uA %ld\n", without_current, with_current);
	test_check("M10 has no current source", adc_is_near(with_current, without_current, CLIPPING_TOLERANCE));
}

int main(void) {
	test_start("ADC measurement modes");
	cpu_enable_irq(false);
	adc_power_up();

	test_category("Reference resistor");
	for (uint32_t i = 0; i < ARRAY_SIZE(MODE_CASES); i++)
		test_mode(&MODE_CASES[i]);

	test_category("Differential modes");
	test_differential_modes(ADC_CTRL_TC_I_30);
	test_differential_modes(ADC_CTRL_TC_I_120);
	test_differential_modes(ADC_CTRL_TC_I_210);
	test_m10_current();
	ADC_CTRL = 0;
	return test_finish();
}
