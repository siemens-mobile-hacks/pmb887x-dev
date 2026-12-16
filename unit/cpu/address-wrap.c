#include <pmb887x.h>

#include "test.h"

#define ITCM_BASE 0xFFFE0000
#define ITCM_REGION_SIZE_8K (4 << 2)
#define ITCM_REGION_ENABLE BIT(0)

#define SECTION_DESCRIPTOR (BIT(4) | BIT(1))
#define SECTION_READ_WRITE (3 << 10)
#define DOMAIN0_MANAGER 3
#define CONTROL_MMU_ENABLE BIT(0)

#define CODE_WORDS 16
#define ARGUMENT 0x100
#define RESULT 0x111

#define ARM_PUSH_LR 0xE52DE004		/* push {lr} */
#define ARM_BL 0xEB000000			/* bl <offset> */
#define ARM_ADD_R0_1 0xE2800001		/* add r0, r0, #0x01 */
#define ARM_ADD_R0_10 0xE2800010	/* add r0, r0, #0x10 */
#define ARM_POP_PC 0xE49DF004		/* pop {pc} */
#define ARM_BX_LR 0xE12FFF1E		/* bx lr */

#define THUMB_PUSH_LR 0xB500		/* push {lr} */
#define THUMB_BL_PREFIX 0xF000		/* bl <offset>, first half */
#define THUMB_BL_SUFFIX 0xF800		/* bl <offset>, second half */
#define THUMB_ADDS_R0_1 0x3001		/* adds r0, #0x01 */
#define THUMB_ADDS_R0_10 0x3010		/* adds r0, #0x10 */
#define THUMB_POP_PC 0xBD00			/* pop {pc} */
#define THUMB_BX_LR 0x4770			/* bx lr */

static __SRAM_NOINIT uint32_t sram_code[CODE_WORDS];
static uint32_t translation_table[4096] __attribute__((aligned(16384)));

static void write_itcm(uint32_t value) {
	__asm__ volatile("mcr p15, 0, %0, c9, c1, 1" : : "r" (value) : "memory");
}

static void sync_code(void) {
	uint32_t value = 0;
	__asm__ volatile("mcr p15, 0, %0, c7, c10, 4" : : "r" (value) : "memory");
	__asm__ volatile("mcr p15, 0, %0, c7, c5, 0" : : "r" (value) : "memory");
}

static void mmu_enable(void) {
	for (uint32_t section = 0; section < ARRAY_SIZE(translation_table); section++)
		translation_table[section] = (section << 20) | SECTION_READ_WRITE | SECTION_DESCRIPTOR;

	__asm__ volatile(
		"mcr p15, 0, %0, c7, c10, 4\n"
		"mcr p15, 0, %0, c8, c7, 0\n"
		"mcr p15, 0, %1, c2, c0, 0\n"
		"mcr p15, 0, %2, c3, c0, 0\n"
		: : "r" (0), "r" (translation_table), "r" (DOMAIN0_MANAGER) : "memory");

	uint32_t control;
	__asm__ volatile("mrc p15, 0, %0, c1, c0, 0" : "=r" (control));
	control |= CONTROL_MMU_ENABLE;
	__asm__ volatile("mcr p15, 0, %0, c1, c0, 0\n" "nop\n" "nop\n" : : "r" (control) : "memory");
}

static uint32_t call_arm(uint32_t caller, uint32_t callee) {
	MMIO32(callee) = ARM_ADD_R0_10;
	MMIO32(callee + 4) = ARM_BX_LR;

	uint32_t offset = callee - (caller + 4 + 8);
	MMIO32(caller) = ARM_PUSH_LR;
	MMIO32(caller + 4) = ARM_BL | ((offset >> 2) & 0xFFFFFF);
	MMIO32(caller + 8) = ARM_ADD_R0_1;
	MMIO32(caller + 12) = ARM_POP_PC;
	sync_code();

	return ((uint32_t (*)(uint32_t)) caller)(ARGUMENT);
}

static uint32_t call_thumb(uint32_t caller, uint32_t callee) {
	MMIO16(callee) = THUMB_ADDS_R0_10;
	MMIO16(callee + 2) = THUMB_BX_LR;

	uint32_t offset = callee - (caller + 2 + 4);
	MMIO16(caller) = THUMB_PUSH_LR;
	MMIO16(caller + 2) = THUMB_BL_PREFIX | ((offset >> 12) & 0x7FF);
	MMIO16(caller + 4) = THUMB_BL_SUFFIX | ((offset >> 1) & 0x7FF);
	MMIO16(caller + 6) = THUMB_ADDS_R0_1;
	MMIO16(caller + 8) = THUMB_POP_PC;
	sync_code();

	return ((uint32_t (*)(uint32_t)) (caller | 1))(ARGUMENT);
}

int main(void) {
	test_start("Calls across the end of the address space");

	uint32_t sram = (uint32_t) sram_code;
	write_itcm(ITCM_BASE | ITCM_REGION_SIZE_8K | ITCM_REGION_ENABLE);
	mmu_enable();

	test_eq_u32("ARM call from low to high addresses", RESULT, call_arm(sram, ITCM_BASE));
	test_eq_u32("ARM call from high to low addresses", RESULT, call_arm(ITCM_BASE, sram));
	test_eq_u32("Thumb call from low to high addresses", RESULT, call_thumb(sram, ITCM_BASE));
	test_eq_u32("Thumb call from high to low addresses", RESULT, call_thumb(ITCM_BASE, sram));

	return test_finish();
}
