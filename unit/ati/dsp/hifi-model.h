#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "ati/dsp/monitor-layout.h"

#define HIFI_USER_REGISTER_COUNT 24U
#define HIFI_MEMORY_WORDS 512U
#define HIFI_LSCI_OP0 3U
#define HIFI_CUST0_OP1 6U
#define HIFI_CUST1_OP1 7U
#define HIFI_CUST0(op2, r, s, t) (((op2) << 20) | (HIFI_CUST0_OP1 << 16) | ((r) << 12) | ((s) << 8) | ((t) << 4))
#define HIFI_CUST1(op2, r, s, t) (((op2) << 20) | (HIFI_CUST1_OP1 << 16) | ((r) << 12) | ((s) << 8) | ((t) << 4))
#define HIFI_LSCI(imm, r, s, t) (((imm) << 16) | ((r) << 12) | ((s) << 8) | ((t) << 4) | HIFI_LSCI_OP0)

enum hifi_cust0_operation {
	HIFI_CUST0_GET_CODE_BIT = 1,
	HIFI_CUST0_LOAD_BIT_WORD = 2,
	HIFI_CUST0_GET_BIT = 3,
	HIFI_CUST0_WALK_TREE = 4,
	HIFI_CUST0_SHIFT_D0_TO_C0 = 5,
	HIFI_CUST0_SHIFT_C1_TO_D1 = 6,
	HIFI_CUST0_SHIFT_PAIR = 7,
	HIFI_CUST0_SHIFT_ACC = 8,
	HIFI_CUST0_BIT_STATE = 9,
};

enum hifi_cust1_operation {
	HIFI_CUST1_ARITHMETIC = 0,
	HIFI_CUST1_TRANSFER = 1,
	HIFI_CUST1_LOAD_ACC = 2,
	HIFI_CUST1_ADD = 3,
	HIFI_CUST1_LOAD_D0 = 4,
	HIFI_CUST1_LOAD_C1 = 7,
	HIFI_CUST1_STORE_HALF_UPDATE = 8,
	HIFI_CUST1_STORE_HALF = 9,
	HIFI_CUST1_STORE_WORD_UPDATE = 10,
	HIFI_CUST1_STORE_WORD = 11,
	HIFI_CUST1_STORE_PAIR_UPDATE = 12,
	HIFI_CUST1_STORE_PAIR = 13,
	HIFI_CUST1_STORE_ACC_HALF = 14,
	HIFI_CUST1_STORE_ACC_WORD = 15,
};

enum hifi_arithmetic_operation {
	HIFI_ARITHMETIC_CLEAR_ACC = 0,
	HIFI_ARITHMETIC_ABS_ACC = 1,
	HIFI_ARITHMETIC_ROUND_ACC = 2,
	HIFI_ARITHMETIC_CLEAR_OVERFLOW = 3,
	HIFI_ARITHMETIC_DIVIDE_STEP = 4,
	HIFI_ARITHMETIC_DIVIDE_START = 5,
	HIFI_ARITHMETIC_BUTTERFLY = 6,
	HIFI_ARITHMETIC_SATURATE_ACC = 7,
};

enum hifi_transfer_operation {
	HIFI_TRANSFER_ACC_TO_AR = 0,
	HIFI_TRANSFER_AR_TO_ACC = 1,
	HIFI_TRANSFER_MAX = 2,
};

enum hifi_lsci_operation {
	HIFI_LSCI_MAC_LAST = 0xB,
	HIFI_LSCI_UNPACK = 0xD,
	HIFI_LSCI_PACK = 0xE,
};

enum hifi_user_register {
	HIFI_D0_L = 0,
	HIFI_D0_H = 1,
	HIFI_D1_L = 2,
	HIFI_D1_H = 3,
	HIFI_C0_L = 4,
	HIFI_C0_H = 5,
	HIFI_C1_L = 6,
	HIFI_C1_H = 7,
	HIFI_ACC_L = 8,
	HIFI_ACC_H = 9,
	HIFI_STATE = 11,
	HIFI_BIT_WORD = 16,
	HIFI_BITS_LEFT = 17,
	HIFI_BIT_ADDRESS = 18,
	HIFI_WORD_NEEDED = 19,
	HIFI_CODE = 20,
	HIFI_CODE_FOUND = 21,
	HIFI_WIDE_TABLE = 22,
	HIFI_LAST_CODE_ADDRESS = 23,
};

#define HIFI_STATE_24_BIT (1U << 0)
#define HIFI_STATE_FRACTIONAL (1U << 1)
#define HIFI_STATE_SATURATE_MAC (1U << 2)
#define HIFI_STATE_SATURATE_ADD (1U << 3)
#define HIFI_STATE_SATURATE_SHIFT (1U << 4)
#define HIFI_STATE_DIVIDE_ADD (1U << 5)
#define HIFI_STATE_OVERFLOW (1U << 6)
#define HIFI_STATE_LOAD_16_BIT (1U << 7)
#define HIFI_STATE_SQUARE (1U << 8)
#define HIFI_STATE_NARROW_LOGICAL_SHIFT (1U << 9)
#define HIFI_STATE_BITS 10U

struct hifi_model {
	uint32_t ar[DSP_AR_COUNT];
	uint32_t ur[HIFI_USER_REGISTER_COUNT];
	/* Not readable by the program: next step of the tree walk and offset from a code to its symbol. */
	uint32_t tree_offset;
	uint32_t symbol_offset;
	uint32_t memory[HIFI_MEMORY_WORDS];
};

extern const uint8_t HIFI_USER_REGISTERS[DSP_HIFI_REGISTER_COUNT];
extern const uint8_t HIFI_USER_REGISTER_WIDTHS[DSP_HIFI_REGISTER_COUNT];

bool hifi_is_legal(uint32_t code);
/* True for the code groups of the HiFi extension, legal or not. */
bool hifi_has_code(uint32_t code);
/* The highest address register a legal code names; it decides about a window overflow. */
uint32_t hifi_get_highest_register(uint32_t code);
/* Executes one legal HiFi instruction; memory addresses wrap inside model->memory. */
void hifi_model_execute(struct hifi_model *model, uint32_t code);
