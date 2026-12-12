#include "flash-disk.h"
#include "fat-boot.h"

#include <stddef.h>
#include <string.h>

#define FAT_ENTRIES_PER_SECTOR (MSC_SECTOR_SIZE / sizeof(uint16_t))
#define FAT_ROOT_ENTRIES 16
#define FAT_BLOCK_ENTRIES 32
#define FAT_ENTRIES_PER_DIRECTORY_SECTOR (MSC_SECTOR_SIZE / sizeof(struct fat_entry))
#define FAT_STATE_DIRTY 0x01
#define FAT_ALIAS "FULLFL~1BIN"

struct fat_long_name {
	uint8_t sequence;
	uint16_t first[5];
	uint8_t attributes;
	uint8_t type;
	uint8_t checksum;
	uint16_t middle[6];
	uint16_t cluster;
	uint16_t last[2];
} __attribute__((packed));

_Static_assert(sizeof(struct fat_long_name) == 32, "VFAT long name");

struct flash_file {
	uint32_t sector;
	uint32_t sectors;
	uint32_t offset;
};

_Static_assert(REGION_MAX_COUNT + 1 <= FAT_BLOCK_ENTRIES, "Room for dot entries and all partial images");

static struct fat_boot boot;
static uint32_t data_sector;
static uint32_t directory_sector;
static struct flash_writer *writer;
static bool write_bootcore;
static uint16_t fat_flags[2];
static struct fat_entry root[FAT_ROOT_ENTRIES];
static struct fat_entry blocks[FAT_BLOCK_ENTRIES];
static struct flash_file files[REGION_MAX_COUNT];
static uint32_t file_count;

static void flash_disk_root(void) {
	struct fat_entry label = { .attributes = 0x08 };
	memcpy(label.name, boot.label, sizeof(label.name));
	struct fat_long_name name = {
		.sequence = 0x41,
		.first = { 'F', 'U', 'L', 'L', 'F' },
		.attributes = 0x0F,
		.middle = { 'L', 'A', 'S', 'H', '.', 'b' },
		.last = { 'i', 'n' },
	};
	struct fat_entry file = {
		.name = FAT_ALIAS,
		.attributes = writer ? 0x20 : 0x21,
		.date = 0x21,
		.cluster = 2,
		.size = files[0].sectors * MSC_SECTOR_SIZE,
	};
	for (size_t i = 0; i < sizeof(file.name); i++)
		name.checksum = ((name.checksum >> 1) | (name.checksum << 7)) + file.name[i];
	memset(root, 0, sizeof(root));
	root[0] = label;
	memcpy(&root[1], &name, sizeof(name));
	root[2] = file;
	if (file_count == 1)
		return;
	uint32_t cluster = 2 + (directory_sector - data_sector) / boot.sectors_per_cluster;
	root[3] = (struct fat_entry) { .name = "BLOCKS     ", .attributes = 0x10, .date = 0x21, .cluster = cluster };
	blocks[0] = (struct fat_entry) { .name = ".          ", .attributes = 0x10, .date = 0x21, .cluster = cluster };
	blocks[1] = (struct fat_entry) { .name = "..         ", .attributes = 0x10, .date = 0x21 };
}

static void flash_disk_fat(uint32_t sector, uint8_t *data) {
	uint32_t first = ((sector - 1) % boot.fat_sectors) * FAT_ENTRIES_PER_SECTOR;
	uint32_t end = 2 + (boot.sectors - data_sector) / boot.sectors_per_cluster;
	for (uint32_t i = 0; i < FAT_ENTRIES_PER_SECTOR; i++) {
		uint32_t cluster = first + i;
		uint16_t value = cluster < end ? cluster + 1 : 0;
		if (cluster == 0) {
			value = 0xFFF8;
		} else if (cluster == 1) {
			value = fat_flags[(sector - 1) / boot.fat_sectors];
		} else if (cluster == end - 1) {
			value = 0xFFFF;
		}
		memcpy(data + i * sizeof(value), &value, sizeof(value));
	}
	for (uint32_t i = 0; i < file_count; i++) {
		uint32_t last = 1 + (files[i].sector + files[i].sectors - data_sector) / boot.sectors_per_cluster;
		if (last >= first && last - first < FAT_ENTRIES_PER_SECTOR)
			memset(data + (last - first) * sizeof(uint16_t), 0xFF, sizeof(uint16_t));
	}
}

