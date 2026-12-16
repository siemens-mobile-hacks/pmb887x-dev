#pragma once

#include <stdbool.h>
#include <stdint.h>

#define SCCU_HW_NQTZ 151
#define SCCU_HW_REFERENCE_HZ 13000000
#define SCCU_HW_CALIBRATION_FRAMES 16
#define SCCU_HW_STM_TICKS_PER_FRAME 120000
#define SCCU_HW_RTC_TICK_CLOCKS 8

void sccu_hw_init(void);
void sccu_hw_drain_console(void);
void sccu_hw_wait_for_interrupt(void);
void sccu_hw_reset_timer(void);
bool sccu_hw_calibrate(void);
bool sccu_hw_start_timer(uint32_t frames);
bool sccu_hw_wait_timer_end(void);
bool sccu_hw_wait_state(uint32_t state);
void sccu_hw_enter_standby(uint32_t frames);
void sccu_hw_start_rtc(uint16_t count, bool overflow_interrupt);
uint32_t sccu_hw_rtc_ticks(void);
void sccu_hw_start_tpu(void);
void sccu_hw_wait_tpu_counter(uint32_t value);
