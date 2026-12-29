#include <pmb887x.h>
#include <printf.h>

#include "cpu/jazelle-unit.h"
#include "test.h"

#define OBJECT_TAG 0xB1EC0000
#define OBJECT(index) (OBJECT_TAG + (index))
#define RETURN_ADDRESS_TAG 0xC0DE0000
#define RETURN_ADDRESS(pc) (RETURN_ADDRESS_TAG + (pc))

/* A two-word store to local 0 leaves its copy in r4 stale until the next taken branch. */
#define R4_STALE true
#define R4_CURRENT false

/* Area 0 is the local variables, areas 1-4 are the objects. */
struct store {
	uint32_t area;
	uint32_t index;
	uint32_t value;
};

struct opcode_case {
	const char *name;
	const uint8_t *code;
	const uint32_t *stack_before;
	const uint32_t *stack_after;
	const struct store *stores;
	uint8_t code_size;
	uint8_t count_before;
	uint8_t count_after;
	uint8_t stores_count;
	uint8_t cached;
	uint8_t top;
	uint8_t flags_before;
	uint8_t flags_after;
	bool is_r4_stale;
	uint16_t handler;
	uint16_t pc;
};

#define BYTES(...) ((const uint8_t[]) { __VA_ARGS__ }), sizeof((const uint8_t[]) { __VA_ARGS__ })
#define WORDS(...) ((const uint32_t[]) { __VA_ARGS__ }), sizeof((const uint32_t[]) { __VA_ARGS__ }) / 4
#define STORES(...) ((const struct store[]) { __VA_ARGS__ }), \
	sizeof((const struct store[]) { __VA_ARGS__ }) / sizeof(struct store)
#define CASE(...) CASE_EXPANDED(__VA_ARGS__)
#define CASE_EXPANDED(name_, code_, size_, before_, before_n, cached_, top_, flags_, handler_, pc_, after_, after_n, \
	flags2_, stores_, stores_n, stale_) { \
	.name = name_, .code = code_, .code_size = size_, .stack_before = before_, .count_before = before_n, \
	.cached = cached_, .top = top_, .flags_before = flags_, .handler = handler_, .pc = pc_, .stack_after = after_, \
	.count_after = after_n, .flags_after = flags2_, .stores = stores_, .stores_count = stores_n, .is_r4_stale = stale_, \
},

static const struct opcode_case CASES[] = {
#include "cpu/jazelle-opcodes.inc"
};

static uint32_t value_resolve(uint32_t value) {
	if ((value & 0xFFFF0000) == OBJECT_TAG)
		return (uint32_t) jazelle.objects[value & 0xFFFF];
	if ((value & 0xFFFF0000) == RETURN_ADDRESS_TAG)
		return (uint32_t) &jazelle.code[value & 0xFFFF];
	return value;
}

static bool value_matches(const char *what, uint32_t index, uint32_t expected, uint32_t actual) {
	if (expected == actual)
		return true;
	printf("#   %s[%u]: expected %08X, got %08X\n", what, (unsigned int) index, (unsigned int) expected,
		(unsigned int) actual);
	return false;
}

static bool memory_matches(const struct opcode_case *test) {
	uint32_t expected_r4 = test->is_r4_stale ? jazelle_local_initial(0) : jazelle.locals[0];
	bool matches = value_matches("r4", 0, expected_r4, jazelle.context.r[4]);

	for (uint32_t area = 0; area <= JAZELLE_OBJECTS; area++) {
		uint32_t words = area == 0 ? JAZELLE_WORDS : JAZELLE_OBJECT_WORDS;

		for (uint32_t i = 0; i < words; i++) {
			uint32_t expected = area == 0 ? jazelle_local_initial(i) : jazelle_object_initial(area - 1, i);
			uint32_t actual = area == 0 ? jazelle.locals[i] : jazelle.objects[area - 1][i];

			for (uint32_t store = 0; store < test->stores_count; store++) {
				if (test->stores[store].area == area && test->stores[store].index == i)
					expected = value_resolve(test->stores[store].value);
			}
			matches &= value_matches(area == 0 ? "local" : "object", i, expected, actual);
		}
	}
	return matches;
}

static bool case_passes(const struct opcode_case *test) {
	uint32_t stack[16];

	for (uint32_t i = 0; i < test->count_before; i++)
		stack[i] = value_resolve(test->stack_before[i]);
	jazelle_prepare(test->code, test->code_size);
	jazelle_stack_set(stack, test->count_before, test->cached, test->top);
	jazelle.context.cpsr |= (uint32_t) test->flags_before << 28;
	jazelle_run();

	bool matches = value_matches("handler", 0, test->handler, jazelle_exit());
	matches &= value_matches("pc", 0, test->pc, jazelle_pc());
	matches &= value_matches("flags", 0, test->flags_after, jazelle.context.cpsr >> 28);
	uint32_t count = jazelle_stack_count();
	if (!value_matches("stack count", 0, test->count_after, count))
		return false;
	for (uint32_t i = 0; i < count; i++)
		matches &= value_matches("stack", i, value_resolve(test->stack_after[i]), jazelle_stack_get(i));
	return matches & memory_matches(test);
}

static void test_wide(void) {
	bool passes = true;

	for (uint32_t opcode = 0; opcode < 256; opcode++) {
		uint8_t code[] = { 0xC4, opcode, 0, 1, 0, 1 };

		jazelle_prepare(code, sizeof(code));
		jazelle_run();
		passes &= value_matches("handler of wide", opcode, JAZELLE_HANDLER(0xC4), jazelle_exit());
		passes &= value_matches("pc of wide", opcode, 0, jazelle_pc());
		test_watchdog_serve();
	}
	test_check("wide uses its handler with every opcode", passes);
}

/* pop and pop2 write the removed words to the stack memory; istore only removes its word from the cache. */
static void test_removed_words(void) {
	static const uint8_t POP[] = { 0x04, 0x57 };
	static const uint8_t POP2[] = { 0x04, 0x05, 0x58 };
	static const uint8_t ISTORE_1[] = { 0x04, 0x3C };
	const uint32_t *stack = &jazelle.stack[JAZELLE_STACK_BASE];

	jazelle_prepare(ISTORE_1, sizeof(ISTORE_1));
	uint32_t untouched = stack[0];
	jazelle_run();
	test_eq_u32("istore_1 leaves the stack memory", untouched, stack[0]);
	jazelle_prepare(POP, sizeof(POP));
	jazelle_run();
	test_eq_u32("pop writes the removed word", 1, stack[0]);
	jazelle_prepare(POP2, sizeof(POP2));
	jazelle_run();
	test_eq_u32("pop2 writes the lower word", 1, stack[0]);
	test_eq_u32("pop2 writes the upper word", 2, stack[1]);
}

int main(void) {
	test_start("Jazelle opcodes");
	jazelle_configure(JAZELLE_DEFAULT, JAZELLE_ARRAY_LAYOUT);
	for (size_t i = 0; i < ARRAY_SIZE(CASES);) {
		const char *name = CASES[i].name;
		uint32_t opcode = CASES[i].code[0];
		bool passes = true;

		for (; i < ARRAY_SIZE(CASES) && CASES[i].code[0] == opcode && CASES[i].name == name; i++) {
			if (!case_passes(&CASES[i])) {
				printf("# %s: case %u failed\n", name, (unsigned int) i);
				passes = false;
			}
			test_watchdog_serve();
		}
		test_check(name, passes);
	}
	test_wide();
	test_removed_words();
	return test_finish();
}
