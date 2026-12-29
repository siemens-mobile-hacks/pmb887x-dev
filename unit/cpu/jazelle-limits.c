#include <pmb887x.h>
#include <printf.h>
#include <string.h>

#include "cpu/jazelle-patterns.h"
#include "cpu/jazelle-unit.h"
#include "test.h"

#define LAST_LOCAL 255
#define LAST_INDEX 65535
#define CONFIGURED_OPCODE 0xD0
#define BRANCH_CODE_BYTES 0x10010
#define BRANCH_POSITION 0x8001
#define BRANCH_BYTES 3
#define BASE_WORDS 4
#define ZERO_OFFSET_REPEATS 4

static uint32_t words[LAST_INDEX + 2];
static uint8_t branch_code[BRANCH_CODE_BYTES];

static void check_completed(const char *name, uint32_t count) {
	test_eq_u32(name, JAZELLE_HANDLER(JAZELLE_STOP), jazelle_exit());
	test_eq_u32("Stack words", count, jazelle_stack_count());
}

static void test_last_local(void) {
	static const uint8_t LOADS[] = { 0x15, LAST_LOCAL, 0x16, LAST_LOCAL };
	static const uint8_t STORES[] = { 0x36, LAST_LOCAL, 0x37, LAST_LOCAL };
	static const uint8_t IINC[] = { 0x84, LAST_LOCAL, 0x80 };
	static const uint32_t STACK[] = { 0x11111111, 0x22222222, 0x33333333 };

	test_category("Local 255");
	words[LAST_LOCAL] = 0x1000;
	words[LAST_LOCAL + 1] = 0x2000;
	jazelle_prepare(LOADS, sizeof(LOADS));
	jazelle.context.r[7] = (uint32_t) words;
	jazelle_run();
	check_completed("iload and lload", 3);
	test_eq_u32("iload", 0x1000, jazelle_stack_get(0));
	test_eq_u32("lload, low word", 0x1000, jazelle_stack_get(1));
	test_eq_u32("lload, high word", 0x2000, jazelle_stack_get(2));

	jazelle_prepare(IINC, sizeof(IINC));
	jazelle.context.r[7] = (uint32_t) words;
	jazelle_run();
	check_completed("iinc", 0);
	test_eq_u32("iinc by -128", 0x1000 - 128, words[LAST_LOCAL]);

	jazelle_prepare(STORES, 2);
	jazelle.context.r[7] = (uint32_t) words;
	jazelle_stack_set(STACK, 3, 3, 0);
	jazelle_run();
	check_completed("istore", 2);
	test_eq_u32("istore", STACK[2], words[LAST_LOCAL]);

	jazelle_prepare(STORES + 2, 2);
	jazelle.context.r[7] = (uint32_t) words;
	jazelle_stack_set(STACK, 3, 3, 0);
	jazelle_run();
	check_completed("lstore", 1);
	test_eq_u32("lstore, low word", STACK[1], words[LAST_LOCAL]);
	test_eq_u32("lstore, high word", STACK[2], words[LAST_LOCAL + 1]);
}

static void test_last_index(void) {
	static const uint8_t CODE[] = { CONFIGURED_OPCODE, 0xFF, 0xFF };
	uint32_t stack[] = { (uint32_t) words, 0x44444444 };

	test_category("Index 65535");
	words[LAST_INDEX] = 0x12345678;
	jazelle_configure(JAZELLE_DEFAULT, JAZELLE_ARRAY_LAYOUT);
	jazelle_opcode_configure(CONFIGURED_OPCODE, JAZELLE_GETFIELD);
	jazelle_prepare(CODE, sizeof(CODE));
	jazelle_stack_set(stack, 1, 1, 0);
	jazelle_run();
	check_completed("getfield", 1);
	test_eq_u32("Field", 0x12345678, jazelle_stack_get(0));

	jazelle_configure(JAZELLE_DEFAULT, JAZELLE_ARRAY_LAYOUT);
	jazelle_opcode_configure(CONFIGURED_OPCODE, JAZELLE_LDC_W);
	jazelle_prepare(CODE, sizeof(CODE));
	jazelle.context.r[8] = (uint32_t) words;
	jazelle_run();
	check_completed("ldc_w", 1);
	test_eq_u32("Constant", 0x12345678, jazelle_stack_get(0));

	jazelle_configure(JAZELLE_DEFAULT, JAZELLE_ARRAY_LAYOUT);
	jazelle_opcode_configure(CONFIGURED_OPCODE, JAZELLE_PUTFIELD);
	jazelle_prepare(CODE, sizeof(CODE));
	jazelle_stack_set(stack, 2, 2, 1);
	jazelle_run();
	check_completed("putfield", 0);
	test_eq_u32("Written field", 0x44444444, words[LAST_INDEX]);
}

/* Operands that take each branch and operands that do not. */
static const struct {
	uint8_t first;
	uint8_t last;
	uint8_t operands;
	uint8_t pushed;
	uint32_t values[8][2];
	uint32_t untaken[8][2];
} BRANCHES[] = {
	{ 0x99, 0x9E, 1, 0,
		{ { 0 }, { 1 }, { 0xFFFFFFFF }, { 0 }, { 1 }, { 0 } },
		{ { 1 }, { 0 }, { 0 }, { 0xFFFFFFFF }, { 0 }, { 1 } } },
	{ 0x9F, 0xA6, 2, 0,
		{ { 5, 5 }, { 5, 6 }, { 5, 6 }, { 5, 5 }, { 6, 5 }, { 5, 5 }, { 5, 5 }, { 5, 6 } },
		{ { 5, 6 }, { 5, 5 }, { 5, 5 }, { 5, 6 }, { 5, 5 }, { 6, 5 }, { 5, 6 }, { 5, 5 } } },
	{ 0xA7, 0xA7, 0, 0, { { 0 } }, { { 0 } } },
	{ 0xA8, 0xA8, 0, 1, { { 0 } }, { { 0 } } },
	{ 0xC6, 0xC7, 1, 0, { { 0 }, { 1 } }, { { 1 }, { 0 } } },
};

