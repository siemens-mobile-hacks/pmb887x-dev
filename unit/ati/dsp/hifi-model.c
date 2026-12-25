#include "ati/dsp/hifi-model.h"

#include <stddef.h>

#define ARRAY_LENGTH(array) (sizeof(array) / sizeof((array)[0]))
#define TREE_BRANCH_LIMIT 0x100U
#define TREE_LINK_MASK 0x3FFFU
#define BIT_ADDRESS_MASK 0x7FFU
#define DIVISOR_BITS 24U

enum mac_mode {
	MAC_REPLACE = 0,
	MAC_SUBTRACT = 2,
};

struct mac_operands {
	uint8_t x;
	uint8_t y;
};

struct add_operands {
	uint8_t a;
	uint8_t b;
	uint8_t target;
	bool is_pair;
};

const uint8_t HIFI_USER_REGISTERS[DSP_HIFI_REGISTER_COUNT] = {
	0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 11, 16, 17, 18, 19, 20, 21, 22, 23,
};

const uint8_t HIFI_USER_REGISTER_WIDTHS[DSP_HIFI_REGISTER_COUNT] = {
	32, 32, 32, 32, 32, 32, 32, 32, 24, 32, HIFI_STATE_BITS, 32, 6, 16, 1, 32, 1, 1, 16,
};

static const struct mac_operands MAC_OPERANDS[HIFI_LSCI_MAC_LAST + 1] = {
	{ HIFI_D0_H, HIFI_C0_H }, { HIFI_D0_L, HIFI_C0_L }, { HIFI_D1_H, HIFI_C1_H }, { HIFI_D1_L, HIFI_C1_L },
	{ HIFI_D0_H, HIFI_C0_L }, { HIFI_D0_L, HIFI_C0_H }, { HIFI_D1_H, HIFI_C1_L }, { HIFI_D1_L, HIFI_C1_H },
	{ HIFI_D0_H, HIFI_C1_L }, { HIFI_D0_L, HIFI_C1_H }, { HIFI_D1_H, HIFI_C0_L }, { HIFI_D1_L, HIFI_C0_H },
};

static const struct add_operands ADD_OPERANDS[] = {
	{ HIFI_D0_L, HIFI_C0_L, HIFI_C1_L, false },
	{ HIFI_D0_H, HIFI_C0_H, HIFI_C1_H, false },
	{ HIFI_D1_L, HIFI_C1_L, HIFI_C0_L, false },
	{ HIFI_D1_H, HIFI_C1_H, HIFI_C0_H, false },
	{ HIFI_D0_L, HIFI_C0_L, HIFI_C1_L, true },
	{ HIFI_D1_L, HIFI_C1_L, HIFI_C0_L, true },
};

static const int MAC_POINTER_STEPS[] = { -8, -4, -2, 0, 2, 4, 8, 256 };

static uint64_t zero_extend(uint64_t value, uint32_t width) {
	return value & (UINT64_MAX >> (64 - width));
}

static int64_t sign_extend(uint64_t value, uint32_t width) {
	return (int64_t) (value << (64 - width)) >> (64 - width);
}

static bool fits_signed(int64_t value, uint32_t width) {
	return sign_extend(value, width) == value;
}

static int64_t get_limit(bool negative, uint32_t width) {
	int64_t limit = (int64_t) 1 << (width - 1);
	return negative ? -limit : limit - 1;
}

static bool has_state(const struct hifi_model *model, uint32_t flag) {
	return (model->ur[HIFI_STATE] & flag) != 0;
}

static uint32_t get_operand_width(const struct hifi_model *model) {
	return has_state(model, HIFI_STATE_24_BIT) ? 24 : 16;
}

static uint64_t get_acc(const struct hifi_model *model) {
	return ((uint64_t) model->ur[HIFI_ACC_H] << 24) | model->ur[HIFI_ACC_L];
}

