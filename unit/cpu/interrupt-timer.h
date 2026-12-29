#pragma once

#include <stdint.h>

#include "cpu/execute.h"

/* CAPCOM0 T0 requests one interrupt after `ticks`. */
void interrupt_timer_start(uint32_t ticks);
void interrupt_timer_stop(void);

/* Selects the exception of the request; the VIC control register is restored by the caller. */
void interrupt_timer_route(enum cpu_exit exit);
void interrupt_timer_acknowledge(enum cpu_exit exit);
