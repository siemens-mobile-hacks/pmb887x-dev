#include <pmb887x.h>
#include <printf.h>
#include <string.h>

#include "cpu/jazelle-patterns.h"
#include "cpu/jazelle-unit.h"
#include "cpu/mmu.h"
#include "test.h"

#define BOUNDARY (CPU_PAGE_WINDOW + CPU_PAGE_SIZE)
#define PAGE_WORDS (CPU_PAGE_SIZE / 4)
#define FIRST_PAGE_FILL 0x100
#define SECOND_PAGE_FILL 0x55000000
#define STACK_WORDS 6
#define COMPARED_WORDS 16
#define CODE_PADDING 32
#define OPERAND_INDEX 5
#define CONFIGURED_OPCODE 0xD0
#define RET 0xA9

enum area {
	AREA_LOCALS,
	AREA_ARRAY,
};

static uint32_t first_page[PAGE_WORDS] __attribute__((aligned(CPU_PAGE_SIZE)));
static uint32_t second_page[PAGE_WORDS] __attribute__((aligned(CPU_PAGE_SIZE)));

/*
 * The area starts `mapped` words before an unmapped page.
 * The last fields describe the restart: the stack top and the first word of the second page.
 */
static const struct data_case {
	const char *name;
	enum area area;
	uint8_t code[3];
	uint32_t mapped;
	uint32_t array_position;
	uint32_t fault_offset;
	uint32_t cached;
	uint32_t count_after;
	uint32_t results[2];
	uint32_t memory_after;
} DATA_CASES[] = {
	{ "iload_1", AREA_LOCALS, { 0x1B }, 1, 0, 0, 3, 7, { 0x606, SECOND_PAGE_FILL }, SECOND_PAGE_FILL },
	{ "iload_1, local 0 is not mapped", AREA_LOCALS, { 0x1B }, 0, 0, 0, 4, 7,
		{ 0x606, SECOND_PAGE_FILL + 1 }, SECOND_PAGE_FILL },
	{ "lload_0, second word", AREA_LOCALS, { 0x1E }, 1, 0, 0, 2, 8,
		{ FIRST_PAGE_FILL, SECOND_PAGE_FILL }, SECOND_PAGE_FILL },
	{ "istore_1", AREA_LOCALS, { 0x3C }, 1, 0, 0, 4, 5, { 0x404, 0x505 }, 0x606 },
	{ "lstore_0, second word", AREA_LOCALS, { 0x3F }, 1, 0, 0, 4, 4, { 0x303, 0x404 }, 0x606 },
	{ "lstore_1", AREA_LOCALS, { 0x40 }, 1, 0, 4, 4, 4, { 0x303, 0x404 }, 0x505 },
	{ "iinc 1", AREA_LOCALS, { 0x84, 0x01, 0x01 }, 1, 0, 0, 4, 6, { 0x505, 0x606 }, SECOND_PAGE_FILL + 1 },
	{ "iaload, length", AREA_ARRAY, { 0x2E }, 1, 4, 0, 4, 5, { 0x404, SECOND_PAGE_FILL + 1 }, 1 },
	{ "iaload, element", AREA_ARRAY, { 0x2E }, 2, 4, 0, 4, 5, { 0x404, SECOND_PAGE_FILL }, SECOND_PAGE_FILL },
	{ "laload, second word", AREA_ARRAY, { 0x2F }, 3, 4, 0, 2, 6,
		{ FIRST_PAGE_FILL, SECOND_PAGE_FILL }, SECOND_PAGE_FILL },
	{ "iastore, element", AREA_ARRAY, { 0x4F }, 2, 3, 0, 4, 3, { 0x202, 0x303 }, 0x606 },
	{ "lastore, first word", AREA_ARRAY, { 0x50 }, 2, 2, 0, 4, 2, { 0x101, 0x202 }, 0x505 },
	{ "lastore, second word", AREA_ARRAY, { 0x50 }, 3, 2, 0, 4, 2, { 0x101, 0x202 }, 0x606 },
};

