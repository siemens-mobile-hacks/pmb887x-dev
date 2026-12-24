#include "memory.h"

#include <pmb887x.h>

#include "mmu.h"
#include "test.h"

#define SDRAM_WINDOW_BYTES (64 << 20)
#define LINE_WORDS 8
#define LINE_BYTES (LINE_WORDS * sizeof(uint32_t))
#define CHUNK_BYTES 0x40000
#define STREAM_BYTES 0x100000
#define SINGLE_READS 4096
#define NOISE_MULTIPLIER 0x9E3779B1

enum pattern {
	PATTERN_NOISE,
	PATTERN_INVERTED_NOISE,
	PATTERN_BUS_TOGGLE,
	PATTERN_COUNT,
};

void memory_map_init(void) {
	mmu_map_identity();
	mmu_map(SDRAM_CACHED, SDRAM_CACHED, SDRAM_WINDOW_BYTES, MMU_WRITE_BACK);
	mmu_map(SDRAM_UNCACHED, SDRAM_CACHED, SDRAM_WINDOW_BYTES, MMU_UNCACHED);
	mmu_enable();
}

static void read_lines(const uint32_t *source, size_t bytes) {
	__asm__ volatile(
		"1: ldmia %0!, {r2-r6, r8-r10}\n"
		"subs %1, %1, #32\n"
		"bne 1b\n"
		: "+r" (source), "+r" (bytes) : : "r2", "r3", "r4", "r5", "r6", "r8", "r9", "r10", "cc", "memory");
}

static void write_lines(uint32_t *destination, size_t bytes) {
	__asm__ volatile(
		"1: stmia %0!, {r2-r6, r8-r10}\n"
		"subs %1, %1, #32\n"
		"bne 1b\n"
		: "+r" (destination), "+r" (bytes) : : "r2", "r3", "r4", "r5", "r6", "r8", "r9", "r10", "cc", "memory");
}

static void copy_lines(uint32_t *destination, const uint32_t *source, size_t bytes) {
	__asm__ volatile(
		"1: ldmia %1!, {r2-r6, r8-r10}\n"
		"stmia %0!, {r2-r6, r8-r10}\n"
		"subs %2, %2, #32\n"
		"bne 1b\n"
		: "+r" (destination), "+r" (source), "+r" (bytes) : :
		"r2", "r3", "r4", "r5", "r6", "r8", "r9", "r10", "cc", "memory");
}

static inline uint32_t pattern_word(enum pattern pattern, uint32_t index) {
	switch (pattern) {
		case PATTERN_NOISE:
			return index * NOISE_MULTIPLIER;
		case PATTERN_INVERTED_NOISE:
			return ~(index * NOISE_MULTIPLIER);
		default:
			return 0x0000FFFF;
	}
}

static void fill(enum pattern pattern, size_t offset, size_t bytes) {
	uint32_t *memory = (uint32_t *) SDRAM_CACHED;
	size_t end = (offset + bytes) / sizeof(*memory);
	for (size_t index = offset / sizeof(*memory); index < end; index += LINE_WORDS) {
		uint32_t line[LINE_WORDS];
		for (size_t i = 0; i < LINE_WORDS; i++)
			line[i] = pattern_word(pattern, index + i);
		copy_lines(&memory[index], line, sizeof(line));
		if ((index * sizeof(*memory)) % CHUNK_BYTES == 0)
			test_watchdog_reset();
	}
	mmu_flush_dcache();
}

static void record_error(struct memory_errors *errors, uint32_t address, uint32_t expected, uint32_t actual) {
	if (errors->count == 0) {
		errors->address = address;
		errors->expected = expected;
		errors->actual = actual;
	}
	errors->count++;
}

/* The words at offset must hold the pattern written for source_offset. */
static void verify(
	enum pattern pattern,
	size_t offset,
	size_t source_offset,
	size_t bytes,
	struct memory_errors *errors
) {
	const volatile uint32_t *memory = (const volatile uint32_t *) (SDRAM_CACHED + offset);
	for (size_t i = 0; i < bytes / sizeof(*memory); i++) {
		uint32_t expected = pattern_word(pattern, source_offset / sizeof(*memory) + i);
		uint32_t actual = memory[i];
		if (actual != expected)
			record_error(errors, (uint32_t) &memory[i], expected, actual);
		if ((i * sizeof(*memory)) % CHUNK_BYTES == 0)
			test_watchdog_reset();
	}
	mmu_flush_dcache();
}

void memory_test_patterns(size_t bytes, struct memory_errors *errors) {
	for (enum pattern pattern = 0; pattern < PATTERN_COUNT; pattern++) {
		fill(pattern, 0, bytes);
		verify(pattern, 0, 0, bytes, errors);
	}
}

