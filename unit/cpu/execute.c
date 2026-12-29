#include "cpu/execute.h"

#include <stddef.h>

#define VECTOR_ADDRESSES ((volatile uint32_t *) 0x20)
#define VECTORS_COUNT 8

extern volatile uint32_t cpu_execute_slot[];
void cpu_exit_undefined(void);
void cpu_exit_swi(void);
void cpu_exit_prefetch_abort(void);
void cpu_exit_data_abort(void);
void cpu_exit_irq(void);
void cpu_exit_fiq(void);
void cpu_context_enter(struct cpu_context *context);

void cpu_code_line_synchronize(const volatile void *address) {
	__asm__ volatile(
		"mcr p15, 0, %0, c7, c10, 1\n"
		"mcr p15, 0, %1, c7, c10, 4\n"
		"mcr p15, 0, %0, c7, c5, 1\n"
		: : "r" (address), "r" (0) : "memory");
}

uint32_t cpu_execute_address(void) {
	return (uint32_t) cpu_execute_slot;
}

uint32_t cpu_exit_swi_number(const struct cpu_context *context) {
	return *(const volatile uint32_t *) context->r[15] & 0xFFFFFF;
}

void cpu_resume(struct cpu_context *context) {
	static void (*const HANDLERS[VECTORS_COUNT])(void) = {
		NULL, cpu_exit_undefined, cpu_exit_swi, cpu_exit_prefetch_abort, cpu_exit_data_abort,
		NULL, cpu_exit_irq, cpu_exit_fiq,
	};
	uint32_t vectors[VECTORS_COUNT];

	for (size_t i = 0; i < VECTORS_COUNT; i++) {
		vectors[i] = VECTOR_ADDRESSES[i];
		if (HANDLERS[i])
			VECTOR_ADDRESSES[i] = (uint32_t) HANDLERS[i];
	}
	cpu_context_enter(context);
	for (size_t i = 0; i < VECTORS_COUNT; i++)
		VECTOR_ADDRESSES[i] = vectors[i];
}

void cpu_execute(struct cpu_context *context, uint32_t instruction) {
	cpu_execute_slot[0] = instruction;
	cpu_code_line_synchronize(cpu_execute_slot);
	context->r[13] = (uint32_t) context;
	context->r[15] = cpu_execute_address();
	cpu_resume(context);
}