static void pages_reset(void) {
	for (uint32_t i = 0; i < PAGE_WORDS; i++) {
		first_page[i] = FIRST_PAGE_FILL;
		second_page[i] = SECOND_PAGE_FILL + i;
	}
	cpu_page_map(0, first_page, CPU_PAGE_READ_WRITE);
	cpu_page_map(1, NULL, CPU_PAGE_NONE);
}

static void check_data_abort(uint32_t bytecode, uint32_t fault_address) {
	test_eq_u32("Data abort", CPU_EXIT_DATA_ABORT, jazelle.context.exit);
	test_eq_u32("Jazelle state is saved", CPU_STATE_JAZELLE, jazelle.context.cpsr & CPU_STATE_JAZELLE);
	test_eq_u32("LR is the bytecode + 8", bytecode, jazelle.context.r[15]);
	test_eq_u32("Fault status", CPU_FAULT_PAGE_TRANSLATION, jazelle.context.fault_status);
	test_eq_u32("Fault address", fault_address, jazelle.context.fault_address);
}

static void resume(void) {
	cpu_page_map(1, second_page, CPU_PAGE_READ_WRITE);
	jazelle_resume();
	test_eq_u32("The restarted code completes", JAZELLE_HANDLER(JAZELLE_STOP), jazelle_exit());
}

static void test_data_abort(const struct data_case *test) {
	uint32_t stack[STACK_WORDS] = { 0x101, 0x202, 0x303, 0x404, 0x505, 0x606 };
	uint32_t area = BOUNDARY - test->mapped * 4;

	test_category(test->name);
	pages_reset();
	jazelle_prepare(test->code, test->code[1] ? 3 : 1);
	if (test->area == AREA_ARRAY) {
		stack[test->array_position] = area;
		stack[test->array_position + 1] = 0;
	}
	jazelle_stack_set(stack, STACK_WORDS, 4, 0);
	if (test->area == AREA_LOCALS)
		jazelle.context.r[7] = area;
	jazelle_run();
	check_data_abort((uint32_t) jazelle.code, BOUNDARY + test->fault_offset);
	test_eq_u32("The operands stay on the stack", STACK_WORDS, jazelle_stack_count());
	test_eq_u32("Cached words", test->cached, jazelle_cached_count());

	if (test->area == AREA_ARRAY && test->mapped == 1)
		second_page[0] = 1;
	resume();
	test_eq_u32("Stack words", test->count_after, jazelle_stack_count());
	test_eq_u32("Word below the top", test->results[0], jazelle_stack_get(test->count_after - 2));
	test_eq_u32("Stack top", test->results[1], jazelle_stack_get(test->count_after - 1));
	test_eq_u32("First word of the second page", test->memory_after, second_page[0]);
}

/* Opcodes that access the first word of the second page when they run with the stack of the row. */
enum access {
	ACCESS_LOCAL,
	ACCESS_ARRAY_LENGTH,
	ACCESS_ARRAY_LOAD,
	ACCESS_ARRAY_STORE,
	ACCESS_ARRAY_STORE_LONG,
	ACCESS_OBJECT,
	ACCESS_OBJECT_STORE,
	ACCESS_OBJECT_STORE_LONG,
	ACCESS_POOL,
};

