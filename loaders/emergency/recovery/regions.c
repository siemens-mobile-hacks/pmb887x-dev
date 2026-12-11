#include "regions.h"

#include <pmb887x.h>
#include <string.h>

#define REGION_HEADER_SIZE		32
#define REGION_HEADER_NAME_SIZE	8
#define REGION_HEADER_MARK		0xF0
#define REGION_BOOTCORE_SIZE	0x40000
#define REGION_FIRMWARE_START	0x80000
#define REGION_FFS_PREFIX		"FFS_"
#define REGION_CJKT_OFFSET		0x3C
#define REGION_CJKT_MAGIC		0x544B4A43

static bool region_is_name_char(char character) {
	return (character >= 'A' && character <= 'Z') || (character >= '0' && character <= '9') || character == '_';
}

static bool region_read_name(const fullflash_reader_t *reader, uint32_t block_end, char *name) {
	uint8_t header[REGION_HEADER_SIZE];
	if (!reader->read(reader->context, block_end - REGION_HEADER_SIZE, header, sizeof(header)))
		return false;
	if (header[10] != 0 || header[11] != 0 || header[12] != REGION_HEADER_MARK)
		return false;

	uint32_t length = 0;
	while (length < REGION_HEADER_NAME_SIZE && header[length] != 0) {
		if (!region_is_name_char(header[length]))
			return false;
		name[length] = header[length];
		length++;
	}
	name[length] = 0;
	return length > 0;
}

static void region_add(region_t *regions, uint32_t *count, const char *name, uint32_t start, uint32_t size) {
	if (*count == REGION_MAX_COUNT)
		return;
	region_t *region = &regions[(*count)++];
	strcpy(region->name, name);
	region->start = start;
	region->size = size;
}

static uint32_t regions_scan_named(const flash_chip_t *chip, const fullflash_reader_t *reader, region_t *named) {
	uint32_t count = 0;

	for (uint32_t offset = REGION_BOOTCORE_SIZE; offset < chip->size;) {
		flash_block_t block;
		if (!flash_get_block(FLASH_SPACE_MAIN, chip->address + offset, &block))
			break;

		char name[REGION_NAME_MAX];
		if (region_read_name(reader, offset + block.size, name)) {
			region_t *last = count != 0 ? &named[count - 1] : NULL;
			if (last && strcmp(last->name, name) == 0 && last->start + last->size == offset) {
				last->size += block.size;
			} else {
				region_add(named, &count, name, offset, block.size);
			}
		}
		offset += block.size;
	}
	return count;
}

static bool region_is_ffs_name(const char *name) {
	return strncmp(name, REGION_FFS_PREFIX, strlen(REGION_FFS_PREFIX)) == 0;
}

static void regions_add_ffs_union(const region_t *named, uint32_t count, region_t *regions, uint32_t *regions_count) {
	uint32_t ffs_count = 0;
	uint32_t start = 0;
	uint32_t end = 0;

	for (uint32_t i = 0; i < count; i++) {
		if (!region_is_ffs_name(named[i].name))
			continue;
		if (ffs_count != 0 && named[i].start != end)
			return;
		if (ffs_count == 0)
			start = named[i].start;
		end = named[i].start + named[i].size;
		ffs_count++;
	}
	if (ffs_count > 1)
		region_add(regions, regions_count, "FFS", start, end - start);
}

uint32_t regions_scan(const flash_chip_t *chip, const fullflash_reader_t *reader, region_t *regions) {
	region_t named[REGION_MAX_COUNT];
	uint32_t named_count = regions_scan_named(chip, reader, named);
	uint32_t count = 0;

	uint32_t firmware_end = chip->size;
	for (uint32_t i = 0; i < named_count; i++) {
		if (named[i].start >= REGION_FIRMWARE_START) {
			firmware_end = named[i].start;
			break;
		}
	}

	region_add(regions, &count, "FULLFLASH", 0, chip->size);
	region_add(regions, &count, "BOOTCORE", 0, REGION_BOOTCORE_SIZE);
	for (uint32_t i = 0; i < named_count && named[i].start < REGION_FIRMWARE_START; i++)
		region_add(regions, &count, named[i].name, named[i].start, named[i].size);
	region_add(regions, &count, "FIRMWARE", REGION_FIRMWARE_START, firmware_end - REGION_FIRMWARE_START);
	regions_add_ffs_union(named, named_count, regions, &count);
	for (uint32_t i = 0; i < named_count; i++) {
		if (named[i].start >= REGION_FIRMWARE_START)
			region_add(regions, &count, named[i].name, named[i].start, named[i].size);
	}
	return count;
}

static bool region_is_equal(const region_t *first, const region_t *second) {
	return strcmp(first->name, second->name) == 0 && first->start == second->start && first->size == second->size;
}

const region_t *regions_find(const region_t *regions, uint32_t count, const region_t *wanted) {
	for (uint32_t i = 0; i < count; i++) {
		if (region_is_equal(&regions[i], wanted))
			return &regions[i];
	}
	return NULL;
}

bool regions_is_same_layout(
	const region_t *first,
	uint32_t first_count,
	const region_t *second,
	uint32_t second_count
) {
	if (first_count != second_count)
		return false;
	for (uint32_t i = 0; i < first_count; i++) {
		if (!region_is_equal(&first[i], &second[i]))
			return false;
	}
	return true;
}

static bool region_has_cjkt(const fullflash_reader_t *reader) {
	uint8_t magic[4];
	if (!reader->read(reader->context, REGION_CJKT_OFFSET, magic, sizeof(magic)))
		return false;
	return (magic[0] | (magic[1] << 8) | (magic[2] << 16) | ((uint32_t) magic[3] << 24)) == REGION_CJKT_MAGIC;
}

static bool region_has_block_names(const flash_chip_t *chip, const fullflash_reader_t *reader, const region_t *region) {
	bool is_ffs_union = strcmp(region->name, "FFS") == 0;

	for (uint32_t offset = 0; offset < region->size;) {
		flash_block_t block;
		if (!flash_get_block(FLASH_SPACE_MAIN, chip->address + region->start + offset, &block))
			return false;

		char name[REGION_NAME_MAX];
		if (!region_read_name(reader, offset + block.size, name))
			return false;
		if (is_ffs_union ? !region_is_ffs_name(name) : strcmp(name, region->name) != 0)
			return false;
		offset += block.size;
	}
	return true;
}

bool regions_is_region_image(const flash_chip_t *chip, const fullflash_reader_t *reader, const region_t *region) {
	if (strcmp(region->name, "BOOTCORE") == 0 || strcmp(region->name, "FIRMWARE") == 0)
		return region_has_cjkt(reader);
	return region_has_block_names(chip, reader, region);
}
