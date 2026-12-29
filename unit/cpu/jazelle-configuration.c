#include <pmb887x.h>
#include <printf.h>

#include "cpu/jazelle-unit.h"
#include "test.h"

#define QUICK_OPCODE 0xCB
#define ICONST_1 0x04
#define FIRST_CONFIGURABLE_OPCODE 0xCB
#define LAST_CONFIGURABLE_OPCODE 0xFD
#define LAST_OPERATION JAZELLE_PUTSTATIC
#define OPCODE_TABLE_ENTRIES 4
#define LAST_LENGTH_SHIFT 7
#define VALUE_LOW 0x55667788
#define VALUE_HIGH 0x99AABBCC
#define ARRAY_LAYOUT(length_shift, is_length_before, length, data) \
	((length_shift) << 17 | (is_length_before) << 16 | (length) << 12 | (data) << 8)

static uint32_t *const OBJECT = jazelle.objects[1];
static uint32_t *const HANDLE_TARGET = jazelle.objects[2];

static void quick_run(
	uint32_t configuration,
	uint32_t parameters,
	enum jazelle_operation operation,
	uint32_t index,
	const uint32_t *stack,
	uint32_t count
) {
	uint8_t code[] = { QUICK_OPCODE, index >> 8, index & 0xFF };
	uint32_t static_offset = (parameters >> 4) & 15;

	jazelle_configure(configuration, parameters);
	jazelle_opcode_configure(QUICK_OPCODE, operation);
	jazelle_prepare(code, sizeof(code));
	OBJECT[0] = (uint32_t) HANDLE_TARGET;
	jazelle.pool[5] = (uint32_t) &OBJECT[8];
	OBJECT[8 + static_offset] = (uint32_t) &HANDLE_TARGET[4 + static_offset];
	jazelle_stack_set(stack, count, count, count - 1);
	jazelle_run();
}

static void check_completed(uint32_t pc, uint32_t stack_count) {
	test_eq_u32("Handler", JAZELLE_HANDLER(JAZELLE_STOP), jazelle_exit());
	test_eq_u32("Bytecode address", pc, jazelle_pc());
	test_eq_u32("Stack words", stack_count, jazelle_stack_count());
}

static void test_fields(void) {
	/* An index operand of two bytes, or of the first byte only; an object pointer or a handle. */
	static const struct {
		const char *name;
		uint32_t configuration;
		uint32_t index;
		uint32_t object;
	} CASES[] = {
		{ "16-bit index, pointer", JAZELLE_DEFAULT, 0x0005, 1 },
		{ "8-bit index, pointer", JAZELLE_DEFAULT & ~JAZELLE_INDEX_16BIT, 0x05FF, 1 },
		{ "16-bit index, handle", JAZELLE_DEFAULT & ~JAZELLE_OBJECT_POINTERS, 0x0005, 2 },
		{ "8-bit index, handle", JAZELLE_DEFAULT & ~JAZELLE_OBJECT_POINTERS & ~JAZELLE_INDEX_16BIT, 0x05FF, 2 },
	};
	uint32_t stack[] = { (uint32_t) OBJECT, VALUE_LOW, VALUE_HIGH };

	for (size_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		const uint32_t *object = jazelle.objects[CASES[i].object];

		test_category(CASES[i].name);
		quick_run(CASES[i].configuration, JAZELLE_ARRAY_LAYOUT, JAZELLE_GETFIELD, CASES[i].index, stack, 1);
		check_completed(3, 1);
		test_eq_u32("getfield", jazelle_object_initial(CASES[i].object, 5), jazelle_stack_get(0));

		quick_run(CASES[i].configuration, JAZELLE_ARRAY_LAYOUT, JAZELLE_GETFIELD2, CASES[i].index, stack, 1);
		check_completed(3, 2);
		test_eq_u32("getfield2 low word", jazelle_object_initial(CASES[i].object, 5), jazelle_stack_get(0));
		test_eq_u32("getfield2 high word", jazelle_object_initial(CASES[i].object, 6), jazelle_stack_get(1));

		quick_run(CASES[i].configuration, JAZELLE_ARRAY_LAYOUT, JAZELLE_PUTFIELD, CASES[i].index, stack, 2);
		check_completed(3, 0);
		test_eq_u32("putfield", VALUE_LOW, object[5]);
		test_eq_u32("putfield keeps the next word", jazelle_object_initial(CASES[i].object, 6), object[6]);

		quick_run(CASES[i].configuration, JAZELLE_ARRAY_LAYOUT, JAZELLE_PUTFIELD2, CASES[i].index, stack, 3);
		check_completed(3, 0);
		test_eq_u32("putfield2 low word", VALUE_LOW, object[5]);
		test_eq_u32("putfield2 high word", VALUE_HIGH, object[6]);
	}
}

