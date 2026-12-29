#include <pmb887x.h>
#include <printf.h>

#include "cpu/interrupt-timer.h"
#include "cpu/mmu.h"
#include "cpu/move-unit.h"
#include "test.h"

#define WRITEBACK_8 0xECF08802
#define ACCUMULATED 0x100
#define FILL 0x01010101
#define KEPT 0x5A5A5A5A
#define INTERRUPT_RUNS 400
#define MAXIMUM_DELAY_TICKS 1000
#define SWEEP_TICKS 40

static uint32_t memory[CPU_PAGE_SIZE / 4] __attribute__((aligned(CPU_PAGE_SIZE)));

static const struct fault_case {
	const char *name;
	uint32_t is_sad;
	uint32_t byte_offset;
	uint32_t mapped_words;
	bool is_aborted;
	uint32_t buffer_word0;
	uint32_t buffer_word1;
} CASES[] = {
	{ "UBBLD, no word mapped", 0, 0, 0, true, 0, KEPT },
	{ "UBBLD, one word mapped", 0, 0, 1, true, FILL, FILL },
	{ "UBBLD, two words mapped", 0, 0, 2, false, FILL, FILL },
	{ "UBBLD ignores CR_BYO", 0, 1, 2, false, FILL, FILL },
	{ "USALD, no word mapped", 1, 0, 0, true, 0, 0 },
	{ "USALD, one word mapped", 1, 0, 1, true, 0, 0 },
	{ "USALD, two words mapped", 1, 0, 2, false, 0, 0 },
	{ "USALD with byte offset, no word mapped", 1, 1, 0, true, 0, 0 },
	{ "USALD with byte offset, one word mapped", 1, 1, 1, true, 0, 0 },
	{ "USALD with byte offset, two words mapped", 1, 1, 2, true, 0, 0 },
	{ "USALD with byte offset, three words mapped", 1, 1, 3, false, 0, 0 },
};

static void test_page_end(const struct fault_case *test) {
	struct cpu_context context;
	uint32_t base = CPU_PAGE_WINDOW + CPU_PAGE_SIZE - test->mapped_words * 4;

	test_category(test->name);
	move_reset();
	move_register_write(MOVE_CONFIGURATION, MOVE_INDEX_INCREMENT);
	move_register_write(MOVE_BYTE_OFFSET, test->byte_offset);
	move_register_write(MOVE_LINE_INDEX, 2);
	move_register_write(MOVE_ACCUMULATOR, ACCUMULATED);
	if (!test->is_sad)
		move_buffer_write(5, KEPT);
	move_context_reset(&context);
	context.r[0] = base;
	cpu_execute(&context, WRITEBACK_8 | test->is_sad << 12);

	test_eq_u32("Exit", test->is_aborted ? CPU_EXIT_DATA_ABORT : CPU_EXIT_SWI, context.exit);
	test_eq_u32("Base", test->is_aborted ? base : base + 8, context.r[0]);
	if (test->is_aborted) {
		test_eq_u32("Aborted instruction", cpu_execute_address(), context.r[15]);
		test_eq_u32("Fault status", CPU_FAULT_PAGE_TRANSLATION, context.fault_status);
		test_eq_u32("Fault address", CPU_PAGE_WINDOW + CPU_PAGE_SIZE, context.fault_address);
	}
	test_eq_u32("CR_IDX", test->is_aborted ? 2 : 3, move_register_read(MOVE_LINE_INDEX));
	test_eq_u32("CR_ACC", ACCUMULATED + (test->is_sad && !test->is_aborted ? 8 : 0),
		move_register_read(MOVE_ACCUMULATOR));
	bool is_word0_defined = test->is_sad || test->mapped_words;
	if (is_word0_defined)
		test_eq_u32("Block buffer word 0", test->buffer_word0, move_buffer_read(4));
	test_eq_u32("Block buffer word 1", test->buffer_word1, move_buffer_read(5));
}