static const struct opcode_range {
	const char *name;
	enum access access;
	uint8_t first;
	uint8_t last;
	uint8_t first_operand;
	uint8_t second_operand;
	uint8_t local_step;
	enum jazelle_operation operation;
} OPCODE_RANGES[] = {
	{ "Loads with an index", ACCESS_LOCAL, 0x15, 0x19, OPERAND_INDEX, JAZELLE_STOP, 0, 0 },
	{ "Loads of locals 0-3", ACCESS_LOCAL, 0x1A, 0x2D, JAZELLE_STOP, JAZELLE_STOP, 1, 0 },
	{ "Array loads", ACCESS_ARRAY_LOAD, 0x2E, 0x35, JAZELLE_STOP, JAZELLE_STOP, 0, 0 },
	{ "Stores with an index", ACCESS_LOCAL, 0x36, 0x3A, OPERAND_INDEX, JAZELLE_STOP, 0, 0 },
	{ "Stores to locals 0-3", ACCESS_LOCAL, 0x3B, 0x4E, JAZELLE_STOP, JAZELLE_STOP, 1, 0 },
	{ "iastore", ACCESS_ARRAY_STORE, 0x4F, 0x4F, JAZELLE_STOP, JAZELLE_STOP, 0, 0 },
	{ "lastore", ACCESS_ARRAY_STORE_LONG, 0x50, 0x50, JAZELLE_STOP, JAZELLE_STOP, 0, 0 },
	{ "fastore", ACCESS_ARRAY_STORE, 0x51, 0x51, JAZELLE_STOP, JAZELLE_STOP, 0, 0 },
	{ "dastore", ACCESS_ARRAY_STORE_LONG, 0x52, 0x52, JAZELLE_STOP, JAZELLE_STOP, 0, 0 },
	{ "bastore, castore, sastore", ACCESS_ARRAY_STORE, 0x54, 0x56, JAZELLE_STOP, JAZELLE_STOP, 0, 0 },
	{ "arraylength", ACCESS_ARRAY_LENGTH, 0xBE, 0xBE, JAZELLE_STOP, JAZELLE_STOP, 0, 0 },
	{ "iinc", ACCESS_LOCAL, 0x84, 0x84, OPERAND_INDEX, 1, 0, 0 },
	{ "ret", ACCESS_LOCAL, RET, RET, OPERAND_INDEX, JAZELLE_STOP, 0, 0 },
	{ "getfield", ACCESS_OBJECT, CONFIGURED_OPCODE, CONFIGURED_OPCODE, 0, OPERAND_INDEX, 0, JAZELLE_GETFIELD },
	{ "getfield2", ACCESS_OBJECT, CONFIGURED_OPCODE, CONFIGURED_OPCODE, 0, OPERAND_INDEX, 0, JAZELLE_GETFIELD2 },
	{ "putfield", ACCESS_OBJECT_STORE, CONFIGURED_OPCODE, CONFIGURED_OPCODE, 0, OPERAND_INDEX, 0, JAZELLE_PUTFIELD },
	{ "putfield2", ACCESS_OBJECT_STORE_LONG, CONFIGURED_OPCODE, CONFIGURED_OPCODE, 0, OPERAND_INDEX, 0,
		JAZELLE_PUTFIELD2 },
	{ "ldc", ACCESS_POOL, CONFIGURED_OPCODE, CONFIGURED_OPCODE, OPERAND_INDEX, JAZELLE_STOP, 0, JAZELLE_LDC },
	{ "ldc_w", ACCESS_POOL, CONFIGURED_OPCODE, CONFIGURED_OPCODE, 0, OPERAND_INDEX, 0, JAZELLE_LDC_W },
	{ "ldc2_w", ACCESS_POOL, CONFIGURED_OPCODE, CONFIGURED_OPCODE, 0, OPERAND_INDEX, 0, JAZELLE_LDC2_W },
	{ "getstatic", ACCESS_POOL, CONFIGURED_OPCODE, CONFIGURED_OPCODE, 0, OPERAND_INDEX, 0, JAZELLE_GETSTATIC },
	{ "putstatic", ACCESS_POOL, CONFIGURED_OPCODE, CONFIGURED_OPCODE, 0, OPERAND_INDEX, 0, JAZELLE_PUTSTATIC },
};

struct outcome {
	uint32_t pc;
	uint32_t count;
	uint32_t r4;
	uint32_t stack[STACK_WORDS + 2];
	uint32_t first_page_end[COMPARED_WORDS];
	uint32_t second_page_start[COMPARED_WORDS];
};