static void set_acc(struct hifi_model *model, int64_t value) {
	model->ur[HIFI_ACC_L] = zero_extend(value, 24);
	model->ur[HIFI_ACC_H] = value >> 24;
}

static uint64_t get_pair(const struct hifi_model *model, uint32_t low) {
	uint32_t width = get_operand_width(model);
	return ((uint64_t) model->ur[low + 1] << width) | zero_extend(model->ur[low], width);
}

static void set_pair(struct hifi_model *model, uint32_t low, int64_t value) {
	uint32_t width = get_operand_width(model);
	model->ur[low] = zero_extend(value, width);
	model->ur[low + 1] = value >> width;
}

static uint32_t *get_memory_word(struct hifi_model *model, uint32_t address) {
	return &model->memory[(address / 4) % HIFI_MEMORY_WORDS];
}

static uint8_t load_byte(struct hifi_model *model, uint32_t address) {
	return *get_memory_word(model, address) >> ((address & 3) * 8);
}

static uint32_t load_rotated_word(struct hifi_model *model, uint32_t address) {
	uint32_t word = *get_memory_word(model, address);
	uint32_t shift = (address & 3) * 8;
	return shift ? (word >> shift) | (word << (32 - shift)) : word;
}

static uint64_t load_rotated_pair(struct hifi_model *model, uint32_t address) {
	uint32_t base = address & ~7U;
	uint64_t pair = ((uint64_t) *get_memory_word(model, base + 4) << 32) | *get_memory_word(model, base);
	uint32_t shift = (address & 7) * 8;
	return shift ? (pair >> shift) | (pair << (64 - shift)) : pair;
}

static void store_word(struct hifi_model *model, uint32_t address, uint32_t value) {
	*get_memory_word(model, address) = value;
}

static void store_half(struct hifi_model *model, uint32_t address, uint32_t value) {
	uint32_t shift = (address & 2) * 8;
	uint32_t *word = get_memory_word(model, address);
	*word = (*word & ~(0xFFFFU << shift)) | ((value & 0xFFFF) << shift);
}

static void refill_bits(struct hifi_model *model, uint32_t address_step) {
	model->ur[HIFI_BITS_LEFT] = 32;
	model->ur[HIFI_BIT_ADDRESS] += address_step;
	model->ur[HIFI_WORD_NEEDED] = 1;
}

static uint32_t take_bit(struct hifi_model *model, uint32_t address_step) {
	uint32_t bit = model->ur[HIFI_BIT_WORD] >> 31;
	model->ur[HIFI_BIT_WORD] <<= 1;
	model->ur[HIFI_BITS_LEFT] = zero_extend(model->ur[HIFI_BITS_LEFT] - 1, 6);
	model->ur[HIFI_WORD_NEEDED] = 0;
	if (model->ur[HIFI_BITS_LEFT] == 0)
		refill_bits(model, address_step);
	return bit;
}

static void execute_get_code_bit(struct hifi_model *model, uint32_t table_address, uint32_t last_code) {
	bool is_last_word = model->ur[HIFI_BIT_ADDRESS] == model->ur[HIFI_LAST_CODE_ADDRESS];
	uint32_t bit = take_bit(model, 1);
	if (model->ur[HIFI_WORD_NEEDED] && is_last_word)
		model->ur[HIFI_BIT_ADDRESS] = 0;
	model->ur[HIFI_BIT_ADDRESS] = zero_extend(model->ur[HIFI_BIT_ADDRESS], 16);
	model->ur[HIFI_CODE] = (model->ur[HIFI_CODE] << 1) | bit;
	model->ur[HIFI_CODE_FOUND] = model->ur[HIFI_CODE] <= last_code;
	uint32_t symbol_end = load_byte(model, table_address);
	if (model->ur[HIFI_WIDE_TABLE])
		symbol_end |= load_byte(model, table_address ^ 1) << 8;
	model->symbol_offset = symbol_end - 1 - last_code;
}

