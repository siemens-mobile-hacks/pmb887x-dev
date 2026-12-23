#include <pmb887x.h>
#include <printf.h>

#include "test.h"

#define CONTROL_MMU_ENABLE BIT(0)
#define CONTROL_ALIGNMENT_CHECK BIT(1)
#define CONTROL_DCACHE_ENABLE BIT(2)

#define SECTION_DESCRIPTOR (BIT(4) | BIT(1))
#define SECTION_CACHEABLE (BIT(3) | BIT(2))
#define SECTION_READ_WRITE (3 << 10)
#define DOMAIN0_MANAGER 3

#define FSR_STATUS_MASK 0xD		/* alignment faults read as 0b0001 or 0b0011 */
#define FSR_STATUS_ALIGNMENT 0x1

#define WORD0 0x77665544
#define WORD1 0xBBAA9988
#define WORD2 0xFFEEDDCC
#define STORED 0xD4C3B2A1

struct access {
	const char *name;
	uint32_t (*execute)(uint32_t address, uint32_t value);
	uint32_t offset;
	uint32_t result;
	uint32_t memory[3];
};

static uint32_t translation_table[4096] __attribute__((aligned(16384)));
static volatile uint32_t memory[3] __attribute__((aligned(8)));
static volatile uint32_t access_result;

static __attribute__((naked)) uint32_t arm_ldr(uint32_t, uint32_t) {
	__asm__("ldr r0, [r0]\n\t" "bx lr");
}

static __attribute__((naked)) uint32_t arm_ldrb(uint32_t, uint32_t) {
	__asm__("ldrb r0, [r0]\n\t" "bx lr");
}

static __attribute__((naked)) uint32_t arm_ldrh(uint32_t, uint32_t) {
	__asm__("ldrh r0, [r0]\n\t" "bx lr");
}

static __attribute__((naked)) uint32_t arm_ldrsh(uint32_t, uint32_t) {
	__asm__("ldrsh r0, [r0]\n\t" "bx lr");
}

static __attribute__((naked)) uint32_t arm_ldm(uint32_t, uint32_t) {
	__asm__("ldmia r0, {r0, r1}\n\t" "bx lr");
}

/* Combines both words so that a rotated or swapped word changes the result. */
static __attribute__((naked)) uint32_t arm_ldrd(uint32_t, uint32_t) {
	__asm__("ldrd r2, r3, [r0]\n\t" "eor r0, r2, r3, lsl #4\n\t" "bx lr");
}

static __attribute__((naked)) uint32_t arm_swp(uint32_t, uint32_t) {
	__asm__("swp r2, r1, [r0]\n\t" "mov r0, r2\n\t" "bx lr");
}

static __attribute__((naked)) uint32_t arm_str(uint32_t, uint32_t) {
	__asm__("str r1, [r0]\n\t" "mov r0, #0\n\t" "bx lr");
}

static __attribute__((naked)) uint32_t arm_strh(uint32_t, uint32_t) {
	__asm__("strh r1, [r0]\n\t" "mov r0, #0\n\t" "bx lr");
}

static __attribute__((naked)) uint32_t arm_stm(uint32_t, uint32_t) {
	__asm__("mov r2, r1\n\t" "stmia r0, {r1, r2}\n\t" "mov r0, #0\n\t" "bx lr");
}

static __attribute__((naked)) uint32_t arm_strd(uint32_t, uint32_t) {
	__asm__("mov r2, r1\n\t" "mov r3, r1\n\t" "strd r2, r3, [r0]\n\t" "mov r0, #0\n\t" "bx lr");
}

static __attribute__((naked, target("thumb"))) uint32_t thumb_ldr(uint32_t, uint32_t) {
	__asm__("ldr r0, [r0]\n\t" "bx lr");
}

static __attribute__((naked, target("thumb"))) uint32_t thumb_str(uint32_t, uint32_t) {
	__asm__("str r1, [r0]\n\t" "mov r0, #0\n\t" "bx lr");
}

static const struct access ALIGNED_ACCESSES[] = {
	{ "LDR +0", arm_ldr, 0, WORD0, { WORD0, WORD1, WORD2 } },
	{ "LDRB +1", arm_ldrb, 1, 0x55, { WORD0, WORD1, WORD2 } },
	{ "LDRB +3", arm_ldrb, 3, 0x77, { WORD0, WORD1, WORD2 } },
	{ "LDRH +2", arm_ldrh, 2, 0x7766, { WORD0, WORD1, WORD2 } },
	{ "STR +0", arm_str, 0, 0, { STORED, WORD1, WORD2 } },
	{ "LDRD +0", arm_ldrd, 0, WORD0 ^ (WORD1 << 4), { WORD0, WORD1, WORD2 } },
	{ "LDRD +4", arm_ldrd, 4, WORD1 ^ (WORD2 << 4), { WORD0, WORD1, WORD2 } },
	{ "STRD +4", arm_strd, 4, 0, { WORD0, STORED, STORED } },
};

