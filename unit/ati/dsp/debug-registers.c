#include <pmb887x.h>

#include "ati/dsp/monitor.h"
#include "test.h"

#include "ati/dsp/control-code.inc"

#define SETTLE_US 3000U
#define SAMPLE_COUNT 256U
#define DATA_OFFSET 0x40U
#define DATA_ADDRESS (DSP_NCW1_BASE + DATA_OFFSET)
#define DATA_CHIP_ADDRESS (DSP_SCRATCH_CHIP_ADDRESS + DATA_OFFSET)
#define SLOT_ADDRESS (DSP_CW1_BASE + DSP_MONITOR_SLOT)
#define FETCH_AHEAD_BYTES 8U
#define FREEZE_COUNT 200U
#define INSTRUCTION_BYTES 3U
#define LOOP_INSTRUCTIONS 6U
#define JUMP_OPCODE 6U
#define JUMP_BASE_BYTES 4U
#define JUMP_OFFSET_SHIFT 6U
#define FREEZE_PHASES_US 13U
#define LATER_WORD_HALF 6U
#define BUS_COUNTS 8U

struct instruction_case {
	const char *name;
	uint8_t code[INSTRUCTION_BYTES];
	uint32_t destination;
	bool is_load;
	bool is_store;
};

struct frozen_sample {
	uint32_t position;
	uint32_t instruction;
	uint32_t destination;
	uint32_t bus_distance;
	bool is_waiting;
};

static const struct instruction_case INSTRUCTION_CASES[] = {
	{ "addi a3, a3, 1", { 0x32, 0xC3, 0x01 }, 3, false, false },
	{ "add a5, a3, a4", { 0x40, 0x53, 0x80 }, 5, false, false },
	{ "movi a5, 123", { 0x52, 0xA0, 0x7B }, 5, false, false },
	{ "l32i a4, a2, 0", { 0x42, 0x22, 0x00 }, 4, true, false },
	{ "l8ui a4, a2, 0", { 0x42, 0x02, 0x00 }, 4, true, false },
	{ "s32i a3, a2, 0 (r field)", { 0x32, 0x62, 0x00 }, 6, false, true },
};

static bool program_start(const struct dsp_core *core, const uint8_t *code, size_t size, uint32_t address) {
	if (!test_check("the monitor starts", dsp_monitor_start(core)))
		return false;
	dsp_window_set(core, DSP_WINDOW_NCW1, DSP_SCRATCH_CHIP_ADDRESS);
	struct dsp_input input = { .ar[2] = address, .ar[3] = 1 };
	dsp_code_write(core, code, size);
	dsp_run_start(core, &input, 1, false);
	stopwatch_usleep_wd(SETTLE_US);
	return true;
}

static bool is_loop_address(uint32_t address, size_t loop_bytes) {
	return address - SLOT_ADDRESS < loop_bytes + FETCH_AHEAD_BYTES;
}

static void test_program_counters(const struct dsp_core *core, size_t loop_bytes) {
	uint32_t execute_strays = 0;
	uint32_t fetch_strays = 0;
	uint32_t fetches = 0;
	for (uint32_t i = 0; i < SAMPLE_COUNT; i++) {
		if (!is_loop_address(ati_mm_read(dsp_register(core, W218X_DSP0_DEBUG_PC_EXECUTE)), loop_bytes))
			execute_strays++;
		uint32_t fetch = ati_mm_read(dsp_register(core, W218X_DSP0_DEBUG_PC_FETCH));
		if (is_loop_address(fetch, loop_bytes)) {
			fetches++;
		} else if (fetch != DATA_ADDRESS) {
			fetch_strays++;
		}
	}
	test_eq_u32("PC_EXECUTE stays at the loop", 0, execute_strays);
	test_check("PC_FETCH shows the loop", fetches != 0);
	test_eq_u32("and nothing else but the data address", 0, fetch_strays);
	test_watchdog_reset();
}

static void test_transfer_address(const struct dsp_core *core, size_t loop_bytes, uint32_t data_transfer) {
	uint32_t slot = core->monitor_chip_address + DSP_MONITOR_SLOT;
	uint32_t fetches = 0;
	uint32_t transfers = 0;
	for (uint32_t i = 0; i < SAMPLE_COUNT; i++) {
		uint32_t value = ati_mm_read(dsp_register(core, W218X_DSP0_DEBUG_FETCH_ADDR));
		if (value - slot < loop_bytes + FETCH_AHEAD_BYTES)
			fetches++;
		if (value == data_transfer)
			transfers++;
	}
	test_eq_u32("FETCH_ADDR shows only code and data of the loop", SAMPLE_COUNT, fetches + transfers);
	test_check("both appear", fetches != 0 && transfers != 0);
	test_watchdog_reset();
}