static void execute_walk_tree(struct hifi_model *model, uint32_t *pointer) {
	*pointer += model->tree_offset;
	uint32_t node = load_rotated_word(model, *pointer) & 0xFFFF;
	bool is_right = model->ur[HIFI_BIT_WORD] >> 31;
	model->tree_offset = is_right ? 2 : (node & TREE_LINK_MASK) * 4;
	model->ur[HIFI_CODE] = node;
	if (node < TREE_BRANCH_LIMIT) {
		take_bit(model, 4);
	} else if (model->ur[HIFI_BITS_LEFT] == 0) {
		refill_bits(model, 4);
	} else {
		model->ur[HIFI_WORD_NEEDED] = 0;
	}
	model->ur[HIFI_BIT_ADDRESS] &= BIT_ADDRESS_MASK;
}

static int64_t shift_value(
	struct hifi_model *model,
	uint64_t source,
	uint32_t width,
	uint32_t register_width,
	int amount,
	bool is_logical
) {
	uint32_t guarded_width = width + 8;
	int64_t value = sign_extend(source, guarded_width);
	if (is_logical)
		value = zero_extend(source, has_state(model, HIFI_STATE_NARROW_LOGICAL_SHIFT) ? width : guarded_width);
	if (amount < -32) {
		amount = -32;
	} else if (amount > 31) {
		amount = 31;
	}
	if (amount < 0) {
		int64_t result = value >> -amount;
		if (amount == -32 && value < 0)
			result &= ~((int64_t) 1 << (guarded_width - 1));
		return sign_extend(result, guarded_width);
	}
	/* Measured: a logical shift by 31 checks the value as a signed one, shorter shifts as an unsigned one. */
	int64_t checked = amount == 31 ? sign_extend(value, guarded_width) : value;
	bool overflow = amount < (int) width ? !fits_signed(checked, width - amount) : value != 0;
	if (overflow) {
		model->ur[HIFI_STATE] |= HIFI_STATE_OVERFLOW;
		if (has_state(model, HIFI_STATE_SATURATE_SHIFT))
			return get_limit(sign_extend(value, register_width) < 0, width);
	}
	return sign_extend((uint64_t) value << amount, guarded_width);
}

static void execute_shift(struct hifi_model *model, uint32_t operation, uint32_t code) {
	uint32_t r = (code >> 12) & 15;
	uint32_t s = (code >> 8) & 15;
	uint32_t t = (code >> 4) & 15;
	uint32_t immediate = (r << 2) | (t >> 2);
	int amount = immediate ? sign_extend(immediate, 6) : sign_extend(model->ar[s], 9);
	bool is_logical = t & 2;
	uint32_t width = get_operand_width(model);
	uint32_t *ur = model->ur;

	if (operation == HIFI_CUST0_SHIFT_ACC) {
		set_acc(model, shift_value(model, get_acc(model), width * 2, 56, amount, is_logical));
		return;
	}
	if (operation == HIFI_CUST0_SHIFT_PAIR) {
		uint32_t source = t & 1 ? HIFI_C1_L : HIFI_D0_L;
		uint32_t target = t & 1 ? HIFI_D1_L : HIFI_C0_L;
		set_pair(model, target, shift_value(model, get_pair(model, source), width * 2, 56, amount, is_logical));
		return;
	}
	uint32_t source = (operation == HIFI_CUST0_SHIFT_D0_TO_C0 ? HIFI_D0_L : HIFI_C1_L) + (t & 1);
	uint32_t target = (operation == HIFI_CUST0_SHIFT_D0_TO_C0 ? HIFI_C0_L : HIFI_D1_L) + (t & 1);
	ur[target] = shift_value(model, ur[source], width, 32, amount, is_logical);
}