static void test_null_fields(void) {
	static const uint32_t STACK[] = { 0, VALUE_LOW, VALUE_HIGH };
	static const uint32_t COUNTS[] = {
		[JAZELLE_GETFIELD] = 1, [JAZELLE_PUTFIELD] = 2, [JAZELLE_GETFIELD2] = 1, [JAZELLE_PUTFIELD2] = 3,
	};

	test_category("Null object");
	for (uint32_t operation = 0; operation < ARRAY_SIZE(COUNTS); operation++) {
		quick_run(JAZELLE_DEFAULT, JAZELLE_ARRAY_LAYOUT, operation, 5, STACK, COUNTS[operation]);
		test_eq_u32("Handler", JAZELLE_HANDLER_NULL_POINTER, jazelle_exit());
		test_eq_u32("Bytecode address", 0, jazelle_pc());
		test_eq_u32("The stack stays cached", COUNTS[operation], jazelle_cached_count());
	}
}

static void test_constants(void) {
	static const uint32_t STACK[] = { 0x11 };

	test_category("Constant pool");
	quick_run(JAZELLE_DEFAULT, JAZELLE_ARRAY_LAYOUT, JAZELLE_LDC, 0x0700 | ICONST_1, STACK, 1);
	check_completed(3, 3);
	test_eq_u32("ldc has an 8-bit index", 0xC0007, jazelle_stack_get(1));
	test_eq_u32("ldc has one operand byte", 1, jazelle_stack_get(2));
	quick_run(JAZELLE_DEFAULT, JAZELLE_ARRAY_LAYOUT, JAZELLE_LDC_W, 0x0009, STACK, 1);
	check_completed(3, 2);
	test_eq_u32("ldc_w has a 16-bit index", 0xC0009, jazelle_stack_get(1));
	quick_run(JAZELLE_DEFAULT, JAZELLE_ARRAY_LAYOUT, JAZELLE_LDC2_W, 0x0009, STACK, 1);
	check_completed(3, 3);
	test_eq_u32("ldc2_w low word", 0xC0009, jazelle_stack_get(1));
	test_eq_u32("ldc2_w high word", 0xC000A, jazelle_stack_get(2));
}

/* The constant pool entry points to a word that holds the address of the static field. */
static void test_statics(void) {
	static const uint32_t STACK[] = { 0x11, VALUE_LOW };

	for (uint32_t offset = 0; offset < 16; offset += 5) {
		uint32_t parameters = JAZELLE_ARRAY_LAYOUT | offset << 4;

		test_category("Static fields");
		printf("# Offset %u\n", (unsigned int) offset);
		quick_run(JAZELLE_DEFAULT, parameters, JAZELLE_GETSTATIC, 5, STACK, 1);
		check_completed(3, 2);
		test_eq_u32("getstatic", HANDLE_TARGET[4 + offset], jazelle_stack_get(1));
		quick_run(JAZELLE_DEFAULT, parameters, JAZELLE_PUTSTATIC, 5, STACK, 2);
		check_completed(3, 1);
		test_eq_u32("putstatic", VALUE_LOW, HANDLE_TARGET[4 + offset]);
	}
}

/* The pool entry points to the static fields, not to a word with their address. */
static void test_static_pointers(void) {
	static const uint32_t STACK[] = { 0x11, VALUE_LOW };
	uint32_t configuration = JAZELLE_DEFAULT | JAZELLE_STATIC_POINTERS;

	for (uint32_t offset = 0; offset < 16; offset += 5) {
		uint32_t parameters = JAZELLE_ARRAY_LAYOUT | offset << 4;

		test_category("Static pointers");
		printf("# Offset %u\n", (unsigned int) offset);
		quick_run(configuration, parameters, JAZELLE_GETSTATIC, 5, STACK, 1);
		check_completed(3, 2);
		test_eq_u32("getstatic", OBJECT[8 + offset], jazelle_stack_get(1));
		quick_run(configuration, parameters, JAZELLE_PUTSTATIC, 5, STACK, 2);
		check_completed(3, 1);
		test_eq_u32("putstatic", VALUE_LOW, OBJECT[8 + offset]);
	}
}

