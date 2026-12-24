#include <pmb887x.h>
#include <string.h>

#include "ati/common/ati-board.h"
#include "ati/dsp/monitor.h"
#include "test.h"

#include "ati/dsp/image-base-code.inc"
#include "ati/dsp/timing-code.inc"

#define RATE_WINDOW_US 32000U
#define PROGRAM_INSTRUCTIONS 160U
#define INSTRUCTION_BYTES 3U
#define PROGRAM_BYTES (PROGRAM_INSTRUCTIONS * INSTRUCTION_BYTES)
#define SUM_FIRST_INCREMENT 4U
#define SUM_ADDITIONS 9U

/* An image is aligned to 64 bytes, so its base lies anywhere in a 4 KiB page. */
static const uint32_t BASE_OFFSETS[] = { 0x40, 0x7C0, 0xFC0 };

/* The function crosses a 64 KiB boundary of the chip memory or starts at it. */
static const uint32_t SUM_CHIP_ADDRESSES[] = { DSP_SCRATCH_CHIP_ADDRESS - 16, DSP_SCRATCH_CHIP_ADDRESS };

static uint32_t cycle_count_read(const struct dsp_core *core) {
	struct dsp_input input = { 0 };
	struct dsp_output output = { 0 };
	test_check_invariant("CCOUNT is read", dsp_execute(core, DSP_CODE(CYCLE_COUNT), &input, &output));
	return output.ar[4];
}

static void test_speed(const struct dsp_core *core) {
	uint32_t first = cycle_count_read(core);
	stopwatch_t started = stopwatch_get();
	stopwatch_usleep_wd(RATE_WINDOW_US);
	uint32_t last = cycle_count_read(core);
	uint32_t rate_khz = (uint64_t) (last - first) * 1000 / stopwatch_elapsed_us(started);
	printf("# %lu kHz, expected %u kHz\n", rate_khz, ATI_BOARD_REFERENCE_KHZ);
	test_check("the core runs at SCLK",
		test_u32_in_interval(rate_khz, ATI_BOARD_REFERENCE_KHZ * 95 / 100, ATI_BOARD_REFERENCE_KHZ * 105 / 100));
}

/* addi a4, a4, increment */
static void program_set_increment(uint8_t *program, uint32_t instruction, uint8_t increment) {
	uint8_t *code = &program[instruction * INSTRUCTION_BYTES];
	code[0] = 0x42;
	code[1] = 0xC4;
	code[2] = increment;
}

static uint32_t program_execute(const struct dsp_core *core, const uint8_t *program) {
	struct dsp_input input = { 0 };
	struct dsp_output output = { 0 };
	bool completed = dsp_execute(core, program, PROGRAM_BYTES, &input, &output);
	test_check_invariant("the program completes", completed && output.vector == DSP_VECTOR_NONE);
	return output.ar[4];
}

static void test_code_changes(const struct dsp_core *core) {
	static uint8_t program[PROGRAM_BYTES];
	for (uint32_t i = 0; i < PROGRAM_INSTRUCTIONS; i++)
		program_set_increment(program, i, 1);
	test_eq_u32("a straight program runs", PROGRAM_INSTRUCTIONS, program_execute(core, program));

	uint32_t errors = 0;
	for (uint32_t i = 0; i < PROGRAM_INSTRUCTIONS; i++) {
		program_set_increment(program, i, 2);
		uint32_t sum = program_execute(core, program);
		program_set_increment(program, i, 1);
		if (sum == PROGRAM_INSTRUCTIONS + 1)
			continue;
		printf("# instruction %lu at chip address %06lX: sum %lu\n", i,
			core->monitor_chip_address + DSP_MONITOR_SLOT + i * INSTRUCTION_BYTES, sum);
		errors++;
	}
	test_eq_u32("every changed instruction takes effect", 0, errors);
}

static uint32_t sum_get_word(uint32_t offset) {
	uint32_t word;
	memcpy(&word, &DSP_CODE_SUM[offset], sizeof(word));
	return word;
}

/* No code of the function stays in front of the boundary when it starts there. */
static void sum_write(uint32_t chip_address) {
	for (size_t i = 0; i < ARRAY_SIZE(SUM_CHIP_ADDRESSES); i++) {
		for (uint32_t offset = 0; offset < sizeof(DSP_CODE_SUM); offset += 4)
			ati_write32(SUM_CHIP_ADDRESSES[i] + offset, 0);
	}
	for (uint32_t offset = 0; offset < sizeof(DSP_CODE_SUM); offset += 4)
		ati_write32(chip_address + offset, sum_get_word(offset));
}

