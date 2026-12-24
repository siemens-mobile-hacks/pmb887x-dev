#include "mmu.h"

#include <pmb887x.h>

#define SECTION_COUNT 4096
#define SECTION_BYTES (1 << 20)
#define SECTION_DESCRIPTOR ((3 << 10) | BIT(4) | BIT(1))
#define DOMAIN0_MANAGER 3
#define CONTROL_MMU_ENABLE BIT(0)
#define CONTROL_DCACHE_ENABLE BIT(2)

static __attribute__((section(".noinit"), aligned(16384))) uint32_t translation_table[SECTION_COUNT];

void mmu_map(uint32_t virtual_address, uint32_t physical_address, size_t bytes, enum mmu_caching caching) {
	for (size_t offset = 0; offset < bytes; offset += SECTION_BYTES) {
		translation_table[(virtual_address + offset) / SECTION_BYTES] =
			(physical_address + offset) | SECTION_DESCRIPTOR | caching;
	}
}

/* Everything is uncached except the first section with the SRAM. */
void mmu_map_identity(void) {
	for (uint32_t section = 0; section < SECTION_COUNT; section++)
		translation_table[section] = (section * SECTION_BYTES) | SECTION_DESCRIPTOR;
	mmu_map(0, 0, SECTION_BYTES, MMU_WRITE_BACK);
}

void mmu_enable(void) {
	uint32_t control;
	__asm__ volatile(
		"mcr p15, 0, %1, c7, c10, 4\n"
		"mcr p15, 0, %1, c7, c7, 0\n"
		"mcr p15, 0, %1, c8, c7, 0\n"
		"mcr p15, 0, %2, c2, c0, 0\n"
		"mcr p15, 0, %3, c3, c0, 0\n"
		"mrc p15, 0, %0, c1, c0, 0\n"
		: "=&r" (control) : "r" (0), "r" (translation_table), "r" (DOMAIN0_MANAGER) : "memory");
	control |= CONTROL_MMU_ENABLE | CONTROL_DCACHE_ENABLE;
	__asm__ volatile("mcr p15, 0, %0, c1, c0, 0\nnop\nnop" : : "r" (control) : "memory");
}

void mmu_flush_dcache(void) {
	__asm__ volatile(
		"1: mrc p15, 0, r15, c7, c14, 3\n"
		"bne 1b\n"
		"mcr p15, 0, %0, c7, c10, 4\n"
		: : "r" (0) : "memory", "cc");
}