static void test_object_offset(void) {
	uint32_t stack[] = { (uint32_t) OBJECT, VALUE_LOW };

	test_category("Object data offset");
	for (uint32_t offset = 5; offset < 16; offset += 5) {
		printf("# Offset %u\n", (unsigned int) offset);
		quick_run(JAZELLE_DEFAULT, JAZELLE_ARRAY_LAYOUT | offset, JAZELLE_GETFIELD, 5, stack, 1);
		test_eq_u32("getfield", OBJECT[5 + offset], jazelle_stack_get(0));
		quick_run(JAZELLE_DEFAULT, JAZELLE_ARRAY_LAYOUT | offset, JAZELLE_PUTFIELD, 5, stack, 2);
		test_eq_u32("putfield", VALUE_LOW, OBJECT[5 + offset]);
	}
}

static uint32_t ldc_w_exit(uint32_t opcode) {
	uint8_t code[] = { opcode, 0, 9 };

	jazelle_prepare(code, sizeof(code));
	jazelle_run();
	return jazelle_exit();
}

static uint32_t quick_opcode_exit(uint32_t opcode, uint32_t operation) {
	jazelle_configure(JAZELLE_DEFAULT, JAZELLE_ARRAY_LAYOUT);
	jazelle_register_write(JAZELLE_OPCODE_TABLE, (opcode & 0x3F) << 10 | operation);
	return ldc_w_exit(opcode);
}

static void test_opcode_table(void) {
	test_category("Opcode table");
	for (uint32_t opcode = 0xC0; opcode < 0xFF; opcode++) {
		bool is_configurable = opcode >= FIRST_CONFIGURABLE_OPCODE && opcode <= LAST_CONFIGURABLE_OPCODE;
		if (opcode == 0xC6 || opcode == 0xC7)
			continue;
		printf("# Opcode %02X\n", (unsigned int) opcode);
		test_eq_u32("Exit", JAZELLE_HANDLER(is_configurable ? JAZELLE_STOP : opcode),
			quick_opcode_exit(opcode, JAZELLE_LDC_W));
	}
	for (uint32_t operation = LAST_OPERATION + 1; operation < 16; operation++)
		test_eq_u32("Operations 9-15 use the opcode handler", JAZELLE_HANDLER(QUICK_OPCODE),
			quick_opcode_exit(QUICK_OPCODE, operation));

	jazelle_configure(JAZELLE_DEFAULT, JAZELLE_ARRAY_LAYOUT);
	for (uint32_t i = 0; i < OPCODE_TABLE_ENTRIES + 2; i++)
		jazelle_opcode_configure(LAST_CONFIGURABLE_OPCODE - i, JAZELLE_LDC_W);
	for (uint32_t i = 0; i < OPCODE_TABLE_ENTRIES + 2; i++) {
		uint32_t opcode = LAST_CONFIGURABLE_OPCODE - i;
		test_eq_u32("Four entries are kept", JAZELLE_HANDLER(i < OPCODE_TABLE_ENTRIES ? JAZELLE_STOP : opcode),
			ldc_w_exit(opcode));
	}
	jazelle_register_write(JAZELLE_ID, 0);
	test_eq_u32("A write to the ID clears the table", JAZELLE_HANDLER(LAST_CONFIGURABLE_OPCODE),
		ldc_w_exit(LAST_CONFIGURABLE_OPCODE));
}

