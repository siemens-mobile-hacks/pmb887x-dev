#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "cpu/execute.h"

#define MOVE_COPROCESSOR (8U << 8)

enum move_register {
	MOVE_ID,
	MOVE_CONFIGURATION,
	MOVE_BYTE_OFFSET,
	MOVE_LINE_INDEX = 4,
	MOVE_ACCUMULATOR = 7,
};

#define MOVE_INDEX_INCREMENT 1

/* ARM encodings with Rn or Rd = r0 (ARM DDI 0235C, Table 3-8). */
#define UMCR(crd) (0xEE000010U | MOVE_COPROCESSOR | (uint32_t) (crd) << 16)
#define UMRC(crn) (0xEE100010U | MOVE_COPROCESSOR | (uint32_t) (crn) << 16)
#define UMBBR(word) (0xEE000030U | MOVE_COPROCESSOR | (uint32_t) (word) << 16)
#define UMRBB(word) (0xEE100030U | MOVE_COPROCESSOR | (uint32_t) (word) << 16)
#define UBBLD_R0 (0xEDD08000U | MOVE_COPROCESSOR)
#define USALD_R0 (0xEDD09000U | MOVE_COPROCESSOR)

void move_context_reset(struct cpu_context *context);
void move_register_write(uint32_t reg, uint32_t value);
uint32_t move_register_read(uint32_t reg);
void move_buffer_write(uint32_t word, uint32_t value);
uint32_t move_buffer_read(uint32_t word);
void move_reset(void);
