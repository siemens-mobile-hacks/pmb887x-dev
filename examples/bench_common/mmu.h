#pragma once

#include <stddef.h>
#include <stdint.h>

enum mmu_caching {
	MMU_UNCACHED,
	MMU_WRITE_THROUGH = 2 << 2,
	MMU_WRITE_BACK = 3 << 2,
};

void mmu_map_identity(void);
void mmu_map(uint32_t virtual_address, uint32_t physical_address, size_t bytes, enum mmu_caching caching);
void mmu_enable(void);
void mmu_flush_dcache(void);
