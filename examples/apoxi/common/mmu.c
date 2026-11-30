#include <pmb887x.h>
#include "mmu.h"

#define FLASH_BASE 0xA0000000u
#define FLASH_SECTION_FLAGS 0xC12u
#define MMU_SECTION_SHIFT 20
#define MMU_SECTION_SIZE (1u << MMU_SECTION_SHIFT)
#define MMU_TABLE_ALIGNMENT (1u << 14)

volatile uint32_t *get_mmu_table(void) {
	uintptr_t address;
	__asm__ volatile("mrc p15, 0, %0, c2, c0, 0" : "=r" (address));
	return (volatile uint32_t *) (address & ~(MMU_TABLE_ALIGNMENT - 1));
}

uint32_t get_domain_access(void) {
	volatile uint32_t domains;
	__asm__ volatile("mrc p15, 0, %0, c3, c0, 0" : "=r" (domains));
	return domains;
}

uint32_t set_domain_access(volatile uint32_t domains) {
	volatile uint32_t old_domains;
	__asm__ volatile("mrc p15, 0, %0, c3, c0, 0" : "=r" (old_domains));
	__asm__ volatile("mcr p15, 0, %0, c3, c0, 0" : : "r" (domains) : "memory");
	__asm__ volatile("NOP");
	__asm__ volatile("NOP");
	__asm__ volatile("NOP");
	__asm__ volatile("NOP");
	__asm__ volatile("NOP");
	__asm__ volatile("NOP");
	__asm__ volatile("NOP");
	__asm__ volatile("NOP");
	__asm__ volatile("NOP");
	__asm__ volatile("NOP");
	return old_domains;
}

static void mmu_publish_flash_entry(volatile uint32_t *entry, uint32_t descriptor) {
	*entry = descriptor;
	__asm__ volatile(
		"mcr p15, 0, %0, c7, c10, 1\n"
		"mcr p15, 0, %1, c7, c10, 4\n"
		"mcr p15, 0, %1, c8, c7, 0"
		: : "r" (entry), "r" (0) : "memory");
}

void unlock_flash_access(flash_access_state_t *state, uintptr_t address) {
	uintptr_t target_section = address & ~(MMU_SECTION_SIZE - 1);
	volatile uint32_t *table = get_mmu_table();
	volatile uint32_t *entry = &table[FLASH_BASE >> MMU_SECTION_SHIFT];
	state->domain_access = get_domain_access();
	state->flash_mmu = *entry;
	state->buscon = EBU_BUSCON(0);
	state->target_section = target_section;

	if (state->domain_access != UINT32_MAX)
		set_domain_access(UINT32_MAX);
	EBU_BUSCON(0) = state->buscon & ~EBU_BUSCON_WRITE;
	mmu_publish_flash_entry(entry, FLASH_BASE | FLASH_SECTION_FLAGS);
	if (target_section != FLASH_BASE) {
		volatile uint32_t *target_entry = &table[target_section >> MMU_SECTION_SHIFT];
		state->target_mmu = *target_entry;
		mmu_publish_flash_entry(target_entry, target_section | FLASH_SECTION_FLAGS);
	}
}

void lock_flash_access(const flash_access_state_t *state) {
	volatile uint32_t *table = get_mmu_table();
	EBU_BUSCON(0) = state->buscon;
	if (state->target_section != FLASH_BASE)
		mmu_publish_flash_entry(&table[state->target_section >> MMU_SECTION_SHIFT], state->target_mmu);
	mmu_publish_flash_entry(&table[FLASH_BASE >> MMU_SECTION_SHIFT], state->flash_mmu);
	if (state->domain_access != UINT32_MAX)
		set_domain_access(state->domain_access);
}
