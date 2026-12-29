#include <pmb887x.h>
#include <printf.h>

#include "cpu/jazelle-unit.h"
#include "test.h"

#define THUMB_SWI 0xDF00
#define STACK_POINTER 13
#define PREVIOUS_FAULT_STATUS 0x07

static const uint8_t ICONST_1[] = { 0x04 };

static void test_bx_behaviour(void) {
	static uint16_t thumb_code[2] __attribute__((aligned(4))) = { THUMB_SWI, THUMB_SWI };

	test_category("BXJ with Jazelle disabled");
	for (uint32_t valid = 0; valid < 2; valid++) {
		jazelle_configure(JAZELLE_DEFAULT & ~JAZELLE_ENABLE, JAZELLE_ARRAY_LAYOUT);
		jazelle_register_write(JAZELLE_OS_CONTROL, valid ? JAZELLE_CONFIGURATION_VALID : 0);
		jazelle_prepare(ICONST_1, sizeof(ICONST_1));
		jazelle.context.r[4] = 0x4444;
		jazelle_run();
		test_eq_u32("Branches to Rm", JAZELLE_FALLBACK, jazelle_exit());
		test_eq_u32("Bytecode address is unchanged", 0, jazelle_pc());
		test_eq_u32("r4 is unchanged", 0x4444, jazelle.context.r[4]);
		test_eq_u32("Stack is empty", 0, jazelle_stack_count());
	}

	jazelle_prepare(ICONST_1, sizeof(ICONST_1));
	jazelle.context.r[12] = (uint32_t) thumb_code | 1;
	jazelle_run();
	test_eq_u32("Bit 0 of Rm enters Thumb", CPU_STATE_THUMB, jazelle.context.cpsr & CPU_STATE_THUMB);
}

static void test_branch_registers(void) {
	test_category("Branch register of BXJ");
	jazelle_configure(JAZELLE_DEFAULT & ~JAZELLE_ENABLE, JAZELLE_ARRAY_LAYOUT);
	for (uint32_t reg = 0; reg < 15; reg++) {
		if (reg == STACK_POINTER)
			continue;
		jazelle_prepare(ICONST_1, sizeof(ICONST_1));
		uint32_t target = jazelle.context.r[12];
		jazelle.context.r[reg] = target;
		jazelle_execute(BXJ(reg));
		test_eq_u32("Branches to Rm", target, jazelle.context.r[15]);
	}
}

static void test_enabled_branch_registers(void) {
	static const uint8_t REGISTERS[] = { 0, 1, 2, 3, 4, 9, 10, 11, 12 };

	test_category("Branch register of BXJ, Jazelle enabled");
	for (size_t i = 0; i < ARRAY_SIZE(REGISTERS) * 2; i++) {
		uint32_t reg = REGISTERS[i / 2];
		bool is_valid = i % 2;

		jazelle_configure(JAZELLE_DEFAULT, JAZELLE_ARRAY_LAYOUT);
		jazelle_register_write(JAZELLE_OS_CONTROL, is_valid ? JAZELLE_CONFIGURATION_VALID : 0);
		jazelle_prepare(ICONST_1, sizeof(ICONST_1));
		jazelle.context.r[reg] = jazelle.context.r[12];
		jazelle_execute(BXJ(reg));
		test_eq_u32("Handler", is_valid ? JAZELLE_HANDLER(JAZELLE_STOP) : JAZELLE_HANDLER_INVALID_CONFIGURATION,
			jazelle_exit());
		test_eq_u32("r12 is the address of the handler", jazelle.context.r[15], jazelle.context.r[12]);
	}
}

static void test_thumb_handler(void) {
	static uint16_t thumb_code[2] __attribute__((aligned(4))) = { THUMB_SWI, THUMB_SWI };

	test_category("Handler in Thumb state");
	jazelle_configure(JAZELLE_DEFAULT, JAZELLE_ARRAY_LAYOUT);
	jazelle_prepare(ICONST_1, sizeof(ICONST_1));
	((uint32_t *) jazelle.context.r[5])[JAZELLE_STOP] = (uint32_t) thumb_code | 1;
	jazelle_run();
	test_eq_u32("Bit 0 of the handler address enters Thumb", CPU_STATE_THUMB, jazelle.context.cpsr & CPU_STATE_THUMB);
	test_eq_u32("Bytecode address", sizeof(ICONST_1), jazelle_pc());
	test_eq_u32("Pushed constant", 1, jazelle_stack_get(0));
}

