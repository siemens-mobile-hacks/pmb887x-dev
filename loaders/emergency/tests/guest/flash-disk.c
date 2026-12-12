#include <assert.h>
#include <pmb887x.h>
#include <string.h>

#include "test.h"
#include "flash-disk.h"
#include "fat-boot.h"
#include "flash-ebu.h"

static uint32_t now_ms(void) {
	return stopwatch_elapsed_ms(0);
}

void run_tests(void) {
	assert(test_is_qemu());
	flash_init((flash_host_t) { .get_time_ms = now_ms, .idle = wdt_serve });
	flash_ebu_mount_chips();
	assert(flash_get_chip_count() == 2);
	const flash_chip_t *first = flash_get_chip(0);
	const flash_chip_t *second = flash_get_chip(1);
	struct msc_disk disk = flash_disk_init(NULL);
	test_check("read-only export", !disk.write);
	uint32_t start = disk.sectors - (first->size + second->size) / MSC_SECTOR_SIZE;
	uint32_t sector = start + first->size / MSC_SECTOR_SIZE - 1;
	uint8_t data[3 * MSC_SECTOR_SIZE];
	const uint8_t *left = (const uint8_t *) (first->address + first->size - MSC_SECTOR_SIZE);
	const uint8_t *right = (const uint8_t *) second->address;
	assert(disk.read(sector, 3, data));
	test_check("cross-chip read", !memcmp(data, left, MSC_SECTOR_SIZE) &&
		!memcmp(data + MSC_SECTOR_SIZE, right, 2 * MSC_SECTOR_SIZE));

	static struct flash_writer writer;
	writer.program = flash_block_write;
	struct flash_disk_config config = { .label = "S75", .writer = &writer };
	disk = flash_disk_init(&config);
	uint16_t fat[MSC_SECTOR_SIZE / sizeof(uint16_t)];
	assert(disk.read(1, 1, fat));
	fat[1] = 0x7FFF;
	assert(disk.write(1, 1, fat));
	fat[2] = 0;
	assert(!disk.write(1, 1, fat));
	test_check("FAT chain protection", disk.read(1, 1, fat) && fat[1] == 0x7FFF && fat[2] == 3);

	struct fat_entry root[MSC_SECTOR_SIZE / sizeof(struct fat_entry)];
	assert(disk.read(start - 1, 1, root));
	root[2].time = 0x22;
	assert(disk.write(start - 1, 1, root));
	root[2].size = 1;
	assert(!disk.write(start - 1, 1, root));
	test_check("directory size protection", disk.read(start - 1, 1, root) &&
		root[2].time == 0x22 && root[2].size == first->size + second->size);

	uint8_t before[MSC_SECTOR_SIZE];
	uint8_t after[MSC_SECTOR_SIZE];
	memcpy(before, left - MSC_SECTOR_SIZE, sizeof(before));
	memcpy(after, right + 2 * MSC_SECTOR_SIZE, sizeof(after));
	for (size_t i = 0; i < sizeof(data); i++)
		data[i] = i ^ (i >> 9);
	assert(!disk.write(start, 1, data));
	assert(!disk.write(disk.sectors - 1, 2, data));
	assert(disk.write(sector, 3, data));
	test_check("cross-chip write", !memcmp(left, data, MSC_SECTOR_SIZE) &&
		!memcmp(right, data + MSC_SECTOR_SIZE, 2 * MSC_SECTOR_SIZE));
	test_check("adjacent sectors preserved", !memcmp(before, left - MSC_SECTOR_SIZE, sizeof(before)) &&
		!memcmp(after, right + 2 * MSC_SECTOR_SIZE, sizeof(after)));
}
