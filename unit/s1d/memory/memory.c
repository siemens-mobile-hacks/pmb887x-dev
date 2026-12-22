#include <pmb887x.h>

#include "s1d/common/s1d.h"
#include "test.h"

#define PAGE_SIZE 0x10000U
#define BLOCK_WORDS 256U

static uint16_t written[BLOCK_WORDS];
static uint16_t actual[BLOCK_WORDS];

static void fill_pattern(uint16_t seed) {
	for (uint32_t i = 0; i < BLOCK_WORDS; i++)
		written[i] = (i * 0x2D + seed) ^ (i << 7);
}

static void check_block(const char *name, uint32_t address, uint16_t seed) {
	fill_pattern(seed);
	s1d_memory_write(address, written, sizeof(written));
	s1d_memory_read(address, actual, sizeof(actual));
	test_eq_memory(name, written, actual, sizeof(written));
}

static void test_blocks(void) {
	test_category("Blocks");
	check_block("first block", 0, 0x53);
	check_block("block across the 64 KiB page", PAGE_SIZE - sizeof(written) / 2, 0x1234);
	check_block("last block", s1d_memory_size - sizeof(written), 0xBEEF);

	fill_pattern(0x53);
	s1d_memory_read(0, actual, sizeof(actual));
	test_eq_memory("first block is kept", written, actual, sizeof(written));
}

static void test_single_word(void) {
	static const uint16_t BEFORE[] = { 0x1111, 0x2222, 0x3333 };
	static const uint16_t WORD = 0xA55A;
	static const uint16_t EXPECTED[] = { 0x1111, 0xA55A, 0x3333 };
	uint16_t after[ARRAY_SIZE(EXPECTED)];

	test_category("Single word");
	s1d_memory_write(0x200, BEFORE, sizeof(BEFORE));
	s1d_memory_write(0x202, &WORD, sizeof(WORD));
	s1d_memory_read(0x200, after, sizeof(after));
	test_eq_memory("neighbours are kept", EXPECTED, after, sizeof(EXPECTED));
}

int main(void) {
	test_start("S1D memory");
	s1d_init();
	s1d_start();
	test_blocks();
	test_single_word();
	return test_finish();
}
