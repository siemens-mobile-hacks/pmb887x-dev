#include "cpu/jazelle-patterns.h"

#include <string.h>
#include <pmb887x.h>

#include "cpu/jazelle-unit.h"

#define SOFTWARE_OPCODE 0xBA
#define PUSH 0x04
#define STORE 0x3E
#define ARRAY 0x2B
#define INDEX 0x1C
#define PATTERN(...) { __VA_ARGS__ }, sizeof((const uint8_t[]) { __VA_ARGS__ })

/* The cycles are those of the whole pattern with all data in the cache. */
const struct jazelle_pattern JAZELLE_PATTERNS[] = {
#include "cpu/jazelle-patterns.inc"
};
const size_t JAZELLE_PATTERNS_COUNT = ARRAY_SIZE(JAZELLE_PATTERNS);

/* ADD LR, LR, #1 and BXJ R12. */
__attribute__((naked, aligned(32))) static void software_opcode_handler(void) {
	__asm__ volatile("add lr, lr, #1\n.word 0xE12FFF2C\n");
}

void jazelle_patterns_configure(void) {
	jazelle_configure(JAZELLE_DEFAULT, JAZELLE_ARRAY_LAYOUT);
	jazelle_opcode_configure(0xCB, JAZELLE_GETFIELD);
	jazelle_opcode_configure(0xCC, JAZELLE_PUTFIELD);
	jazelle_opcode_configure(0xCD, JAZELLE_GETFIELD2);
	jazelle_opcode_configure(0xCE, JAZELLE_LDC_W);
}

void jazelle_pattern_prepare(void) {
	jazelle_prepare(NULL, 0);
	jazelle.locals[1] = (uint32_t) jazelle.objects[1];
	jazelle.locals[2] = 1;
	((uint32_t *) jazelle.context.r[5])[SOFTWARE_OPCODE] = (uint32_t) software_opcode_handler;
}

void jazelle_pattern_repeat(const struct jazelle_pattern *pattern, uint8_t *code, uint32_t repeats) {
	for (uint32_t i = 0; i < repeats; i++)
		memcpy(code + i * pattern->size, pattern->code, pattern->size);
}
