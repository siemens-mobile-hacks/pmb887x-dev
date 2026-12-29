#pragma once

#include <stddef.h>
#include <stdint.h>

#define JAZELLE_LONGEST_PATTERN 12

/* A piece of bytecode that leaves the stack as it was and can be repeated; the named opcode is at `opcode_offset`. */
struct jazelle_pattern {
	const char *name;
	uint8_t code[JAZELLE_LONGEST_PATTERN];
	uint32_t size;
	uint32_t opcode_offset;
	uint32_t mcycles;
};

extern const struct jazelle_pattern JAZELLE_PATTERNS[];
extern const size_t JAZELLE_PATTERNS_COUNT;

/* Configures the opcodes that the patterns use. */
void jazelle_patterns_configure(void);

/* Prepares an empty stack and the locals that the patterns read. */
void jazelle_pattern_prepare(void);
void jazelle_pattern_repeat(const struct jazelle_pattern *pattern, uint8_t *code, uint32_t repeats);