static void interrupted_usald(struct cpu_context *context, uint32_t ticks) {
	move_reset();
	move_register_write(MOVE_CONFIGURATION, MOVE_INDEX_INCREMENT);
	move_register_write(MOVE_BYTE_OFFSET, 1);
	move_context_reset(context);
	context->r[0] = (uint32_t) memory;
	context->cpsr &= ~CPU_IRQ_MASKED;
	interrupt_timer_start(ticks);
	cpu_execute(context, WRITEBACK_8 | 1 << 12);
	interrupt_timer_stop();
	if (context->exit == CPU_EXIT_IRQ)
		interrupt_timer_acknowledge(CPU_EXIT_IRQ);
	test_watchdog_reset();
	test_watchdog_serve();
}

static void test_interrupts(void) {
	uint32_t saved_vic = VIC_CON(VIC_CAPCOM0_T0_IRQ);
	struct cpu_context context;
	uint32_t before = 0;
	uint32_t after = 0;
	uint32_t ticks = 0;
	bool is_whole = true;

	test_category("Interrupt at USALD");
	bool irq_was_disabled = cpu_enable_irq(false);
	interrupt_timer_route(CPU_EXIT_IRQ);
	do {
		interrupted_usald(&context, ++ticks);
	} while (context.exit == CPU_EXIT_IRQ && ticks < MAXIMUM_DELAY_TICKS);

	for (uint32_t run = 0; run < INTERRUPT_RUNS; run++) {
		interrupted_usald(&context, ticks - SWEEP_TICKS + run % SWEEP_TICKS);
		if (context.exit != CPU_EXIT_IRQ)
			continue;
		bool is_executed = context.r[15] != cpu_execute_address();

		before += !is_executed;
		after += is_executed;
		is_whole &= context.r[15] == cpu_execute_address() + (is_executed ? 4 : 0);
		is_whole &= context.r[0] == (uint32_t) memory + (is_executed ? 8 : 0);
		is_whole &= move_register_read(MOVE_LINE_INDEX) == (is_executed ? 1 : 0);
		is_whole &= move_register_read(MOVE_ACCUMULATOR) == (is_executed ? 8 : 0);
	}
	VIC_CON(VIC_CAPCOM0_T0_IRQ) = saved_vic;
	cpu_enable_irq(!irq_was_disabled);
	printf("# Delay %u ticks, interrupts before USALD: %u, after: %u\n", (unsigned int) ticks, (unsigned int) before,
		(unsigned int) after);
	test_check("Interrupts before and after USALD", before && after);
	test_check("USALD completes or does not start", is_whole);
}

static void test_alignment_check(void) {
	uint32_t address = (uint32_t) memory + 1;

	test_category("Alignment check");
	for (uint32_t is_sad = 0; is_sad < 2; is_sad++) {
		struct cpu_context context;

		move_context_reset(&context);
		context.r[0] = address;
		cpu_alignment_check_set(true);
		cpu_execute(&context, WRITEBACK_8 | is_sad << 12);
		cpu_alignment_check_set(false);
		test_eq_u32(is_sad ? "USALD aborts" : "UBBLD aborts", CPU_EXIT_DATA_ABORT, context.exit);
		test_check("Alignment fault status", cpu_fault_is_alignment(context.fault_status));
		test_eq_u32("Fault address", address, context.fault_address);
		test_eq_u32("Base", address, context.r[0]);
	}
}

int main(void) {
	test_start("MOVE coprocessor exceptions");
	for (uint32_t i = 0; i < ARRAY_SIZE(memory); i++)
		memory[i] = FILL;
	cpu_page_map(0, memory, CPU_PAGE_READ_WRITE);
	cpu_page_map(1, NULL, CPU_PAGE_NONE);
	cpu_mmu_enable(false);

	for (size_t i = 0; i < ARRAY_SIZE(CASES); i++)
		test_page_end(&CASES[i]);
	test_alignment_check();
	test_interrupts();
	return test_finish();
}