static void test_opcode_table_slots(void) {
	static const struct {
		const char *name;
		uint32_t entry;
		uint32_t last_exit;
	} CASES[] = {
		{ "Operation 9 takes no entry", 0x14 << 10 | 9, JAZELLE_HANDLER(JAZELLE_STOP) },
		{ "Opcode C0 takes an entry", 0x00 << 10 | JAZELLE_LDC_W, JAZELLE_HANDLER(0xD3) },
		{ "Opcode FE takes an entry", 0x3E << 10 | JAZELLE_LDC_W, JAZELLE_HANDLER(0xD3) },
	};

	test_category("Opcode table entries");
	for (size_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		jazelle_configure(JAZELLE_DEFAULT, JAZELLE_ARRAY_LAYOUT);
		jazelle_register_write(JAZELLE_OPCODE_TABLE, CASES[i].entry);
		for (uint32_t opcode = 0xD0; opcode < 0xD0 + OPCODE_TABLE_ENTRIES; opcode++)
			jazelle_opcode_configure(opcode, JAZELLE_LDC_W);
		test_eq_u32("The third opcode is configured", JAZELLE_HANDLER(JAZELLE_STOP), ldc_w_exit(0xD2));
		test_eq_u32(CASES[i].name, CASES[i].last_exit, ldc_w_exit(0xD3));
	}

	/* 4 (ldc) | 1 (putfield) = 5 (ldc_w) */
	jazelle_configure(JAZELLE_DEFAULT, JAZELLE_ARRAY_LAYOUT);
	jazelle_opcode_configure(QUICK_OPCODE, JAZELLE_LDC);
	jazelle_opcode_configure(QUICK_OPCODE, JAZELLE_PUTFIELD);
	ldc_w_exit(QUICK_OPCODE);
	test_eq_u32("Two entries of one opcode are combined with OR", 0xC0009, jazelle_stack_get(0));
}

static void test_array_layout(void) {
	static const uint8_t IALOAD[] = { 0x2E };
	static const uint8_t ARRAYLENGTH[] = { 0xBE };
	uint32_t stack[] = { (uint32_t) &OBJECT[4], 2 };
	static const struct {
		const char *name;
		uint32_t parameters;
		int32_t length_word;
		int32_t data_word;
		uint32_t length_shift;
	} CASES[] = {
		{ "Length at word 1, data at word 2", ARRAY_LAYOUT(0, 0, 1, 2), 5, 6, 0 },
		{ "Length at word 0, data at word 1", ARRAY_LAYOUT(0, 0, 0, 1), 4, 5, 0 },
		{ "Length at word -2, data at word 0", ARRAY_LAYOUT(0, 1, 2, 0), 2, 4, 0 },
		{ "Length at word 10, data at word 5", ARRAY_LAYOUT(0, 0, 10, 5), 14, 9, 0 },
		{ "Length at word -15, data at word 15", ARRAY_LAYOUT(0, 1, 15, 15), -11, 19, 0 },
		{ "Length shifted by 3", ARRAY_LAYOUT(3, 0, 1, 2), 5, 6, 3 },
		{ "Length shifted by 7", ARRAY_LAYOUT(LAST_LENGTH_SHIFT, 0, 1, 2), 5, 6, LAST_LENGTH_SHIFT },
	};

	for (size_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		test_category(CASES[i].name);
		jazelle_configure(JAZELLE_DEFAULT, CASES[i].parameters);
		jazelle_prepare(ARRAYLENGTH, sizeof(ARRAYLENGTH));
		jazelle_stack_set(stack, 1, 1, 0);
		jazelle_run();
		test_eq_u32("arraylength", jazelle_object_initial(1, CASES[i].length_word) >> CASES[i].length_shift,
			jazelle_stack_get(0));

		for (uint32_t length = 2; length < 4; length++) {
			jazelle_prepare(IALOAD, sizeof(IALOAD));
			OBJECT[CASES[i].length_word] = length << CASES[i].length_shift;
			jazelle_stack_set(stack, 2, 2, 1);
			jazelle_run();
			test_eq_u32("Bounds", length == 2 ? JAZELLE_HANDLER_ARRAY_BOUNDS : JAZELLE_HANDLER(JAZELLE_STOP),
				jazelle_exit());
			if (length == 3)
				test_eq_u32("iaload", jazelle_object_initial(1, CASES[i].data_word + 2), jazelle_stack_get(0));
		}
	}
}