static void execute_cust0(struct hifi_model *model, uint32_t code) {
	uint32_t operation = code >> 20;
	uint32_t r = (code >> 12) & 15;
	uint32_t *address = &model->ar[(code >> 8) & 15];
	uint32_t operand = model->ar[(code >> 4) & 15];
	switch (operation) {
		case HIFI_CUST0_GET_CODE_BIT:
			execute_get_code_bit(model, *address, operand);
			break;
		case HIFI_CUST0_LOAD_BIT_WORD:
			if (model->ur[HIFI_WORD_NEEDED])
				model->ur[HIFI_BIT_WORD] = load_rotated_word(model, *address + operand);
			break;
		case HIFI_CUST0_GET_BIT:
			*address = take_bit(model, 4);
			model->ur[HIFI_BIT_ADDRESS] &= BIT_ADDRESS_MASK;
			break;
		case HIFI_CUST0_WALK_TREE:
			execute_walk_tree(model, address);
			break;
		case HIFI_CUST0_BIT_STATE:
			if (r == 0) {
				*address = model->ur[HIFI_CODE] + model->symbol_offset;
			} else {
				model->tree_offset = 0;
			}
			break;
		default:
			execute_shift(model, operation, code);
	}
}

static int64_t limit_acc(struct hifi_model *model, int64_t value, bool saturate) {
	uint32_t width = get_operand_width(model) * 2;
	if (fits_signed(value, width))
		return value;
	model->ur[HIFI_STATE] |= HIFI_STATE_OVERFLOW;
	return saturate ? get_limit(value < 0, width) : value;
}

static void divide_step(struct hifi_model *model) {
	uint32_t *ur = model->ur;
	int64_t divisor = sign_extend(ur[HIFI_C0_L], DIVISOR_BITS);
	int64_t remainder = sign_extend(((uint64_t) ur[HIFI_D0_H] << 8) | (ur[HIFI_D0_L] >> 24), DIVISOR_BITS);
	remainder += has_state(model, HIFI_STATE_DIVIDE_ADD) ? divisor : -divisor;
	bool signs_differ = ((remainder ^ divisor) >> (DIVISOR_BITS - 1)) & 1;
	uint64_t result = ((uint64_t) remainder << 25) | (zero_extend(ur[HIFI_D0_L], 24) << 1) | !signs_differ;
	ur[HIFI_D0_L] = result;
	ur[HIFI_D0_H] = sign_extend(result >> 32, 17);
	ur[HIFI_STATE] &= ~HIFI_STATE_DIVIDE_ADD;
	if (signs_differ)
		ur[HIFI_STATE] |= HIFI_STATE_DIVIDE_ADD;
}

static void divide_start(struct hifi_model *model) {
	uint32_t *ur = model->ur;
	uint32_t width = get_operand_width(model);
	uint64_t pair = (zero_extend(ur[HIFI_D0_H], width) << width) | zero_extend(ur[HIFI_D0_L], width);
	uint64_t dividend = pair << (48 - width * 2);
	int64_t divisor = sign_extend((uint64_t) ur[HIFI_C0_L] << (DIVISOR_BITS - width), DIVISOR_BITS);
	bool signs_differ = ((dividend >> 47) & 1) != (divisor < 0);
	uint64_t result = (dividend << 1) | signs_differ;
	ur[HIFI_D0_L] = result;
	ur[HIFI_D0_H] = sign_extend(result >> 32, 16);
	ur[HIFI_C0_L] = divisor;
	ur[HIFI_STATE] &= ~HIFI_STATE_DIVIDE_ADD;
	if (signs_differ)
		ur[HIFI_STATE] |= HIFI_STATE_DIVIDE_ADD;
}

static void execute_butterfly(struct hifi_model *model) {
	for (uint32_t half = 0; half < 2; half++) {
		uint32_t *d = &model->ur[HIFI_D0_L + half];
		uint32_t *c = &model->ur[HIFI_C0_L + half];
		uint32_t sum = *d + *c;
		uint32_t difference = *d - *c;
		if (!fits_signed((int32_t) sum, 24) || !fits_signed((int32_t) difference, 24))
			model->ur[HIFI_STATE] |= HIFI_STATE_OVERFLOW;
		*d = sum;
		*c = difference;
	}
}

