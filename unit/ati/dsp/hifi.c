#include <pmb887x.h>

#include "ati/dsp/hifi-model.h"
#include "ati/dsp/monitor.h"
#include "test.h"

#define BATCH_COUNT 10U
#define MISMATCHES_SHOWN 3U
#define POINTER_MIN 0x100U
/* Address register of the first record of a group. */
#define FIRST_POINTER 3U
/* The first byte of the next filler instruction completes the code word of a record. */
#define NEXT_CODE_BYTE 0x10000000U
#define CODE_MASK 0xFFFFFFU
#define ANY_DATA 0xFFFFFFFFU
/* Halfwords below 0x100: every node of the tree is a branch. */
#define TREE_BRANCHES 0x003F003FU
#define SWEPT_ADDRESSES 0x800U
/* Tree nodes with links short enough to stay inside the model memory. */
#define TREE_NODES 0xC13FC13FU

struct hifi_group {
	const char *name;
	uint32_t memory_mask;
	/* First record of the group; it sets the state that no register shows. */
	uint32_t first_code;
	uint32_t (*prepare)(struct dsp_input *input);
};

static struct dsp_input inputs[DSP_RECORD_COUNT];
static struct hifi_model model;
static uint32_t chip_memory[HIFI_MEMORY_WORDS];
static uint32_t random_state;

static uint32_t random_next(void) {
	random_state ^= random_state << 13;
	random_state ^= random_state >> 17;
	random_state ^= random_state << 5;
	return random_state;
}

static uint32_t random_below(uint32_t limit) {
	return (random_next() >> 8) % limit;
}

static size_t user_register_get_index(enum hifi_user_register number) {
	size_t index = 0;
	while (HIFI_USER_REGISTERS[index] != number)
		index++;
	return index;
}

static uint32_t input_get_user_register(const struct dsp_input *input, enum hifi_user_register number) {
	return input->hifi[user_register_get_index(number)];
}

static uint32_t input_set_pointer(struct dsp_input *input, uint32_t range) {
	uint32_t s = random_below(DSP_AR_COUNT);
	input->ar[s] = DSP_NCW1_BASE + POINTER_MIN + random_below(range);
	return s;
}

static uint32_t register_choose_other(uint32_t s) {
	return (s + 1 + random_below(DSP_AR_COUNT - 1)) % DSP_AR_COUNT;
}

static uint32_t prepare_shift(struct dsp_input *input) {
	uint32_t operation = HIFI_CUST0_SHIFT_D0_TO_C0 + random_below(4);
	uint32_t s = random_below(16);
	uint32_t t = operation == HIFI_CUST0_SHIFT_ACC ? random_below(8) * 2 : random_below(16);
	uint32_t r = random_below(16);
	if (random_below(2)) {
		r = 0;
		t &= 3;
		input->ar[s] = random_below(80) - 40;
	}
	return HIFI_CUST0(operation, r, s, t);
}

static uint32_t prepare_add(struct dsp_input *_input __attribute__((unused))) {
	return HIFI_CUST1(HIFI_CUST1_ADD, random_below(6), random_below(4) * 4, 0);
}

static uint32_t prepare_arithmetic(struct dsp_input *_input __attribute__((unused))) {
	return HIFI_CUST1(HIFI_CUST1_ARITHMETIC, 0, 0, random_below(8));
}

static uint32_t prepare_transfer(struct dsp_input *_input __attribute__((unused))) {
	uint32_t form = random_below(4);
	if (form == 3)
		return HIFI_CUST1(HIFI_CUST1_TRANSFER, 1, random_below(16), HIFI_TRANSFER_MAX);
	return HIFI_CUST1(HIFI_CUST1_TRANSFER, 0, random_below(16), form);
}

static uint32_t prepare_mac(struct dsp_input *input) {
	uint32_t s = input_set_pointer(input, 0x400);
	return HIFI_LSCI(random_below(256), random_below(HIFI_LSCI_MAC_LAST + 1), s, random_below(16));
}

