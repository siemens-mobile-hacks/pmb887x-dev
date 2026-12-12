#include <assert.h>
#include <pmb887x.h>
#include <string.h>

#include "test.h"
#include "sd.h"
#include "fat-boot.h"

#define SECTOR_COUNT 65536
#define TRANSFER_COUNT 65

static uint32_t data[TRANSFER_COUNT * SD_BLOCK_SIZE / sizeof(uint32_t)];
static uint32_t result[ARRAY_SIZE(data)];

void run_tests(void) {
	assert(test_is_qemu());
	assert(sd_init() == SD_STATUS_OK);
	struct fat_boot boot __attribute__((aligned(4)));
	assert(sd_read_blocks(0, 1, &boot));
	assert(!memcmp(boot.label, "RECOVERY   ", sizeof(boot.label)));
	assert(sd_get_sector_count() == SECTOR_COUNT);
	test_check("32 MiB SDSC geometry", sd_get_card_type() == SD_CARD_SDSC);

	for (size_t i = 0; i < ARRAY_SIZE(data); i++)
		data[i] = i ^ 0xDEADBEEF;
	uint32_t start = SECTOR_COUNT - TRANSFER_COUNT;
	assert(sd_write_blocks(start, TRANSFER_COUNT, data));
	assert(sd_read_blocks(SECTOR_COUNT - 1, 1, result));
	test_check("last sector after multi-block write",
		!memcmp(result, data + ARRAY_SIZE(data) - SD_BLOCK_SIZE / sizeof(uint32_t), SD_BLOCK_SIZE));
	assert(sd_read_blocks(start, TRANSFER_COUNT, result));
	test_check("multi-block read through the last sector", !memcmp(data, result, sizeof(data)));
	assert(!sd_read_blocks(SECTOR_COUNT, 1, result));
	memset(&boot, 0, sizeof(boot));
	test_check("read after out-of-range command", sd_read_blocks(0, 1, &boot) &&
		!memcmp(boot.label, "RECOVERY   ", sizeof(boot.label)));
	sd_power_off();
	test_check("power off invalidates capacity", !sd_get_sector_count());
}
