#include "ffs-disk.h"
#include "fat-boot.h"
#include "workspace.h"

#include <common/flash/flash.h>
#include <ff.h>
#include <stddef.h>
#include <string.h>

#define FAT16_EOC 0xFFF8
#define FFS_MAX_DEPTH 32
#define FFS_ATTRIBUTES (AM_RDO | AM_HID | AM_SYS | AM_ARC)
#define FFS_PREFIX "1:/FFS_0"
#define FFS_ROOT_LEN (sizeof(FFS_PREFIX) - 1)

static const char NAMES[FFS_VOLUMES][8] = { "FFS_0", "FFS_1", "FFS_2" };
static struct ffs_map *current;
static struct ffs_map *pending;
static uint32_t free_slots;
static uint32_t data_sector;
static flash_program_t program_block;
static struct ffs_staged_block {
	uint32_t address;
	uint32_t size;
} staged;
static FATFS fs;
static struct fat_boot exported_boot;
static char path[FFS_ROOT_LEN + SIEFFS_PATH_MAX + 1];
static char *const relative = path + FFS_ROOT_LEN;
static sieffs_dirent_t entry;
static FILINFO info;
static FIL file;
static bool dirty;
static uint8_t buffer[4096];
uint32_t ffs_sector_count;

static int ffs_read(sieffs_flash_t *flash, uint32_t offset, void *data, uint32_t size) {
	struct ffs_partition *part = flash->ctx;
	uint8_t *bytes = data;
	while (size) {
		uint32_t index = offset / flash->block_size;
		if (index >= flash->nblocks)
			return SIEFFS_ERR_IO;
		uint32_t start = offset % flash->block_size;
		uint32_t length = flash->block_size - start;
		if (length > size)
			length = size;
		if (staged.size && staged.address == part->addresses[index]) {
			memcpy(bytes, workspace.ffs.block + start, length);
		} else {
			flash_read(FLASH_SPACE_MAIN, part->addresses[index] + start, bytes, length);
		}
		bytes += length;
		size -= length;
		offset += length;
	}
	return 0;
}

static bool ffs_commit_block(void) {
	if (!staged.size)
		return true;
	for (uint32_t offset = 0; offset < staged.size;) {
		flash_block_t block;
		uint32_t address = staged.address + offset;
		if (!flash_get_block(FLASH_SPACE_MAIN, address, &block))
			return false;
		if (block.address != address || block.size > staged.size - offset)
			return false;
		if (program_block(&block, workspace.ffs.block + offset).status != FLASH_STATUS_DONE)
			return false;
		offset += block.size;
	}
	staged.size = 0;
	return true;
}

static int ffs_stage_block(sieffs_flash_t *flash, uint32_t index) {
	if (!program_block)
		return SIEFFS_ERR_ROFS;
	if (index >= flash->nblocks)
		return SIEFFS_ERR_IO;
	struct ffs_partition *part = flash->ctx;
	uint32_t address = part->addresses[index];
	if (staged.size && address == staged.address)
		return 0;
	if (!ffs_commit_block())
		return SIEFFS_ERR_IO;
	staged.address = address;
	staged.size = flash->block_size;
	flash_read(FLASH_SPACE_MAIN, address, workspace.ffs.block, staged.size);
	return 0;
}

static int ffs_program(sieffs_flash_t *flash, uint32_t offset, const void *data, uint32_t size) {
	uint32_t start = offset % flash->block_size;
	if (size > flash->block_size - start)
		return SIEFFS_ERR_IO;
	int result = ffs_stage_block(flash, offset / flash->block_size);
	if (result)
		return result;
	memcpy(workspace.ffs.block + start, data, size);
	return 0;
}

static int ffs_erase(sieffs_flash_t *flash, uint32_t index) {
	int result = ffs_stage_block(flash, index);
	if (result)
		return result;
	memset(workspace.ffs.block, 0xFF, staged.size);
	return 0;
}