static uint32_t prepare_load(struct dsp_input *input) {
	uint32_t s = input_set_pointer(input, 0x400);
	uint32_t form = random_below(6);
	if (form == 0)
		return HIFI_CUST1(HIFI_CUST1_LOAD_ACC, random_below(16), s, random_below(4) * 4);
	if (form == 1)
		return HIFI_LSCI(random_below(256), HIFI_LSCI_UNPACK, s, random_below(16));
	return HIFI_CUST1(HIFI_CUST1_LOAD_D0 + form - 2, random_below(16), s, random_below(16));
}

static uint32_t prepare_store(struct dsp_input *input) {
	uint32_t s = input_set_pointer(input, 0x400);
	uint32_t form = random_below(9);
	if (form == 8)
		return HIFI_LSCI(random_below(256), HIFI_LSCI_PACK, s, random_below(16));
	return HIFI_CUST1(HIFI_CUST1_STORE_HALF_UPDATE + form, random_below(16), s, random_below(16));
}

static uint32_t prepare_bits(struct dsp_input *input) {
	uint32_t s = input_set_pointer(input, 0x400);
	uint32_t t = register_choose_other(s);
	switch (random_below(4)) {
		case 0:
			if (random_below(2)) {
				uint32_t next_bit = input_get_user_register(input, HIFI_BIT_WORD) >> 31;
				uint32_t next_code = (input_get_user_register(input, HIFI_CODE) << 1) | next_bit;
				input->ar[t] = next_code + random_below(3) - 1;
			}
			return HIFI_CUST0(HIFI_CUST0_GET_CODE_BIT, 0, s, t);
		case 1:
			input->ar[t] = random_below(0x100) - 0x80;
			return HIFI_CUST0(HIFI_CUST0_LOAD_BIT_WORD, random_below(16), s, t);
		case 2:
			return HIFI_CUST0(HIFI_CUST0_GET_BIT, random_below(16), s, t);
	}
	return HIFI_CUST0(HIFI_CUST0_BIT_STATE, 0, s, t);
}

static uint32_t prepare_tree(struct dsp_input *input) {
	uint32_t s = input_set_pointer(input, 0x100);
	input->ar[s] &= ~1U;
	uint32_t t = random_below(16);
	if (random_below(8) == 0)
		return HIFI_CUST0(HIFI_CUST0_BIT_STATE, 1, s, t);
	return HIFI_CUST0(HIFI_CUST0_WALK_TREE, random_below(16), s, t);
}

static const struct hifi_group GROUPS[] = {
	{ "shifts", ANY_DATA, 0, prepare_shift },
	{ "additions", ANY_DATA, 0, prepare_add },
	{ "accumulator arithmetic, division and butterfly", ANY_DATA, 0, prepare_arithmetic },
	{ "transfers and maxima", ANY_DATA, 0, prepare_transfer },
	{ "multiplications with parallel loads", ANY_DATA, 0, prepare_mac },
	{ "loads", ANY_DATA, 0, prepare_load },
	{ "stores", ANY_DATA, 0, prepare_store },
	{ "bit stream and Huffman codes", ANY_DATA, HIFI_CUST0(HIFI_CUST0_GET_CODE_BIT, 0, FIRST_POINTER, 4),
		prepare_bits },
	{ "Huffman trees", TREE_NODES, HIFI_CUST0(HIFI_CUST0_BIT_STATE, 1, FIRST_POINTER, 4), prepare_tree },
};

/* Random registers are almost never equal or neighbours, where comparisons and carries change. */
static void registers_make_neighbours(struct dsp_input *input) {
	size_t from = random_below(DSP_HIFI_REGISTER_COUNT);
	size_t to = random_below(DSP_HIFI_REGISTER_COUNT);
	uint32_t value = input->hifi[from] + random_below(3) - 1;
	input->hifi[to] = value & (UINT32_MAX >> (32 - HIFI_USER_REGISTER_WIDTHS[to]));
}

