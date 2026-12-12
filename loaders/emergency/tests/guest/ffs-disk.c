#include <assert.h>
#include <string.h>
#include <ff.h>
#include <pmb887x.h>
#include <common/flash/flash.h>

#include "test.h"
#include "flash-ebu.h"
#include "fat-boot.h"
#include "ffs-disk.h"
#include "workspace.h"

union recovery_workspace workspace;

#ifdef BOARD_SIEMENS_S75
static const sieffs_layout_t LAYOUT = SIEFFS_LAYOUT_SGOLD2;
static const char LABEL[] = "S75 FFS";
#else
static const sieffs_layout_t LAYOUT = SIEFFS_LAYOUT_ELKA;
static const char LABEL[] = "EL71 FFS";
#endif

static void test_directory_chain(void) {
	struct msc_disk disk = ffs_disk_init(LAYOUT, flash_block_write, LABEL);
	FATFS fs;
	assert(f_mount(&fs, "1:", 1) == FR_OK);
	uint32_t root = fs.dirbase;
	uint32_t unused = fs.n_fatent - 1;
	uint32_t fat_start = fs.fatbase;
	assert(f_mount(NULL, "1:", 0) == FR_OK);

	uint16_t entries[MSC_SECTOR_SIZE / sizeof(uint16_t)];
	uint32_t per_sector = sizeof(entries) / sizeof(entries[0]);
	assert(disk.read(fat_start + unused / per_sector, 1, entries));
	assert(!entries[unused % per_sector]);
	struct fat_entry listing[MSC_SECTOR_SIZE / sizeof(struct fat_entry)];
	assert(disk.read(root, 1, listing));
	struct fat_entry *volume = NULL;
	for (size_t i = 0; i < sizeof(listing) / sizeof(listing[0]); i++) {
		if (!memcmp(listing[i].name, "FFS_0      ", sizeof(listing[i].name)))
			volume = &listing[i];
	}
	assert(volume);
	uint16_t first = volume->cluster;
	volume->cluster = unused;
	assert(disk.write(root, 1, listing));
	test_check("unallocated directory cluster rejected", !disk.sync());

	volume->cluster = first;
	assert(disk.write(root, 1, listing));
	uint32_t sector = fat_start + first / per_sector;
	assert(disk.read(sector, 1, entries));
	uint16_t next = entries[first % per_sector];
	entries[first % per_sector] = first;
	assert(disk.write(sector, 1, entries));
	test_check("invalid directory chain rejected", !disk.sync());
	entries[first % per_sector] = next;
	assert(disk.write(sector, 1, entries) && disk.sync());
}

static void swap_names(const char *first, const char *second) {
	static const char TEMP[] = "1:/FFS_0/SWAP_TMP.BIN";
	FATFS fs;
	assert(f_mount(&fs, "1:", 1) == FR_OK);
	assert(f_rename(first, TEMP) == FR_OK);
	assert(f_rename(second, first) == FR_OK);
	assert(f_rename(TEMP, second) == FR_OK);
	assert(f_mount(NULL, "1:", 0) == FR_OK);
}

static void test_swap(void) {
	static const char *const NAMES[] = { "1:/FFS_0/SWAP_A.BIN", "1:/FFS_0/SWAP_B.BIN" };
	static const char *const CONTENTS[] = { "AAAA", "BBBB" };
	struct msc_disk disk = ffs_disk_init(LAYOUT, flash_block_write, LABEL);
	FATFS fs;
	FIL file;
	UINT size;
	assert(f_mount(&fs, "1:", 1) == FR_OK);
	for (size_t i = 0; i < 2; i++) {
		assert(f_open(&file, NAMES[i], FA_WRITE | FA_CREATE_NEW) == FR_OK);
		assert(f_write(&file, CONTENTS[i], 4, &size) == FR_OK && size == 4);
		assert(f_close(&file) == FR_OK);
	}
	assert(f_mount(NULL, "1:", 0) == FR_OK && disk.sync());

	disk = ffs_disk_init(LAYOUT, flash_block_write, LABEL);
	swap_names(NAMES[0], NAMES[1]);
	uint8_t sector[MSC_SECTOR_SIZE];
	uint32_t end = disk.sectors;
	while (end) {
		test_watchdog_serve();
		assert(disk.read(end - 1, 1, sector));
		if (!disk.write(end - 1, 1, sector))
			break;
		end--;
	}
	test_check("cache exhaustion rejects swap", end && !disk.sync());

	disk = ffs_disk_init(LAYOUT, flash_block_write, LABEL);
	swap_names(NAMES[0], NAMES[1]);
	assert(disk.sync());
	ffs_disk_init(LAYOUT, NULL, LABEL);
	assert(f_mount(&fs, "1:", 1) == FR_OK);
	for (size_t i = 0; i < 2; i++) {
		char data[4];
		assert(f_open(&file, NAMES[i], FA_READ) == FR_OK);
		assert(f_read(&file, data, sizeof(data), &size) == FR_OK && size == sizeof(data));
		test_check("swapped file contents", !memcmp(data, CONTENTS[1 - i], size));
		assert(f_close(&file) == FR_OK);
	}
	assert(f_mount(NULL, "1:", 0) == FR_OK);
}