static void test_length_shift_limit(void) {
	static const uint8_t ARRAYLENGTH[] = { 0xBE };
	static const uint32_t SHIFTS[] = { LAST_LENGTH_SHIFT + 1, 31 };
	uint32_t stack[] = { (uint32_t) OBJECT };

	test_category("Length shift above 7");
	for (size_t i = 0; i < ARRAY_SIZE(SHIFTS); i++) {
		jazelle_configure(JAZELLE_DEFAULT, ARRAY_LAYOUT(SHIFTS[i], 0, 1, 2));
		jazelle_prepare(ARRAYLENGTH, sizeof(ARRAYLENGTH));
		jazelle_stack_set(stack, 1, 1, 0);
		jazelle_run();
		test_eq_u32("arraylength uses its handler", JAZELLE_HANDLER(0xBE), jazelle_exit());
	}
}

/* The word at the data offset points to the elements; the length stays in the object. */
static void test_array_handles(void) {
	static const uint8_t ARRAYLENGTH[] = { 0xBE };
	static const uint8_t IALOAD[] = { 0x2E };

	test_category("Array handles");
	for (uint32_t index = 0; index < 4; index += 3) {
		uint32_t stack[] = { (uint32_t) OBJECT, index };

		jazelle_configure(JAZELLE_DEFAULT & ~JAZELLE_ARRAY_POINTERS, JAZELLE_ARRAY_LAYOUT);
		jazelle_prepare(ARRAYLENGTH, sizeof(ARRAYLENGTH));
		jazelle_stack_set(stack, 1, 1, 0);
		jazelle_run();
		check_completed(1, 1);
		test_eq_u32("arraylength", JAZELLE_ARRAY_LENGTH, jazelle_stack_get(0));

		jazelle_prepare(IALOAD, sizeof(IALOAD));
		OBJECT[2] = (uint32_t) HANDLE_TARGET;
		jazelle_stack_set(stack, 2, 2, 1);
		jazelle_run();
		check_completed(1, 1);
		test_eq_u32("iaload", jazelle_object_initial(2, index), jazelle_stack_get(0));
	}
}

static void test_null_handle_targets(void) {
	static const uint8_t IALOAD[] = { 0x2E };
	uint32_t stack[] = { (uint32_t) OBJECT, 1 };

	test_category("Handles with a null target");
	jazelle_configure(JAZELLE_DEFAULT & ~JAZELLE_OBJECT_POINTERS & ~JAZELLE_ARRAY_POINTERS, JAZELLE_ARRAY_LAYOUT);
	jazelle_opcode_configure(QUICK_OPCODE, JAZELLE_GETFIELD);
	for (uint32_t is_array = 0; is_array < 2; is_array++) {
		static const uint8_t GETFIELD[] = { QUICK_OPCODE, 0, 5 };

		jazelle_prepare(is_array ? IALOAD : GETFIELD, is_array ? sizeof(IALOAD) : sizeof(GETFIELD));
		OBJECT[0] = 0;
		OBJECT[2] = 0;
		jazelle_stack_set(stack, is_array + 1, is_array + 1, is_array);
		jazelle_run();
		test_eq_u32(is_array ? "iaload has no null check" : "getfield has no null check",
			JAZELLE_HANDLER(JAZELLE_STOP), jazelle_exit());
		test_eq_u32("Word near address 0", MMIO32((is_array ? 1 : 5) * 4), jazelle_stack_get(0));
	}
}

