#pragma once

#include "msc.h"

struct fat_boot {
	uint8_t jump[3];
	char oem[8] __attribute__((nonstring));
	uint16_t bytes_per_sector;
	uint8_t sectors_per_cluster;
	uint16_t reserved;
	uint8_t copies;
	uint16_t root_entries;
	uint16_t small_sectors;
	uint8_t media;
	uint16_t fat_sectors;
	uint16_t sectors_per_track;
	uint16_t heads;
	uint32_t hidden;
	uint32_t sectors;
	uint8_t drive;
	uint8_t state;
	uint8_t extended;
	uint32_t serial;
	char label[11] __attribute__((nonstring));
	char type[8] __attribute__((nonstring));
	uint8_t boot_code[448];
	uint16_t signature;
} __attribute__((packed));

_Static_assert(sizeof(struct fat_boot) == MSC_SECTOR_SIZE, "FAT16 boot sector");

struct fat_entry {
	char name[11] __attribute__((nonstring));
	uint8_t attributes;
	uint8_t case_flags;
	uint8_t timestamps[7];
	uint16_t cluster_high;
	uint16_t time;
	uint16_t date;
	uint16_t cluster;
	uint32_t size;
} __attribute__((packed));

_Static_assert(sizeof(struct fat_entry) == 32, "FAT directory entry");
