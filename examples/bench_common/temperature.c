#include "temperature.h"

#include <math.h>
#include <pmb887x.h>

#include "adc/measure.h"

#define THERMISTOR_INPUT (ADC_CTRL_MX_M0 | ADC_CTRL_TC_I_30)
#define REFERENCE_INPUT (ADC_CTRL_MX_M9 | ADC_CTRL_TC_I_30)
#define REFERENCE_OHMS 15000.0f
#define REFERENCE_TO_THERMISTOR_GAIN 2
#define CELSIUS_0_KELVIN 273.15f
#define NOMINAL_KELVIN (CELSIUS_0_KELVIN + 25.0f)

void temperature_init(void) {
	adc_power_up();
}

#ifdef BOARD_VCXO_TEMP_PINS_A_M_0
static int32_t measure_without_offset(uint32_t input) {
	return (adc_measure(input) - adc_measure(input | ADC_CTRL_INV)) / 2;
}

/* The same current through the reference resistor of M9 cancels the tolerance of the current source. */
void temperature_print(void) {
	float ratio = fabsf((float) measure_without_offset(THERMISTOR_INPUT) / measure_without_offset(REFERENCE_INPUT));
	float parallel_ohms = ratio * REFERENCE_TO_THERMISTOR_GAIN * REFERENCE_OHMS;
	float ohms = 1.0f / (1.0f / parallel_ohms - 1.0f / BOARD_VCXO_TEMP_PROPS_SHUNT);
	float inverse_kelvin = 1.0f / NOMINAL_KELVIN + logf(ohms / BOARD_VCXO_TEMP_PROPS_R25) / BOARD_VCXO_TEMP_PROPS_BETA;
	printf("# board thermistor %ld C\n", lroundf(1.0f / inverse_kelvin - CELSIUS_0_KELVIN));
}
#else
void temperature_print(void) {}
#endif