static bool ffs_discover(sieffs_layout_t layout) {
	for (uint32_t i = 0; i < FFS_VOLUMES; i++) {
		struct ffs_partition *part = &workspace.ffs.partitions[i];
		part->flash = (sieffs_flash_t) {
			.ctx = part, .read = ffs_read, .program = ffs_program, .erase = ffs_erase,
		};
	}
	for (uint32_t i = 0; i < flash_get_chip_count(); i++) {
		const flash_chip_t *chip = flash_get_chip(i);
		for (uint32_t offset = 0; offset < chip->size;) {
			flash_block_t block;
			if (!flash_get_block(FLASH_SPACE_MAIN, chip->address + offset, &block))
				return false;
			uint8_t name[8];
			uint32_t header = layout == SIEFFS_LAYOUT_ELKA ? block.size - 32 : 0;
			flash_read(FLASH_SPACE_MAIN, block.address + header, name, sizeof(name));
			offset += block.size;
			for (uint32_t j = 0; j < FFS_VOLUMES; j++) {
				if (memcmp(name, NAMES[j], sizeof(name)))
					continue;
				struct ffs_partition *part = &workspace.ffs.partitions[j];
				sieffs_flash_t *flash = &part->flash;
				if (flash->nblocks == FFS_MAX_BLOCKS || block.size > sizeof(workspace.ffs.block))
					return false;
				if (!flash->nblocks)
					flash->block_size = block.size;
				if (flash->block_size != block.size) {
					if (layout != SIEFFS_LAYOUT_SGOLD2 || block.size > flash->block_size)
						return false;
					if (block.address % flash->block_size)
						return false;
					uint32_t end = block.address + flash->block_size;
					flash_block_t last;
					if (!flash_get_block(FLASH_SPACE_MAIN, end - 1, &last))
						return false;
					if (last.chip != chip || last.address + last.size != end)
						return false;
					offset = end - chip->address;
				}
				part->addresses[flash->nblocks++] = block.address;
				break;
			}
		}
	}
	return true;
}

static sieffs_file_t *ffs_sector_source(uint32_t sector, uint32_t *offset) {
	uint32_t index = sector - data_sector;
	struct ffs_cluster cluster = current->clusters[index / FFS_CLUSTER_SECTORS];
	if (!cluster.file)
		return NULL;
	*offset = (cluster.offset * FFS_CLUSTER_SECTORS + index % FFS_CLUSTER_SECTORS) * MSC_SECTOR_SIZE;
	return &current->files[cluster.file - 1];
}

static bool ffs_read_sector(uint32_t sector, uint8_t *data) {
	uint16_t slot = workspace.ffs.sector_map[sector];
	if (slot) {
		memcpy(data, workspace.ffs.cache[slot - 1], MSC_SECTOR_SIZE);
		return true;
	}
	memset(data, 0, MSC_SECTOR_SIZE);
	if (sector < data_sector)
		return true;
	uint32_t offset;
	sieffs_file_t *source = ffs_sector_source(sector, &offset);
	if (!source || offset >= source->size)
		return true;
	uint32_t size = source->size - offset;
	if (size > MSC_SECTOR_SIZE)
		size = MSC_SECTOR_SIZE;
	if (sieffs_seek(source, offset, SIEFFS_SEEK_SET) < 0)
		return false;
	return sieffs_read(source, data, size) == (int) size;
}

bool ffs_disk_read(uint32_t sector, uint32_t count, void *data) {
	if (sector >= ffs_sector_count || count > ffs_sector_count - sector)
		return false;
	for (uint32_t i = 0; i < count; i++) {
		if (!ffs_read_sector(sector + i, (uint8_t *) data + i * MSC_SECTOR_SIZE))
			return false;
	}
	return true;
}

bool ffs_disk_write(uint32_t sector, uint32_t count, const void *data) {
	if (sector >= ffs_sector_count || count > ffs_sector_count - sector)
		return false;
	uint32_t needed = 0;
	for (uint32_t i = 0; i < count; i++)
		needed += !workspace.ffs.sector_map[sector + i];
	if (needed > free_slots)
		return false;
	for (uint32_t i = 0; i < count; i++) {
		uint16_t *slot = &workspace.ffs.sector_map[sector + i];
		if (!*slot)
			*slot = workspace.ffs.free_slots[--free_slots];
		memcpy(workspace.ffs.cache[*slot - 1], (const uint8_t *) data + i * MSC_SECTOR_SIZE, MSC_SECTOR_SIZE);
	}
	dirty = true;
	return true;
}