/*
 * ARMv5 rotates the word of an unaligned LDR and SWP; STR, LDM and STM ignore address bits 1:0.
 * It leaves unaligned halfword, LDRD, STRD and Thumb accesses UNPREDICTABLE; their values come from a PMB8876.
 */
static const struct access UNALIGNED_ACCESSES[] = {
	{ "LDR +1", arm_ldr, 1, 0x44776655, { WORD0, WORD1, WORD2 } },
	{ "LDR +2", arm_ldr, 2, 0x55447766, { WORD0, WORD1, WORD2 } },
	{ "LDR +3", arm_ldr, 3, 0x66554477, { WORD0, WORD1, WORD2 } },
	{ "LDM +1", arm_ldm, 1, WORD0, { WORD0, WORD1, WORD2 } },
	{ "LDM +2", arm_ldm, 2, WORD0, { WORD0, WORD1, WORD2 } },
	{ "SWP +1", arm_swp, 1, 0x44776655, { STORED, WORD1, WORD2 } },
	{ "STR +1", arm_str, 1, 0, { STORED, WORD1, WORD2 } },
	{ "STR +2", arm_str, 2, 0, { STORED, WORD1, WORD2 } },
	{ "STR +3", arm_str, 3, 0, { STORED, WORD1, WORD2 } },
	{ "STM +2", arm_stm, 2, 0, { STORED, STORED, WORD2 } },
	{ "LDRD +1", arm_ldrd, 1, WORD0 ^ (WORD1 << 4), { WORD0, WORD1, WORD2 } },
	{ "LDRD +2", arm_ldrd, 2, WORD0 ^ (WORD1 << 4), { WORD0, WORD1, WORD2 } },
	{ "STRD +2", arm_strd, 2, 0, { STORED, STORED, WORD2 } },
	{ "LDRH +1", arm_ldrh, 1, 0x5544, { WORD0, WORD1, WORD2 } },
	{ "LDRH +3", arm_ldrh, 3, 0x7766, { WORD0, WORD1, WORD2 } },
	{ "LDRSH +1", arm_ldrsh, 1, 0x5544, { WORD0, WORD1, WORD2 } },
	{ "STRH +1", arm_strh, 1, 0, { 0x7766B2A1, WORD1, WORD2 } },
	{ "STRH +3", arm_strh, 3, 0, { 0xB2A15544, WORD1, WORD2 } },
	{ "Thumb LDR +1", thumb_ldr, 1, 0x44776655, { WORD0, WORD1, WORD2 } },
	{ "Thumb LDR +2", thumb_ldr, 2, 0x55447766, { WORD0, WORD1, WORD2 } },
	{ "Thumb STR +1", thumb_str, 1, 0, { STORED, WORD1, WORD2 } },
};

static uint32_t control_read(void) {
	uint32_t control;
	__asm__ volatile("mrc p15, 0, %0, c1, c0, 0" : "=r" (control));
	return control;
}

static void control_write(uint32_t control) {
	__asm__ volatile("mcr p15, 0, %0, c1, c0, 0\n" "nop\n" "nop\n" "nop\n" : : "r" (control) : "memory");
}

static uint32_t fault_status_read(void) {
	uint32_t status;
	__asm__ volatile("mrc p15, 0, %0, c5, c0, 0" : "=r" (status));
	return status;
}

static uint32_t fault_address_read(void) {
	uint32_t address;
	__asm__ volatile("mrc p15, 0, %0, c6, c0, 0" : "=r" (address));
	return address;
}

/* Flat sections; the external RAM that holds the test data is cacheable. */
static void mmu_enable(void) {
	for (uint32_t section = 0; section < ARRAY_SIZE(translation_table); section++) {
		uint32_t cacheable = section >= 0xA00 && section < 0xC00 ? SECTION_CACHEABLE : 0;
		translation_table[section] = (section << 20) | SECTION_READ_WRITE | SECTION_DESCRIPTOR | cacheable;
	}

	__asm__ volatile(
		"mcr p15, 0, %0, c7, c10, 4\n"
		"mcr p15, 0, %0, c7, c7, 0\n"
		"mcr p15, 0, %0, c8, c7, 0\n"
		"mcr p15, 0, %1, c2, c0, 0\n"
		"mcr p15, 0, %2, c3, c0, 0\n"
		: : "r" (0), "r" (translation_table), "r" (DOMAIN0_MANAGER) : "memory");
	control_write(control_read() | CONTROL_MMU_ENABLE | CONTROL_DCACHE_ENABLE);
}

