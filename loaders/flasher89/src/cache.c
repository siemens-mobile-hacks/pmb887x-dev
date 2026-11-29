#include "cache.h"

#include <pmb887x.h>

#define SECTION_COUNT			4096
#define SECTION_SHIFT			20
#define SECTION_DESCRIPTOR		0x12
#define SECTION_BUFFERABLE		BIT(2)
#define SECTION_CACHEABLE		BIT(3)
#define SECTION_FULL_ACCESS		(3 << 10)
#define DOMAIN0_CLIENT			1
#define CONTROL_MMU				BIT(0)
#define CONTROL_DCACHE			BIT(2)
#define SDRAM_FIRST_SECTION		0xB00
#define SDRAM_SECTION_COUNT		64
#define CACHE_LINE_SIZE			32

static uint32_t cache_sections[SECTION_COUNT] __attribute__((aligned(SECTION_COUNT * sizeof(uint32_t))));

/* ARM926EJ-S enables the data cache only together with the MMU, so memory is mapped one to one. */
void cache_enable(void) {
	for (uint32_t i = 0; i < SECTION_COUNT; i++)
		cache_sections[i] = (i << SECTION_SHIFT) | SECTION_FULL_ACCESS | SECTION_DESCRIPTOR;
	for (uint32_t i = 0; i < SDRAM_SECTION_COUNT; i++)
		cache_sections[SDRAM_FIRST_SECTION + i] |= SECTION_CACHEABLE | SECTION_BUFFERABLE;

	uint32_t zero = 0;
	uint32_t control;
	__asm__ volatile("mcr p15, 0, %0, c2, c0, 0" : : "r" (cache_sections));
	__asm__ volatile("mcr p15, 0, %0, c3, c0, 0" : : "r" (DOMAIN0_CLIENT));
	__asm__ volatile("mcr p15, 0, %0, c8, c7, 0" : : "r" (zero));
	__asm__ volatile("mcr p15, 0, %0, c7, c7, 0" : : "r" (zero));
	__asm__ volatile("mrc p15, 0, %0, c1, c0, 0" : "=r" (control));
	control |= CONTROL_MMU | CONTROL_DCACHE;
	__asm__ volatile("mcr p15, 0, %0, c1, c0, 0" : : "r" (control) : "memory");
}

void cache_clean_range(const void *data, uint32_t size) {
	uint32_t zero = 0;
	uint32_t end = (uint32_t) data + size;
	for (uint32_t line = (uint32_t) data & ~(CACHE_LINE_SIZE - 1); line < end; line += CACHE_LINE_SIZE)
		__asm__ volatile("mcr p15, 0, %0, c7, c10, 1" : : "r" (line) : "memory");
	__asm__ volatile("mcr p15, 0, %0, c7, c10, 4" : : "r" (zero) : "memory");
}