static void opcode_prepare(const struct opcode_range *range, uint32_t opcode) {
	const uint8_t code[] = { opcode, range->first_operand, range->second_operand };
	uint32_t stack[STACK_WORDS] = { 0x101, 0x202, 0x303, 0x404, 0x505, 0x606 };
	uint32_t local = range->local_step ? (opcode - range->first) % 4 : OPERAND_INDEX;

	pages_reset();
	jazelle_prepare(code, sizeof(code));
	switch (range->access) {
		case ACCESS_LOCAL:
			jazelle.context.r[7] = BOUNDARY - local * 4;
			break;
		case ACCESS_ARRAY_LENGTH:
			stack[5] = BOUNDARY - 4;
			break;
		case ACCESS_ARRAY_LOAD:
			stack[4] = BOUNDARY - 8;
			stack[5] = 0;
			break;
		case ACCESS_ARRAY_STORE:
			stack[3] = BOUNDARY - 8;
			stack[4] = 0;
			break;
		case ACCESS_ARRAY_STORE_LONG:
			stack[2] = BOUNDARY - 8;
			stack[3] = 0;
			break;
		case ACCESS_OBJECT:
			stack[5] = BOUNDARY - OPERAND_INDEX * 4;
			break;
		case ACCESS_OBJECT_STORE:
			stack[4] = BOUNDARY - OPERAND_INDEX * 4;
			break;
		case ACCESS_OBJECT_STORE_LONG:
			stack[3] = BOUNDARY - OPERAND_INDEX * 4;
			break;
		case ACCESS_POOL:
			jazelle.context.r[8] = BOUNDARY - OPERAND_INDEX * 4;
			break;
	}
	jazelle_stack_set(stack, STACK_WORDS, 4, 0);

	if (opcode == RET)
		second_page[0] = (uint32_t) &jazelle.code[2];
	if (range->operation == JAZELLE_GETSTATIC || range->operation == JAZELLE_PUTSTATIC) {
		second_page[0] = (uint32_t) &first_page[0];
		first_page[0] = (uint32_t) &first_page[PAGE_WORDS - 1];
	}
}

static void outcome_capture(struct outcome *outcome) {
	memset(outcome, 0, sizeof(*outcome));
	outcome->pc = jazelle_pc();
	outcome->count = jazelle_stack_count();
	outcome->r4 = jazelle.context.r[4];
	for (uint32_t i = 0; i < outcome->count && i < ARRAY_SIZE(outcome->stack); i++)
		outcome->stack[i] = jazelle_stack_get(i);
	memcpy(outcome->first_page_end, &first_page[PAGE_WORDS - COMPARED_WORDS], sizeof(outcome->first_page_end));
	memcpy(outcome->second_page_start, second_page, sizeof(outcome->second_page_start));
}

static bool opcode_restarts(const struct opcode_range *range, uint32_t opcode) {
	struct outcome direct;
	struct outcome restarted;

	if (opcode == CONFIGURED_OPCODE) {
		jazelle_configure(JAZELLE_DEFAULT, JAZELLE_ARRAY_LAYOUT);
		jazelle_opcode_configure(opcode, range->operation);
	}
	opcode_prepare(range, opcode);
	cpu_page_map(1, second_page, CPU_PAGE_READ_WRITE);
	jazelle_run();
	if (jazelle_exit() != JAZELLE_HANDLER(JAZELLE_STOP))
		return false;
	outcome_capture(&direct);

	opcode_prepare(range, opcode);
	jazelle_run();
	bool is_aborted = jazelle.context.exit == CPU_EXIT_DATA_ABORT;
	is_aborted &= (jazelle.context.cpsr & CPU_STATE_JAZELLE) != 0;
	is_aborted &= jazelle.context.r[15] == (uint32_t) jazelle.code;
	is_aborted &= (jazelle.context.fault_address & ~7U) == BOUNDARY;
	is_aborted &= jazelle_stack_count() == STACK_WORDS;
	if (!is_aborted)
		return false;
	cpu_page_map(1, second_page, CPU_PAGE_READ_WRITE);
	jazelle_resume();
	outcome_capture(&restarted);
	return jazelle_exit() == JAZELLE_HANDLER(JAZELLE_STOP) && memcmp(&direct, &restarted, sizeof(direct)) == 0;
}

