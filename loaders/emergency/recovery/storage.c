#include "storage.h"

#include <pmb887x.h>
#include <string.h>
#include <stdlib.h>
#include <strings.h>

static FATFS storage_volume;

bool storage_mount(void) {
	return f_mount(&storage_volume, "", 1) == FR_OK;
}

bool storage_get_info(storage_info_t *info) {
	FATFS *volume;
	DWORD free_clusters;
	if (f_getfree("", &free_clusters, &volume) != FR_OK)
		return false;
	uint64_t cluster_bytes = (uint64_t) volume->csize * FF_MAX_SS;
	info->total_mb = (uint32_t) ((uint64_t) (volume->n_fatent - 2) * cluster_bytes >> 20);
	info->free_mb = (uint32_t) ((uint64_t) free_clusters * cluster_bytes >> 20);
	info->is_exfat = volume->fs_type == FS_EXFAT;
	return true;
}

static uint32_t storage_limit_size(FSIZE_t size) {
	return size > UINT32_MAX ? UINT32_MAX : (uint32_t) size;
}

static bool storage_has_extension(const char *name, const char *extension) {
	uint32_t name_length = strlen(name);
	uint32_t extension_length = strlen(extension);
	return name_length >= extension_length && strcasecmp(name + name_length - extension_length, extension) == 0;
}

static int storage_compare_entries(const void *a, const void *b) {
	const storage_entry_t *first = a;
	const storage_entry_t *second = b;
	if (first->is_directory != second->is_directory)
		return first->is_directory ? -1 : 1;
	return strcasecmp(first->name, second->name);
}

uint32_t storage_list(const char *dir, const char *extension, storage_entry_t *entries, uint32_t max_entries) {
	DIR handle;
	FILINFO info;
	uint32_t count = 0;

	if (f_opendir(&handle, dir) != FR_OK)
		return 0;
	while (count < max_entries && f_readdir(&handle, &info) == FR_OK && info.fname[0] != 0) {
		bool is_hidden = (info.fattrib & (AM_HID | AM_SYS)) != 0;
		bool is_directory = (info.fattrib & AM_DIR) != 0;
		if (is_hidden || (!is_directory && !storage_has_extension(info.fname, extension)))
			continue;

		storage_entry_t *entry = &entries[count++];
		snprintf(entry->name, sizeof(entry->name), "%s", info.fname);
		snprintf(entry->path, sizeof(entry->path), "%s%s%s", dir, dir[0] != 0 ? "/" : "", info.fname);
		entry->size = storage_limit_size(info.fsize);
		entry->is_directory = is_directory;
	}
	f_closedir(&handle);
	qsort(entries, count, sizeof(entries[0]), storage_compare_entries);
	return count;
}

bool storage_open(const storage_entry_t *entry, storage_file_t *file) {
	snprintf(file->path, sizeof(file->path), "%s", entry->path);
	snprintf(file->name, sizeof(file->name), "%s", entry->name);
	return f_open(&file->fil, file->path, FA_READ) == FR_OK;
}

uint32_t storage_get_size(storage_file_t *file) {
	return storage_limit_size(f_size(&file->fil));
}

bool storage_read(storage_file_t *file, uint32_t offset, void *buffer, uint32_t size) {
	UINT read;
	if (f_lseek(&file->fil, offset) != FR_OK || f_read(&file->fil, buffer, size, &read) != FR_OK)
		return false;
	return read == size;
}

bool storage_create(const char *dir, const char *name, storage_file_t *file) {
	FRESULT made = f_mkdir(dir);
	if (made != FR_OK && made != FR_EXIST)
		return false;

	snprintf(file->path, sizeof(file->path), "%s/%s", dir, name);
	snprintf(file->name, sizeof(file->name), "%s", name);
	return f_open(&file->fil, file->path, FA_WRITE | FA_CREATE_NEW) == FR_OK;
}

bool storage_write(storage_file_t *file, const void *data, uint32_t size) {
	UINT written;
	return f_write(&file->fil, data, size, &written) == FR_OK && written == size;
}

bool storage_close(storage_file_t *file) {
	return f_close(&file->fil) == FR_OK;
}

bool storage_reopen_read(storage_file_t *file) {
	if (!storage_close(file))
		return false;
	return f_open(&file->fil, file->path, FA_READ) == FR_OK;
}

bool storage_remove(storage_file_t *file) {
	return f_unlink(file->path) == FR_OK;
}
