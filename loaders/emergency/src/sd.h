#pragma once

#include <stdbool.h>
#include <stdint.h>

#define SD_BLOCK_SIZE		512
#define SD_BLOCK_SIZE_LOG2	9

enum sd_card_type {
	SD_CARD_SDSC,
	SD_CARD_SDHC,
	SD_CARD_MMC,
};

enum sd_status {
	SD_STATUS_OK,
	SD_STATUS_NO_CARD,
	SD_STATUS_UNSUPPORTED,
	SD_STATUS_IO_ERROR,
};

void sd_set_module_clock(uint32_t clock_select, uint32_t hz);
uint32_t sd_get_bus_clock(void);
uint32_t sd_get_sector_count(void);
enum sd_card_type sd_get_card_type(void);
enum sd_status sd_init(void);
bool sd_read_blocks(uint32_t block, uint32_t count, void *buffer);
bool sd_write_blocks(uint32_t block, uint32_t count, const void *buffer);
void sd_power_off(void);
