#include "loader.h"

#include "elf.h"
#include "fat.h"
#include "sd.h"

#define LOADER_RECOVERY_PATH	"BOOT/RECOVERY.ELF"

bool loader_load_recovery(uint32_t base, uint32_t limit, uint32_t *entry) {
	if (sd_init() != SD_STATUS_OK || !fat_mount())
		return false;

	fat_file_t file;
	return fat_open(LOADER_RECOVERY_PATH, &file) && elf_load(&file, base, limit, entry);
}
