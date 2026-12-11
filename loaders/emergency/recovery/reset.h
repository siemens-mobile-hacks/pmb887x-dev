#pragma once

#include <stdint.h>

void reset_request_normal_mode(void);
void __attribute__((noreturn)) reset_execute_from_sram(uint32_t boot_addrsel0);