static void execute_arithmetic(struct hifi_model *model, enum hifi_arithmetic_operation operation) {
	uint32_t width = get_operand_width(model);
	uint32_t acc_width = width * 2 + 8;
	int64_t acc = sign_extend(get_acc(model), acc_width);
	switch (operation) {
		case HIFI_ARITHMETIC_CLEAR_ACC:
			set_acc(model, 0);
			break;
		case HIFI_ARITHMETIC_ABS_ACC: {
			int32_t value = get_acc(model);
			set_acc(model, value < 0 ? -(uint32_t) value : (uint32_t) value);
			break;
		}
		case HIFI_ARITHMETIC_ROUND_ACC: {
			int64_t rounded = limit_acc(model, acc + (1 << (width - 1)), has_state(model, HIFI_STATE_SATURATE_MAC));
			set_acc(model, sign_extend(rounded, acc_width));
			break;
		}
		case HIFI_ARITHMETIC_CLEAR_OVERFLOW:
			model->ur[HIFI_STATE] &= ~HIFI_STATE_OVERFLOW;
			break;
		case HIFI_ARITHMETIC_DIVIDE_STEP:
			divide_step(model);
			break;
		case HIFI_ARITHMETIC_DIVIDE_START:
			divide_start(model);
			break;
		case HIFI_ARITHMETIC_BUTTERFLY:
			execute_butterfly(model);
			break;
		case HIFI_ARITHMETIC_SATURATE_ACC:
			if (!fits_signed(acc, width * 2))
				set_acc(model, zero_extend(limit_acc(model, acc, true), acc_width));
			break;
	}
}

static void execute_max(const struct hifi_model *model, uint32_t *ar, bool is_signed) {
	static const uint8_t SOURCES[] = { HIFI_D0_L, HIFI_D0_H, HIFI_C0_L, HIFI_C0_H };
	for (size_t i = 0; i < ARRAY_LENGTH(SOURCES); i++) {
		uint32_t value = model->ur[SOURCES[i]];
		if (is_signed ? (int32_t) value > (int32_t) *ar : value > *ar)
			*ar = value;
	}
}

static void execute_transfer(
	struct hifi_model *model,
	enum hifi_transfer_operation operation,
	uint32_t *ar,
	bool is_signed_max
) {
	switch (operation) {
		case HIFI_TRANSFER_ACC_TO_AR:
			*ar = get_acc(model);
			break;
		case HIFI_TRANSFER_AR_TO_ACC:
			set_acc(model, (int32_t) *ar);
			break;
		case HIFI_TRANSFER_MAX:
			execute_max(model, ar, is_signed_max);
			break;
	}
}

static void execute_add(struct hifi_model *model, uint32_t operation, bool is_subtract) {
	const struct add_operands *operands = &ADD_OPERANDS[operation];
	uint32_t *ur = model->ur;
	uint32_t width = get_operand_width(model) * (operands->is_pair ? 2 : 1);
	uint32_t guarded_width = width + 8;
	int64_t a = sign_extend(operands->is_pair ? get_pair(model, operands->a) : ur[operands->a], guarded_width);
	int64_t b = sign_extend(operands->is_pair ? get_pair(model, operands->b) : ur[operands->b], guarded_width);
	int64_t wrapped = sign_extend(is_subtract ? a - b : a + b, guarded_width);
	int64_t result = operands->is_pair ? (int64_t) zero_extend(wrapped, guarded_width) : wrapped;
	bool is_addend_negative = is_subtract ? b >= 0 : b < 0;
	if ((a < 0) == is_addend_negative && (a >> (width - 1)) != (wrapped >> (width - 1))) {
		ur[HIFI_STATE] |= HIFI_STATE_OVERFLOW;
		if (has_state(model, HIFI_STATE_SATURATE_ADD))
			result = get_limit(wrapped < 0, width);
	}
	if (operands->is_pair) {
		set_pair(model, operands->target, result);
	} else {
		ur[operands->target] = result;
	}
}

