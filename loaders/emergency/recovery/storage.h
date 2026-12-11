#pragma once

#include <ff.h>
#include <stdbool.h>
#include <stdint.h>

#define STORAGE_NAME_MAX	64
#define STORAGE_PATH_MAX	(2 * STORAGE_NAME_MAX)
#define STORAGE_BACKUP_DIR	"backup"

typedef struct storage_entry_t storage_entry_t;
typedef struct storage_file_t storage_file_t;
typedef struct storage_info_t storage_info_t;

struct storage_entry_t {
	char path[STORAGE_PATH_MAX];
	char name[STORAGE_NAME_MAX];
	uint32_t size;
	bool is_directory;
};

struct storage_file_t {
	FIL fil;
	char path[STORAGE_PATH_MAX];
	char name[STORAGE_NAME_MAX];
};

struct storage_info_t {
	uint32_t total_mb;
	uint32_t free_mb;
	bool is_exfat;
};

bool storage_mount(void);
bool storage_get_info(storage_info_t *info);
uint32_t storage_list(const char *dir, const char *extension, storage_entry_t *entries, uint32_t max_entries);
bool storage_open(const storage_entry_t *entry, storage_file_t *file);
uint32_t storage_get_size(storage_file_t *file);
bool storage_read(storage_file_t *file, uint32_t offset, void *buffer, uint32_t size);
bool storage_create(const char *dir, const char *name, storage_file_t *file);
bool storage_write(storage_file_t *file, const void *data, uint32_t size);
bool storage_close(storage_file_t *file);
bool storage_reopen_read(storage_file_t *file);
bool storage_remove(storage_file_t *file);