static void test_invalid_configuration(void) {
	test_category("Invalid configuration");
	jazelle_configure(JAZELLE_DEFAULT, JAZELLE_ARRAY_LAYOUT);
	jazelle_register_write(JAZELLE_OS_CONTROL, 0);
	jazelle_prepare(ICONST_1, sizeof(ICONST_1));
	jazelle_run();
	test_eq_u32("Handler", JAZELLE_HANDLER_INVALID_CONFIGURATION, jazelle_exit());
	test_eq_u32("Bytecode address is unchanged", 0, jazelle_pc());
	test_eq_u32("Stack is empty", 0, jazelle_stack_count());
	test_eq_u32("The entry marks the configuration valid", JAZELLE_CONFIGURATION_VALID,
		jazelle_register_read(JAZELLE_OS_CONTROL));
	jazelle_prepare(ICONST_1, sizeof(ICONST_1));
	jazelle_run();
	test_eq_u32("The second entry runs the bytecode", JAZELLE_HANDLER(JAZELLE_STOP), jazelle_exit());
}

static void test_registers(void) {
	test_category("Registers");
	jazelle_configure(JAZELLE_DEFAULT, JAZELLE_ARRAY_LAYOUT);
	jazelle_prepare(ICONST_1, sizeof(ICONST_1));
	for (uint32_t i = 9; i < 12; i++)
		jazelle.context.r[i] = 0x9000 + i;
	jazelle.context.r[4] = 0x4444;
	jazelle_run();
	test_eq_u32("r4 is loaded from local 0", jazelle_local_initial(0), jazelle.context.r[4]);
	test_eq_u32("r7 points to the locals", (uint32_t) jazelle.locals, jazelle.context.r[7]);
	test_eq_u32("r8 points to the constant pool", (uint32_t) jazelle.pool, jazelle.context.r[8]);
	for (uint32_t i = 9; i < 12; i++)
		test_eq_u32("r9-r11 are unchanged", 0x9000 + i, jazelle.context.r[i]);
	test_eq_u32("r12 is the address of the handler", jazelle.context.r[15], jazelle.context.r[12]);
}

/* Depth 0 has one state, depths 1-4 have four each. */
static void test_stack_cache(void) {
	static const uint32_t VALUES[] = { 0x101, 0x202, 0x303, 0x404, 0x505, 0x606 };

	test_category("Stack cache states");
	jazelle_configure(JAZELLE_DEFAULT, JAZELLE_ARRAY_LAYOUT);
	for (uint32_t state = 0; state < 17; state++) {
		uint32_t cached = (state + 3) / 4;
		uint32_t top = cached ? (state - 1) & 3 : 0;

		printf("# %u cached, top in r%u\n", (unsigned int) cached, (unsigned int) top);
		jazelle_prepare(NULL, 0);
		jazelle_stack_set(VALUES, ARRAY_SIZE(VALUES), cached, top);
		jazelle_run();
		test_eq_u32("Handler", JAZELLE_HANDLER(JAZELLE_STOP), jazelle_exit());
		test_eq_u32("The opcode handler gets an empty cache", 0, jazelle.context.r[5] & 0x1F);
		test_eq_u32("Stack pointer", (uint32_t) &jazelle.stack[JAZELLE_STACK_BASE + ARRAY_SIZE(VALUES)],
			jazelle.context.r[6]);
		test_eq_memory("Flushed stack", (const uint8_t *) VALUES, (const uint8_t *) &jazelle.stack[JAZELLE_STACK_BASE],
			sizeof(VALUES));
	}
}

static void test_code_alignment(void) {
	static const uint8_t CODE[] = { 0x00, 0x00, 0x00, 0x00, 0x11, 0x12, 0x34 };

	test_category("Unaligned bytecode");
	for (uint32_t start = 0; start < 5; start++) {
		jazelle_prepare(CODE, sizeof(CODE));
		jazelle.context.r[14] += start;
		jazelle_run();
		test_eq_u32("End of the code", sizeof(CODE), jazelle_pc());
		test_eq_u32("Operand", 0x1234, jazelle_stack_get(0));
	}
}

static void test_breakpoint(void) {
	static const uint8_t BREAKPOINT[] = { 0x04, 0xFF };

	test_category("Opcode FF");
	jazelle_prepare(BREAKPOINT, sizeof(BREAKPOINT));
	__asm__ volatile("mcr p15, 0, %0, c5, c0, 1" : : "r" (PREVIOUS_FAULT_STATUS));
	jazelle_run();
	test_eq_u32("Prefetch abort", CPU_EXIT_PREFETCH_ABORT, jazelle.context.exit);
	test_eq_u32("Aborted instruction", (uint32_t) jazelle.code + 1, jazelle.context.r[15]);
	test_eq_u32("The fault status is not updated", PREVIOUS_FAULT_STATUS, jazelle.context.fault_status);
	test_eq_u32("The stack stays cached", 1, jazelle_cached_count());
	test_eq_u32("Stack top", 1, jazelle_stack_get(0));
}

