#pragma once

#include <stddef.h>
#include <stdint.h>

#include "ati/dsp/core.h"
#include "ati/dsp/state-layout.h"

/* A case is a complete state: core words of a state record, timer, HiFi registers and data memory. */
#define DSP_CASE_WORDS 112U
#define DSP_CASE_AR_WORDS 32U
#define DSP_CASE_HIFI_WORD 64U
#define DSP_CASE_DATA_WORD 96U
#define DSP_CASE_DATA_WORDS 16U
#define DSP_CASE_BLOCK_BYTES 0x200U
#define DSP_CASES_PER_SHARD 32U
/* Index of a word of the state record. */
#define DSP_CASE_WORD(offset) ((offset) / 4U)

struct dsp_case {
	/* AR registers are in physical order. */
	uint32_t words[DSP_CASE_WORDS];
	uint32_t code[DSP_CASE_BLOCK_BYTES / 4];
};

/* Both functions return the position after the case. */
const uint8_t *case_read_input(const uint8_t *stream, const uint32_t *base, struct dsp_case *test);
const uint8_t *case_read_changes(const uint8_t *stream, uint32_t *words);
/* Clears what depends on time or on earlier cases. */
void case_normalize(uint32_t *words);
