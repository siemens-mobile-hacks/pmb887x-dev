#include "boot.h"

#define BOOT_MAGIC_CJKT				0x544B4A43
#define BOOT_FIRMWARE_MAGIC_ALT		0x930D572B

static uint32_t boot_read_word(uint32_t address) {
	return *(volatile uint32_t *) address;
}

bool boot_is_firmware_present(void) {
	uint32_t magic = boot_read_word(BOOT_FIRMWARE_MAGIC_ADDR);
	return magic == BOOT_MAGIC_CJKT || magic == BOOT_FIRMWARE_MAGIC_ALT;
}

uint32_t boot_get_early_init(void) {
	uint32_t service_mode = 0xA0001028 + 8 + ((int32_t) (boot_read_word(0xA0001028) << 8) >> 6);
	return service_mode + 4 + 8 + ((int32_t) (boot_read_word(service_mode + 4) << 8) >> 6);
}

void __attribute__((target("arm"))) boot_clean_caches_for_execution(void) {
	__asm__ volatile(
		"1: mrc p15, 0, r15, c7, c10, 3\n"
		"bne 1b\n"
		"mov r0, #0\n"
		"mcr p15, 0, r0, c7, c10, 4\n"
		"mcr p15, 0, r0, c7, c5, 0\n"
		::: "r0", "cc", "memory"
	);
}