static bool is_wide_load(const struct hifi_model *model) {
	return has_state(model, HIFI_STATE_24_BIT) && !has_state(model, HIFI_STATE_LOAD_16_BIT);
}

static void load_items(struct hifi_model *model, uint32_t address, uint32_t *first, uint32_t *second) {
	uint64_t pair = load_rotated_pair(model, address);
	*first = is_wide_load(model) ? pair : (uint64_t) sign_extend(pair, 16);
	*second = is_wide_load(model) ? pair >> 32 : (uint64_t) sign_extend(pair >> 16, 16);
}

static void execute_load(struct hifi_model *model, uint32_t operation, uint32_t select, uint32_t address) {
	if (operation == HIFI_CUST1_LOAD_ACC) {
		uint64_t pair = load_rotated_pair(model, address);
		bool is_wide = has_state(model, HIFI_STATE_24_BIT);
		model->ur[HIFI_ACC_L] = zero_extend(pair, 24);
		model->ur[HIFI_ACC_H] = is_wide ? sign_extend(pair >> 32, 24) : sign_extend(pair >> 24, 8);
		return;
	}
	uint32_t *target = &model->ur[(operation - HIFI_CUST1_LOAD_D0) * 2];
	uint32_t first;
	uint32_t second;
	load_items(model, address, &first, &second);
	if (select == 0) {
		target[0] = first;
	} else if (select == 1) {
		bool is_truncated = !has_state(model, HIFI_STATE_24_BIT) && !has_state(model, HIFI_STATE_LOAD_16_BIT);
		target[1] = is_truncated ? first & 0xFFFFFF : first;
	} else {
		target[0] = first;
		target[1] = second;
	}
}

static void execute_store(struct hifi_model *model, uint32_t operation, uint32_t t, uint32_t address) {
	const uint32_t *ur = model->ur;
	const uint32_t *pair = &ur[t & 4 ? HIFI_D0_L : (t & 3) * 2];
	bool is_24_bit = has_state(model, HIFI_STATE_24_BIT);
	switch (operation) {
		case HIFI_CUST1_STORE_HALF_UPDATE:
		case HIFI_CUST1_STORE_HALF:
			store_half(model, address, ur[t & 7]);
			break;
		case HIFI_CUST1_STORE_WORD_UPDATE:
		case HIFI_CUST1_STORE_WORD:
			store_word(model, address, is_24_bit ? ur[t & 7] : (pair[1] << 16) | (pair[0] & 0xFFFF));
			break;
		case HIFI_CUST1_STORE_PAIR_UPDATE:
		case HIFI_CUST1_STORE_PAIR:
			store_word(model, address & ~7U, pair[0]);
			store_word(model, (address & ~7U) + 4, pair[1]);
			break;
		case HIFI_CUST1_STORE_ACC_HALF:
			store_half(model, address, get_acc(model) >> 16);
			break;
		case HIFI_CUST1_STORE_ACC_WORD:
			store_word(model, address, is_24_bit ? ur[HIFI_ACC_H] : get_acc(model));
			break;
	}
}

static bool has_pointer_update(uint32_t operation, uint32_t t) {
	switch (operation) {
		case HIFI_CUST1_STORE_HALF:
		case HIFI_CUST1_STORE_WORD:
		case HIFI_CUST1_STORE_PAIR:
			return false;
		case HIFI_CUST1_STORE_HALF_UPDATE:
		case HIFI_CUST1_STORE_WORD_UPDATE:
		case HIFI_CUST1_STORE_PAIR_UPDATE:
		case HIFI_CUST1_STORE_ACC_HALF:
		case HIFI_CUST1_STORE_ACC_WORD:
			return true;
		default:
			return t & 4;
	}
}

