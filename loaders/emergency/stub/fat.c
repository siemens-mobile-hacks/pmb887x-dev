#include "fat.h"

#include <pmb887x.h>
#include <string.h>

#include "sd.h"

#define FAT_SIGNATURE				0xAA55
#define FAT_SIGNATURE_OFFSET		510
#define FAT_MBR_PARTITIONS_OFFSET	446
#define FAT_MBR_PARTITION_SIZE		16
#define FAT_MBR_PARTITION_COUNT		4
#define FAT_DIR_ENTRY_SIZE			32
#define FAT_DIR_ENTRIES_PER_SECTOR	(SD_BLOCK_SIZE / FAT_DIR_ENTRY_SIZE)
#define FAT_LFN_CHARS				13
#define FAT_MIN_FAT16_CLUSTERS		4085
#define FAT_MIN_FAT32_CLUSTERS		65525
#define FAT32_CLUSTER_MASK			0x0FFFFFFF
#define FAT_CASE_BASE_LOWER			BIT(3)
#define FAT_CASE_EXTENSION_LOWER	BIT(4)
#define EXFAT_SIGNATURE				"EXFAT   "
#define EXFAT_NAME_CHARS			15
#define EXFAT_ATTRIBUTE_DIRECTORY	BIT(4)
#define EXFAT_NO_FAT_CHAIN			BIT(1)

enum fat_type {
	FAT_TYPE_FAT16,
	FAT_TYPE_FAT32,
	FAT_TYPE_EXFAT,
};

enum fat_partition_type {
	FAT_PARTITION_FAT16_SMALL = 0x04,
	FAT_PARTITION_FAT16 = 0x06,
	FAT_PARTITION_EXFAT = 0x07,
	FAT_PARTITION_FAT32_CHS = 0x0B,
	FAT_PARTITION_FAT32_LBA = 0x0C,
	FAT_PARTITION_FAT16_LBA = 0x0E,
};

enum fat_attribute {
	FAT_ATTRIBUTE_VOLUME_ID = 0x08,
	FAT_ATTRIBUTE_DIRECTORY = 0x10,
	FAT_ATTRIBUTE_LFN = 0x0F,
};

enum fat_dir_marker {
	FAT_DIR_END = 0x00,
	FAT_DIR_DELETED = 0xE5,
	FAT_LFN_LAST = 0x40,
	FAT_LFN_ORDINAL_MASK = 0x3F,
};

enum exfat_entry_type {
	EXFAT_ENTRY_FILE = 0x85,
	EXFAT_ENTRY_STREAM = 0xC0,
	EXFAT_ENTRY_NAME = 0xC1,
};

typedef struct fat_dir_t fat_dir_t;

struct fat_dir_t {
	uint32_t first_cluster;
	bool is_contiguous;
};

struct fat_volume {
	enum fat_type type;
	uint32_t sectors_per_cluster;
	uint32_t fat_start;
	uint32_t root_start;
	uint32_t root_sectors;
	uint32_t root_cluster;
	uint32_t data_start;
	uint32_t cluster_count;
};

static struct fat_volume fat_volume;
static uint32_t fat_sector[SD_BLOCK_SIZE / 4];
static uint32_t fat_cached_sector = UINT32_MAX;
static uint32_t fat_table[SD_BLOCK_SIZE / 4];
static uint32_t fat_cached_table = UINT32_MAX;

static uint16_t fat_get_u16(const uint8_t *data, uint32_t offset) {
	return data[offset] | (data[offset + 1] << 8);
}

static uint32_t fat_get_u32(const uint8_t *data, uint32_t offset) {
	return fat_get_u16(data, offset) | ((uint32_t) fat_get_u16(data, offset + 2) << 16);
}

static const uint8_t *fat_load_sector(uint32_t *buffer, uint32_t *cached, uint32_t sector) {
	if (*cached != sector) {
		*cached = UINT32_MAX;
		if (!sd_read_blocks(sector, 1, buffer))
			return NULL;
		*cached = sector;
	}
	return (const uint8_t *) buffer;
}