static void test_deferred_size(void) {
	static const char NAME[] = "1:/FFS_0/TAIL.BIN";
	struct msc_disk disk = ffs_disk_init(LAYOUT, flash_block_write, LABEL);
	FATFS fs;
	FIL file;
	UINT size;
	assert(f_mount(&fs, "1:", 1) == FR_OK);
	assert(f_open(&file, NAME, FA_WRITE | FA_CREATE_NEW) == FR_OK);
	assert(f_write(&file, "head", 4, &size) == FR_OK && size == 4);
	uint32_t first = fs.database + (file.obj.sclust - 2) * fs.csize;
	assert(f_close(&file) == FR_OK);
	assert(f_mount(NULL, "1:", 0) == FR_OK && disk.sync());

	uint8_t bytes[2 * MSC_SECTOR_SIZE];
	memset(bytes, 0xA5, sizeof(bytes));
	memcpy(bytes, "head", 4);
	assert(disk.write(first, 2, bytes) && disk.sync());
	assert(f_mount(&fs, "1:", 1) == FR_OK);
	assert(f_open(&file, NAME, FA_WRITE) == FR_OK);
	assert(f_lseek(&file, sizeof(bytes)) == FR_OK && f_close(&file) == FR_OK);
	assert(f_mount(NULL, "1:", 0) == FR_OK && disk.sync());

	ffs_disk_init(LAYOUT, NULL, LABEL);
	assert(f_mount(&fs, "1:", 1) == FR_OK);
	assert(f_open(&file, NAME, FA_READ) == FR_OK);
	static uint8_t result[sizeof(bytes)];
	assert(f_read(&file, result, sizeof(result), &size) == FR_OK && size == sizeof(bytes));
	test_check("deferred size preserves tail", !memcmp(result, bytes, size));
	assert(f_close(&file) == FR_OK && f_mount(NULL, "1:", 0) == FR_OK);
}

static void test_full_partition(void) {
	struct msc_disk disk = ffs_disk_init(LAYOUT, flash_block_write, LABEL);
	uint32_t free_bytes;
	assert(workspace.ffs.partitions[1].flash.nblocks);
	sieffs_statvfs(&workspace.ffs.partitions[1].volume, NULL, &free_bytes);

	FATFS fs;
	FIL file;
	assert(f_mount(&fs, "1:", 1) == FR_OK);
	assert(f_open(&file, "1:/FFS_1/Too large.bin", FA_WRITE | FA_CREATE_NEW) == FR_OK);
	assert(f_lseek(&file, free_bytes + 1) == FR_OK && f_size(&file) == free_bytes + 1);
	assert(f_close(&file) == FR_OK && f_mount(NULL, "1:", 0) == FR_OK);
	test_check("full FFS_1 rejects oversized file", !disk.sync());
}

#ifdef BOARD_SIEMENS_S75
static void test_split_block(void) {
	struct msc_disk disk = ffs_disk_init(LAYOUT, flash_block_write, LABEL);
	assert(disk.write);
	struct ffs_partition *part = &workspace.ffs.partitions[0];
	sieffs_flash_t *flash = &part->flash;
	static uint8_t bytes[128 * 1024];
	assert(flash->block_size == sizeof(bytes));
	const flash_chip_t *chip = flash_get_chip(0);
	uint32_t address = chip->address + chip->size - sizeof(bytes);
	uint32_t index = 0;
	while (index < flash->nblocks && part->addresses[index] != address)
		index++;
	assert(index < flash->nblocks);
	flash_block_t block;
	assert(flash_get_block(FLASH_SPACE_MAIN, address, &block) && block.size == 32 * 1024);

	for (size_t i = 0; i < sizeof(bytes); i++)
		bytes[i] = i ^ (i >> 15);
	assert(!flash->erase(flash, index));
	assert(!flash->program(flash, index * sizeof(bytes), bytes, sizeof(bytes)));
	assert(!flash->erase(flash, index + 1));
	test_check("FFS block spans four CFI erase blocks", !memcmp((const void *) address, bytes, sizeof(bytes)));
}
#endif

static uint32_t now_ms(void) {
	return stopwatch_elapsed_ms(0);
}