static bool ffs_export_file(sieffs_volume_t *vol, uint32_t size) {
	if (!size)
		return true;
	if (current->count == FFS_MAX_FILES || f_expand(&file, size, 1) != FR_OK)
		return false;
	if (sieffs_open(vol, relative, SIEFFS_O_RDONLY, NULL, &current->files[current->count]))
		return false;
	current->count++;
	uint32_t first = file.obj.sclust - 2;
	for (uint32_t i = 0; i * FFS_CLUSTER_SECTORS * MSC_SECTOR_SIZE < size; i++)
		current->clusters[first + i] = (struct ffs_cluster) { current->count, i };
	return true;
}

static bool ffs_append(size_t length, const char *name) {
	size_t size = strlen(name);
	if (!size || length + size + 2 > sizeof(path) || strchr(name, '/') || strchr(name, '\\'))
		return false;
	path[length] = '/';
	memcpy(path + length + 1, name, size + 1);
	return true;
}

static bool ffs_export_tree(sieffs_volume_t *vol, uint32_t depth) {
	sieffs_dir_t dir;
	if (depth >= FFS_MAX_DEPTH || sieffs_opendir(vol, depth ? relative : "/", &dir))
		return false;
	size_t length = strlen(path);
	int result;
	while ((result = sieffs_readdir(&dir, &entry)) == 1) {
		if (!ffs_append(length, entry.name))
			return false;
		sieffs_stat_t st;
		int status = sieffs_stat(vol, relative, &st);
		if (status == SIEFFS_ERR_NOENT) {
			path[length] = 0;
			continue;
		}
		if (status)
			return false;
		if (entry.is_dir) {
			if (f_mkdir(path) != FR_OK || !ffs_export_tree(vol, depth + 1))
				return false;
		} else {
			if (f_open(&file, path, FA_WRITE | FA_CREATE_NEW) != FR_OK)
				return false;
			bool ok = ffs_export_file(vol, st.size);
			if (f_close(&file) != FR_OK || !ok)
				return false;
		}
		info.fdate = st.time >> 16;
		info.ftime = st.time;
		if (f_utime(path, &info) != FR_OK || f_chmod(path, st.attributes, FFS_ATTRIBUTES) != FR_OK)
			return false;
		path[length] = 0;
	}
	return !result && !sieffs_closedir(&dir);
}

static bool ffs_update_file(sieffs_volume_t *vol, bool exists, uint32_t size) {
	static uint8_t piece[4096];
	static uint8_t original[4096];
	sieffs_file_t target;
	if (sieffs_open(vol, relative, SIEFFS_O_RDWR | SIEFFS_O_CREAT, piece, &target))
		return false;
	for (uint32_t offset = 0; offset < size;) {
		UINT chunk = size - offset;
		if (chunk > sizeof(buffer))
			chunk = sizeof(buffer);
		UINT received;
		if (f_read(&file, buffer, chunk, &received) != FR_OK || received != chunk)
			return false;
		if (exists && offset + chunk <= target.size) {
			if (sieffs_read(&target, original, chunk) != (int) chunk)
				return false;
			if (!memcmp(buffer, original, chunk)) {
				offset += chunk;
				continue;
			}
			if (sieffs_seek(&target, offset, SIEFFS_SEEK_SET) < 0)
				return false;
		}
		if (sieffs_write(&target, buffer, chunk) != (int) chunk)
			return false;
		offset += chunk;
	}
	if (size < target.size && sieffs_truncate(&target, size))
		return false;
	return !sieffs_close(&target);
}