static bool flash_disk_transfer(uint32_t offset, uint32_t size, uint8_t *out, const uint8_t *in) {
	for (uint32_t i = 0; i < flash_get_chip_count() && size; i++) {
		const flash_chip_t *chip = flash_get_chip(i);
		if (offset >= chip->size) {
			offset -= chip->size;
			continue;
		}
		while (offset < chip->size && size) {
			uint32_t address = chip->address + offset;
			uint32_t part = chip->size - offset;
			if (part > size)
				part = size;
			if (out) {
				flash_read(FLASH_SPACE_MAIN, address, out, part);
				out += part;
			} else {
				flash_block_t block;
				if (!flash_get_block(FLASH_SPACE_MAIN, address, &block) || block.size > sizeof(writer->data))
					return false;
				uint32_t start = address - block.address;
				if (part > block.size - start)
					part = block.size - start;
				flash_read(FLASH_SPACE_MAIN, block.address, writer->data, block.size);
				if (memcmp(writer->data + start, in, part)) {
					memcpy(writer->data + start, in, part);
					if (writer->program(&block, writer->data).status != FLASH_STATUS_DONE)
						return false;
				}
				in += part;
			}
			offset += part;
			size -= part;
		}
		offset = 0;
	}
	return size == 0;
}

static struct fat_entry *flash_disk_directory(uint32_t sector) {
	if (sector == data_sector - 1)
		return root;
	if (sector < directory_sector)
		return NULL;
	uint32_t index = (sector - directory_sector) * FAT_ENTRIES_PER_DIRECTORY_SECTOR;
	return index < FAT_BLOCK_ENTRIES ? &blocks[index] : NULL;
}

static void flash_disk_metadata(uint32_t sector, uint8_t *data) {
	struct fat_entry *entries = flash_disk_directory(sector);
	if (entries) {
		memcpy(data, entries, MSC_SECTOR_SIZE);
	} else if (!sector) {
		memcpy(data, &boot, sizeof(boot));
	} else if (sector < data_sector) {
		flash_disk_fat(sector, data);
	} else {
		memset(data, 0, MSC_SECTOR_SIZE);
	}
}

static bool flash_disk_update_metadata(uint32_t sector, const uint8_t *data) {
	uint8_t expected[MSC_SECTOR_SIZE];
	flash_disk_metadata(sector, expected);
	if (!sector) {
		size_t state = offsetof(struct fat_boot, state);
		expected[state] = data[state] & FAT_STATE_DIRTY;
		if (memcmp(expected, data, sizeof(expected)))
			return false;
		boot.state = expected[state];
		return true;
	}
	struct fat_entry *entries = flash_disk_directory(sector);
	if (entries) {
		for (uint32_t i = 0; i < FAT_ENTRIES_PER_DIRECTORY_SECTOR; i++) {
			if (!entries[i].size || (entries[i].attributes & 0x18))
				continue;
			struct fat_entry updated;
			uint32_t offset = i * sizeof(updated);
			memcpy(&updated, data + offset, sizeof(updated));
			struct fat_entry allowed = entries[i];
			allowed.time = updated.time;
			allowed.date = updated.date;
			allowed.attributes = (allowed.attributes & ~0x20) | (updated.attributes & 0x20);
			memcpy(allowed.timestamps, updated.timestamps, sizeof(allowed.timestamps));
			memcpy(expected + offset, &allowed, sizeof(allowed));
		}
		if (memcmp(expected, data, sizeof(expected)))
			return false;
		memcpy(entries, data, MSC_SECTOR_SIZE);
		return true;
	}
	if (sector == 1 || sector == 1u + boot.fat_sectors) {
		uint16_t flags;
		memcpy(&flags, data + sizeof(uint16_t), sizeof(flags));
		if ((flags & 0x3FFF) != 0x3FFF)
			return false;
		memcpy(expected + sizeof(uint16_t), &flags, sizeof(flags));
		if (memcmp(expected, data, sizeof(expected)))
			return false;
		fat_flags[sector != 1] = flags;
		return true;
	}
	return !memcmp(expected, data, sizeof(expected));
}

static bool flash_disk_can_write(uint32_t sector, uint32_t count) {
	if (write_bootcore || !count)
		return true;
	for (uint32_t i = 0; i < file_count; i++) {
		const struct flash_file *file = &files[i];
		if (file->offset >= REGION_BOOTCORE_SIZE)
			continue;
		uint32_t protected = (REGION_BOOTCORE_SIZE - file->offset) / MSC_SECTOR_SIZE;
		if (protected > file->sectors)
			protected = file->sectors;
		if (sector < file->sector + protected && sector + count > file->sector)
			return false;
	}
	return true;
}

static bool flash_disk_access(uint32_t sector, uint32_t count, uint8_t *out, const uint8_t *in) {
	if (sector >= boot.sectors || count > boot.sectors - sector)
		return false;
	if (in && !flash_disk_can_write(sector, count))
		return false;
	uint32_t index = 0;
	while (count) {
		uint32_t part = 1;
		if (sector < data_sector || sector >= directory_sector) {
			if (out) {
				flash_disk_metadata(sector, out);
			} else if (!flash_disk_update_metadata(sector, in)) {
				return false;
			}
		} else {
			while (sector >= files[index].sector + files[index].sectors)
				index++;
			const struct flash_file *file = &files[index];
			uint32_t start = sector - file->sector;
			part = file->sectors - start;
			if (part > count)
				part = count;
			uint32_t offset = file->offset + start * MSC_SECTOR_SIZE;
			if (!flash_disk_transfer(offset, part * MSC_SECTOR_SIZE, out, in))
				return false;
		}
		sector += part;
		count -= part;
		if (out) {
			out += part * MSC_SECTOR_SIZE;
		} else {
			in += part * MSC_SECTOR_SIZE;
		}
	}
	return true;
}