void run_tests(void) {
	assert(test_is_qemu());
	flash_init((flash_host_t) { .get_time_ms = now_ms, .idle = wdt_serve });
	flash_ebu_mount_chips();
	assert(flash_get_chip_count());
	struct msc_disk disk = ffs_disk_init(LAYOUT, flash_block_write, LABEL);
	assert(disk.sectors && disk.write);
	static const char DIR_NAME[] = "1:/FFS_0/Recovery USB test";
	static const char NAME[] = "1:/FFS_0/Recovery USB test/Long name 123.bin";
	static const char COPY[] = "1:/FFS_0/Recovery USB test/Copy.bin";
	static const char MOVED[] = "1:/FFS_0/Recovery moved.bin";
	static uint8_t bytes[8251];
	static uint8_t result[sizeof(bytes)];
	for (size_t i = 0; i < sizeof(bytes); i++)
		bytes[i] = i ^ (i >> 8);
	FATFS fs;
	FIL file;
	FILINFO info;
	UINT size;
	assert(f_mount(&fs, "1:", 1) == FR_OK);
	assert(f_mkdir(DIR_NAME) == FR_OK);
	assert(f_open(&file, NAME, FA_WRITE | FA_CREATE_NEW) == FR_OK);
	assert(f_write(&file, bytes, sizeof(bytes), &size) == FR_OK && size == sizeof(bytes));
	assert(f_close(&file) == FR_OK);
	assert(f_chmod(NAME, AM_RDO, AM_RDO) == FR_OK);
	assert(f_mount(NULL, "1:", 0) == FR_OK);
	assert(disk.sync());

	disk = ffs_disk_init(LAYOUT, flash_block_write, LABEL);
	assert(disk.sectors && f_mount(&fs, "1:", 1) == FR_OK);
	assert(f_stat(NAME, &info) == FR_OK && (info.fattrib & AM_RDO));
	assert(f_chmod(NAME, 0, AM_RDO) == FR_OK);
	assert(f_open(&file, NAME, FA_READ | FA_WRITE) == FR_OK);
	assert(f_read(&file, result, sizeof(result), &size) == FR_OK && size == sizeof(bytes));
	assert(!memcmp(result, bytes, sizeof(bytes)));
	assert(f_lseek(&file, 4094) == FR_OK);
	memcpy(bytes + 4094, "test", 4);
	assert(f_write(&file, "test", 4, &size) == FR_OK && size == 4);
	assert(f_truncate(&file) == FR_OK && f_close(&file) == FR_OK);
	assert(f_chmod(NAME, AM_RDO, AM_RDO) == FR_OK);
	assert(f_open(&file, COPY, FA_WRITE | FA_CREATE_NEW) == FR_OK);
	assert(f_write(&file, result, sizeof(result), &size) == FR_OK && size == sizeof(result));
	assert(f_close(&file) == FR_OK);
	assert(f_mount(NULL, "1:", 0) == FR_OK && disk.sync());

	disk = ffs_disk_init(LAYOUT, flash_block_write, LABEL);
	assert(disk.sectors && f_mount(&fs, "1:", 1) == FR_OK);
	assert(f_stat(NAME, &info) == FR_OK && info.fsize == 4098 && (info.fattrib & AM_RDO));
	assert(f_chmod(NAME, 0, AM_RDO) == FR_OK);
	assert(f_stat(COPY, &info) == FR_OK && info.fsize == sizeof(bytes));
	assert(f_unlink(COPY) == FR_OK);
	assert(f_rename(NAME, MOVED) == FR_OK && f_unlink(DIR_NAME) == FR_OK);
	assert(f_chmod(MOVED, AM_HID, AM_HID) == FR_OK);
	info.fdate = 0x58A1;
	info.ftime = 0xAC26;
	assert(f_utime(MOVED, &info) == FR_OK);
	assert(f_mount(NULL, "1:", 0) == FR_OK && disk.sync());

	disk = ffs_disk_init(LAYOUT, NULL, LABEL);
	assert(disk.sectors && f_mount(&fs, "1:", 1) == FR_OK);
	assert(f_stat(DIR_NAME, &info) == FR_NO_FILE);
	assert(f_stat(MOVED, &info) == FR_OK && info.fsize == 4098 && (info.fattrib & AM_HID));
	assert(info.fdate == 0x58A1 && info.ftime == 0xAC26);
	assert(f_open(&file, MOVED, FA_READ) == FR_OK);
	assert(f_read(&file, result, sizeof(result), &size) == FR_OK && size == 4098);
	test_check("truncate and move across remounts", !memcmp(result, bytes, size) && f_close(&file) == FR_OK);
	assert(f_mount(NULL, "1:", 0) == FR_OK);
	disk = ffs_disk_init(LAYOUT, flash_block_write, LABEL);
	assert(disk.sectors && f_mount(&fs, "1:", 1) == FR_OK);
	assert(f_unlink(MOVED) == FR_OK);
	assert(f_mount(NULL, "1:", 0) == FR_OK && disk.sync());
	disk = ffs_disk_init(LAYOUT, NULL, LABEL);
	assert(disk.sectors && f_mount(&fs, "1:", 1) == FR_OK);
	test_check("deleted file stays absent", f_stat(MOVED, &info) == FR_NO_FILE);
	assert(f_mount(NULL, "1:", 0) == FR_OK);
	disk = ffs_disk_init(LAYOUT, flash_block_write, LABEL);
	uint8_t bad_sector[MSC_SECTOR_SIZE] = { 0 };
	assert(disk.write(0, 1, bad_sector));
	test_check("corrupt boot sector rejected", !disk.sync());

	test_deferred_size();
	test_swap();
	test_directory_chain();
	test_full_partition();
#ifdef BOARD_SIEMENS_S75
	test_split_block();
#endif
}