static bool ffs_prune(sieffs_volume_t *vol, uint32_t depth, bool remove_all) {
	size_t length = strlen(path);
	sieffs_dir_t dir;
	if (depth >= FFS_MAX_DEPTH || sieffs_opendir(vol, depth ? relative : "/", &dir))
		return false;
	int result;
	while ((result = sieffs_readdir(&dir, &entry)) == 1) {
		if (!ffs_append(length, entry.name))
			return false;
		sieffs_stat_t st;
		int lookup = sieffs_stat(vol, relative, &st);
		if (lookup == SIEFFS_ERR_NOENT) {
			path[length] = 0;
			continue;
		}
		if (lookup)
			return false;
		bool directory = entry.is_dir;
		FRESULT status = remove_all ? FR_NO_FILE : f_stat(path, &info);
		if (status != FR_OK && status != FR_NO_FILE)
			return false;
		bool remove = status == FR_NO_FILE || directory != !!(info.fattrib & AM_DIR);
		if (directory && !ffs_prune(vol, depth + 1, remove))
			return false;
		if (remove && (directory ? sieffs_rmdir(vol, relative) : sieffs_unlink(vol, relative)))
			return false;
		path[length] = 0;
		if (remove) {
			sieffs_closedir(&dir);
			if (sieffs_opendir(vol, depth ? relative : "/", &dir))
				return false;
		}
	}
	return !result && !sieffs_closedir(&dir);
}

static bool ffs_claim_cluster(uint32_t *cluster, struct ffs_cluster owner) {
	if (*cluster < 2 || *cluster >= fs.n_fatent)
		return false;
	uint32_t index = *cluster - 2;
	if (workspace.ffs.directories[index] || pending->clusters[index].file)
		return false;

	uint32_t offset = *cluster * sizeof(uint16_t);
	uint16_t slot = workspace.ffs.sector_map[fs.fatbase + offset / MSC_SECTOR_SIZE];
	if (!slot)
		return false;
	uint16_t next;
	memcpy(&next, workspace.ffs.cache[slot - 1] + offset % MSC_SECTOR_SIZE, sizeof(next));
	workspace.ffs.directories[index] = !owner.file;
	pending->clusters[index] = owner;
	*cluster = next;
	return true;
}

static bool ffs_validate_directory(uint32_t first, uint32_t parent) {
	uint32_t cluster = first;
	do {
		if (!ffs_claim_cluster(&cluster, (struct ffs_cluster) { 0 }))
			return false;
	} while (cluster < FAT16_EOC);

	struct fat_entry entries[MSC_SECTOR_SIZE / sizeof(struct fat_entry)];
	if (!ffs_read_sector(data_sector + (first - 2) * FFS_CLUSTER_SECTORS, (uint8_t *) entries))
		return false;
	if (memcmp(entries[0].name, ".          ", 11) || memcmp(entries[1].name, "..         ", 11))
		return false;
	if (!(entries[0].attributes & AM_DIR) || !(entries[1].attributes & AM_DIR))
		return false;
	return entries[0].cluster == first && entries[1].cluster == parent;
}

static bool ffs_same_source(struct ffs_cluster old, const sieffs_file_t *target, uint32_t offset) {
	if (!old.file || old.offset != offset)
		return false;
	const sieffs_file_t *source = &current->files[old.file - 1];
	return source->vol == target->vol && source->id == target->id;
}

static bool ffs_plan_file(sieffs_volume_t *vol, bool exists) {
	uint32_t size = f_size(&file);
	uint32_t cluster = file.obj.sclust;
	if (!size && cluster)
		return false;
	if (size && pending->count == FFS_MAX_FILES)
		return false;
	sieffs_file_t target = { 0 };
	if (exists && sieffs_open(vol, relative, SIEFFS_O_RDONLY, NULL, &target))
		return false;

	bool changed = !exists || target.size != size;
	for (uint32_t i = 0; i * FFS_CLUSTER_SECTORS * MSC_SECTOR_SIZE < size; i++) {
		uint32_t first = cluster;
		struct ffs_cluster owner = { pending->count + 1, i };
		if (!ffs_claim_cluster(&cluster, owner))
			return false;
		if (!ffs_same_source(current->clusters[first - 2], &target, i))
			changed = true;
		uint32_t sector = data_sector + (first - 2) * FFS_CLUSTER_SECTORS;
		for (uint32_t j = 0; j < FFS_CLUSTER_SECTORS; j++) {
			if (workspace.ffs.sector_map[sector + j])
				changed = true;
		}
	}
	if (size) {
		if (cluster < FAT16_EOC)
			return false;
		workspace.ffs.changed[pending->count] = changed;
		pending->files[pending->count++] = target;
	}
	if (changed && target.size) {
		for (uint32_t i = 0; i < current->count; i++) {
			if (current->files[i].vol == vol && current->files[i].id == target.id) {
				workspace.ffs.overwritten[i] = true;
				break;
			}
		}
	}
	return true;
}