static void tlb_invalidate(void) {
	__asm__ volatile("mcr p15, 0, %0, c8, c7, 0" : : "r" (0) : "memory");
}

static bool access_faults(const struct access *access, bool is_tlb_empty) {
	memory[0] = WORD0;
	memory[1] = WORD1;
	memory[2] = WORD2;
	access_result = 0;

	bool fault = test_fault_guard();
	if (!fault) {
		if (is_tlb_empty)
			tlb_invalidate();
		access_result = access->execute((uint32_t) memory + access->offset, STORED);
	}
	test_fault_guard_end();
	return fault;
}

static void test_completed_access(const struct access *access, bool is_tlb_empty) {
	bool fault = access_faults(access, is_tlb_empty);

	printf("# %s: fault=%u result=%08X memory=%08X %08X %08X\n", access->name, fault, (unsigned int) access_result,
		(unsigned int) memory[0], (unsigned int) memory[1], (unsigned int) memory[2]);
	test_check("Access completes", !fault);
	test_eq_u32("Loaded value", access->result, access_result);
	test_eq_memory("Memory after the access", access->memory, memory, sizeof(memory));
}

static void test_alignment_fault(const struct access *access, bool is_tlb_empty) {
	static const uint32_t UNCHANGED[] = { WORD0, WORD1, WORD2 };

	control_write(control_read() | CONTROL_ALIGNMENT_CHECK);
	bool fault = access_faults(access, is_tlb_empty);
	uint32_t status = fault_status_read();
	uint32_t address = fault_address_read();
	control_write(control_read() & ~CONTROL_ALIGNMENT_CHECK);

	printf("# %s\n", access->name);
	if (!test_check("Data abort", fault))
		return;
	test_eq_u32("Fault status", FSR_STATUS_ALIGNMENT, status & FSR_STATUS_MASK);
	test_eq_u32("Fault address", (uint32_t) memory + access->offset, address);
	test_eq_memory("Memory is unchanged", UNCHANGED, memory, sizeof(memory));
}

static void test_aligned_accesses_with_check(void) {
	for (size_t i = 0; i < ARRAY_SIZE(ALIGNED_ACCESSES); i++) {
		control_write(control_read() | CONTROL_ALIGNMENT_CHECK);
		test_completed_access(&ALIGNED_ACCESSES[i], false);
		control_write(control_read() & ~CONTROL_ALIGNMENT_CHECK);
	}
}

int main(void) {
	test_start("ARM926 unaligned data accesses");
	control_write(control_read() & ~CONTROL_ALIGNMENT_CHECK);

	test_category("Alignment check off, MMU off");
	for (size_t i = 0; i < ARRAY_SIZE(ALIGNED_ACCESSES); i++)
		test_completed_access(&ALIGNED_ACCESSES[i], false);
	for (size_t i = 0; i < ARRAY_SIZE(UNALIGNED_ACCESSES); i++)
		test_completed_access(&UNALIGNED_ACCESSES[i], false);

	test_category("Alignment check on, MMU off");
	test_aligned_accesses_with_check();
	for (size_t i = 0; i < ARRAY_SIZE(UNALIGNED_ACCESSES); i++)
		test_alignment_fault(&UNALIGNED_ACCESSES[i], false);

	mmu_enable();

	test_category("Alignment check off, MMU and data cache on");
	for (size_t i = 0; i < ARRAY_SIZE(UNALIGNED_ACCESSES); i++)
		test_completed_access(&UNALIGNED_ACCESSES[i], false);

	test_category("Alignment check on, MMU and data cache on");
	test_aligned_accesses_with_check();
	for (size_t i = 0; i < ARRAY_SIZE(UNALIGNED_ACCESSES); i++)
		test_alignment_fault(&UNALIGNED_ACCESSES[i], false);

	test_category("Alignment check off, empty TLB");
	for (size_t i = 0; i < ARRAY_SIZE(UNALIGNED_ACCESSES); i++)
		test_completed_access(&UNALIGNED_ACCESSES[i], true);

	test_category("Alignment check on, empty TLB");
	for (size_t i = 0; i < ARRAY_SIZE(UNALIGNED_ACCESSES); i++)
		test_alignment_fault(&UNALIGNED_ACCESSES[i], true);

	return test_finish();
}
