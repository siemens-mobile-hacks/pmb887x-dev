#include <pmb887x.h>
#include <printf.h>

#include "cpu/move-unit.h"
#include "test.h"

#define MOVE_ID_VALUE 0x41001020
#define ACCUMULATOR_MAX 0x3FFF
#define LINE_WORDS 2

static uint32_t memory[256] __attribute__((aligned(1024)));

static uint32_t execute(uint32_t instruction, uint32_t r0) {
	struct cpu_context context;

	move_context_reset(&context);
	context.r[0] = r0;
	cpu_execute(&context, instruction);
	test_check_invariant("Instruction completes", context.exit == CPU_EXIT_SWI);
	return context.r[0];
}

static void memory_fill_bytes(void) {
	for (uint32_t i = 0; i < sizeof(memory); i++)
		((uint8_t *) memory)[i] = (uint8_t) i;
}

static void test_registers(void) {
	test_category("Registers");
	test_id_u32("MOVE CR_ID", MOVE_ID_VALUE, move_register_read(MOVE_ID));

	move_reset();
	move_register_write(MOVE_ID, 0);
	test_eq_u32("CR_ID ignores writes", MOVE_ID_VALUE, move_register_read(MOVE_ID));

	move_register_write(MOVE_BYTE_OFFSET, 0xA8001236);
	test_eq_u32("CR_BYO keeps the byte offset of an address", 2, move_register_read(MOVE_BYTE_OFFSET));
	move_register_write(MOVE_ACCUMULATOR, 0x7FFF1158);
	test_eq_u32("CR_ACC is 14 bits wide", 0x1158, move_register_read(MOVE_ACCUMULATOR));
	move_register_write(MOVE_LINE_INDEX, 0xFFFFFFFD);
	test_eq_u32("CR_IDX is 3 bits wide", 5, move_register_read(MOVE_LINE_INDEX));
	move_register_write(MOVE_CONFIGURATION, 1);
	test_eq_u32("CR_CFG", 1, move_register_read(MOVE_CONFIGURATION));
	move_buffer_write(5 * LINE_WORDS, 0x11111111);
	move_buffer_write(5 * LINE_WORDS + 1, 0x22222222);

	test_category("Reserved registers");
	test_eq_u32("Register 3 combines CR_CFG and CR_BYO", 3, move_register_read(3));
	test_eq_u32("Register 5 reads the second word of the current line", 0x22222222, move_register_read(5));
	test_eq_u32("Register 6 combines CR_IDX and CR_ACC", 0x115D, move_register_read(6));
	move_register_write(3, 0);
	move_register_write(5, 0);
	move_register_write(6, 0);
	test_eq_u32("CR_CFG after reserved writes", 1, move_register_read(MOVE_CONFIGURATION));
	test_eq_u32("CR_BYO after reserved writes", 2, move_register_read(MOVE_BYTE_OFFSET));
	test_eq_u32("CR_IDX after reserved writes", 5, move_register_read(MOVE_LINE_INDEX));
	test_eq_u32("CR_ACC after reserved writes", 0x1158, move_register_read(MOVE_ACCUMULATOR));
	test_eq_u32("Block buffer after reserved writes", 0x22222222, move_buffer_read(5 * LINE_WORDS + 1));
}

static void test_flags_transfer(void) {
	struct cpu_context context;

	test_category("UMRC to r15");
	move_context_reset(&context);
	context.cpsr |= CPU_FLAG_CARRY;
	cpu_execute(&context, UMRC(MOVE_ID) | 15 << 12);
	test_eq_u32("Flags are bits 31:28 of CR_ID", CPU_FLAG_ZERO, context.cpsr & 0xF0000000);
	test_eq_u32("Execution continues", cpu_execute_address() + 4, context.r[15]);
}

static void test_user_mode(void) {
	struct cpu_context context;

	test_category("User mode");
	move_reset();
	memory_fill_bytes();

	move_context_reset(&context);
	context.cpsr = CPU_MODE_USER;
	context.r[0] = 0x123;
	cpu_execute(&context, UMCR(MOVE_ACCUMULATOR));
	test_eq_u32("UMCR completes", CPU_EXIT_SWI, context.exit);
	context.r[0] = (uint32_t) memory;
	cpu_execute(&context, USALD_R0);
	test_eq_u32("USALD completes", CPU_EXIT_SWI, context.exit);
	cpu_execute(&context, UMRC(MOVE_ACCUMULATOR));
	test_eq_u32("UMRC completes", CPU_EXIT_SWI, context.exit);
	test_eq_u32("Accumulated result", 0x123 + 0 + 1 + 2 + 3 + 4 + 5 + 6 + 7, context.r[0]);
}

