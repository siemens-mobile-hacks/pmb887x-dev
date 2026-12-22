#pragma once

#include <pmb887x.h>

#include <gen/peripheral/gpu/S1D13732.h>

#ifndef BOARD_GIMMICK_TYPE_S1D13732
#error The board has no S1D13732
#endif

#define S1D13732_PRODUCT_ID 0x706BU

enum s1d13732_command {
	S1D13732_COMMAND_WRITE = 0x0000,
	S1D13732_COMMAND_READ = 0x4000,
	S1D13732_COMMAND_READ_LAST = 0x8000,
	S1D13732_COMMAND_BYPASS_DATA = 0x1000,
	S1D13732_COMMAND_BYPASS_COMMAND = 0x3000,
	S1D13732_COMMAND_BYPASS_STREAM = 0xD000,
};

enum s1d13732_bypass_mode {
	S1D13732_BYPASS_MODE_LCD1_PARALLEL = 2,
	S1D13732_BYPASS_MODE_LCD2_SERIAL = 6,
};

void s1d13732_host_init(void);
void s1d13732_host_select(bool selected);
void s1d13732_host_send_command(uint16_t command);
void s1d13732_host_send_data(uint16_t data);
void s1d13732_host_send_word(uint16_t data);
uint16_t s1d13732_host_exchange_command(uint16_t command);
uint16_t s1d13732_host_exchange_data(uint16_t data);

uint16_t s1d13732_register_read(uint16_t reg);
void s1d13732_register_write(uint16_t reg, uint16_t value);
void s1d13732_register_update(uint16_t reg, uint16_t clear, uint16_t set);

void s1d13732_burst_write_start(uint16_t reg);
void s1d13732_burst_write_stop(void);
void s1d13732_burst_write(uint16_t reg, const uint16_t *data, uint32_t count);
void s1d13732_burst_read(uint16_t reg, uint16_t *data, uint32_t count);

void s1d13732_memory_set_write_address(uint32_t address);
void s1d13732_memory_set_read_address(uint32_t address);
void s1d13732_memory_write_start(uint32_t address);

void s1d13732_bypass_write_command(uint8_t command);
void s1d13732_bypass_write_data(uint8_t data);
void s1d13732_bypass_stream_start(void);
void s1d13732_bypass_stream_stop(void);
