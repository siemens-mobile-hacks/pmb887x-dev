#include <pmb887x.h>

#include "cpu/jazelle-unit.h"
#include "cpu/mmu.h"
#include "test.h"

#define BIPUSH 0x10
#define ICONST_1 0x04
#define ICONST_5 0x08

/* Runs the code as it is in the caches, without the maintenance of jazelle_run(). */
static uint32_t run_again(void) {
	jazelle.context.r[12] = jazelle.context.r[15];
	jazelle.context.r[14] = (uint32_t) jazelle.code;
	jazelle_stack_set(NULL, 0, 0, 0);
	jazelle_run_cached();
	return jazelle_stack_get(0);
}

int main(void) {
	static const uint8_t CODE[] = { ICONST_1 };
	volatile uint8_t *code = jazelle.code;

	test_start("Jazelle code changes");
	jazelle_configure(JAZELLE_DEFAULT, JAZELLE_ARRAY_LAYOUT);
	for (uint32_t is_dcache_enabled = 0; is_dcache_enabled < 2; is_dcache_enabled++) {
		test_category(is_dcache_enabled ? "Data cache enabled" : "Data cache disabled");
		cpu_mmu_enable(is_dcache_enabled);
		jazelle_prepare(CODE, sizeof(CODE));
		jazelle_run();
		test_eq_u32("Original opcode", 1, jazelle_stack_get(0));
		code[0] = ICONST_5;
		cpu_code_line_synchronize(jazelle.code);
		test_eq_u32("New opcode after cache maintenance", 5, run_again());

		code[0] = BIPUSH;
		code[1] = 0x55;
		cpu_code_line_synchronize(jazelle.code);
		test_eq_u32("New opcode with an operand", 0x55, run_again());
		test_eq_u32("Code size", 2, jazelle_pc());
	}
	return test_finish();
}