static void test_condition(void) {
	static const uint32_t BXJEQ_R12 = 0x012FFF2C;

	test_category("Conditional BXJ");
	for (uint32_t is_taken = 0; is_taken < 2; is_taken++) {
		jazelle_prepare(ICONST_1, sizeof(ICONST_1));
		jazelle.context.cpsr |= is_taken ? CPU_FLAG_ZERO : 0;
		jazelle_execute(BXJEQ_R12);
		if (is_taken) {
			test_eq_u32("Condition true", JAZELLE_HANDLER(JAZELLE_STOP), jazelle_exit());
		} else {
			test_eq_u32("Condition false, the next instruction runs", cpu_execute_address() + 4, jazelle.context.r[15]);
		}
	}
}

static void test_exception_return(void) {
	static const uint32_t STACK[] = { 0x101, 0x202 };
	static const struct {
		const char *name;
		uint32_t os_control;
		uint32_t configuration;
		uint32_t handler;
		uint32_t os_control_after;
	} CASES[] = {
		{ "Valid configuration", JAZELLE_CONFIGURATION_VALID, JAZELLE_DEFAULT, JAZELLE_HANDLER(JAZELLE_STOP),
			JAZELLE_CONFIGURATION_VALID },
		{ "Invalid configuration", 0, JAZELLE_DEFAULT, JAZELLE_HANDLER_INVALID_CONFIGURATION, JAZELLE_CONFIGURATION_VALID },
		{ "Jazelle disabled", JAZELLE_CONFIGURATION_VALID, JAZELLE_DEFAULT & ~JAZELLE_ENABLE, JAZELLE_HANDLER_DISABLED,
			JAZELLE_CONFIGURATION_VALID },
		{ "Jazelle disabled, invalid configuration", 0, JAZELLE_DEFAULT & ~JAZELLE_ENABLE, JAZELLE_HANDLER_DISABLED, 0 },
	};

	for (size_t i = 0; i < ARRAY_SIZE(CASES) * 2; i++) {
		uint32_t mode = i % 2 ? CPU_MODE_USER : CPU_MODE_SYSTEM;
		size_t index = i / 2;

		test_category("Exception return to Jazelle state");
		printf("# %s, %s mode\n", CASES[index].name, i % 2 ? "User" : "System");
		jazelle_configure(CASES[index].configuration, JAZELLE_ARRAY_LAYOUT);
		jazelle_register_write(JAZELLE_OS_CONTROL, CASES[index].os_control);
		jazelle_prepare(ICONST_1, sizeof(ICONST_1));
		jazelle_stack_set(STACK, ARRAY_SIZE(STACK), 2, 2);
		jazelle.context.cpsr = mode | CPU_INTERRUPTS_MASKED | CPU_STATE_JAZELLE;
		jazelle.context.r[4] = 0x4444;
		jazelle.context.r[15] = (uint32_t) jazelle.code;
		jazelle_resume();
		test_eq_u32("Handler", CASES[index].handler, jazelle_exit());
		test_eq_u32("The handler runs in ARM state", mode | CPU_INTERRUPTS_MASKED, jazelle.context.cpsr);
		test_eq_u32("OS control", CASES[index].os_control_after, jazelle_register_read(JAZELLE_OS_CONTROL));
		if (CASES[index].handler != JAZELLE_HANDLER(JAZELLE_STOP)) {
			test_eq_u32("LR is the bytecode address", 0, jazelle_pc());
			test_eq_u32("The stack stays cached", 2, jazelle_cached_count());
			test_eq_u32("r4 is not loaded", 0x4444, jazelle.context.r[4]);
			jazelle_configure(JAZELLE_DEFAULT, JAZELLE_ARRAY_LAYOUT);
			jazelle_run();
			test_eq_u32("The handler restores the configuration and enters again", JAZELLE_HANDLER(JAZELLE_STOP),
				jazelle_exit());
			test_eq_u32("Stack words", 3, jazelle_stack_count());
		}
	}

	test_category("Exception return with J and T");
	jazelle_configure(JAZELLE_DEFAULT, JAZELLE_ARRAY_LAYOUT);
	jazelle_prepare(ICONST_1, sizeof(ICONST_1));
	jazelle.context.cpsr |= CPU_STATE_JAZELLE | CPU_STATE_THUMB;
	jazelle.context.r[15] = (uint32_t) jazelle.code;
	jazelle_resume();
	test_eq_u32("Undefined instruction", CPU_EXIT_UNDEFINED, jazelle.context.exit);
	test_eq_u32("Both bits are saved", CPU_STATE_JAZELLE | CPU_STATE_THUMB,
		jazelle.context.cpsr & (CPU_STATE_JAZELLE | CPU_STATE_THUMB));
}