static bool ffs_preserve_sources(void) {
	uint32_t count = 0;
	for (uint32_t i = 0; i < fs.n_fatent - 2; i++) {
		struct ffs_cluster old = current->clusters[i];
		if (!old.file)
			continue;
		struct ffs_cluster next = pending->clusters[i];
		if (!workspace.ffs.directories[i]) {
			if (!next.file || !workspace.ffs.overwritten[old.file - 1])
				continue;
			if (ffs_same_source(old, &pending->files[next.file - 1], next.offset))
				continue;
		}
		uint32_t first = data_sector + i * FFS_CLUSTER_SECTORS;
		for (uint32_t sector = first; sector < first + FFS_CLUSTER_SECTORS; sector++) {
			if (workspace.ffs.sector_map[sector])
				continue;
			if (count == free_slots)
				return false;
			uint16_t slot = workspace.ffs.free_slots[free_slots - count - 1];
			if (!ffs_read_sector(sector, workspace.ffs.cache[slot - 1]))
				return false;
			workspace.ffs.saved_sectors[count++] = sector;
		}
	}
	for (uint32_t i = 0; i < count; i++) {
		uint32_t sector = workspace.ffs.saved_sectors[i];
		workspace.ffs.sector_map[sector] = workspace.ffs.free_slots[--free_slots];
	}
	return true;
}

static bool ffs_import_file(sieffs_volume_t *vol, bool exists) {
	uint32_t size = f_size(&file);
	if (!size)
		return ffs_update_file(vol, exists, 0);
	uint32_t index = pending->clusters[file.obj.sclust - 2].file - 1;
	if (!workspace.ffs.changed[index])
		return true;
	if (!ffs_update_file(vol, exists, size))
		return false;
	return !sieffs_open(vol, relative, SIEFFS_O_RDONLY, NULL, &pending->files[index]);
}

static bool ffs_import_tree(sieffs_volume_t *vol, uint32_t depth, uint32_t parent, bool apply) {
	DIR dir;
	if (depth >= FFS_MAX_DEPTH || f_opendir(&dir, path) != FR_OK)
		return false;
	if (!apply && !ffs_validate_directory(dir.obj.sclust, parent)) {
		f_closedir(&dir);
		return false;
	}
	size_t length = strlen(path);
	for (;;) {
		if (f_readdir(&dir, &info) != FR_OK)
			return false;
		if (!info.fname[0])
			return f_closedir(&dir) == FR_OK;
		if (!ffs_append(length, info.fname) || info.fsize > fs.n_fatent * fs.csize * MSC_SECTOR_SIZE)
			return false;
		uint16_t attributes = info.fattrib & FFS_ATTRIBUTES;
		uint32_t time = ((uint32_t) info.fdate << 16) | info.ftime;
		sieffs_stat_t st;
		int result = sieffs_stat(vol, relative, &st);
		if (result && result != SIEFFS_ERR_NOENT)
			return false;
		if (!result && ((info.fattrib ^ st.attributes) & AM_DIR))
			return false;
		if (info.fattrib & AM_DIR) {
			if (apply && result && sieffs_mkdir(vol, relative))
				return false;
			if (!ffs_import_tree(vol, depth + 1, dir.obj.sclust, apply))
				return false;
		} else {
			if (f_open(&file, path, FA_READ) != FR_OK)
				return false;
			bool ok = apply ? ffs_import_file(vol, !result) : ffs_plan_file(vol, !result);
			if (f_close(&file) != FR_OK || !ok)
				return false;
		}
		if (apply) {
			if (sieffs_stat(vol, relative, &st))
				return false;
			if (st.time != time && sieffs_set_time(vol, relative, time))
				return false;
			attributes |= st.attributes & ~FFS_ATTRIBUTES;
			if (st.attributes != attributes && sieffs_set_attr(vol, relative, attributes))
				return false;
		}
		path[length] = 0;
	}
}

