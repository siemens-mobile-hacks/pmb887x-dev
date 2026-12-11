#pragma once

#include <stdbool.h>
#include <stdint.h>

#define FAT_NAME_MAX	64

typedef struct fat_file_t fat_file_t;

struct fat_file_t {
	char name[FAT_NAME_MAX];
	uint32_t first_cluster;
	bool is_contiguous;
	bool is_directory;
	uint32_t size;
	uint32_t cursor_cluster;
	uint32_t cursor_index;
};

bool fat_mount(void);
bool fat_open(const char *path, fat_file_t *file);
bool fat_read(fat_file_t *file, uint32_t offset, void *buffer, uint32_t size);
