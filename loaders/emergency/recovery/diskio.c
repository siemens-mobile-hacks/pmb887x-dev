#include <ff.h>
#include <diskio.h>
#include <pmb887x.h>
#include <string.h>

#include "ffs-disk.h"
#include "rtc.h"
#include "sd.h"
#include "ui.h"

#define DISKIO_FAT_EPOCH_YEAR	1980

static uint32_t diskio_bounce[SD_BLOCK_SIZE / 4];

static bool diskio_is_aligned(const void *buffer) {
	return ((uintptr_t) buffer & 3) == 0;
}

DSTATUS disk_status(__attribute__((unused)) BYTE _pdrv) {
	return 0;
}

DSTATUS disk_initialize(__attribute__((unused)) BYTE _pdrv) {
	return 0;
}

static bool diskio_read(uint32_t sector, uint32_t count, void *buffer) {
	ui_animate_spinner();
	return sd_read_blocks(sector, count, buffer);
}

static bool diskio_write(uint32_t sector, uint32_t count, const void *buffer) {
	ui_animate_spinner();
	return sd_write_blocks(sector, count, buffer);
}

DRESULT disk_read(BYTE drive, BYTE *buffer, LBA_t sector, UINT count) {
	if (drive == 1) {
		ui_animate_spinner();
		return ffs_disk_read(sector, count, buffer) ? RES_OK : RES_ERROR;
	}
	if (diskio_is_aligned(buffer))
		return diskio_read(sector, count, buffer) ? RES_OK : RES_ERROR;

	for (UINT i = 0; i < count; i++) {
		if (!diskio_read(sector + i, 1, diskio_bounce))
			return RES_ERROR;
		memcpy(buffer + i * SD_BLOCK_SIZE, diskio_bounce, SD_BLOCK_SIZE);
	}
	return RES_OK;
}

DRESULT disk_write(BYTE drive, const BYTE *buffer, LBA_t sector, UINT count) {
	if (drive == 1) {
		ui_animate_spinner();
		return ffs_disk_write(sector, count, buffer) ? RES_OK : RES_ERROR;
	}
	if (diskio_is_aligned(buffer))
		return diskio_write(sector, count, buffer) ? RES_OK : RES_ERROR;

	for (UINT i = 0; i < count; i++) {
		memcpy(diskio_bounce, buffer + i * SD_BLOCK_SIZE, SD_BLOCK_SIZE);
		if (!diskio_write(sector + i, 1, diskio_bounce))
			return RES_ERROR;
	}
	return RES_OK;
}

DRESULT disk_ioctl(BYTE drive, BYTE command, void *buffer) {
	if (drive == 1 && command == GET_SECTOR_COUNT) {
		*(LBA_t *) buffer = ffs_sector_count;
		return RES_OK;
	}
	return command == CTRL_SYNC ? RES_OK : RES_PARERR;
}

DWORD get_fattime(void) {
	rtc_time_t now;
	if (!rtc_read_time(&now))
		now = (rtc_time_t) { .year = DISKIO_FAT_EPOCH_YEAR, .month = 1, .day = 1 };
	return ((DWORD) (now.year - DISKIO_FAT_EPOCH_YEAR) << 25) | ((DWORD) now.month << 21) |
		((DWORD) now.day << 16) | ((DWORD) now.hour << 11) | ((DWORD) now.minute << 5) | (now.second / 2);
}
