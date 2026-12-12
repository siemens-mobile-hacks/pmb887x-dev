#pragma once

#include <pmb887x.h>

void cpu_wdt_enable(uint32_t timeout_ms);
void cpu_wdt_reload(void);
void cpu_wdt_disable(void);
void cpu_wdt_clear_endinit(void);

void wdt_init(void);
void wdt_init_custom(uint32_t interval);
void wdt_disable(void);
void wdt_set_interval(uint32_t interval);
void wdt_serve(void);
uint32_t wdt_get_elapsed_us(void);
void wdt_set_max_execution_time(uint32_t ms);