static void test_branch_offsets(void) {
	static const int32_t OFFSETS[] = { 32767, -32768, 32766, -32767 };

	test_category("Branch offsets");
	jazelle_configure(JAZELLE_DEFAULT, JAZELLE_ARRAY_LAYOUT);
	memset(branch_code, JAZELLE_STOP, sizeof(branch_code));
	for (size_t i = 0; i < ARRAY_SIZE(OFFSETS); i++) {
		uint8_t *branch = &branch_code[BRANCH_POSITION];
		bool passes = true;

		branch[1] = (uint32_t) OFFSETS[i] >> 8;
		branch[2] = OFFSETS[i];
		for (size_t range = 0; range < ARRAY_SIZE(BRANCHES); range++) {
			for (uint32_t opcode = BRANCHES[range].first; opcode <= BRANCHES[range].last; opcode++) {
				branch[0] = opcode;
				jazelle_prepare(NULL, 0);
				jazelle_stack_set(BRANCHES[range].values[opcode - BRANCHES[range].first], BRANCHES[range].operands,
					BRANCHES[range].operands, 0);
				jazelle.context.r[14] = (uint32_t) branch;
				jazelle_run();
				bool is_taken = jazelle_exit() == JAZELLE_HANDLER(JAZELLE_STOP);
				is_taken &= jazelle.context.r[14] == (uint32_t) branch + OFFSETS[i];
				is_taken &= jazelle_stack_count() == BRANCHES[range].pushed;
				if (BRANCHES[range].pushed)
					is_taken &= jazelle_stack_get(0) == (uint32_t) branch + BRANCH_BYTES;
				if (!is_taken)
					printf("# Opcode %02X: address %08X\n", (unsigned int) opcode, (unsigned int) jazelle.context.r[14]);
				passes &= is_taken;
			}
		}
		printf("# Offset %d\n", (int) OFFSETS[i]);
		test_check("Every branch reaches its target", passes);
	}
	memset(&branch_code[BRANCH_POSITION], JAZELLE_STOP, BRANCH_BYTES);
}

/* A branch to itself repeats until its operands are used up; the last ones do not take it. */
static void test_zero_offset(void) {
	test_category("Conditional branches to themselves");
	for (size_t range = 0; range < ARRAY_SIZE(BRANCHES); range++) {
		uint32_t operands = BRANCHES[range].operands;

		if (!operands)
			continue;
		for (uint32_t opcode = BRANCHES[range].first; opcode <= BRANCHES[range].last; opcode++) {
			const uint8_t code[] = { opcode, 0, 0 };
			uint32_t index = opcode - BRANCHES[range].first;
			uint32_t stack[ZERO_OFFSET_REPEATS * 2];

			for (uint32_t i = 0; i < ZERO_OFFSET_REPEATS; i++)
				memcpy(&stack[i * operands], i ? BRANCHES[range].values[index] : BRANCHES[range].untaken[index],
					operands * sizeof(stack[0]));
			jazelle_prepare(code, sizeof(code));
			jazelle_stack_set(stack, ZERO_OFFSET_REPEATS * operands, 4, 1);
			jazelle_run();
			printf("# Opcode %02X\n", (unsigned int) opcode);
			check_completed("The last branch falls through", 0);
			test_eq_u32("Bytecode address", sizeof(code), jazelle_pc());
		}
	}
}

/* The result does not depend on how many words are cached and which register holds the top. */
static void test_stack_states(void) {
	static const uint32_t BASE[BASE_WORDS] = { 0xA0000001, 0xA0000002, 0xA0000003, 0xA0000004 };
	static struct jazelle_machine expected;

	test_category("Every bytecode in every stack cache state");
	jazelle_patterns_configure();
	for (size_t i = 0; i < JAZELLE_PATTERNS_COUNT; i++) {
		const struct jazelle_pattern *pattern = &JAZELLE_PATTERNS[i];
		bool passes = true;

		for (uint32_t cached = 0; cached <= BASE_WORDS; cached++) {
			for (uint32_t top = 0; top < (cached ? 4 : 1); top++) {
				jazelle_pattern_prepare();
				jazelle_pattern_repeat(pattern, jazelle.code, 1);
				jazelle_stack_set(BASE, BASE_WORDS, cached, top);
				jazelle_run();
				if (cached == 0)
					expected = jazelle;
				passes &= jazelle_exit() == JAZELLE_HANDLER(JAZELLE_STOP);
				passes &= jazelle_stack_count() == BASE_WORDS;
				for (uint32_t word = 0; word < BASE_WORDS; word++)
					passes &= jazelle_stack_get(word) == BASE[word];
				passes &= jazelle.context.r[14] == expected.context.r[14];
				passes &= memcmp(jazelle.locals, expected.locals, sizeof(jazelle.locals)) == 0;
				passes &= memcmp(jazelle.objects, expected.objects, sizeof(jazelle.objects)) == 0;
				test_watchdog_serve();
			}
		}
		test_check(pattern->name, passes);
	}
}

int main(void) {
	test_start("Jazelle limits");
	jazelle_configure(JAZELLE_DEFAULT, JAZELLE_ARRAY_LAYOUT);
	test_last_local();
	test_last_index();
	test_branch_offsets();
	test_zero_offset();
	test_stack_states();
	return test_finish();
}