static const uint8_t *fat_read_sector(uint32_t sector) {
	return fat_load_sector(fat_sector, &fat_cached_sector, sector);
}

static bool fat_is_boot_sector(const uint8_t *sector) {
	return (sector[0] == 0xEB || sector[0] == 0xE9) && fat_get_u16(sector, 11) == SD_BLOCK_SIZE;
}

static bool fat_is_exfat_boot_sector(const uint8_t *sector) {
	return memcmp(sector + 3, EXFAT_SIGNATURE, strlen(EXFAT_SIGNATURE)) == 0;
}

static bool fat_is_fat_partition(uint8_t type) {
	switch (type) {
		case FAT_PARTITION_FAT16_SMALL:
		case FAT_PARTITION_FAT16:
		case FAT_PARTITION_EXFAT:
		case FAT_PARTITION_FAT32_CHS:
		case FAT_PARTITION_FAT32_LBA:
		case FAT_PARTITION_FAT16_LBA:
			return true;
	}
	return false;
}

static bool fat_find_partition(uint32_t *start) {
	const uint8_t *sector = fat_read_sector(0);
	if (!sector || fat_get_u16(sector, FAT_SIGNATURE_OFFSET) != FAT_SIGNATURE)
		return false;

	if (fat_is_boot_sector(sector) || fat_is_exfat_boot_sector(sector)) {
		*start = 0;
		return true;
	}
	for (uint32_t i = 0; i < FAT_MBR_PARTITION_COUNT; i++) {
		const uint8_t *entry = sector + FAT_MBR_PARTITIONS_OFFSET + i * FAT_MBR_PARTITION_SIZE;
		if (fat_is_fat_partition(entry[4])) {
			*start = fat_get_u32(entry, 8);
			return true;
		}
	}
	return false;
}

static bool fat_mount_fat(uint32_t start, const uint8_t *bpb) {
	uint32_t sectors_per_cluster = bpb[13];
	uint32_t reserved_sectors = fat_get_u16(bpb, 14);
	uint32_t fat_count = bpb[16];
	uint32_t root_entries = fat_get_u16(bpb, 17);
	uint32_t total_sectors = fat_get_u16(bpb, 19) != 0 ? fat_get_u16(bpb, 19) : fat_get_u32(bpb, 32);
	uint32_t fat_size = fat_get_u16(bpb, 22) != 0 ? fat_get_u16(bpb, 22) : fat_get_u32(bpb, 36);
	if (sectors_per_cluster == 0 || fat_count == 0 || fat_size == 0)
		return false;

	fat_volume.sectors_per_cluster = sectors_per_cluster;
	fat_volume.fat_start = start + reserved_sectors;
	fat_volume.root_start = fat_volume.fat_start + fat_count * fat_size;
	fat_volume.root_sectors = (root_entries * FAT_DIR_ENTRY_SIZE + SD_BLOCK_SIZE - 1) / SD_BLOCK_SIZE;
	fat_volume.data_start = fat_volume.root_start + fat_volume.root_sectors;
	if (fat_volume.data_start - start >= total_sectors)
		return false;
	fat_volume.cluster_count = (total_sectors - (fat_volume.data_start - start)) / sectors_per_cluster;
	bool is_fat32 = fat_volume.cluster_count >= FAT_MIN_FAT32_CLUSTERS;
	fat_volume.type = is_fat32 ? FAT_TYPE_FAT32 : FAT_TYPE_FAT16;
	fat_volume.root_cluster = is_fat32 ? fat_get_u32(bpb, 44) : 0;
	return fat_volume.cluster_count >= FAT_MIN_FAT16_CLUSTERS;
}

static bool fat_mount_exfat(uint32_t start, const uint8_t *boot) {
	if (boot[108] != SD_BLOCK_SIZE_LOG2)
		return false;

	fat_volume.type = FAT_TYPE_EXFAT;
	fat_volume.sectors_per_cluster = 1 << boot[109];
	fat_volume.fat_start = start + fat_get_u32(boot, 80);
	fat_volume.data_start = start + fat_get_u32(boot, 88);
	fat_volume.cluster_count = fat_get_u32(boot, 92);
	fat_volume.root_cluster = fat_get_u32(boot, 96);
	fat_volume.root_sectors = 0;
	return fat_volume.cluster_count != 0;
}

