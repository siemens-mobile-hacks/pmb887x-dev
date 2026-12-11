#include "cache.h"

#include <pmb887x.h>

#define CACHE_SECTION_COUNT			4096
#define CACHE_SECTION_SHIFT			20
#define CACHE_SECTION_DESCRIPTOR	0x12
#define CACHE_SECTION_BUFFERABLE	BIT(2)
#define CACHE_SECTION_CACHEABLE		BIT(3)
#define CACHE_SECTION_FULL_ACCESS	(3 << 10)
#define CACHE_DOMAIN0_CLIENT		1
#define CACHE_CONTROL_MMU			BIT(0)
#define CACHE_CONTROL_DCACHE		BIT(2)
#define CACHE_RAM_SECTION_COUNT		64
#define CACHE_LINE_SIZE				32

static uint32_t cache_sections[CACHE_SECTION_COUNT] __attribute__((aligned(CACHE_SECTION_COUNT * sizeof(uint32_t))));

void cache_enable(void) {
	for (uint32_t i = 0; i < CACHE_SECTION_COUNT; i++)
		cache_sections[i] = (i << CACHE_SECTION_SHIFT) | CACHE_SECTION_FULL_ACCESS | CACHE_SECTION_DESCRIPTOR;
	uint32_t ram_section = (uint32_t) cache_sections >> CACHE_SECTION_SHIFT;
	for (uint32_t i = ram_section & ~(CACHE_RAM_SECTION_COUNT - 1); i < ram_section + CACHE_RAM_SECTION_COUNT; i++)
		cache_sections[i] |= CACHE_SECTION_CACHEABLE | CACHE_SECTION_BUFFERABLE;

	uint32_t zero = 0;
	uint32_t control;
	__asm__ volatile("mcr p15, 0, %0, c2, c0, 0" : : "r" (cache_sections));
	__asm__ volatile("mcr p15, 0, %0, c3, c0, 0" : : "r" (CACHE_DOMAIN0_CLIENT));
	__asm__ volatile("mcr p15, 0, %0, c8, c7, 0" : : "r" (zero));
	__asm__ volatile("mcr p15, 0, %0, c7, c7, 0" : : "r" (zero));
	__asm__ volatile("mrc p15, 0, %0, c1, c0, 0" : "=r" (control));
	control |= CACHE_CONTROL_MMU | CACHE_CONTROL_DCACHE;
	__asm__ volatile("mcr p15, 0, %0, c1, c0, 0" : : "r" (control) : "memory");
}

void cache_disable(void) {
	uint32_t zero = 0;
	uint32_t control;
	__asm__ volatile("1: mrc p15, 0, r15, c7, c14, 3\n bne 1b" ::: "cc", "memory");
	__asm__ volatile("mcr p15, 0, %0, c7, c10, 4" : : "r" (zero) : "memory");
	__asm__ volatile("mrc p15, 0, %0, c1, c0, 0" : "=r" (control));
	control &= ~(CACHE_CONTROL_MMU | CACHE_CONTROL_DCACHE);
	__asm__ volatile("mcr p15, 0, %0, c1, c0, 0" : : "r" (control) : "memory");
	__asm__ volatile("mcr p15, 0, %0, c7, c7, 0" : : "r" (zero) : "memory");
}

void cache_clean_range(const void *data, uint32_t size) {
	uint32_t zero = 0;
	uint32_t end = (uint32_t) data + size;
	for (uint32_t line = (uint32_t) data & ~(CACHE_LINE_SIZE - 1); line < end; line += CACHE_LINE_SIZE)
		__asm__ volatile("mcr p15, 0, %0, c7, c10, 1" : : "r" (line) : "memory");
	__asm__ volatile("mcr p15, 0, %0, c7, c10, 4" : : "r" (zero) : "memory");
}

void cache_flush_range(const void *data, uint32_t size) {
	uint32_t zero = 0;
	uint32_t end = (uint32_t) data + size;
	for (uint32_t line = (uint32_t) data & ~(CACHE_LINE_SIZE - 1); line < end; line += CACHE_LINE_SIZE)
		__asm__ volatile("mcr p15, 0, %0, c7, c14, 1" : : "r" (line) : "memory");
	__asm__ volatile("mcr p15, 0, %0, c7, c10, 4" : : "r" (zero) : "memory");
}