static void test_every_array_handle(void) {
	enum outcome {
		OUTCOME_ELEMENT,
		OUTCOME_NULL,
		OUTCOME_BOUNDS,
		OUTCOMES_COUNT,
	};
	static const uint32_t HANDLERS[OUTCOMES_COUNT] = {
		JAZELLE_HANDLER(JAZELLE_STOP), JAZELLE_HANDLER_NULL_POINTER, JAZELLE_HANDLER_ARRAY_BOUNDS,
	};
	/* `words` are on the stack after a load and at `word_index` of the array after a store. */
	static const struct {
		uint8_t opcode;
		uint8_t index;
		uint8_t operands;
		bool is_store;
		uint8_t word_index;
		uint8_t words_count;
		uint32_t words[2];
	} OPCODES[] = {
		{ 0x2E, 3, 2, false, 0, 1, { 0xA4958677 } },
		{ 0x2F, 3, 2, false, 0, 2, { 0xA798897A, 0xA8998A7B } },
		{ 0x30, 3, 2, false, 0, 1, { 0xA4958677 } },
		{ 0x31, 3, 2, false, 0, 2, { 0xA798897A, 0xA8998A7B } },
		{ 0x32, 3, 2, false, 0, 1, { 0xA4958677 } },
		{ 0x33, 3, 2, false, 0, 1, { 0xFFFFFFA1 } },
		{ 0x34, 5, 2, false, 0, 1, { 0x0000A394 } },
		{ 0x35, 5, 2, false, 0, 1, { 0xFFFFA394 } },
		{ 0x4F, 3, 3, true, 3, 1, { 0x89ABCDEF } },
		{ 0x50, 3, 4, true, 6, 2, { 0x89ABCDEF, 0x01234567 } },
		{ 0x51, 3, 3, true, 3, 1, { 0x89ABCDEF } },
		{ 0x52, 3, 4, true, 6, 2, { 0x89ABCDEF, 0x01234567 } },
		{ 0x54, 3, 3, true, 0, 1, { 0xEF928374 } },
		{ 0x55, 5, 3, true, 2, 1, { 0xCDEF8576 } },
		{ 0x56, 5, 3, true, 2, 1, { 0xCDEF8576 } },
	};

	jazelle_configure(JAZELLE_DEFAULT & ~JAZELLE_ARRAY_POINTERS, JAZELLE_ARRAY_LAYOUT);
	for (size_t i = 0; i < ARRAY_SIZE(OPCODES); i++) {
		uint32_t operands = OPCODES[i].operands;

		test_category("Array opcodes with handles");
		printf("# Opcode %02X\n", (unsigned int) OPCODES[i].opcode);
		for (enum outcome outcome = OUTCOME_ELEMENT; outcome < OUTCOMES_COUNT; outcome++) {
			uint32_t stack[] = {
				outcome == OUTCOME_NULL ? 0 : (uint32_t) OBJECT,
				outcome == OUTCOME_BOUNDS ? JAZELLE_ARRAY_LENGTH : OPCODES[i].index,
				0x89ABCDEF,
				0x01234567,
			};

			jazelle_prepare(&OPCODES[i].opcode, 1);
			OBJECT[2] = (uint32_t) HANDLE_TARGET;
			jazelle_stack_set(stack, operands, operands, operands - 1);
			jazelle_run();
			test_eq_u32("Handler", HANDLERS[outcome], jazelle_exit());
			if (outcome != OUTCOME_ELEMENT) {
				test_eq_u32("The operands stay on the stack", operands, jazelle_cached_count());
				continue;
			}
			test_eq_u32("Stack words", OPCODES[i].is_store ? 0 : OPCODES[i].words_count, jazelle_stack_count());
			for (uint32_t word = 0; word < OPCODES[i].words_count; word++) {
				test_eq_u32(OPCODES[i].is_store ? "Stored word" : "Loaded word", OPCODES[i].words[word],
					OPCODES[i].is_store ? HANDLE_TARGET[OPCODES[i].word_index + word] : jazelle_stack_get(word));
			}
		}
	}
}

static void test_arrays_disabled(void) {
	uint32_t stack[] = { (uint32_t) jazelle.objects[1], 1, 0x33, 0x44 };

	test_category("Arrays disabled");
	jazelle_configure(JAZELLE_DEFAULT | JAZELLE_NO_ARRAYS, JAZELLE_ARRAY_LAYOUT);
	for (uint32_t opcode = 0x2E; opcode <= 0xBE; opcode++) {
		if ((opcode > 0x35 && opcode < 0x4F) || (opcode > 0x56 && opcode < 0xBE))
			continue;
		uint8_t code[] = { opcode };
		jazelle_prepare(code, sizeof(code));
		jazelle_stack_set(stack, 4, 4, 3);
		jazelle_run();
		test_eq_u32("Opcode handler", JAZELLE_HANDLER(opcode), jazelle_exit());
	}
}

int main(void) {
	test_start("Jazelle configuration");
	test_fields();
	test_null_fields();
	test_constants();
	test_statics();
	test_static_pointers();
	test_object_offset();
	test_opcode_table();
	test_opcode_table_slots();
	test_array_layout();
	test_length_shift_limit();
	test_array_handles();
	test_every_array_handle();
	test_null_handle_targets();
	test_arrays_disabled();
	return test_finish();
}
