#pragma once

#include <stdbool.h>
#include <stdint.h>

bool camera_bus_write(uint8_t address, const uint8_t *data, uint32_t size);
bool camera_bus_read(uint8_t address, uint8_t reg, uint8_t *data, uint32_t size);