static bool sum_execute(const struct dsp_core *core, const struct dsp_input *input, uint32_t *sum) {
	struct dsp_output output = { 0 };
	bool completed = dsp_execute(core, DSP_CODE(CALL_SUM), input, &output);
	*sum = output.ar[4];
	return completed;
}

static bool patch_execute(const struct dsp_core *core, const struct dsp_input *input) {
	struct dsp_output output = { 0 };
	return dsp_execute(core, DSP_CODE(PATCH), input, &output);
}

/* The core calls the function as written, with one addition patched, and with the old code back. */
static bool sum_change_takes_effect(
	const struct dsp_core *core,
	const struct dsp_core *writer,
	uint32_t chip_address,
	bool same_window,
	uint32_t addition
) {
	uint32_t function = DSP_NCW1_BASE + chip_address - core->monitor_chip_address;
	uint32_t patch_base = same_window ? function : DSP_NCW2_BASE + chip_address;
	uint32_t offset = SUM_FIRST_INCREMENT + addition * INSTRUCTION_BYTES;
	uint32_t word_offset = offset & ~3U;
	struct dsp_input input = {
		.ar[2] = function,
		.ar[3] = patch_base + word_offset,
		.ar[5] = sum_get_word(word_offset) + (1U << ((offset & 3) * 8)),
	};
	uint32_t before = 0, patched = 0, restored = 0;
	bool completed;
	sum_write(chip_address);
	if (writer == core) {
		struct dsp_output output = { 0 };
		completed = dsp_execute(core, DSP_CODE(CALL_PATCH_RESTORE), &input, &output);
		before = output.ar[6];
		patched = output.ar[7];
		restored = output.ar[4];
	} else {
		struct dsp_input old_code = input;
		old_code.ar[5] = sum_get_word(word_offset);
		completed = sum_execute(core, &input, &before) &&
			patch_execute(writer, &input) && sum_execute(core, &input, &patched) &&
			patch_execute(writer, &old_code) && sum_execute(core, &input, &restored);
	}
	if (completed && before == SUM_ADDITIONS && patched == SUM_ADDITIONS + 1 && restored == SUM_ADDITIONS)
		return true;
	printf("# function at %06lX, addition %lu: completed %u, sums %lu, %lu, %lu\n",
		chip_address, addition, completed, before, patched, restored);
	return false;
}

static void test_dsp_changes(
	const char *name,
	const struct dsp_core *core,
	const struct dsp_core *writer,
	bool same_window
) {
	uint32_t errors = 0;
	for (size_t i = 0; i < ARRAY_SIZE(SUM_CHIP_ADDRESSES); i++) {
		for (uint32_t addition = 0; addition < SUM_ADDITIONS; addition++)
			errors += !sum_change_takes_effect(core, writer, SUM_CHIP_ADDRESSES[i], same_window, addition);
	}
	test_eq_u32(name, 0, errors);
}

int main(void) {
	test_start("ATI media DSP image base");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	for (size_t i = 0; i < ARRAY_SIZE(BASE_OFFSETS); i++) {
		struct dsp_core cores[] = { DSP_CORES[0], DSP_CORES[1] };
		bool started = true;
		for (size_t n = 0; n < ARRAY_SIZE(cores); n++) {
			cores[n].monitor_chip_address += BASE_OFFSETS[i];
			started = test_check("the monitor starts", dsp_monitor_start(&cores[n])) && started;
			dsp_window_set(&cores[n], DSP_WINDOW_NCW1, cores[n].monitor_chip_address);
		}
		for (size_t n = 0; started && n < ARRAY_SIZE(cores); n++) {
			const struct dsp_core *core = &cores[n];
			test_category(core->name);
			printf("# image at %06lX\n", core->monitor_chip_address);
			test_speed(core);
			test_code_changes(core);
			test_dsp_changes("a store through the same window changes code", core, core, true);
			test_dsp_changes("a store through another window changes code", core, core, false);
			test_dsp_changes("a store of the other core changes code", core, &cores[1 - n], false);
		}
		for (size_t n = 0; n < ARRAY_SIZE(cores); n++)
			dsp_reset_assert(&cores[n]);
	}
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