static void registers_randomize(struct dsp_input *input) {
	for (size_t i = 0; i < DSP_AR_COUNT; i++)
		input->ar[i] = random_next();
	for (size_t i = 0; i < DSP_HIFI_REGISTER_COUNT; i++) {
		uint32_t value = random_next();
		if (HIFI_USER_REGISTERS[i] <= HIFI_ACC_H)
			value = (int32_t) value >> random_below(32);
		if (HIFI_USER_REGISTERS[i] == HIFI_BITS_LEFT && random_below(4) == 0)
			value = random_below(3);
		input->hifi[i] = value & (UINT32_MAX >> (32 - HIFI_USER_REGISTER_WIDTHS[i]));
	}
	if (random_below(2) == 0)
		registers_make_neighbours(input);
}

static uint32_t record_prepare(const struct hifi_group *group, struct dsp_input *input, bool is_first) {
	registers_randomize(input);
	if (is_first && group->first_code != 0) {
		input->ar[FIRST_POINTER] = DSP_NCW1_BASE + POINTER_MIN;
		return group->first_code;
	}
	return group->prepare(input);
}

static void memory_randomize(uint32_t mask) {
	for (size_t i = 0; i < HIFI_MEMORY_WORDS; i++)
		model.memory[i] = random_next() & mask;
	ati_write_words(DSP_SCRATCH_CHIP_ADDRESS, model.memory, HIFI_MEMORY_WORDS);
}

static uint32_t memory_count_errors(void) {
	uint32_t errors = 0;
	ati_read_words(DSP_SCRATCH_CHIP_ADDRESS, chip_memory, HIFI_MEMORY_WORDS);
	for (size_t i = 0; i < HIFI_MEMORY_WORDS; i++)
		errors += chip_memory[i] != model.memory[i];
	return errors;
}

static bool register_check(
	const struct dsp_input *input,
	const char *file,
	uint32_t number,
	uint32_t expected,
	uint32_t got,
	bool show
) {
	if (got != expected && show) {
		printf("# %06lX state %03lX: %s%lu expected %08lX, got %08lX\n", input->code & CODE_MASK,
			input_get_user_register(input, HIFI_STATE), file, number, expected, got);
	}
	return got == expected;
}

static bool record_check(const struct dsp_core *core, size_t index, bool show) {
	const struct dsp_input *input = &inputs[index];
	for (size_t i = 0; i < DSP_AR_COUNT; i++)
		model.ar[i] = input->ar[i];
	for (size_t i = 0; i < DSP_HIFI_REGISTER_COUNT; i++)
		model.ur[HIFI_USER_REGISTERS[i]] = input->hifi[i];
	hifi_model_execute(&model, input->code & CODE_MASK);

	struct dsp_output output;
	dsp_run_get_output(core, index, &output);
	bool matches = output.vector == DSP_VECTOR_NONE;
	if (!matches && show)
		printf("# %06lX raised vector %lu cause %lu\n", input->code & CODE_MASK, output.vector, output.cause);
	for (uint32_t i = 0; i < DSP_AR_COUNT; i++)
		matches &= register_check(input, "a", i, model.ar[i], output.ar[i], show);
	for (size_t i = 0; i < DSP_HIFI_REGISTER_COUNT; i++) {
		uint32_t number = HIFI_USER_REGISTERS[i];
		matches &= register_check(input, "u", number, model.ur[number], output.hifi[i], show);
	}
	return matches;
}

static void test_group(const struct hifi_group *group, const struct dsp_core *core) {
	uint32_t register_errors = 0;
	uint32_t memory_errors = 0;
	random_state = 0x13579BDF;
	memory_randomize(group->memory_mask);
	for (uint32_t batch = 0; batch < BATCH_COUNT; batch++) {
		for (size_t i = 0; i < DSP_RECORD_COUNT; i++) {
			uint32_t code = record_prepare(group, &inputs[i], batch == 0 && i == 0);
			inputs[i].code = NEXT_CODE_BYTE | code;
		}
		dsp_run_start(core, inputs, DSP_RECORD_COUNT, true);
		if (!test_check_invariant(group->name, dsp_run_wait(core)))
			return;
		for (size_t i = 0; i < DSP_RECORD_COUNT; i++)
			register_errors += !record_check(core, i, register_errors < MISMATCHES_SHOWN);
		memory_errors += memory_count_errors();
	}
	test_eq_u32(group->name, 0, register_errors);
	test_eq_u32("memory matches the model", 0, memory_errors);
}