static void test_every_opcode(void) {
	test_category("Every opcode with a memory access");
	for (size_t i = 0; i < ARRAY_SIZE(OPCODE_RANGES); i++) {
		const struct opcode_range *range = &OPCODE_RANGES[i];
		bool passes = true;

		for (uint32_t opcode = range->first; opcode <= range->last; opcode++) {
			if (opcode_restarts(range, opcode))
				continue;
			printf("# Opcode %02X: exit %X, address %08X\n", (unsigned int) opcode, (unsigned int) jazelle_exit(),
				(unsigned int) jazelle.context.fault_address);
			passes = false;
		}
		test_check(range->name, passes);
	}
}

static void test_spill_abort(void) {
	static const uint8_t CODE[] = { 0x04, 0x05, 0x06, 0x07, 0x08 };
	static const uint32_t STACK[] = { 0x303, 0x404, 0x505, 0x606 };
	static const uint32_t EXPECTED[] = { 0x303, 0x404, 0x505, 0x606, 1, 2, 3, 4, 5 };

	for (uint32_t room = 0; room < 5; room++) {
		test_category("Stack cache spill");
		printf("# Room for %u words\n", (unsigned int) room);
		pages_reset();
		jazelle_prepare(CODE, sizeof(CODE));
		jazelle_stack_set(STACK, 4, 4, 0);
		jazelle.context.r[6] = BOUNDARY - room * 4;
		jazelle_run();
		check_data_abort((uint32_t) jazelle.code + room, BOUNDARY);
		test_eq_u32("Stack pointer", BOUNDARY, jazelle.context.r[6]);
		test_eq_u32("Four words are cached", 4, jazelle_cached_count());
		for (uint32_t i = 0; i < room; i++)
			test_eq_u32("Spilled word", EXPECTED[i], first_page[PAGE_WORDS - room + i]);
		resume();
		for (uint32_t i = 0; i < ARRAY_SIZE(EXPECTED); i++) {
			uint32_t word = i < room ? first_page[PAGE_WORDS - room + i] : second_page[i - room];
			test_eq_u32("Stack word after the restart", EXPECTED[i], word);
		}
	}
}

static void test_refill_abort(void) {
	static const uint8_t CODE[] = { 0x60, 0x60 };
	static const uint32_t TOP = 0x1000;

	for (uint32_t available = 0; available < 2; available++) {
		test_category("Stack cache refill");
		printf("# %u words available\n", (unsigned int) available);
		pages_reset();
		cpu_page_map(0, NULL, CPU_PAGE_NONE);
		cpu_page_map(1, second_page, CPU_PAGE_READ_WRITE);
		second_page[0] = 0x20;
		jazelle_prepare(CODE, sizeof(CODE));
		jazelle_stack_set(&TOP, 1, 1, 0);
		jazelle.context.r[6] = BOUNDARY + available * 4;
		jazelle_run();
		check_data_abort((uint32_t) jazelle.code + available, BOUNDARY - 4);
		test_eq_u32("One word is cached", 1, jazelle_cached_count());
		cpu_page_map(0, first_page, CPU_PAGE_READ_WRITE);
		resume();
		test_eq_u32("Sum after the restart", TOP + (available ? 0x20 + FIRST_PAGE_FILL : 2 * FIRST_PAGE_FILL),
			available ? first_page[PAGE_WORDS - 1] : first_page[PAGE_WORDS - 2]);
	}
}