static void test_trace_data(const struct dsp_core *core) {
	if (test_is_qemu()) {
		test_skip("TRACE_DATA", "requires a trace of every bus transfer");
		return;
	}
	uint32_t last = 0;
	uint32_t values = 0;
	uint32_t failures = 0;
	for (uint32_t i = 0; i < SAMPLE_COUNT; i++) {
		uint32_t value = ati_mm_read(dsp_register(core, W218X_DSP0_DEBUG_TRACE_DATA));
		if (value == 0 || is_loop_address(value, sizeof(DSP_CODE_INCREMENT_FOREVER)))
			continue;
		if (value <= last)
			failures++;
		last = value;
		values++;
	}
	test_check("TRACE_DATA shows the counter of the loop", values > 1);
	test_eq_u32("which only grows, 0 or an address of the loop", 0, failures);
	test_watchdog_reset();
}

static void test_read_count(const struct dsp_core *core) {
	uint32_t offset = dsp_register(core, W218X_DSP0_DEBUG_UNK34);
	uint32_t failures = 0;
	uint32_t last = ati_mm_read(offset) & W218X_DSP0_DEBUG_UNK34_READ_COUNT;
	for (uint32_t i = 0; i < SAMPLE_COUNT; i++) {
		uint32_t count = ati_mm_read(offset) & W218X_DSP0_DEBUG_UNK34_READ_COUNT;
		uint32_t next = (last + BIT(W218X_DSP0_DEBUG_UNK34_READ_COUNT_SHIFT)) & W218X_DSP0_DEBUG_UNK34_READ_COUNT;
		if (count != next)
			failures++;
		last = count;
	}
	test_eq_u32("READ_COUNT counts the host reads of its word", 0, failures);
	test_watchdog_reset();
}

static void test_stopped_core(const struct dsp_core *core) {
	static const uint32_t OFFSETS[] = {
		W218X_DSP0_DEBUG_TRACE_DATA, W218X_DSP0_DEBUG_PC_FETCH, W218X_DSP0_DEBUG_PC_EXECUTE,
		W218X_DSP0_DEBUG_FETCH_ADDR, W218X_DSP0_DEBUG_BUS_ADDR,
	};
	ati_mm_write(dsp_register(core, W218X_DSP0_CTRL_RUN), 0);
	uint32_t changes = 0;
	for (size_t i = 0; i < ARRAY_SIZE(OFFSETS); i++) {
		uint32_t offset = dsp_register(core, OFFSETS[i]);
		uint32_t held = ati_mm_read(offset);
		for (uint32_t sample = 0; sample < SAMPLE_COUNT; sample++) {
			if (ati_mm_read(offset) != held)
				changes++;
		}
		test_watchdog_reset();
	}
	test_eq_u32("a stopped core holds all of them", 0, changes);
}

static size_t loop_build(const struct instruction_case *test, uint8_t *code) {
	size_t size = 0;
	for (uint32_t i = 0; i < LOOP_INSTRUCTIONS; i++) {
		for (uint32_t byte = 0; byte < INSTRUCTION_BYTES; byte++)
			code[size++] = test->code[byte];
	}
	uint32_t jump = ((0U - size - JUMP_BASE_BYTES) << JUMP_OFFSET_SHIFT) | JUMP_OPCODE;
	for (uint32_t byte = 0; byte < INSTRUCTION_BYTES; byte++)
		code[size++] = jump >> (byte * 8);
	return size;
}

static uint32_t read_field(const struct dsp_core *core, uint32_t offset, uint32_t mask) {
	return (ati_mm_read(dsp_register(core, offset)) & mask) / (mask & (~mask + 1));
}

static struct frozen_sample read_frozen_sample(const struct dsp_core *core) {
	uint32_t run = dsp_register(core, W218X_DSP0_CTRL_RUN);
	ati_mm_write(run, 0);
	struct frozen_sample sample = {
		.position = ati_mm_read(dsp_register(core, W218X_DSP0_DEBUG_PC_EXECUTE)) - SLOT_ADDRESS,
		.instruction = ati_mm_read(dsp_register(core, W218X_DSP0_DEBUG_UNK20)),
		.destination = read_field(core, W218X_DSP0_DEBUG_UNK00, W218X_DSP0_DEBUG_UNK00_DEST),
		.is_waiting = read_field(core, W218X_DSP0_DEBUG_UNK00, W218X_DSP0_DEBUG_UNK00_LOAD_WAIT) != 0,
	};
	uint32_t bus_count = read_field(core, W218X_DSP0_DEBUG_UNK34, W218X_DSP0_DEBUG_UNK34_UNK12);
	uint32_t control_count = read_field(core, W218X_DSP0_CTRL_UNK18, W218X_DSP0_CTRL_UNK18_UNK20);
	sample.bus_distance = (bus_count - control_count) % BUS_COUNTS;
	ati_mm_write(run, W218X_DSP0_CTRL_RUN_RUN);
	return sample;
}