static void test_block_buffer(void) {
	test_category("Block buffer");
	move_reset();
	move_register_write(MOVE_CONFIGURATION, MOVE_INDEX_INCREMENT);
	for (uint32_t word = 0; word < 16; word++)
		move_buffer_write(word, 0x01010101 * word);
	test_eq_u32("UMBBR leaves CR_IDX", 0, move_register_read(MOVE_LINE_INDEX));
	for (uint32_t word = 0; word < 16; word++)
		test_eq_u32("UMRBB reads the written word", 0x01010101 * word, move_buffer_read(word));

	move_reset();
	memory_fill_bytes();
	execute(UBBLD_R0, (uint32_t) memory);
	execute(UBBLD_R0, (uint32_t) (memory + 4));
	test_eq_u32("Second UBBLD without increment replaces word 0", 0x13121110, move_buffer_read(0));
	test_eq_u32("Second UBBLD without increment replaces word 1", 0x17161514, move_buffer_read(1));
	test_eq_u32("Next line is untouched", 0, move_buffer_read(2));
	test_eq_u32("CR_IDX without increment", 0, move_register_read(MOVE_LINE_INDEX));

	move_reset();
	move_register_write(MOVE_CONFIGURATION, MOVE_INDEX_INCREMENT);
	move_register_write(MOVE_LINE_INDEX, 3);
	for (uint32_t line = 0; line < 8; line++)
		execute(UBBLD_R0, (uint32_t) (memory + line * LINE_WORDS));
	test_eq_u32("CR_IDX wraps after 8 lines", 3, move_register_read(MOVE_LINE_INDEX));
	for (uint32_t line = 0; line < 8; line++) {
		uint32_t target = ((line + 3) & 7) * LINE_WORDS;
		test_eq_u32("Line word 0", 0x03020100 + 0x08080808 * line, move_buffer_read(target));
		test_eq_u32("Line word 1", 0x07060504 + 0x08080808 * line, move_buffer_read(target + 1));
	}
}

static void test_byte_differences(void) {
	test_category("Difference of every byte");
	for (uint32_t byte = 0; byte < 8; byte++) {
		uint32_t shift = (byte & 3) * 8;

		move_reset();
		memory[0] = 0;
		memory[1] = 0;
		move_buffer_write(byte / 4, 0xFFU << shift);
		execute(USALD_R0, (uint32_t) memory);
		test_eq_u32("Block 255, reference 0", 255, move_register_read(MOVE_ACCUMULATOR));

		move_buffer_write(byte / 4, 0x01U << shift);
		memory[byte / 4] = 0x03U << shift;
		execute(USALD_R0, (uint32_t) memory);
		test_eq_u32("Block 1, reference 3 is added", 257, move_register_read(MOVE_ACCUMULATOR));

		move_buffer_write(byte / 4, 0x80U << shift);
		memory[byte / 4] = 0x7FU << shift;
		execute(USALD_R0, (uint32_t) memory);
		test_eq_u32("Block 128, reference 127 is added", 258, move_register_read(MOVE_ACCUMULATOR));
	}
}

static void test_accumulator_limit(void) {
	static const struct {
		uint32_t start;
		uint32_t reference;
		uint32_t result;
	} CASES[] = {
		{ ACCUMULATOR_MAX - 1, 0x00000001, ACCUMULATOR_MAX },
		{ ACCUMULATOR_MAX, 0x00000001, 0 },
		{ ACCUMULATOR_MAX, 0xFFFFFFFF, 1019 },
	};

	test_category("Accumulator limit");
	move_reset();
	move_register_write(MOVE_CONFIGURATION, MOVE_INDEX_INCREMENT);
	memory[0] = memory[1] = 0xFFFFFFFF;
	for (uint32_t line = 0; line < 8; line++)
		execute(USALD_R0, (uint32_t) memory);
	test_eq_u32("Largest 8x8 block", 64 * 255, move_register_read(MOVE_ACCUMULATOR));

	move_reset();
	memory[1] = 0;
	for (size_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		move_register_write(MOVE_ACCUMULATOR, CASES[i].start);
		memory[0] = CASES[i].reference;
		execute(USALD_R0, (uint32_t) memory);
		test_eq_u32("Sum wraps at 14 bits", CASES[i].result, move_register_read(MOVE_ACCUMULATOR));
	}
}

static void test_byte_offset(void) {
	/* Only the selected eight bytes count: 2^n marks byte n of the first eleven bytes. */
	static const uint8_t MARKS[12] = { 1, 2, 4, 8, 16, 32, 64, 128, 3, 5, 9, 17 };
	static const uint32_t SUMS[4] = { 255, 257, 260, 265 };

	test_category("Byte offset");
	for (uint32_t offset = 0; offset < 4; offset++) {
		for (uint32_t address_bits = 0; address_bits < 4; address_bits++) {
			move_reset();
			for (size_t i = 0; i < sizeof(MARKS); i++)
				((uint8_t *) memory)[i] = MARKS[i];
			move_register_write(MOVE_BYTE_OFFSET, offset);
			execute(USALD_R0, (uint32_t) memory + address_bits);
			test_eq_u32("CR_BYO selects the bytes, address bits 1:0 do not", SUMS[offset],
				move_register_read(MOVE_ACCUMULATOR));
		}
	}
}

