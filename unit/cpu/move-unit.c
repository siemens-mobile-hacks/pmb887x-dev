#include "cpu/move-unit.h"

#include <pmb887x.h>

static uint32_t move_transfer(uint32_t instruction, uint32_t value) {
	struct cpu_context context;

	move_context_reset(&context);
	context.r[0] = value;
	cpu_execute(&context, instruction);
	return context.r[0];
}

void move_context_reset(struct cpu_context *context) {
	*context = (struct cpu_context) { .cpsr = CPU_MODE_SYSTEM | CPU_INTERRUPTS_MASKED };
}

void move_register_write(uint32_t reg, uint32_t value) {
	move_transfer(UMCR(reg), value);
}

uint32_t move_register_read(uint32_t reg) {
	return move_transfer(UMRC(reg), 0);
}

void move_buffer_write(uint32_t word, uint32_t value) {
	move_transfer(UMBBR(word), value);
}

uint32_t move_buffer_read(uint32_t word) {
	return move_transfer(UMRBB(word), 0);
}

void move_reset(void) {
	move_register_write(MOVE_CONFIGURATION, 0);
	move_register_write(MOVE_BYTE_OFFSET, 0);
	move_register_write(MOVE_LINE_INDEX, 0);
	move_register_write(MOVE_ACCUMULATOR, 0);
	for (uint32_t word = 0; word < 16; word++)
		move_buffer_write(word, 0);
}
