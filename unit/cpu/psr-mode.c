#include <pmb887x.h>
#include <printf.h>

#include "test.h"

#define PSR_MODE_M4 BIT(4)
#define PSR_CONTROL_MASK 0xFF
#define PSR_IRQ_FIQ_MASKED 0xC0

struct mode {
	const char *name;
	uint32_t bits;
};

struct mode_state {
	uint32_t cpsr;
	uint32_t sp;
};

/* User mode is left out: it cannot return to a privileged mode by writing the CPSR. */
static const struct mode MODES[] = {
	{ "FIQ", 0x11 },
	{ "IRQ", 0x12 },
	{ "SVC", 0x13 },
	{ "ABT", 0x17 },
	{ "UND", 0x1B },
	{ "SYS", 0x1F },
};

static __attribute__((naked)) void mode_enter_by_msr(uint32_t, struct mode_state *) {
	__asm__(
		"mrs r2, cpsr\n\t"
		"msr cpsr_c, r0\n\t"
		"mrs r3, cpsr\n\t"
		"str r3, [r1]\n\t"
		"str sp, [r1, #4]\n\t"
		"msr cpsr_c, r2\n\t"
		"bx lr");
}

static __attribute__((naked)) void mode_enter_by_exception_return(uint32_t, struct mode_state *) {
	__asm__(
		"mrs r2, cpsr\n\t"
		"msr cpsr_c, #0xD3\n\t"
		"msr spsr_cxsf, r0\n\t"
		"adr lr, 1f\n\t"
		"movs pc, lr\n\t"
		"1:\n\t"
		"mrs r3, cpsr\n\t"
		"str r3, [r1]\n\t"
		"str sp, [r1, #4]\n\t"
		"msr cpsr_c, r2\n\t"
		"bx lr");
}

static void test_modes(void (*enter)(uint32_t cpsr, struct mode_state *state)) {
	for (size_t i = 0; i < ARRAY_SIZE(MODES); i++) {
		uint32_t control = MODES[i].bits | PSR_IRQ_FIQ_MASKED;
		struct mode_state expected;
		struct mode_state actual;

		enter(control, &expected);
		enter(control & ~PSR_MODE_M4, &actual);

		printf("# %s: CPSR=%08X SP=%08X, with M4 clear CPSR=%08X SP=%08X\n", MODES[i].name,
			(unsigned int) expected.cpsr, (unsigned int) expected.sp, (unsigned int) actual.cpsr, (unsigned int) actual.sp);
		test_eq_u32("CPSR control bits with M4 set", control, expected.cpsr & PSR_CONTROL_MASK);
		test_eq_u32("CPSR control bits with M4 clear", control, actual.cpsr & PSR_CONTROL_MASK);
		test_eq_u32("Stack pointer bank with M4 clear", expected.sp, actual.sp);
	}
}

int main(void) {
	test_start("ARM926 mode changes with CPSR.M4 clear");

	test_category("MSR to CPSR");
	test_modes(mode_enter_by_msr);

	test_category("Exception return from SPSR");
	test_modes(mode_enter_by_exception_return);

	return test_finish();
}