static void test_code_abort(void) {
	static const uint8_t CODE[] = { 0x04, 0x11, 0x12, 0x34, 0x05, JAZELLE_STOP };

	for (uint32_t mapped = 0; mapped < 4; mapped++) {
		uint8_t *end = (uint8_t *) first_page + CPU_PAGE_SIZE;
		uint32_t start = BOUNDARY - mapped - 1;

		test_category("Code page end");
		printf("# %u bytes of sipush are mapped\n", (unsigned int) mapped);
		pages_reset();
		jazelle_prepare(NULL, 0);
		memcpy(end - mapped - 1, CODE, mapped + 1);
		memcpy(second_page, CODE + mapped + 1, sizeof(CODE) - mapped - 1);
		jazelle.context.r[14] = start;
		jazelle_run();
		if (mapped == 0 || mapped == 3) {
			test_eq_u32("Prefetch abort", CPU_EXIT_PREFETCH_ABORT, jazelle.context.exit);
			test_eq_u32("LR is the bytecode + 4", BOUNDARY, jazelle.context.r[15]);
			test_eq_u32("Jazelle state is saved", CPU_STATE_JAZELLE, jazelle.context.cpsr & CPU_STATE_JAZELLE);
			test_eq_u32("Cached words", mapped ? 2 : 1, jazelle_cached_count());
			resume();
		} else {
			test_eq_u32("A split bytecode calls the abort handler", JAZELLE_HANDLER_ABORT, jazelle_exit());
			test_eq_u32("Bytecode address", start + 1, jazelle.context.r[14]);
			test_eq_u32("Cached words", 1, jazelle_cached_count());
			cpu_page_map(1, second_page, CPU_PAGE_READ_WRITE);
			jazelle_run();
			test_eq_u32("The restarted code completes", JAZELLE_HANDLER(JAZELLE_STOP), jazelle_exit());
		}
		test_eq_u32("Stack words", 3, jazelle_stack_count());
		test_eq_u32("Operand", 0x1234, jazelle_stack_get(1));
		test_eq_u32("Stack top", 2, jazelle_stack_get(2));
	}
}

static void test_code_page_ends(void) {
	static struct jazelle_machine expected;

	test_category("Page end inside every bytecode");
	jazelle_patterns_configure();
	for (size_t i = 0; i < JAZELLE_PATTERNS_COUNT; i++) {
		const struct jazelle_pattern *pattern = &JAZELLE_PATTERNS[i];
		bool passes = true;

		for (uint32_t mapped = 0; mapped < pattern->size; mapped++) {
			uint8_t *end = (uint8_t *) first_page + CPU_PAGE_SIZE;

			pages_reset();
			memcpy(end - mapped, pattern->code, mapped);
			memset(second_page, JAZELLE_STOP, CODE_PADDING);
			memcpy(second_page, pattern->code + mapped, pattern->size - mapped);
			for (uint32_t is_split = 0; is_split < 2; is_split++) {
				cpu_page_map(1, second_page, is_split ? CPU_PAGE_NONE : CPU_PAGE_READ_WRITE);
				jazelle_pattern_prepare();
				jazelle.context.r[14] = BOUNDARY - mapped;
				jazelle_run();
				if (!is_split) {
					expected = jazelle;
					continue;
				}
				bool is_operand = jazelle_exit() == JAZELLE_HANDLER_ABORT;
				passes &= is_operand || jazelle.context.exit == CPU_EXIT_PREFETCH_ABORT;
				cpu_page_map(1, second_page, CPU_PAGE_READ_WRITE);
				if (is_operand) {
					jazelle_run();
				} else {
					jazelle_resume();
				}
				passes &= memcmp(&jazelle, &expected, offsetof(struct jazelle_machine, context)) == 0;
				passes &= jazelle_exit() == JAZELLE_HANDLER(JAZELLE_STOP);
				passes &= jazelle.context.r[14] == expected.context.r[14];
				passes &= jazelle_stack_count() == 0;
			}
			test_watchdog_reset();
		}
		test_check(pattern->name, passes);
	}
}

static void test_flush_abort(void) {
	static const uint8_t CODE[] = { JAZELLE_STOP };
	static const uint32_t STACK[] = { 0x303, 0x404, 0x505, 0x606 };

	for (uint32_t room = 0; room < 4; room++) {
		test_category("Stack cache flush");
		printf("# Room for %u words\n", (unsigned int) room);
		pages_reset();
		jazelle_prepare(CODE, sizeof(CODE));
		jazelle_stack_set(STACK, 4, 4, 2);
		jazelle.context.r[6] = BOUNDARY - room * 4;
		jazelle_run();
		check_data_abort((uint32_t) jazelle.code, BOUNDARY);
		test_eq_u32("Stack pointer", BOUNDARY, jazelle.context.r[6]);
		test_eq_u32("Cached words", 4 - room, jazelle_cached_count());
		resume();
		for (uint32_t i = 0; i < 4; i++) {
			uint32_t word = i < room ? first_page[PAGE_WORDS - room + i] : second_page[i - room];
			test_eq_u32("Stack word after the restart", STACK[i], word);
		}
	}
}