bool fat_mount(void) {
	fat_cached_sector = UINT32_MAX;
	fat_cached_table = UINT32_MAX;

	uint32_t start;
	if (!fat_find_partition(&start))
		return false;

	const uint8_t *boot = fat_read_sector(start);
	if (!boot || fat_get_u16(boot, FAT_SIGNATURE_OFFSET) != FAT_SIGNATURE)
		return false;
	if (fat_is_exfat_boot_sector(boot))
		return fat_mount_exfat(start, boot);
	return fat_is_boot_sector(boot) && fat_mount_fat(start, boot);
}

static bool fat_is_valid_cluster(uint32_t cluster) {
	return cluster >= 2 && cluster < fat_volume.cluster_count + 2;
}

static uint32_t fat_get_cluster_sector(uint32_t cluster) {
	return fat_volume.data_start + (cluster - 2) * fat_volume.sectors_per_cluster;
}

static uint32_t fat_get_next_cluster(uint32_t cluster) {
	uint32_t byte_offset = cluster * (fat_volume.type == FAT_TYPE_FAT16 ? 2 : 4);
	uint32_t offset = byte_offset % SD_BLOCK_SIZE;
	uint32_t sector = fat_volume.fat_start + byte_offset / SD_BLOCK_SIZE;
	const uint8_t *table = fat_load_sector(fat_table, &fat_cached_table, sector);
	if (!table)
		return 0;

	uint32_t next = fat_volume.type == FAT_TYPE_FAT16 ? fat_get_u16(table, offset) : fat_get_u32(table, offset);
	if (fat_volume.type == FAT_TYPE_FAT32)
		next &= FAT32_CLUSTER_MASK;
	return fat_is_valid_cluster(next) ? next : 0;
}

static uint32_t fat_get_chain_cluster(uint32_t first_cluster, bool is_contiguous, uint32_t index) {
	if (is_contiguous)
		return first_cluster + index;

	uint32_t cluster = first_cluster;
	for (uint32_t i = 0; i < index && fat_is_valid_cluster(cluster); i++)
		cluster = fat_get_next_cluster(cluster);
	return cluster;
}

static const uint8_t *fat_read_dir_entry(const fat_dir_t *dir, uint32_t index) {
	uint32_t sector_index = index / FAT_DIR_ENTRIES_PER_SECTOR;
	uint32_t sector;
	if (dir->first_cluster == 0) {
		if (sector_index >= fat_volume.root_sectors)
			return NULL;
		sector = fat_volume.root_start + sector_index;
	} else {
		uint32_t cluster_index = sector_index / fat_volume.sectors_per_cluster;
		uint32_t cluster = fat_get_chain_cluster(dir->first_cluster, dir->is_contiguous, cluster_index);
		if (!fat_is_valid_cluster(cluster))
			return NULL;
		sector = fat_get_cluster_sector(cluster) + sector_index % fat_volume.sectors_per_cluster;
	}

	const uint8_t *data = fat_read_sector(sector);
	return data ? data + (index % FAT_DIR_ENTRIES_PER_SECTOR) * FAT_DIR_ENTRY_SIZE : NULL;
}

static char fat_to_lower(char character, bool is_lower) {
	return is_lower && character >= 'A' && character <= 'Z' ? character + 'a' - 'A' : character;
}

static char fat_to_upper(char character) {
	return character >= 'a' && character <= 'z' ? character - ('a' - 'A') : character;
}

static bool fat_is_same_name(const char *name, const char *other, uint32_t other_length) {
	if (strlen(name) != other_length)
		return false;
	for (uint32_t i = 0; i < other_length; i++) {
		if (fat_to_upper(name[i]) != fat_to_upper(other[i]))
			return false;
	}
	return true;
}

