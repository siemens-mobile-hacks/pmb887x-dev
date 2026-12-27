#pragma once

#include <stdint.h>

#define PLL2_SETTLE_US 1000U
#define CLOCK_TEST_INVALID 0x100U

uint32_t clock_test_measure_timer_khz(void);
uint32_t clock_test_count(uint32_t select);
void clock_test_set_window(uint32_t periods);
void clock_test_start_pll2(void);
void clock_test_check_rate(const char *name, uint32_t expected_khz, uint32_t actual_khz);
void clock_test_check_count(const char *name, uint32_t expected, uint32_t tolerance, uint32_t actual);
