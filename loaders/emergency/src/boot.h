#pragma once

#include <stdbool.h>
#include <stdint.h>

#define BOOT_FIRMWARE_MAGIC_ADDR	0xA008003C

bool boot_is_firmware_present(void);
uint32_t boot_get_early_init(void);
void boot_clean_caches_for_execution(void);