static bool flash_disk_read(uint32_t sector, uint32_t count, void *data) {
	return flash_disk_access(sector, count, data, NULL);
}

static bool flash_disk_write(uint32_t sector, uint32_t count, const void *data) {
	return flash_disk_access(sector, count, NULL, data);
}

static void flash_disk_add_block(uint32_t index, const char *name) {
	struct flash_file *file = &files[index];
	struct fat_entry entry = {
		.name = "        BIN",
		.attributes = writer && (write_bootcore || file->offset >= REGION_BOOTCORE_SIZE) ? 0x20 : 0x21,
		.case_flags = 0x10,
		.date = 0x21,
		.cluster = 2 + (file->sector - data_sector) / boot.sectors_per_cluster,
		.size = file->sectors * MSC_SECTOR_SIZE,
	};
	size_t length = strlen(name);
	memcpy(entry.name, name, length < 8 ? length : 8);
	for (uint32_t i = 1; i < index; i++) {
		if (!memcmp(blocks[i + 1].name, entry.name, sizeof(entry.name))) {
			entry.name[6] = '~';
			entry.name[7] = "0123456789ABCDEF"[index];
			break;
		}
	}
	blocks[index + 1] = entry;
}

struct msc_disk flash_disk_init(const struct flash_disk_config *config) {
	struct msc_disk disk = { .name = "FULLFLASH" };
	uint32_t sectors = 0;
	for (uint32_t i = 0; i < flash_get_chip_count(); i++)
		sectors += flash_get_chip(i)->size / MSC_SECTOR_SIZE;
	if (!sectors)
		return disk;
	writer = config ? config->writer : NULL;
	write_bootcore = config && config->write_bootcore;
	files[0] = (struct flash_file) { .sectors = sectors };
	file_count = 1;
	const char *names[REGION_MAX_COUNT];
	uint32_t total = sectors;
	if (config) {
		for (uint32_t i = REGION_INDEX_BOOTCORE; i < config->region_count; i++) {
			const region_t *region = &config->regions[i];
			if (!region->size)
				continue;
			if (file_count == REGION_MAX_COUNT || region->start % MSC_SECTOR_SIZE || region->size % MSC_SECTOR_SIZE)
				return disk;
			uint32_t start = region->start / MSC_SECTOR_SIZE;
			uint32_t size = region->size / MSC_SECTOR_SIZE;
			if (start >= sectors || size > sectors - start)
				return disk;
			names[file_count] = i == REGION_INDEX_BOOTCORE ? "BCORE" : region->name;
			files[file_count++] = (struct flash_file) { .sector = total, .sectors = size, .offset = region->start };
			total += size;
		}
	}

	uint32_t per_cluster = file_count > 1 ? 2 : 1;
	while (total / per_cluster > 65520)
		per_cluster *= 2;
	uint32_t clusters = total / per_cluster + (file_count > 1);
	if (clusters < 4085 || per_cluster > 128)
		return disk;
	uint32_t fat_sectors = (clusters + 2 + FAT_ENTRIES_PER_SECTOR - 1) / FAT_ENTRIES_PER_SECTOR;
	data_sector = 1 + 2 * fat_sectors + 1;
	directory_sector = data_sector + total;
	for (uint32_t i = 0; i < file_count; i++) {
		if (files[i].sectors % per_cluster)
			return disk;
		files[i].sector += data_sector;
	}

	boot = (struct fat_boot) {
		.jump = { 0xEB, 0x3C, 0x90 },
		.oem = "PMB887X ",
		.bytes_per_sector = MSC_SECTOR_SIZE,
		.sectors_per_cluster = per_cluster,
		.reserved = 1,
		.copies = 2,
		.root_entries = FAT_ROOT_ENTRIES,
		.media = 0xF8,
		.fat_sectors = fat_sectors,
		.sectors_per_track = 32,
		.heads = 64,
		.sectors = data_sector + clusters * per_cluster,
		.drive = 0x80,
		.extended = 0x29,
		.serial = 0x88760001,
		.label = "           ",
		.type = "FAT16   ",
		.signature = 0xAA55,
	};
	const char *label = config ? config->label : disk.name;
	size_t length = strlen(label);
	memcpy(boot.label, label, length < sizeof(boot.label) ? length : sizeof(boot.label));
	fat_flags[0] = fat_flags[1] = 0xFFFF;
	memset(blocks, 0, sizeof(blocks));
	flash_disk_root();
	for (uint32_t i = 1; i < file_count; i++)
		flash_disk_add_block(i, names[i]);
	disk.read = flash_disk_read;
	disk.sectors = boot.sectors;
	if (writer) {
		disk.write = flash_disk_write;
		disk.can_write = flash_disk_can_write;
	}
	return disk;
}