static void fat_store_lfn_part(char *name, const uint8_t *entry) {
	static const uint8_t CHAR_OFFSETS[FAT_LFN_CHARS] = { 1, 3, 5, 7, 9, 14, 16, 18, 20, 22, 24, 28, 30 };
	uint32_t position = ((entry[0] & FAT_LFN_ORDINAL_MASK) - 1) * FAT_LFN_CHARS;

	for (uint32_t i = 0; i < FAT_LFN_CHARS; i++) {
		uint16_t code = fat_get_u16(entry, CHAR_OFFSETS[i]);
		if (position + i >= FAT_NAME_MAX - 1 || code == 0)
			break;
		name[position + i] = code < 0x80 ? (char) code : '?';
	}
}

static void fat_decode_short_name(char *name, const uint8_t *entry) {
	bool is_base_lower = (entry[12] & FAT_CASE_BASE_LOWER) != 0;
	bool is_extension_lower = (entry[12] & FAT_CASE_EXTENSION_LOWER) != 0;
	uint32_t length = 0;

	for (uint32_t i = 0; i < 8 && entry[i] != ' '; i++)
		name[length++] = fat_to_lower(entry[i], is_base_lower);
	if (entry[8] != ' ')
		name[length++] = '.';
	for (uint32_t i = 8; i < 11 && entry[i] != ' '; i++)
		name[length++] = fat_to_lower(entry[i], is_extension_lower);
	name[length] = 0;
}

static bool fat_read_next_fat_file(const fat_dir_t *dir, uint32_t *index, fat_file_t *file) {
	char long_name[FAT_NAME_MAX];
	bool has_long_name = false;

	for (;; (*index)++) {
		const uint8_t *entry = fat_read_dir_entry(dir, *index);
		if (!entry || entry[0] == FAT_DIR_END)
			return false;

		uint8_t attributes = entry[11];
		if (entry[0] == FAT_DIR_DELETED) {
			has_long_name = false;
			continue;
		}
		if (attributes == FAT_ATTRIBUTE_LFN) {
			if ((entry[0] & FAT_LFN_LAST) != 0) {
				memset(long_name, 0, sizeof(long_name));
				has_long_name = true;
			}
			fat_store_lfn_part(long_name, entry);
			continue;
		}
		if ((attributes & FAT_ATTRIBUTE_VOLUME_ID) != 0) {
			has_long_name = false;
			continue;
		}

		memset(file, 0, sizeof(*file));
		if (has_long_name) {
			memcpy(file->name, long_name, sizeof(long_name));
			file->name[FAT_NAME_MAX - 1] = 0;
		} else {
			fat_decode_short_name(file->name, entry);
		}
		bool is_fat32 = fat_volume.type == FAT_TYPE_FAT32;
		file->first_cluster = fat_get_u16(entry, 26) | (is_fat32 ? (uint32_t) fat_get_u16(entry, 20) << 16 : 0);
		file->size = fat_get_u32(entry, 28);
		file->is_directory = (attributes & FAT_ATTRIBUTE_DIRECTORY) != 0;
		(*index)++;
		return true;
	}
}

static bool fat_read_next_exfat_file(const fat_dir_t *dir, uint32_t *index, fat_file_t *file) {
	for (;; (*index)++) {
		const uint8_t *entry = fat_read_dir_entry(dir, *index);
		if (!entry || entry[0] == FAT_DIR_END)
			return false;
		if (entry[0] != EXFAT_ENTRY_FILE)
			continue;

		uint32_t secondary_count = entry[1];
		memset(file, 0, sizeof(*file));
		file->is_directory = (fat_get_u16(entry, 4) & EXFAT_ATTRIBUTE_DIRECTORY) != 0;

		uint32_t name_length = 0;
		uint32_t stored = 0;
		for (uint32_t i = 1; i <= secondary_count; i++) {
			const uint8_t *secondary = fat_read_dir_entry(dir, *index + i);
			if (!secondary)
				return false;
			if (secondary[0] == EXFAT_ENTRY_STREAM) {
				name_length = secondary[3];
				file->is_contiguous = (secondary[1] & EXFAT_NO_FAT_CHAIN) != 0;
				file->first_cluster = fat_get_u32(secondary, 20);
				file->size = fat_get_u32(secondary, 8);
			} else if (secondary[0] == EXFAT_ENTRY_NAME) {
				for (uint32_t j = 0; j < EXFAT_NAME_CHARS && stored < name_length && stored < FAT_NAME_MAX - 1; j++) {
					uint16_t code = fat_get_u16(secondary, 2 + j * 2);
					file->name[stored++] = code < 0x80 ? (char) code : '?';
				}
			}
		}
		*index += secondary_count + 1;
		return true;
	}
}

