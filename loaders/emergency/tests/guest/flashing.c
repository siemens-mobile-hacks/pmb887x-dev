#include <assert.h>
#include <pmb887x.h>
#include <stdio.h>
#include <string.h>

#include "test.h"
#include "patching.h"
#include "sd.h"
#include "workspace.h"

union recovery_workspace workspace;

#define IMAGE_OFFSET 0x1000000

static uint8_t image[2 * FLASH_MAX_BLOCK_SIZE];
static flash_block_t first;
static uint32_t cancel_at;

static bool progress(__attribute__((unused)) uint32_t _address, uint32_t done, uint32_t total) {
	test_watchdog_serve();
	assert(done <= total);
	return !cancel_at || done < cancel_at;
}

static bool read_file(void *context, uint32_t offset, void *data, uint32_t size) {
	test_watchdog_serve();
	return storage_read(context, offset, data, size);
}

static void test_restore(void) {
	uint32_t size = first.size * 2;
	const uint8_t *flash = (const uint8_t *) first.address;
	static uint8_t original[2 * FLASH_MAX_BLOCK_SIZE];
	memcpy(original, flash, size);
	memset(image, 0x11, size);
	assert(memcmp(original + first.size, image + first.size, first.size));
	storage_file_t file;
	assert(storage_create("backup", "test.bin", &file));
	assert(storage_write(&file, image, size));
	assert(storage_reopen_read(&file));

	flashing_range_t range = { .flash_offset = IMAGE_OFFSET, .size = size - 1 };
	assert(flashing_write(&file, &range, 1, progress).outcome == FLASHING_FAILED);
	test_check("unaligned end rejected before erase", !memcmp(flash, original, size));
	range.size = size;
	cancel_at = first.size;
	flashing_result_t result = flashing_write(&file, &range, 1, progress);
	assert(result.outcome == FLASHING_CANCELLED && result.flash.address == first.address + first.size);
	test_check("restore cancellation preserves next block", !memcmp(flash, image, first.size) &&
		!memcmp(flash + first.size, original + first.size, first.size));

	cancel_at = 0;
	assert(flashing_write(&file, &range, 1, progress).outcome == FLASHING_DONE);
	test_check("restore from FAT after cancellation", !memcmp(flash, image, size));
	fullflash_reader_t reader = { .read = read_file, .context = &file, .size = size };
	assert(flashing_verify_md5(&reader, 0, &range, progress) == FLASHING_DONE);
	assert(storage_close(&file));
	image[size - 1] ^= 1;
	assert(storage_create("backup", "bad.bin", &file));
	assert(storage_write(&file, image, size));
	assert(storage_reopen_read(&file));
	test_check("MD5 detects a changed byte on SD",
		flashing_verify_md5(&reader, 0, &range, progress) == FLASHING_MD5_MISMATCH);
	assert(storage_close(&file));
}

static void change_flash_before_verify(void) {
	image[0] = 0x23;
	assert(flash_block_write(&first, image).status == FLASH_STATUS_DONE);
}

static void test_patch(void) {
	char text[64];
	unsigned int next = IMAGE_OFFSET + first.size;
	int length = snprintf(text, sizeof(text), "%08X: 11 22\n%08X: 11 33\n", IMAGE_OFFSET, next);
	assert(length > 0 && (size_t) length < sizeof(text));
	storage_file_t file;
	assert(storage_create("patches", "test.vkp", &file));
	assert(storage_write(&file, text, length) && storage_reopen_read(&file));
	vkp_reader_t reader = { .read = read_file, .context = &file, .length = length };
	vkp_patch_t *patch = &workspace.patch;
	assert(vkp_parse(&reader, patch) && storage_close(&file));

	cancel_at = first.size;
	flashing_result_t result = patching_execute(patch, PATCHING_APPLY, progress, change_flash_before_verify);
	assert(result.outcome == FLASHING_CANCELLED && result.flash.address == first.address + first.size);
	const uint8_t *flash = (const uint8_t *) first.address;
	test_check("VKP apply cancellation", flash[0] == 0x22 && flash[first.size] == 0x11);

	cancel_at = 0;
	assert(flash_block_write(&first, image).status == FLASH_STATUS_DONE);
	result = patching_execute(patch, PATCHING_APPLY, progress, change_flash_before_verify);
	test_check("VKP readback detects corruption", result.outcome == FLASHING_MD5_MISMATCH);
}

static void test_patch_limits(void) {
	static const char RECORD[] = "0: 11 22\n";
	size_t length = sizeof(RECORD) - 1;
	static char text[(VKP_MAX_WRITES + 1) * (sizeof(RECORD) - 1)];
	for (uint32_t i = 0; i <= VKP_MAX_WRITES; i++)
		memcpy(text + i * length, RECORD, length);
	storage_file_t file;
	assert(storage_create("patches", "large.vkp", &file));
	assert(storage_write(&file, text, sizeof(text)) && storage_reopen_read(&file));
	vkp_reader_t reader = { .read = read_file, .context = &file, .length = VKP_MAX_WRITES * length };
	vkp_patch_t *patch = &workspace.patch;
	assert(vkp_parse(&reader, patch) && patch->count == VKP_MAX_WRITES);
	reader.length += length;
	assert(!vkp_parse(&reader, patch) && patch->error == VKP_ERROR_TOO_BIG);
	test_check("VKP write count limit", patch->error_line == VKP_MAX_WRITES + 1);
	assert(storage_close(&file));
}

void run_tests(void) {
	assert(test_is_qemu());
	assert(sd_init() == SD_STATUS_OK && storage_mount());
	char label[STORAGE_NAME_MAX];
	assert(f_getlabel("", label, NULL) == FR_OK && !strcmp(label, "RECOVERY"));
	const flash_chip_t *chip = flashing_mount();
	assert(chip && flash_get_block(FLASH_SPACE_MAIN, chip->address + IMAGE_OFFSET, &first));
	flash_block_t second;
	assert(flash_get_block(FLASH_SPACE_MAIN, first.address + first.size, &second));
	assert(first.size == second.size && first.size <= FLASH_MAX_BLOCK_SIZE);
	test_restore();
	test_patch();
	test_patch_limits();
}
