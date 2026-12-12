#pragma once

#include <stdbool.h>
#include <stdint.h>

#define MSC_SECTOR_SIZE 512

struct msc_disk {
	const char *name;
	uint32_t sectors;
	bool (*read)(uint32_t sector, uint32_t count, void *data);
	bool (*write)(uint32_t sector, uint32_t count, const void *data);
	bool (*sync)(void);
	bool (*can_write)(uint32_t sector, uint32_t count);
};

void msc_start(struct msc_disk *disks, uint8_t count);
void msc_poll(void);
