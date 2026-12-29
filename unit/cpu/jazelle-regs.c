#include <pmb887x.h>
#include <printf.h>

#include "cpu/jazelle-unit.h"
#include "test.h"

#define JAZELLE_ID_VALUE 0x64100004
#define UNCHANGED 0x3FFFF
#define FIRST_ABSENT_REGISTER 5

static uint32_t user_execute(uint32_t instruction, uint32_t *r0) {
	struct cpu_context context = { .cpsr = CPU_MODE_USER | CPU_INTERRUPTS_MASKED };

	context.r[0] = *r0;
	cpu_execute(&context, instruction);
	*r0 = context.r[0];
	return context.exit;
}

static void test_privileged_access(void) {
	test_category("System mode");
	test_id_u32("Jazelle ID", JAZELLE_ID_VALUE, jazelle_register_read(JAZELLE_ID));
	jazelle_configure(JAZELLE_DEFAULT, JAZELLE_ARRAY_LAYOUT);
	test_eq_u32("ID after a write", JAZELLE_ID_VALUE, jazelle_register_read(JAZELLE_ID));
	test_eq_u32("OS control", JAZELLE_CONFIGURATION_VALID, jazelle_register_read(JAZELLE_OS_CONTROL));
	test_eq_u32("Main configuration", JAZELLE_DEFAULT, jazelle_register_read(JAZELLE_MAIN_CONFIGURATION));
	test_eq_u32("Array parameters", JAZELLE_ARRAY_LAYOUT, jazelle_register_read(JAZELLE_ARRAY_PARAMETERS));
	jazelle_register_write(JAZELLE_ID, 0);
	test_eq_u32("A write to the ID keeps OS control", JAZELLE_CONFIGURATION_VALID,
		jazelle_register_read(JAZELLE_OS_CONTROL));
	test_eq_u32("A write to the ID keeps the configuration", JAZELLE_DEFAULT,
		jazelle_register_read(JAZELLE_MAIN_CONFIGURATION));
	for (uint32_t reg = FIRST_ABSENT_REGISTER; reg < 16; reg++)
		test_eq_u32("Absent register reads zero", 0, jazelle_register_read(reg));
}

static void test_user_access(void) {
	/* Exits with the user disable bit clear. */
	static const struct {
		const char *name;
		uint32_t read_exit;
		uint32_t write_exit;
	} REGISTERS[] = {
		{ "ID", CPU_EXIT_SWI, CPU_EXIT_SWI },
		{ "OS control", CPU_EXIT_UNDEFINED, CPU_EXIT_UNDEFINED },
		{ "Main configuration", CPU_EXIT_UNDEFINED, CPU_EXIT_SWI },
		{ "Array parameters", CPU_EXIT_UNDEFINED, CPU_EXIT_SWI },
		{ "Opcode table", CPU_EXIT_UNDEFINED, CPU_EXIT_SWI },
		{ "Absent register 5", CPU_EXIT_SWI, CPU_EXIT_SWI },
	};

	for (uint32_t disable = 0; disable < 2; disable++) {
		test_category(disable ? "User mode, access disabled" : "User mode, access enabled");
		for (uint32_t reg = 0; reg < ARRAY_SIZE(REGISTERS); reg++) {
			bool is_disabled = disable && reg < FIRST_ABSENT_REGISTER;
			uint32_t value = UNCHANGED;

			printf("# %s\n", REGISTERS[reg].name);
			jazelle_configure(JAZELLE_DEFAULT, JAZELLE_ARRAY_LAYOUT);
			jazelle_register_write(JAZELLE_OS_CONTROL, JAZELLE_CONFIGURATION_VALID | disable);
			uint32_t expected = is_disabled ? CPU_EXIT_UNDEFINED : REGISTERS[reg].read_exit;
			test_eq_u32("Read exit", expected, user_execute(JAZELLE_REGISTER_READ(reg), &value));
			if (expected == CPU_EXIT_UNDEFINED)
				test_eq_u32("An undefined read keeps Rd", UNCHANGED, value);
			value = JAZELLE_ARRAY_LAYOUT;
			expected = is_disabled ? CPU_EXIT_UNDEFINED : REGISTERS[reg].write_exit;
			test_eq_u32("Write exit", expected, user_execute(JAZELLE_REGISTER_WRITE(reg), &value));
		}

		static const uint8_t ICONST_1[] = { 0x04 };
		jazelle_configure(JAZELLE_DEFAULT, JAZELLE_ARRAY_LAYOUT);
		jazelle_register_write(JAZELLE_OS_CONTROL, JAZELLE_CONFIGURATION_VALID | disable);
		jazelle_prepare(ICONST_1, sizeof(ICONST_1));
		jazelle.context.cpsr = CPU_MODE_USER | CPU_INTERRUPTS_MASKED;
		jazelle_run();
		test_eq_u32("Bytecode runs in User mode", JAZELLE_HANDLER(JAZELLE_STOP), jazelle_exit());
		test_eq_u32("Exit mode", CPU_MODE_USER | CPU_INTERRUPTS_MASKED, jazelle.context.cpsr);
		test_eq_u32("Pushed constant", 1, jazelle_stack_get(0));
	}
}

int main(void) {
	test_start("Jazelle registers");
	test_privileged_access();
	test_user_access();
	return test_finish();
}
