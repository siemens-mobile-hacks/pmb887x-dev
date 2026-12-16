#include <pmb887x.h>
#include <stdlib.h>

#include "adc/measure.h"

#define ADC_ZERO 2048
#define BAND_GAP_US 2000
#define SETTLE_US 200
#define AVERAGED_SAMPLES 8

void adc_power_up(void) {
	ADC_CLC = 1 << MOD_CLC_RMC_SHIFT;
	ADC_ANA_CTRL = ADC_ANA_CTRL_BG_PWUP;
	ADC_CLK = (4 << ADC_CLK_K_SHIFT) | (13 << ADC_CLK_L_SHIFT);
	ADC_CTRL = ADC_CTRL_ADCON;
	stopwatch_usleep(BAND_GAP_US);
}

void adc_select(uint32_t ctrl) {
	ADC_CTRL = ADC_CTRL_ADCON;
	ADC_CTRL = ADC_CTRL_ADCON | ctrl;
	stopwatch_usleep(SETTLE_US);
	(void) ADC_DATA(0);
}

bool adc_wait_ready(void) {
	stopwatch_t start = stopwatch_get();
	while ((ADC_STAT & ADC_STAT_READY) == 0) {
		if (stopwatch_elapsed_us(start) > ADC_TIMEOUT_US)
			return false;
	}
	return true;
}

int32_t adc_data_to_signed(uint32_t data) {
	return (int32_t) data - ADC_ZERO;
}

int32_t adc_measure(uint32_t ctrl) {
	int32_t sum = 0;
	adc_select(ctrl);
	for (uint32_t i = 0; i < AVERAGED_SAMPLES; i++) {
		ADC_CTRL |= ADC_CTRL_START;
		adc_wait_ready();
		sum += adc_data_to_signed(ADC_DATA(0));
	}
	return sum / AVERAGED_SAMPLES;
}

bool adc_is_near(int32_t value, int32_t expected, int32_t tolerance) {
	return abs(value - expected) <= tolerance;
}
