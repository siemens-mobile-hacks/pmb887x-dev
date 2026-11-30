#pragma once

#include <stdint.h>

typedef struct flash_access_state_t flash_access_state_t;

struct flash_access_state_t {
	uint32_t domain_access;
	uint32_t flash_mmu;
	uint32_t buscon;
	uintptr_t target_section;
	uint32_t target_mmu;
};

volatile uint32_t *get_mmu_table(void);
uint32_t get_domain_access(void);
uint32_t set_domain_access(volatile uint32_t domains);
void unlock_flash_access(flash_access_state_t *state, uintptr_t address);
void lock_flash_access(const flash_access_state_t *state);
