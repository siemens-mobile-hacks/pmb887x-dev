#pragma once

#include <stdbool.h>
#include <stdint.h>

#define CPU_PAGE_SIZE 4096

/* A 1 MiB window of 4 KiB pages; every other address maps to itself. */
#define CPU_PAGE_WINDOW 0x70000000

#define CPU_FAULT_PAGE_TRANSLATION 0x07

enum cpu_page_access {
	CPU_PAGE_NONE,
	CPU_PAGE_PRIVILEGED,
	CPU_PAGE_READ_WRITE,
};

void cpu_mmu_enable(bool is_dcache_enabled);
void cpu_alignment_check_set(bool is_enabled);
bool cpu_fault_is_alignment(uint32_t fault_status);
void cpu_page_map(uint32_t page, const volatile void *memory, enum cpu_page_access access);