__attribute__((naked, aligned(32))) static void banked_entry(void) {
	__asm__ volatile("mov lr, r9\n.word 0xE12FFF2C\n");
}

/* SWI from Supervisor mode replaces the banked LR, so the handler keeps it in r11. */
__attribute__((naked, aligned(32))) static void banked_stop_handler(void) {
	__asm__ volatile("mov r11, lr\nswi #0\n");
}

static void test_privileged_modes(void) {
	static const uint32_t MODES[] = { CPU_MODE_SUPERVISOR, CPU_MODE_IRQ, CPU_MODE_ABORT, CPU_MODE_UNDEFINED };

	test_category("BXJ in privileged modes");
	jazelle_configure(JAZELLE_DEFAULT, JAZELLE_ARRAY_LAYOUT);
	for (size_t i = 0; i < ARRAY_SIZE(MODES); i++) {
		uint32_t cpsr = MODES[i] | CPU_INTERRUPTS_MASKED;

		jazelle_prepare(ICONST_1, sizeof(ICONST_1));
		((uint32_t *) jazelle.context.r[5])[JAZELLE_STOP] = (uint32_t) banked_stop_handler;
		jazelle.context.r[9] = (uint32_t) jazelle.code;
		jazelle.context.r[15] = (uint32_t) banked_entry;
		jazelle.context.cpsr = cpsr;
		jazelle_resume();
		test_eq_u32("The bytecode runs", (uint32_t) banked_stop_handler + 4, jazelle.context.r[15]);
		test_eq_u32("The mode is kept", cpsr, jazelle.context.cpsr);
		test_eq_u32("The banked LR is the bytecode address", (uint32_t) jazelle.code + 1, jazelle.context.r[11]);
		test_eq_u32("Pushed constant", 1, jazelle_stack_get(0));
	}
}

__attribute__((naked, aligned(32))) static void load_return(void) {
	__asm__ volatile("msr spsr_cxsf, r9\nldm r10, {pc}^\n");
}

__attribute__((naked, aligned(32))) static void subtract_return(void) {
	__asm__ volatile("msr spsr_cxsf, r9\nldr lr, [r10]\nadd lr, lr, #4\nsubs pc, lr, #4\n");
}

static void test_return_instructions(void) {
	static const uint8_t CODE[] = { 0x00, 0x04, 0x05 };
	static const struct {
		const char *name;
		void (*run)(void);
	} RETURNS[] = {
		{ "LDM with PC and ^", load_return },
		{ "SUBS PC, LR, #4", subtract_return },
	};

	jazelle_configure(JAZELLE_DEFAULT, JAZELLE_ARRAY_LAYOUT);
	for (size_t i = 0; i < ARRAY_SIZE(RETURNS); i++) {
		test_category(RETURNS[i].name);
		for (uint32_t start = 0; start < 2; start++) {
			uint32_t address = (uint32_t) &jazelle.code[start];

			jazelle_prepare(CODE, sizeof(CODE));
			jazelle.context.r[9] = CPU_MODE_USER | CPU_STATE_JAZELLE;
			jazelle.context.r[10] = (uint32_t) &address;
			jazelle.context.r[15] = (uint32_t) RETURNS[i].run;
			jazelle.context.cpsr = CPU_MODE_SUPERVISOR | CPU_INTERRUPTS_MASKED;
			jazelle_resume();
			test_eq_u32("The bytecode runs", JAZELLE_HANDLER(JAZELLE_STOP), jazelle_exit());
			test_eq_u32("Mode", CPU_MODE_USER, jazelle.context.cpsr);
			test_eq_u32("Bytecode address", sizeof(CODE), jazelle_pc());
			test_eq_u32("Stack words", 2, jazelle_stack_count());
		}
	}
}

int main(void) {
	test_start("Jazelle entry and exit");
	test_bx_behaviour();
	test_branch_registers();
	test_enabled_branch_registers();
	test_thumb_handler();
	test_invalid_configuration();
	test_registers();
	test_stack_cache();
	test_code_alignment();
	test_breakpoint();
	test_condition();
	test_exception_return();
	test_privileged_modes();
	test_return_instructions();
	return test_finish();
}