static void execute_cust1(struct hifi_model *model, uint32_t code) {
	uint32_t operation = code >> 20;
	uint32_t r = (code >> 12) & 15;
	uint32_t s = (code >> 8) & 15;
	uint32_t t = (code >> 4) & 15;
	switch (operation) {
		case HIFI_CUST1_ARITHMETIC:
			execute_arithmetic(model, t);
			return;
		case HIFI_CUST1_TRANSFER:
			execute_transfer(model, t, &model->ar[s], r == 1);
			return;
		case HIFI_CUST1_ADD:
			execute_add(model, r, s & 8);
			return;
	}
	uint32_t offset = (uint32_t) sign_extend(r, 4) * 4 + (t & 8 ? 2 : 0);
	uint32_t address = model->ar[s];
	if (has_pointer_update(operation, t)) {
		model->ar[s] += offset;
	} else {
		address += offset;
	}
	if (operation >= HIFI_CUST1_STORE_HALF_UPDATE) {
		execute_store(model, operation, t, address);
	} else {
		execute_load(model, operation, t & 3, address);
	}
}

static void execute_mac(struct hifi_model *model, uint32_t code) {
	uint32_t immediate = code >> 16;
	uint32_t *pointer = &model->ar[(code >> 8) & 15];
	uint32_t t = (code >> 4) & 15;
	struct mac_operands operands = MAC_OPERANDS[(code >> 12) & 15];
	uint32_t *ur = model->ur;
	bool has_load = (immediate >> 5) != 7 || !(t & 1);
	bool is_square = has_load && (has_state(model, HIFI_STATE_SQUARE) || (t & 1));
	bool is_y_signed = immediate & 2;
	bool is_x_signed = is_square ? is_y_signed : (immediate & 4) != 0;

	uint32_t width = get_operand_width(model);
	uint32_t x_value = ur[is_square ? operands.y : operands.x];
	int64_t x = is_x_signed ? sign_extend(x_value, width) : (int64_t) zero_extend(x_value, width);
	int64_t y = is_y_signed ? sign_extend(ur[operands.y], width) : (int64_t) zero_extend(ur[operands.y], width);
	int64_t product = x * y;
	if (has_state(model, HIFI_STATE_FRACTIONAL))
		product *= 2;

	uint32_t acc_width = width * 2 + 8;
	uint32_t mode = (immediate >> 3) & 3;
	int64_t acc = sign_extend(get_acc(model), acc_width);
	int64_t result = acc + product;
	if (mode == MAC_REPLACE) {
		result = product + (immediate & 1 ? 1 << (width - 1) : 0);
	} else if (mode == MAC_SUBTRACT) {
		result = acc - product;
	}
	result = limit_acc(model, sign_extend(result, acc_width), has_state(model, HIFI_STATE_SATURATE_MAC));
	if (!has_state(model, HIFI_STATE_24_BIT)) {
		/* The 40-bit accumulator keeps bits 33:0 and the sign. */
		bool is_negative = result < 0;
		result = zero_extend(result, 34);
		if (is_negative)
			result -= (int64_t) 1 << 34;
	}
	set_acc(model, result);

	if (!has_load)
		return;
	uint32_t target = ((immediate >> 5) & 3) * 2;
	uint32_t first;
	uint32_t second;
	load_items(model, *pointer, &first, &second);
	*pointer += MAC_POINTER_STEPS[t >> 1];
	if (target == operands.x || target == operands.y)
		return;
	ur[target] = first;
	if ((immediate & 0x80) && target + 1 != operands.x && target + 1 != operands.y)
		ur[target + 1] = second;
}

