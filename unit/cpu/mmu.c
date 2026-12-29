#include "cpu/mmu.h"

#include <stddef.h>
#include <pmb887x.h>

#define CONTROL_MMU_ENABLE BIT(0)
#define CONTROL_ALIGNMENT_CHECK BIT(1)
#define CONTROL_DCACHE_ENABLE BIT(2)

#define FAULT_ALIGNMENT_MASK 0xD
#define FAULT_ALIGNMENT 0x1

#define DESCRIPTOR_COARSE_TABLE (BIT(4) | BIT(0))
#define DESCRIPTOR_SECTION (BIT(4) | BIT(1))
#define DESCRIPTOR_SMALL_PAGE BIT(1)
#define SECTION_CACHEABLE (BIT(3) | BIT(2))
#define SECTION_READ_WRITE (3 << 10)
#define PAGE_PRIVILEGED 0x550
#define PAGE_READ_WRITE 0xFF0
#define DOMAIN0_CLIENT 1
#define EXTRAM_FIRST_SECTION 0xA80
#define EXTRAM_LAST_SECTION 0xBFF

static uint32_t sections[4096] __attribute__((aligned(16384)));
static uint32_t pages[256] __attribute__((aligned(1024)));

static void tlb_invalidate(void) {
	__asm__ volatile(
		"mcr p15, 0, %0, c7, c10, 4\n"
		"mcr p15, 0, %0, c8, c7, 0\n"
		: : "r" (0) : "memory");
}

void cpu_mmu_enable(bool is_dcache_enabled) {
	uint32_t control;

	for (uint32_t i = 0; i < ARRAY_SIZE(sections); i++) {
		bool is_cacheable = is_dcache_enabled && i >= EXTRAM_FIRST_SECTION && i <= EXTRAM_LAST_SECTION;
		sections[i] = (i << 20) | SECTION_READ_WRITE | DESCRIPTOR_SECTION | (is_cacheable ? SECTION_CACHEABLE : 0);
	}
	sections[CPU_PAGE_WINDOW >> 20] = (uint32_t) pages | DESCRIPTOR_COARSE_TABLE;

	tlb_invalidate();
	__asm__ volatile(
		"mcr p15, 0, %0, c7, c7, 0\n"
		"mcr p15, 0, %1, c2, c0, 0\n"
		"mcr p15, 0, %2, c3, c0, 0\n"
		: : "r" (0), "r" (sections), "r" (DOMAIN0_CLIENT) : "memory");
	__asm__ volatile("mrc p15, 0, %0, c1, c0, 0" : "=r" (control));
	control |= CONTROL_MMU_ENABLE | (is_dcache_enabled ? CONTROL_DCACHE_ENABLE : 0);
	__asm__ volatile("mcr p15, 0, %0, c1, c0, 0\n" "nop\n" "nop\n" "nop\n" : : "r" (control) : "memory");
}

void cpu_alignment_check_set(bool is_enabled) {
	uint32_t control;

	__asm__ volatile("mrc p15, 0, %0, c1, c0, 0" : "=r" (control));
	control = (control & ~CONTROL_ALIGNMENT_CHECK) | (is_enabled ? CONTROL_ALIGNMENT_CHECK : 0);
	__asm__ volatile("mcr p15, 0, %0, c1, c0, 0\n" "nop\n" "nop\n" "nop\n" : : "r" (control) : "memory");
}

bool cpu_fault_is_alignment(uint32_t fault_status) {
	return (fault_status & FAULT_ALIGNMENT_MASK) == FAULT_ALIGNMENT;
}

void cpu_page_map(uint32_t page, const volatile void *memory, enum cpu_page_access access) {
	uint32_t permissions = access == CPU_PAGE_PRIVILEGED ? PAGE_PRIVILEGED : PAGE_READ_WRITE;

	pages[page] = access == CPU_PAGE_NONE ? 0 : (uint32_t) memory | permissions | DESCRIPTOR_SMALL_PAGE;
	__asm__ volatile("mcr p15, 0, %0, c7, c10, 1" : : "r" (&pages[page]) : "memory");
	tlb_invalidate();
}
