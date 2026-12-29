#include "cpu/jazelle-unit.h"

#include <string.h>
#include <pmb887x.h>

#define HANDLERS_COUNT 272
#define SWI_ALWAYS 0xEF000000
#define EXCEPTION_EXIT 0x10000

struct jazelle_machine jazelle;

static uint32_t handlers[HANDLERS_COUNT] __attribute__((aligned(4096)));
static uint32_t traps[HANDLERS_COUNT + 1];

static uint32_t cp14_execute(uint32_t instruction, uint32_t value) {
	struct cpu_context context = { .cpsr = CPU_MODE_SYSTEM | CPU_INTERRUPTS_MASKED };

	context.r[0] = value;
	cpu_execute(&context, instruction);
	return context.r[0];
}

static void caches_synchronize(void) {
	__asm__ volatile(
		"1: mrc p15, 0, r15, c7, c10, 3\n"
		"bne 1b\n"
		"mcr p15, 0, %0, c7, c10, 4\n"
		"mcr p15, 0, %0, c7, c5, 0\n"
		: : "r" (0) : "memory", "cc");
}

void jazelle_register_write(uint32_t reg, uint32_t value) {
	cp14_execute(JAZELLE_REGISTER_WRITE(reg), value);
}

uint32_t jazelle_register_read(uint32_t reg) {
	return cp14_execute(JAZELLE_REGISTER_READ(reg), 0);
}

void jazelle_configure(uint32_t configuration, uint32_t parameters) {
	jazelle_register_write(JAZELLE_ID, 0);
	jazelle_register_write(JAZELLE_OS_CONTROL, JAZELLE_CONFIGURATION_VALID);
	jazelle_register_write(JAZELLE_MAIN_CONFIGURATION, configuration);
	jazelle_register_write(JAZELLE_ARRAY_PARAMETERS, parameters);
}

void jazelle_opcode_configure(uint32_t opcode, enum jazelle_operation operation) {
	jazelle_register_write(JAZELLE_OPCODE_TABLE, (opcode & 0x3F) << 10 | operation);
}

uint32_t jazelle_local_initial(uint32_t index) {
	return 0x00010CA0 + index;
}

/* Every byte of the four objects is different from its neighbours. */
uint32_t jazelle_object_initial(uint32_t object, uint32_t index) {
	if (index == 1)
		return JAZELLE_ARRAY_LENGTH;
	return 0x81726354U + 0x01010101U * (object * JAZELLE_OBJECT_WORDS + index);
}

void jazelle_prepare(const uint8_t *code, size_t size) {
	memset(jazelle.code, JAZELLE_STOP, sizeof(jazelle.code));
	memcpy(jazelle.code, code, size);
	for (uint32_t i = 0; i < JAZELLE_WORDS; i++) {
		jazelle.stack[i] = 0x5AC00000 + i;
		jazelle.locals[i] = jazelle_local_initial(i);
		jazelle.pool[i] = 0xC0000 + i;
	}
	for (uint32_t object = 0; object < JAZELLE_OBJECTS; object++)
		for (uint32_t i = 0; i < JAZELLE_OBJECT_WORDS; i++)
			jazelle.objects[object][i] = jazelle_object_initial(object, i);
	for (uint32_t i = 0; i < HANDLERS_COUNT; i++) {
		traps[i] = SWI_ALWAYS | (i * 4);
		handlers[i] = (uint32_t) &traps[i];
	}
	traps[HANDLERS_COUNT] = SWI_ALWAYS | JAZELLE_FALLBACK;

	jazelle.context = (struct cpu_context) { .cpsr = CPU_MODE_SYSTEM | CPU_INTERRUPTS_MASKED };
	jazelle.context.r[4] = jazelle.locals[0];
	jazelle.context.r[7] = (uint32_t) jazelle.locals;
	jazelle.context.r[8] = (uint32_t) jazelle.pool;
	jazelle.context.r[12] = (uint32_t) &traps[HANDLERS_COUNT];
	jazelle.context.r[14] = (uint32_t) jazelle.code;
	jazelle_stack_set(NULL, 0, 0, 0);
}

void jazelle_stack_set(const uint32_t *values, uint32_t count, uint32_t cached, uint32_t top) {
	uint32_t in_memory = count - cached;

	for (uint32_t i = 0; i < in_memory; i++)
		jazelle.stack[JAZELLE_STACK_BASE + i] = values[i];
	for (uint32_t i = 0; i < 4; i++)
		jazelle.context.r[i] = 0xDEAD0000 + i;
	for (uint32_t i = 0; i < cached; i++)
		jazelle.context.r[(top + 1 - cached + i) & 3] = values[in_memory + i];
	jazelle.context.r[5] = (uint32_t) handlers | cached << 2 | top;
	jazelle.context.r[6] = (uint32_t) &jazelle.stack[JAZELLE_STACK_BASE + in_memory];
}

void jazelle_run_cached(void) {
	cpu_execute(&jazelle.context, BXJ(12));
}

void jazelle_execute(uint32_t instruction) {
	caches_synchronize();
	cpu_execute(&jazelle.context, instruction);
}

void jazelle_run(void) {
	jazelle_execute(BXJ(12));
}

void jazelle_resume(void) {
	caches_synchronize();
	cpu_resume(&jazelle.context);
}

uint32_t jazelle_exit(void) {
	if (jazelle.context.exit != CPU_EXIT_SWI)
		return EXCEPTION_EXIT + jazelle.context.exit;
	return cpu_exit_swi_number(&jazelle.context);
}

uint32_t jazelle_pc(void) {
	return jazelle.context.r[14] - (uint32_t) jazelle.code;
}

uint32_t jazelle_cached_count(void) {
	return (jazelle.context.r[5] >> 2) & 7;
}

static uint32_t stack_memory_count(void) {
	return (jazelle.context.r[6] - (uint32_t) &jazelle.stack[JAZELLE_STACK_BASE]) / 4;
}

uint32_t jazelle_stack_count(void) {
	return stack_memory_count() + jazelle_cached_count();
}

uint32_t jazelle_stack_get(uint32_t index) {
	uint32_t in_memory = stack_memory_count();
	uint32_t top = jazelle.context.r[5] & 3;

	if (index < in_memory)
		return jazelle.stack[JAZELLE_STACK_BASE + index];
	return jazelle.context.r[(top + 1 - jazelle_cached_count() + index - in_memory) & 3];
}
