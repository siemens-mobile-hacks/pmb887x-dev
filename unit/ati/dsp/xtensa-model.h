#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ati/dsp/core.h"
#include "ati/dsp/hifi-model.h"
#include "ati/dsp/state-layout.h"

#define XTENSA_PHYSICAL_AR_COUNT 32U
#define XTENSA_WINDOW_COUNT 8U
#define XTENSA_CODE_BYTES 0x200U
#define XTENSA_DATA_WORDS HIFI_MEMORY_WORDS

#define XTENSA_PS_OWB_SHIFT 8U
#define XTENSA_PS_OWB (0xFU << XTENSA_PS_OWB_SHIFT)
#define XTENSA_PS_CALLINC_SHIFT 16U
#define XTENSA_PS_CALLINC (3U << XTENSA_PS_CALLINC_SHIFT)
#define XTENSA_PS_WOE (1U << 18)

/* Fields of an instruction that name an AR register. */
#define XTENSA_USES_R (1U << 0)
#define XTENSA_USES_S (1U << 1)
#define XTENSA_USES_T (1U << 2)

enum xtensa_special_register {
	XTENSA_SR_LBEG = 0,
	XTENSA_SR_LEND = 1,
	XTENSA_SR_LCOUNT = 2,
	XTENSA_SR_SAR = 3,
	XTENSA_SR_WINDOWBASE = 72,
	XTENSA_SR_WINDOWSTART = 73,
	XTENSA_SR_IBREAKENABLE = 96,
	XTENSA_SR_IBREAKA0 = 128,
	XTENSA_SR_IBREAKA1 = 129,
	XTENSA_SR_DBREAKA0 = 144,
	XTENSA_SR_DBREAKA1 = 145,
	XTENSA_SR_DBREAKC0 = 160,
	XTENSA_SR_DBREAKC1 = 161,
	XTENSA_SR_CONFIGID0 = 176,
	XTENSA_SR_EPC1 = 177,
	XTENSA_SR_EPC2 = 178,
	XTENSA_SR_EPC3 = 179,
	XTENSA_SR_EPC4 = 180,
	XTENSA_SR_DEPC = 192,
	XTENSA_SR_EPS2 = 194,
	XTENSA_SR_EPS3 = 195,
	XTENSA_SR_EPS4 = 196,
	XTENSA_SR_CONFIGID1 = 208,
	XTENSA_SR_EXCSAVE1 = 209,
	XTENSA_SR_EXCSAVE4 = 212,
	XTENSA_SR_INTERRUPT = 226,
	XTENSA_SR_INTCLEAR = 227,
	XTENSA_SR_INTENABLE = 228,
	XTENSA_SR_PS = 230,
	XTENSA_SR_EXCCAUSE = 232,
	XTENSA_SR_DEBUGCAUSE = 233,
	XTENSA_SR_CCOUNT = 234,
	XTENSA_SR_PRID = 235,
	XTENSA_SR_ICOUNT = 236,
	XTENSA_SR_ICOUNTLEVEL = 237,
	XTENSA_SR_EXCVADDR = 238,
	XTENSA_SR_CCOMPARE0 = 240,
	XTENSA_SR_CCOMPARE1 = 241,
};

enum xtensa_class {
	XTENSA_CLASS_ALU,
	XTENSA_CLASS_MEMORY,
	XTENSA_CLASS_BRANCH,
	XTENSA_CLASS_LOOP,
	XTENSA_CLASS_WINDOW,
	XTENSA_CLASS_EXCEPTION,
	XTENSA_CLASS_SYNC,
	XTENSA_CLASS_CACHE,
	XTENSA_CLASS_CACHE_TAG,
	XTENSA_CLASS_TLB,
	XTENSA_CLASS_SPECIAL,
	XTENSA_CLASS_WAIT,
};

struct xtensa_instruction {
	const char *name;
	uint32_t code;
	uint32_t mask;
	uint16_t operation;
	uint8_t uses;
	uint8_t class;
};

/* Order of the words is the order of the state record in state-layout.h. */
struct xtensa_state {
	uint32_t ar[XTENSA_PHYSICAL_AR_COUNT];
	uint32_t sar;
	uint32_t lbeg;
	uint32_t lend;
	uint32_t lcount;
	uint32_t ps;
	uint32_t windowbase;
	uint32_t windowstart;
	uint32_t pc;
	uint32_t epc1;
	uint32_t epc2;
	uint32_t epc3;
	uint32_t eps2;
	uint32_t eps3;
	uint32_t depc;
	uint32_t exccause;
	uint32_t excvaddr;
	uint32_t intenable;
	uint32_t interrupt;
	uint32_t ibreakenable;
	uint32_t ibreaka[2];
	uint32_t dbreakc[2];
	uint32_t dbreaka[2];
	uint32_t icount;
	uint32_t icountlevel;
	uint32_t debugcause;
};

_Static_assert(offsetof(struct xtensa_state, sar) == DSP_STATE_SAR, "xtensa_state layout");
_Static_assert(offsetof(struct xtensa_state, pc) == DSP_STATE_PC, "xtensa_state layout");
_Static_assert(offsetof(struct xtensa_state, debugcause) == DSP_STATE_DEBUGCAUSE, "xtensa_state layout");

struct xtensa_model {
	/* AR registers in physical order. PC is the vector offset after an exception. */
	struct xtensa_state state;
	uint32_t code_address;
	/* XTENSA_CODE_BYTES bytes; the program may write them. */
	uint8_t *code;
	uint32_t *data;
	/* HiFi state for programs with HiFi instructions, else NULL. Its memory is the data memory. */
	struct hifi_model *hifi;
	/* EXCSAVE1 to EXCSAVE3; a bit is set when the program has written the register. */
	uint32_t excsave[3];
	uint32_t excsave_written;
	/* The program left what the manual defines or the memory of the test. */
	bool is_unpredictable;
	bool is_stopped;
	uint32_t steps;
};

extern const struct xtensa_instruction XTENSA_INSTRUCTIONS[];
extern const size_t XTENSA_INSTRUCTION_COUNT;

uint32_t xtensa_code_get_size(uint32_t code);
/* Returns NULL for an illegal code. */
const struct xtensa_instruction *xtensa_code_decode(uint32_t code);
/* Executes one instruction or takes one interrupt or exception. */
void xtensa_model_step(struct xtensa_model *model);
/* Runs until an exception; returns false when the result is unpredictable or the program is longer than max_steps. */
bool xtensa_model_run(struct xtensa_model *model, uint32_t max_steps);