static void execute_lsci(struct hifi_model *model, uint32_t code) {
	uint32_t immediate = code >> 16;
	uint32_t operation = (code >> 12) & 15;
	uint32_t address = model->ar[(code >> 8) & 15] + ((immediate >> 2) & 15);
	uint32_t *exponent = &model->ar[(code >> 4) & 15];
	if (operation <= HIFI_LSCI_MAC_LAST) {
		execute_mac(model, code);
	} else if (operation == HIFI_LSCI_UNPACK) {
		uint32_t half = load_rotated_word(model, address) & 0xFFFF;
		int32_t mantissa = ((half & 0x7F) | 0x80) << 15;
		model->ur[immediate >> 6] = sign_extend(half & 0x8000 ? -mantissa : mantissa, 24);
		*exponent = sign_extend(half >> 7, 8);
	} else {
		uint32_t mantissa = model->ur[HIFI_C0_L + (immediate >> 6)];
		uint32_t sign = (mantissa >> 23) & 1;
		store_half(model, address, (sign << 15) | ((*exponent & 0xFF) << 7) | ((mantissa >> 15) & 0x7F));
	}
}

static bool is_cust0_legal(uint32_t operation, uint32_t r, uint32_t t) {
	switch (operation) {
		case HIFI_CUST0_GET_CODE_BIT:
			return r == 0;
		case HIFI_CUST0_SHIFT_ACC:
			return !(t & 1);
		case HIFI_CUST0_BIT_STATE:
			return r <= 1;
		default:
			return operation >= HIFI_CUST0_LOAD_BIT_WORD && operation <= HIFI_CUST0_SHIFT_PAIR;
	}
}

static bool is_cust1_legal(uint32_t operation, uint32_t r, uint32_t s, uint32_t t) {
	switch (operation) {
		case HIFI_CUST1_ARITHMETIC:
			return r == 0 && s == 0 && t <= HIFI_ARITHMETIC_SATURATE_ACC;
		case HIFI_CUST1_TRANSFER:
			return (r == 0 && t <= HIFI_TRANSFER_MAX) || (r == 1 && t == HIFI_TRANSFER_MAX);
		case HIFI_CUST1_LOAD_ACC:
			return !(t & 3);
		case HIFI_CUST1_ADD:
			return r < ARRAY_LENGTH(ADD_OPERANDS) && !(s & 3) && t == 0;
		default:
			return true;
	}
}

uint32_t hifi_get_highest_register(uint32_t code) {
	uint32_t r = (code >> 12) & 15;
	uint32_t s = (code >> 8) & 15;
	uint32_t t = (code >> 4) & 15;
	uint32_t group = (code >> 16) & 15;
	uint32_t operation = code >> 20;
	bool uses_t = operation == HIFI_CUST0_GET_CODE_BIT || operation == HIFI_CUST0_LOAD_BIT_WORD;
	if ((code & 15) == HIFI_LSCI_OP0) {
		uses_t = r > HIFI_LSCI_MAC_LAST;
	} else if (group == HIFI_CUST1_OP1) {
		if (operation == HIFI_CUST1_ADD)
			return 0;
		uses_t = false;
	}
	return uses_t && t > s ? t : s;
}

bool hifi_has_code(uint32_t code) {
	uint32_t op0 = code & 15;
	uint32_t op1 = (code >> 16) & 15;
	return op0 == HIFI_LSCI_OP0 || (op0 == 0 && (op1 == HIFI_CUST0_OP1 || op1 == HIFI_CUST1_OP1));
}

bool hifi_is_legal(uint32_t code) {
	uint32_t r = (code >> 12) & 15;
	uint32_t s = (code >> 8) & 15;
	uint32_t t = (code >> 4) & 15;
	if ((code & 15) == HIFI_LSCI_OP0)
		return r <= HIFI_LSCI_MAC_LAST || r == HIFI_LSCI_UNPACK || r == HIFI_LSCI_PACK;
	if (((code >> 16) & 15) == HIFI_CUST0_OP1)
		return is_cust0_legal(code >> 20, r, t);
	return is_cust1_legal(code >> 20, r, s, t);
}

void hifi_model_execute(struct hifi_model *model, uint32_t code) {
	if ((code & 15) == HIFI_LSCI_OP0) {
		execute_lsci(model, code);
	} else if (((code >> 16) & 15) == HIFI_CUST0_OP1) {
		execute_cust0(model, code);
	} else {
		execute_cust1(model, code);
	}
}