/* Copies the lower half of every bank to its upper half, so each line read and write opens another row. */
void memory_test_row_conflicts(size_t bytes, size_t bank_bytes, struct memory_errors *errors) {
	size_t half = bank_bytes / 2;
	for (size_t bank = 0; bank < bytes; bank += bank_bytes) {
		fill(PATTERN_NOISE, bank, half);
		for (size_t offset = 0; offset < half; offset += CHUNK_BYTES) {
			uint32_t source = SDRAM_CACHED + bank + offset;
			copy_lines((uint32_t *) (source + half), (const uint32_t *) source, CHUNK_BYTES);
			test_watchdog_reset();
		}
		mmu_flush_dcache();
		verify(PATTERN_NOISE, bank, bank, half, errors);
		verify(PATTERN_NOISE, bank + half, bank, half, errors);
	}
}

static void make_stripe_lines(size_t column, bool is_inverted, uint32_t lines[2][LINE_WORDS]) {
	for (size_t i = 0; i < LINE_WORDS; i++) {
		uint32_t word = pattern_word(is_inverted ? PATTERN_INVERTED_NOISE : PATTERN_NOISE, column / sizeof(word) + i);
		lines[0][i] = word;
		lines[1][i] = ~word;
	}
}

/* Neighbouring rows hold opposite data. Every line opens another row, so each row is closed right after its write. */
void memory_write_stripes(size_t bytes, size_t page_bytes, bool is_inverted) {
	for (size_t column = 0; column < page_bytes; column += LINE_BYTES) {
		uint32_t lines[2][LINE_WORDS];
		make_stripe_lines(column, is_inverted, lines);
		for (size_t row = 0; row < bytes / page_bytes; row++)
			copy_lines((uint32_t *) (SDRAM_UNCACHED + row * page_bytes + column), lines[row % 2], LINE_BYTES);
		test_watchdog_reset();
	}
}

/* Every line fill opens the next row of the same bank and starts with the burst of first_word. */
void memory_verify_stripes(
	size_t bytes,
	size_t page_bytes,
	bool is_inverted,
	size_t first_word,
	struct memory_errors *errors
) {
	mmu_flush_dcache();
	for (size_t column = 0; column < page_bytes; column += LINE_BYTES) {
		uint32_t lines[2][LINE_WORDS];
		make_stripe_lines(column, is_inverted, lines);
		for (size_t row = 0; row < bytes / page_bytes; row++) {
			const volatile uint32_t *memory = (const volatile uint32_t *) (SDRAM_CACHED + row * page_bytes + column);
			for (size_t i = 0; i < LINE_WORDS; i++) {
				size_t word = (first_word + i) % LINE_WORDS;
				uint32_t actual = memory[word];
				if (actual != lines[row % 2][word])
					record_error(errors, (uint32_t) &memory[word], lines[row % 2][word], actual);
			}
		}
		test_watchdog_reset();
	}
}

static uint32_t stream_mbps(stopwatch_t start) {
	return STREAM_BYTES * 1000ULL / stopwatch_elapsed_ns(start);
}

uint32_t memory_measure_read_mbps(void) {
	mmu_flush_dcache();
	stopwatch_t start = stopwatch_get();
	read_lines((const uint32_t *) SDRAM_CACHED, STREAM_BYTES);
	return stream_mbps(start);
}

static uint32_t measure_single_read_ns(size_t stride) {
	stopwatch_t start = stopwatch_get();
	for (size_t i = 0; i < SINGLE_READS; i++)
		*(const volatile uint32_t *) (SDRAM_UNCACHED + (i & 1) * stride);
	return stopwatch_elapsed_ns(start) / SINGLE_READS;
}

void memory_measure_speed(size_t page_bytes, struct memory_speed *speed) {
	uint32_t *memory = (uint32_t *) SDRAM_CACHED;
	speed->read_mbps = memory_measure_read_mbps();

	mmu_flush_dcache();
	stopwatch_t start = stopwatch_get();
	write_lines(memory, STREAM_BYTES);
	mmu_flush_dcache();
	speed->write_mbps = stream_mbps(start);

	start = stopwatch_get();
	copy_lines(memory + STREAM_BYTES / sizeof(*memory), memory, STREAM_BYTES);
	mmu_flush_dcache();
	speed->copy_mbps = stream_mbps(start);

	speed->page_hit_ns = measure_single_read_ns(sizeof(*memory));
	speed->page_miss_ns = measure_single_read_ns(page_bytes);
}