static bool fat_find_file(const fat_dir_t *dir, const char *name, uint32_t length, fat_file_t *file) {
	uint32_t index = 0;
	while (true) {
		bool is_read = fat_volume.type == FAT_TYPE_EXFAT ? fat_read_next_exfat_file(dir, &index, file) :
			fat_read_next_fat_file(dir, &index, file);
		if (!is_read)
			return false;
		if (fat_is_same_name(file->name, name, length))
			return true;
	}
}

bool fat_open(const char *path, fat_file_t *file) {
	fat_dir_t dir = { .first_cluster = fat_volume.root_cluster, .is_contiguous = false };

	for (const char *component = path;;) {
		const char *slash = strchr(component, '/');
		uint32_t length = slash ? (uint32_t) (slash - component) : strlen(component);
		if (!fat_find_file(&dir, component, length, file))
			return false;
		if (!slash) {
			file->cursor_cluster = file->first_cluster;
			return !file->is_directory;
		}
		if (!file->is_directory)
			return false;
		dir = (fat_dir_t) { .first_cluster = file->first_cluster, .is_contiguous = file->is_contiguous };
		component = slash + 1;
	}
}

static bool fat_seek_cluster(fat_file_t *file, uint32_t index) {
	if (file->is_contiguous) {
		file->cursor_cluster = file->first_cluster + index;
		file->cursor_index = index;
		return fat_is_valid_cluster(file->cursor_cluster);
	}

	if (index < file->cursor_index) {
		file->cursor_cluster = file->first_cluster;
		file->cursor_index = 0;
	}
	while (file->cursor_index < index && fat_is_valid_cluster(file->cursor_cluster)) {
		file->cursor_cluster = fat_get_next_cluster(file->cursor_cluster);
		file->cursor_index++;
	}
	return fat_is_valid_cluster(file->cursor_cluster);
}

bool fat_read(fat_file_t *file, uint32_t offset, void *buffer, uint32_t size) {
	uint32_t cluster_size = fat_volume.sectors_per_cluster * SD_BLOCK_SIZE;
	uint8_t *output = buffer;

	if (offset > file->size || size > file->size - offset)
		return false;

	while (size > 0) {
		if (!fat_seek_cluster(file, offset / cluster_size))
			return false;

		uint32_t cluster_offset = offset % cluster_size;
		uint32_t sector = fat_get_cluster_sector(file->cursor_cluster) + cluster_offset / SD_BLOCK_SIZE;
		uint32_t sector_offset = offset % SD_BLOCK_SIZE;
		bool is_direct = sector_offset == 0 && size >= SD_BLOCK_SIZE && ((uintptr_t) output & 3) == 0;
		uint32_t chunk;

		if (is_direct) {
			uint32_t sectors = MIN(size, cluster_size - cluster_offset) / SD_BLOCK_SIZE;
			if (!sd_read_blocks(sector, sectors, output))
				return false;
			chunk = sectors * SD_BLOCK_SIZE;
		} else {
			const uint8_t *data = fat_read_sector(sector);
			if (!data)
				return false;
			chunk = MIN(size, SD_BLOCK_SIZE - sector_offset);
			memcpy(output, data + sector_offset, chunk);
		}

		offset += chunk;
		output += chunk;
		size -= chunk;
	}
	return true;
}