/* While the core waits for a load, and at a load itself, the word may still show other bytes. */
static void test_instruction(const struct dsp_core *core, const struct instruction_case *test) {
	uint8_t code[(LOOP_INSTRUCTIONS + 1) * INSTRUCTION_BYTES];
	size_t size = loop_build(test, code);
	printf("# %s\n", test->name);
	if (!program_start(core, code, size, DATA_ADDRESS))
		return;
	uint32_t first_bytes = test->code[0] | ((uint32_t) test->code[1] << 8);
	uint32_t matched = 0;
	uint32_t other = 0;
	uint32_t wrong_bytes = 0;
	uint32_t wrong_registers = 0;
	uint32_t wrong_states = 0;
	uint32_t distances = 0;
	for (uint32_t i = 0; i < FREEZE_COUNT; i++) {
		struct frozen_sample sample = read_frozen_sample(core);
		stopwatch_usleep(i % FREEZE_PHASES_US);
		uint32_t state = sample.instruction & W218X_DSP0_DEBUG_UNK20_STATE;
		uint32_t expected_state =
			sample.is_waiting ? W218X_DSP0_DEBUG_UNK20_STATE_WAIT : W218X_DSP0_DEBUG_UNK20_STATE_RUN;
		wrong_states += state != expected_state;
		distances |= BIT(sample.bus_distance);
		if (sample.position != LATER_WORD_HALF)
			continue;
		if ((sample.instruction & 0xFFFFU) == first_bytes) {
			matched++;
			wrong_registers += sample.destination != test->destination;
		} else if (sample.is_waiting || test->is_load) {
			other++;
		} else {
			wrong_bytes++;
		}
	}
	printf("# %lu matches, %lu samples of loads with other bytes\n", matched, other);
	test_check("UNK20 shows the instruction at PC_EXECUTE", matched != 0 && wrong_bytes == 0);
	test_eq_u32("UNK00.DEST is its register", 0, wrong_registers);
	test_eq_u32("STATE and LOAD_WAIT agree", 0, wrong_states);
	bool is_distance_fixed = (distances & (distances - 1)) == 0;
	test_check(test->is_store ? "stores change the distance of the two bus counters" :
		"the two bus counters keep their distance", is_distance_fixed != test->is_store);
	test_watchdog_reset();
}

static void test_bus_address(const struct dsp_core *core, size_t loop_bytes) {
	uint32_t fetches = 0;
	uint32_t transfers = 0;
	for (uint32_t i = 0; i < SAMPLE_COUNT; i++) {
		uint32_t address = ati_mm_read(dsp_register(core, W218X_DSP0_DEBUG_BUS_ADDR));
		if (is_loop_address(address, loop_bytes))
			fetches++;
		if (address == DATA_ADDRESS)
			transfers++;
	}
	printf("# %lu fetches, %lu transfers\n", fetches, transfers);
	test_eq_u32("BUS_ADDR shows only the loop and its data", SAMPLE_COUNT, fetches + transfers);
	test_check("both appear", fetches != 0 && transfers != 0);
	test_watchdog_reset();
}

static void test_core(const struct dsp_core *core) {
	test_category(core->name);
	if (!program_start(core, DSP_CODE(INCREMENT_FOREVER), 0))
		return;
	test_program_counters(core, sizeof(DSP_CODE_INCREMENT_FOREVER));
	test_trace_data(core);
	test_read_count(core);
	test_stopped_core(core);

	if (!program_start(core, DSP_CODE(LOAD_FOREVER), DATA_ADDRESS))
		return;
	test_program_counters(core, sizeof(DSP_CODE_LOAD_FOREVER));
	if (test_is_qemu()) {
		test_skip("bus trace and frozen instructions", "requires a trace of every instruction and bus transfer");
		dsp_reset_assert(core);
		return;
	}
	test_transfer_address(core, sizeof(DSP_CODE_LOAD_FOREVER), DATA_CHIP_ADDRESS);
	test_bus_address(core, sizeof(DSP_CODE_LOAD_FOREVER));

	if (!program_start(core, DSP_CODE(STORE_FOREVER), DATA_ADDRESS))
		return;
	test_transfer_address(core, sizeof(DSP_CODE_STORE_FOREVER),
		DATA_CHIP_ADDRESS | W218X_DSP0_DEBUG_FETCH_ADDR_IS_WRITE);
	for (uint32_t i = 0; i < ARRAY_SIZE(INSTRUCTION_CASES); i++)
		test_instruction(core, &INSTRUCTION_CASES[i]);
	dsp_reset_assert(core);
}

int main(void) {
	test_start("ATI media DSP debug registers");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	for (size_t i = 0; i < ARRAY_SIZE(DSP_CORES); i++)
		test_core(&DSP_CORES[i]);
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
