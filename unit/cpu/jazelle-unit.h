#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "cpu/execute.h"

enum jazelle_register {
	JAZELLE_ID,
	JAZELLE_OS_CONTROL,
	JAZELLE_MAIN_CONFIGURATION,
	JAZELLE_ARRAY_PARAMETERS,
	JAZELLE_OPCODE_TABLE,
};

#define JAZELLE_REGISTER_WRITE(reg) (0xEEE00E10U | (uint32_t) (reg) << 16)
#define JAZELLE_REGISTER_READ(reg) (0xEEF00E10U | (uint32_t) (reg) << 16)
#define BXJ(rm) (0xE12FFF20U | (rm))

#define JAZELLE_CONFIGURATION_DISABLE 1
#define JAZELLE_CONFIGURATION_VALID 2

#define JAZELLE_ENABLE 1
#define JAZELLE_STATIC_POINTERS (1U << 26)
#define JAZELLE_INDEX_16BIT (1U << 27)
#define JAZELLE_OBJECT_POINTERS (1U << 28)
#define JAZELLE_ARRAY_POINTERS (1U << 29)
#define JAZELLE_NO_ARRAYS (1U << 31)
#define JAZELLE_DEFAULT (JAZELLE_ENABLE | JAZELLE_INDEX_16BIT | JAZELLE_OBJECT_POINTERS | JAZELLE_ARRAY_POINTERS)

/* Array objects: a header word, the length word, then the elements. */
#define JAZELLE_ARRAY_LAYOUT ((1 << 12) | (2 << 8))

enum jazelle_operation {
	JAZELLE_GETFIELD,
	JAZELLE_PUTFIELD,
	JAZELLE_GETFIELD2,
	JAZELLE_PUTFIELD2,
	JAZELLE_LDC,
	JAZELLE_LDC_W,
	JAZELLE_LDC2_W,
	JAZELLE_GETSTATIC,
	JAZELLE_PUTSTATIC,
};

/* Byte offsets in the handler table; 0x000-0x3FC are the handlers of the 256 opcodes. */
#define JAZELLE_HANDLER_NULL_POINTER 0x400
#define JAZELLE_HANDLER_ARRAY_BOUNDS 0x404
#define JAZELLE_HANDLER_DISABLED 0x40C
#define JAZELLE_HANDLER_INVALID_CONFIGURATION 0x410
#define JAZELLE_HANDLER_ABORT 0x414
#define JAZELLE_HANDLER(opcode) ((opcode) * 4)

/* The exit of a BXJ that behaved like BX. */
#define JAZELLE_FALLBACK 0xFFFF

/* An opcode that always leaves the Jazelle state and flushes the stack cache. */
#define JAZELLE_STOP 0xFE

#define JAZELLE_CODE_BYTES 128
#define JAZELLE_WORDS 64
#define JAZELLE_OBJECTS 4
#define JAZELLE_OBJECT_WORDS 16
#define JAZELLE_ARRAY_LENGTH 8
#define JAZELLE_STACK_BASE 16

struct jazelle_machine {
	uint8_t code[JAZELLE_CODE_BYTES] __attribute__((aligned(32)));
	uint32_t stack[JAZELLE_WORDS];
	uint32_t locals[JAZELLE_WORDS];
	uint32_t pool[JAZELLE_WORDS];
	uint32_t objects[JAZELLE_OBJECTS][JAZELLE_OBJECT_WORDS];
	struct cpu_context context;
};

extern struct jazelle_machine jazelle;

void jazelle_register_write(uint32_t reg, uint32_t value);
uint32_t jazelle_register_read(uint32_t reg);
void jazelle_configure(uint32_t configuration, uint32_t parameters);
void jazelle_opcode_configure(uint32_t opcode, enum jazelle_operation operation);

uint32_t jazelle_local_initial(uint32_t index);
uint32_t jazelle_object_initial(uint32_t object, uint32_t index);

/* Fills the memory areas, copies the code and prepares the registers of an empty stack in System mode. */
void jazelle_prepare(const uint8_t *code, size_t size);

/* Puts the values on the stack; the last `cached` of them go to r0-r3 with the top in register `top`. */
void jazelle_stack_set(const uint32_t *values, uint32_t count, uint32_t cached, uint32_t top);
void jazelle_run(void);

/* Enters with another form of BXJ. */
void jazelle_execute(uint32_t instruction);

/* Runs without cache maintenance: the code must be in memory already. */
void jazelle_run_cached(void);

/* Continues at r[15] of the context through an exception return. */
void jazelle_resume(void);

/* The handler offset of the exit, or 0x10000 + cpu_exit for an exception. */
uint32_t jazelle_exit(void);
uint32_t jazelle_pc(void);
uint32_t jazelle_stack_count(void);
uint32_t jazelle_stack_get(uint32_t index);
uint32_t jazelle_cached_count(void);