static void test_addressing(void) {
	static const struct {
		const char *name;
		uint32_t bits;
		int32_t loaded;
		int32_t base;
	} CASES[] = {
		{ "[r0]", 0x01800000, 0, 0 },
		{ "[r0, #8]", 0x01800002, 8, 0 },
		{ "[r0, #-8]", 0x01000002, -8, 0 },
		{ "[r0, #8]!", 0x01A00002, 8, 8 },
		{ "[r0, #-8]!", 0x01200002, -8, -8 },
		{ "[r0], #8", 0x00A00002, 0, 8 },
		{ "[r0], #-8", 0x00200002, 0, -8 },
		{ "[r0], {2}", 0x00800002, 0, 0 },
		{ "[r0, #1020]", 0x018000FF, 1020, 0 },
	};
	static uint32_t field[514];
	uint32_t base = (uint32_t) (field + 256);

	test_category("Addressing");
	for (uint32_t i = 0; i < ARRAY_SIZE(field); i++)
		field[i] = i;
	for (size_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		uint32_t instruction = (UBBLD_R0 & ~0x01A00000U) | CASES[i].bits;
		uint32_t first = 256 + CASES[i].loaded / 4;

		printf("# %s\n", CASES[i].name);
		move_reset();
		test_eq_u32("UBBLD base", base + CASES[i].base, execute(instruction, base));
		test_eq_u32("UBBLD word 0", first, move_buffer_read(0));
		test_eq_u32("UBBLD word 1", first + 1, move_buffer_read(1));

		move_reset();
		test_eq_u32("USALD base", base + CASES[i].base, execute(instruction | 1 << 12, base));
		test_eq_u32("USALD sum", (first & 0xFF) + (first >> 8) + ((first + 1) & 0xFF) + ((first + 1) >> 8),
			move_register_read(MOVE_ACCUMULATOR));
	}
}

static void test_condition(void) {
	test_category("Failed condition");
	move_reset();
	move_register_write(MOVE_CONFIGURATION, MOVE_INDEX_INCREMENT);
	memory_fill_bytes();
	test_eq_u32("UBBLDEQ keeps the base", (uint32_t) memory, execute(0x0CF08802, (uint32_t) memory));
	execute(0x0CF09802, (uint32_t) memory);
	execute(0x0E070810, 0x55);
	test_eq_u32("UMRCEQ keeps Rd", 0x55, execute(0x0E100810, 0x55));
	test_eq_u32("Block buffer", 0, move_buffer_read(1));
	test_eq_u32("CR_IDX", 0, move_register_read(MOVE_LINE_INDEX));
	test_eq_u32("CR_ACC", 0, move_register_read(MOVE_ACCUMULATOR));
}

static void test_random_blocks(void) {
	/* { seed, byte offset, sum }: xorshift32 words, 8x8 block then 16 bytes per reference line, summed on the host. */
	static const struct {
		uint32_t seed;
		uint32_t byte_offset;
		uint32_t sum;
	} CASES[] = {
		{ 0x12345678, 0, 5145 },
		{ 0x9E3779B9, 1, 5338 },
		{ 0xDEADBEEF, 2, 5880 },
		{ 0x00000001, 3, 5276 },
		{ 0x80000001, 0, 4805 },
		{ 0x7FFFFFFF, 1, 5181 },
		{ 0xCAFEBABE, 2, 6278 },
		{ 0x0BADF00D, 3, 5045 },
	};

	test_category("Pseudo-random blocks");
	for (size_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		uint32_t value = CASES[i].seed;

		for (uint32_t word = 0; word < 16 + 36; word++) {
			value ^= value << 13;
			value ^= value >> 17;
			value ^= value << 5;
			memory[word] = value;
		}
		move_reset();
		move_register_write(MOVE_CONFIGURATION, MOVE_INDEX_INCREMENT);
		move_register_write(MOVE_BYTE_OFFSET, CASES[i].byte_offset);
		for (uint32_t line = 0; line < 8; line++)
			execute(UBBLD_R0, (uint32_t) (memory + line * LINE_WORDS));
		for (uint32_t line = 0; line < 8; line++)
			execute(USALD_R0, (uint32_t) (memory + 16 + line * 4));
		test_eq_u32("Sum of absolute differences", CASES[i].sum, move_register_read(MOVE_ACCUMULATOR));
	}
}

int main(void) {
	test_start("MOVE coprocessor");
	test_registers();
	test_flags_transfer();
	test_user_mode();
	test_block_buffer();
	test_byte_differences();
	test_accumulator_limit();
	test_byte_offset();
	test_addressing();
	test_condition();
	test_random_blocks();
	return test_finish();
}