static void test_handler_table_abort(void) {
	static const uint8_t ICONST_1[] = { 0x04 };
	static const uint8_t IALOAD[] = { 0x2E };
	static const uint32_t STACK[] = { 0, 1 };

	test_category("Handler table abort");
	jazelle_configure(JAZELLE_DEFAULT, JAZELLE_ARRAY_LAYOUT);
	pages_reset();
	jazelle_prepare(ICONST_1, sizeof(ICONST_1));
	jazelle.context.r[5] = BOUNDARY;
	jazelle_run();
	check_data_abort((uint32_t) jazelle.code + 1, BOUNDARY + JAZELLE_HANDLER(JAZELLE_STOP));
	test_eq_u32("The stack is flushed", 0, jazelle_cached_count());
	test_eq_u32("Stack top", 1, jazelle_stack_get(0));

	pages_reset();
	jazelle_prepare(IALOAD, sizeof(IALOAD));
	jazelle_stack_set(STACK, 2, 2, 1);
	jazelle.context.r[5] = (BOUNDARY - JAZELLE_HANDLER_NULL_POINTER) | (jazelle.context.r[5] & 0x1F);
	jazelle_run();
	check_data_abort((uint32_t) jazelle.code, BOUNDARY);
	test_eq_u32("The stack stays cached", 2, jazelle_cached_count());
}

static void test_handle_abort(void) {
	static const uint8_t GETFIELD[] = { CONFIGURED_OPCODE, 0, OPERAND_INDEX };
	uint32_t *object = jazelle.objects[1];

	test_category("Handle abort");
	jazelle_configure(JAZELLE_DEFAULT & ~JAZELLE_OBJECT_POINTERS, JAZELLE_ARRAY_LAYOUT);
	jazelle_opcode_configure(CONFIGURED_OPCODE, JAZELLE_GETFIELD);
	for (uint32_t is_handle_mapped = 0; is_handle_mapped < 2; is_handle_mapped++) {
		uint32_t handle = is_handle_mapped ? (uint32_t) object : BOUNDARY;

		pages_reset();
		second_page[0] = is_handle_mapped ? 0x1234 : (uint32_t) object;
		jazelle_prepare(GETFIELD, sizeof(GETFIELD));
		object[0] = BOUNDARY - OPERAND_INDEX * 4;
		jazelle_stack_set(&handle, 1, 1, 0);
		jazelle_run();
		check_data_abort((uint32_t) jazelle.code, BOUNDARY);
		test_eq_u32("The handle stays on the stack", handle, jazelle_stack_get(0));
		resume();
		test_eq_u32("Field after the restart", is_handle_mapped ? 0x1234 : object[OPERAND_INDEX], jazelle_stack_get(0));
	}
	jazelle_configure(JAZELLE_DEFAULT, JAZELLE_ARRAY_LAYOUT);
}

/* The return loads local 0 into r4; the state of the bytecode is saved, not the state of the exception handler. */
static void test_return_abort(void) {
	static const uint8_t CODE[] = { 0x00, 0x1A };
	static const uint32_t STACK[] = { 0x101, 0x202 };
	static const uint32_t CPSR = CPU_MODE_USER | CPU_INTERRUPTS_MASKED | CPU_STATE_JAZELLE | CPU_FLAG_CARRY;

	test_category("Exception return, local 0 is not mapped");
	pages_reset();
	jazelle_prepare(CODE, sizeof(CODE));
	jazelle_stack_set(STACK, ARRAY_SIZE(STACK), 2, 2);
	jazelle.context.cpsr = CPSR;
	jazelle.context.r[4] = 0x4444;
	jazelle.context.r[7] = BOUNDARY;
	jazelle.context.r[15] = (uint32_t) &jazelle.code[1];
	jazelle_resume();
	check_data_abort((uint32_t) &jazelle.code[1], BOUNDARY);
	test_eq_u32("Mode and flags of the bytecode", CPSR, jazelle.context.cpsr);
	test_eq_u32("r4 is not loaded", 0x4444, jazelle.context.r[4]);
	test_eq_u32("The stack stays cached", 2, jazelle_cached_count());
	resume();
	test_eq_u32("iload_0 pushes the loaded word", SECOND_PAGE_FILL, jazelle_stack_get(2));
}