/* The instruction takes the last bit of a word at every address of the bit stream. */
static uint32_t prepare_last_bit(struct dsp_input *input, uint32_t address, enum hifi_cust0_operation operation) {
	input->ar[FIRST_POINTER] = DSP_NCW1_BASE + POINTER_MIN;
	input->hifi[user_register_get_index(HIFI_BITS_LEFT)] = 1;
	input->hifi[user_register_get_index(HIFI_BIT_ADDRESS)] = address;
	/* Close to the address before and after the step. */
	input->hifi[user_register_get_index(HIFI_LAST_CODE_ADDRESS)] = (address + random_below(11) - 3) & 0xFFFF;
	return HIFI_CUST0(operation, 0, FIRST_POINTER, FIRST_POINTER + 1);
}

static uint32_t prepare_code_bit(struct dsp_input *input, uint32_t address) {
	return prepare_last_bit(input, address, HIFI_CUST0_GET_CODE_BIT);
}

static uint32_t prepare_bit(struct dsp_input *input, uint32_t address) {
	return prepare_last_bit(input, address, HIFI_CUST0_GET_BIT);
}

static uint32_t prepare_tree_step(struct dsp_input *input, uint32_t address) {
	return prepare_last_bit(input, address, HIFI_CUST0_WALK_TREE);
}

struct stream_sweep {
	const char *name;
	uint32_t (*prepare)(struct dsp_input *input, uint32_t address);
};

static const struct stream_sweep STREAM_SWEEPS[] = {
	{ "a code bit at every stream address", prepare_code_bit },
	{ "a bit at every stream address", prepare_bit },
	{ "a tree step at every stream address", prepare_tree_step },
};

static void test_stream_sweep(const struct stream_sweep *sweep, const struct dsp_core *core) {
	uint32_t errors = 0;
	random_state = 0x13579BDF;
	memory_randomize(TREE_BRANCHES);
	for (uint32_t address = 0; address < SWEPT_ADDRESSES; address += DSP_RECORD_COUNT) {
		for (size_t i = 0; i < DSP_RECORD_COUNT; i++) {
			registers_randomize(&inputs[i]);
			inputs[i].code = NEXT_CODE_BYTE | sweep->prepare(&inputs[i], address + i);
		}
		dsp_run_start(core, inputs, DSP_RECORD_COUNT, true);
		if (!test_check_invariant(sweep->name, dsp_run_wait(core)))
			return;
		for (size_t i = 0; i < DSP_RECORD_COUNT; i++)
			errors += !record_check(core, i, errors < MISMATCHES_SHOWN);
	}
	test_eq_u32(sweep->name, 0, errors);
}

int main(void) {
	test_start("ATI media DSP HiFi instructions");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	/* or a1, a1, a1 twice; a record replaces the first one. */
	static const uint8_t SLOT_CODE[] = { 0x10, 0x11, 0x20, 0x10, 0x11, 0x20 };
	for (size_t i = 0; i < ARRAY_SIZE(DSP_CORES); i++) {
		const struct dsp_core *core = &DSP_CORES[i];
		test_category(core->name);
		if (!test_check("the monitor starts", dsp_monitor_start(core)))
			continue;
		dsp_window_set(core, DSP_WINDOW_NCW1, DSP_SCRATCH_CHIP_ADDRESS);
		dsp_code_write(core, SLOT_CODE, sizeof(SLOT_CODE));
		for (size_t group = 0; group < ARRAY_SIZE(GROUPS); group++)
			test_group(&GROUPS[group], core);
		for (size_t sweep = 0; sweep < ARRAY_SIZE(STREAM_SWEEPS); sweep++)
			test_stream_sweep(&STREAM_SWEEPS[sweep], core);
		dsp_reset_assert(core);
	}
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
