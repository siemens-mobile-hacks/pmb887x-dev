#pragma once

#include <stdbool.h>
#include <stdint.h>

#define ADC_TIMEOUT_US 1000

void adc_power_up(void);
void adc_select(uint32_t ctrl);
bool adc_wait_ready(void);
int32_t adc_data_to_signed(uint32_t data);
int32_t adc_measure(uint32_t ctrl);
bool adc_is_near(int32_t value, int32_t expected, int32_t tolerance);