static void test_alignment_check(void) {
	static const uint8_t ILOAD_1[] = { 0x1B };
	static const uint8_t ISTORE_1[] = { 0x3C };
	static const uint32_t VALUE = 0x89ABCDEF;

	test_category("Alignment check");
	for (uint32_t is_store = 0; is_store < 2; is_store++) {
		jazelle_prepare(is_store ? ISTORE_1 : ILOAD_1, 1);
		jazelle.context.r[7] += 2;
		jazelle_stack_set(&VALUE, 1, 1, 0);
		cpu_alignment_check_set(true);
		jazelle_run();
		cpu_alignment_check_set(false);
		test_eq_u32("Data abort", CPU_EXIT_DATA_ABORT, jazelle.context.exit);
		test_check("Alignment fault status", cpu_fault_is_alignment(jazelle.context.fault_status));
		test_eq_u32("Aborted bytecode", (uint32_t) jazelle.code, jazelle.context.r[15]);
		test_eq_u32("Stack words", 1, jazelle_stack_count());
	}
}

static void test_unaligned_locals(void) {
	static const uint8_t ILOAD_1[] = { 0x1B };
	static const uint8_t ISTORE_1[] = { 0x3C };
	static const uint32_t VALUE = 0x89ABCDEF;

	test_category("Unaligned locals");
	for (uint32_t offset = 1; offset < 4; offset++) {
		uint32_t initial = jazelle_local_initial(1);

		jazelle_prepare(ILOAD_1, sizeof(ILOAD_1));
		jazelle.context.r[7] += offset;
		jazelle_run();
		test_eq_u32("iload_1", initial >> (offset * 8) | initial << (32 - offset * 8), jazelle_stack_get(0));

		jazelle_prepare(ISTORE_1, sizeof(ISTORE_1));
		jazelle.context.r[7] += offset;
		jazelle_stack_set(&VALUE, 1, 1, 0);
		jazelle_run();
		test_eq_u32("istore_1", VALUE, jazelle.locals[1]);
		test_eq_u32("istore_1 keeps the next word", jazelle_local_initial(2), jazelle.locals[2]);
	}
}

static void test_user_protection(void) {
	static const uint8_t ILOAD_1[] = { 0x1B };

	test_category("Privileged page");
	for (uint32_t is_user = 0; is_user < 2; is_user++) {
		pages_reset();
		cpu_page_map(0, first_page, CPU_PAGE_PRIVILEGED);
		jazelle_prepare(ILOAD_1, sizeof(ILOAD_1));
		jazelle.context.r[7] = CPU_PAGE_WINDOW;
		if (is_user)
			jazelle.context.cpsr = CPU_MODE_USER | CPU_INTERRUPTS_MASKED;
		jazelle_run();
		if (is_user) {
			test_eq_u32("User mode aborts", CPU_EXIT_DATA_ABORT, jazelle.context.exit);
			test_eq_u32("Fault address", CPU_PAGE_WINDOW, jazelle.context.fault_address);
		} else {
			test_eq_u32("System mode completes", JAZELLE_HANDLER(JAZELLE_STOP), jazelle_exit());
		}
	}
}

int main(void) {
	test_start("Jazelle aborts");
	cpu_mmu_enable(false);
	jazelle_configure(JAZELLE_DEFAULT, JAZELLE_ARRAY_LAYOUT);
	for (size_t i = 0; i < ARRAY_SIZE(DATA_CASES); i++)
		test_data_abort(&DATA_CASES[i]);
	test_every_opcode();
	test_spill_abort();
	test_refill_abort();
	test_code_abort();
	test_code_page_ends();
	test_flush_abort();
	test_handler_table_abort();
	test_handle_abort();
	test_return_abort();
	test_alignment_check();
	test_unaligned_locals();
	test_user_protection();
	return test_finish();
}
