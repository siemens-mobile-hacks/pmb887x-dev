#pragma once

#include <stdint.h>

enum cpu_exit {
	CPU_EXIT_UNDEFINED = 1,
	CPU_EXIT_SWI,
	CPU_EXIT_PREFETCH_ABORT,
	CPU_EXIT_DATA_ABORT,
	CPU_EXIT_IRQ,
	CPU_EXIT_FIQ,
};

/*
 * Registers before and after one guest run.
 * cpu_execute() sets sp to the context, cpu_resume() loads it from r[13].
 */
struct cpu_context {
	uint32_t r[16];
	uint32_t cpsr;
	uint32_t exit;
	uint32_t fault_status;
	uint32_t fault_address;
	uint32_t caller_sp;
	uint32_t caller_cpsr;
	uint32_t supervisor_sp;
};

#define CPU_MODE_USER 0x10
#define CPU_MODE_IRQ 0x12
#define CPU_MODE_SUPERVISOR 0x13
#define CPU_MODE_ABORT 0x17
#define CPU_MODE_UNDEFINED 0x1B
#define CPU_MODE_SYSTEM 0x1F
#define CPU_INTERRUPTS_MASKED 0xC0
#define CPU_IRQ_MASKED 0x80
#define CPU_FIQ_MASKED 0x40
#define CPU_STATE_THUMB (1U << 5)
#define CPU_STATE_JAZELLE (1U << 24)
#define CPU_FLAG_CARRY (1U << 29)
#define CPU_FLAG_ZERO (1U << 30)

/*
 * Runs one ARM instruction with the registers and CPSR of the context.
 * An instruction that completes exits through SWI 0; r[15] is the address of the instruction that raised the exit.
 */
void cpu_execute(struct cpu_context *context, uint32_t instruction);

/* Continues an interrupted run at r[15] in the state of the CPSR. */
void cpu_resume(struct cpu_context *context);

/* Cleans the data cache line and invalidates the instruction cache line. */
void cpu_code_line_synchronize(const volatile void *address);
uint32_t cpu_execute_address(void);
uint32_t cpu_exit_swi_number(const struct cpu_context *context);