static bool ffs_validate_roots(void) {
	DIR dir;
	if (f_opendir(&dir, "1:/") != FR_OK)
		return false;
	uint32_t found = 0;
	for (;;) {
		if (f_readdir(&dir, &info) != FR_OK)
			return false;
		if (!info.fname[0])
			break;
		if (!(info.fattrib & AM_DIR))
			return false;
		uint32_t index = 0;
		while (index < FFS_VOLUMES && strcmp(info.fname, NAMES[index]))
			index++;
		if (index == FFS_VOLUMES)
			return false;
		if (!workspace.ffs.partitions[index].flash.nblocks)
			return false;
		if (found & (1u << index))
			return false;
		found |= 1u << index;
	}
	if (f_closedir(&dir) != FR_OK)
		return false;
	for (uint32_t i = 0; i < FFS_VOLUMES; i++) {
		if (workspace.ffs.partitions[i].flash.nblocks && !(found & (1u << i)))
			return false;
	}
	return true;
}

static bool ffs_import(bool apply) {
	for (uint32_t i = 0; i < FFS_VOLUMES; i++) {
		if (!workspace.ffs.partitions[i].flash.nblocks)
			continue;
		memcpy(path, FFS_PREFIX, sizeof(FFS_PREFIX));
		path[FFS_ROOT_LEN - 1] += i;
		sieffs_volume_t *vol = &workspace.ffs.partitions[i].volume;
		if (!ffs_import_tree(vol, 0, 0, apply))
			return false;
	}
	if (!apply)
		return true;
	for (uint32_t i = 0; i < FFS_VOLUMES; i++) {
		if (!workspace.ffs.partitions[i].flash.nblocks)
			continue;
		memcpy(path, FFS_PREFIX, sizeof(FFS_PREFIX));
		path[FFS_ROOT_LEN - 1] += i;
		if (!ffs_prune(&workspace.ffs.partitions[i].volume, 0, false))
			return false;
	}
	return ffs_commit_block();
}

static void ffs_publish_map(void) {
	struct ffs_map *previous = current;
	current = pending;
	pending = previous;
	for (uint32_t i = data_sector; i < ffs_sector_count; i++) {
		uint16_t *slot = &workspace.ffs.sector_map[i];
		if (!*slot)
			continue;
		uint32_t offset;
		const sieffs_file_t *source = ffs_sector_source(i, &offset);
		if (!source)
			continue;
		if (offset + MSC_SECTOR_SIZE > source->size) {
			uint32_t used = offset < source->size ? source->size - offset : 0;
			static const uint8_t ZERO[MSC_SECTOR_SIZE] = { 0 };
			if (memcmp(workspace.ffs.cache[*slot - 1] + used, ZERO, MSC_SECTOR_SIZE - used))
				continue;
		}
		workspace.ffs.free_slots[free_slots++] = *slot;
		*slot = 0;
	}
}

static bool ffs_sync(void) {
	if (!dirty)
		return true;
	struct fat_boot boot;
	if (!ffs_disk_read(0, 1, &boot))
		return false;
	if (memcmp(&boot, &exported_boot, offsetof(struct fat_boot, drive)) || boot.signature != exported_boot.signature)
		return false;
	bool ok = f_mount(&fs, "1:", 1) == FR_OK && fs.fs_type == FS_FAT16 && fs.database == data_sector;
	if (ok) {
		memset(pending, 0, sizeof(*pending));
		memset(workspace.ffs.directories, 0, sizeof(workspace.ffs.directories));
		memset(workspace.ffs.overwritten, 0, sizeof(workspace.ffs.overwritten));
		ok = ffs_validate_roots() && ffs_import(false) && ffs_preserve_sources() && ffs_import(true);
	}
	f_mount(NULL, "1:", 0);
	if (!ok)
		return false;

	ffs_publish_map();
	dirty = false;
	return true;
}

static bool ffs_export(const char *label) {
	MKFS_PARM params = { .fmt = FM_SFD | FM_FAT, .au_size = FFS_CLUSTER_SECTORS * MSC_SECTOR_SIZE };
	if (f_mkfs("1:", &params, buffer, sizeof(buffer)) != FR_OK)
		return false;
	if (!ffs_disk_read(0, 1, &exported_boot))
		return false;
	size_t length = strlen(label);
	if (length > sizeof(exported_boot.label))
		return false;
	char volume[sizeof(exported_boot.label) + 3] = "1:";
	memcpy(volume + 2, label, length + 1);
	memset(exported_boot.label, ' ', sizeof(exported_boot.label));
	memcpy(exported_boot.label, label, length);
	if (!ffs_disk_write(0, 1, &exported_boot))
		return false;
	if (f_mount(&fs, "1:", 1) != FR_OK || f_setlabel(volume) != FR_OK)
		return false;
	if (fs.fs_type != FS_FAT16 || fs.csize != FFS_CLUSTER_SECTORS)
		return false;
	data_sector = fs.database;
	for (uint32_t i = 0; i < FFS_VOLUMES; i++) {
		if (!workspace.ffs.partitions[i].flash.nblocks)
			continue;
		memcpy(path, FFS_PREFIX, sizeof(FFS_PREFIX));
		path[FFS_ROOT_LEN - 1] += i;
		if (f_mkdir(path) != FR_OK || !ffs_export_tree(&workspace.ffs.partitions[i].volume, 0))
			return false;
	}
	return true;
}

struct msc_disk ffs_disk_init(sieffs_layout_t layout, flash_program_t program, const char *label) {
	struct msc_disk disk = { .name = label };
	program_block = program;
	staged.size = 0;
	current = &workspace.ffs.maps[0];
	pending = &workspace.ffs.maps[1];
	memset(current, 0, sizeof(*current));
	free_slots = FFS_CACHE_SECTORS;
	for (uint32_t i = 0; i < free_slots; i++)
		workspace.ffs.free_slots[i] = i + 1;
	data_sector = 0;
	ffs_sector_count = 0;
	memset(workspace.ffs.sector_map, 0, sizeof(workspace.ffs.sector_map));
	if (!ffs_discover(layout))
		return disk;
	for (uint32_t i = 0; i < FFS_VOLUMES; i++) {
		struct ffs_partition *part = &workspace.ffs.partitions[i];
		if (!part->flash.nblocks)
			continue;
		sieffs_config_t config = {
			.layout = layout,
			.name = NAMES[i],
			.chunk_size = i == 2 ? 4096 : 2048,
			.index = { part->keys, part->values, FFS_SLOTS },
			.blocks = part->blocks,
			.scratch = part->scratch,
			.scratch_size = sizeof(part->scratch),
		};
		if (sieffs_mount(&part->volume, &part->flash, &config) || !sieffs_formatted(&part->volume))
			return disk;
		if (part->volume.readonly)
			program_block = NULL;
		uint32_t total;
		sieffs_statvfs(&part->volume, &total, NULL);
		ffs_sector_count += total / MSC_SECTOR_SIZE;
	}
	if (!ffs_sector_count || ffs_sector_count > FFS_MAX_SECTORS)
		return disk;
	bool ok = ffs_export(label);
	f_mount(NULL, "1:", 0);
	if (!ok)
		return disk;
	dirty = false;
	disk.sectors = ffs_sector_count;
	disk.read = ffs_disk_read;
	if (program_block) {
		disk.write = ffs_disk_write;
		disk.sync = ffs_sync;
	}
	return disk;
}
