#include <pmb887x.h>

#include "ati/dsp/hifi-model.h"
#include "ati/dsp/monitor.h"
#include "ati/dsp/opcode-map-layout.h"
#include "ati/dsp/xtensa-model.h"
#include "test.h"

#define BLOCK_CODES 0x1000U
#define BLOCK_WORDS (BLOCK_CODES / 32U)
#define BLOCK_TIMEOUT_US 500000U
#define STOP_LIMIT 16U
#define UPPER_BYTES 256U
#define CANDIDATE_LIMIT 32U
#define SHOWN_LIMIT 40U
#define FIXED_FIELDS 0xFF000FU
/* or a1, a1, a1 and nop.n after a 3-byte code; nop.n three times after a 2-byte one. */
#define WIDE_PADDING 0x10000000U
#define WIDE_NEXT_WORD 0xF03D2011U
#define NARROW_PADDING 0xF03D0000U
#define NARROW_NEXT_WORD 0xF03DF03DU

/* All codes with one op0 field. */
struct opcode_space {
	const char *name;
	uint32_t op0;
};

struct opcode_block {
	uint32_t first_code;
	uint32_t skip[BLOCK_WORDS];
	uint32_t legal[BLOCK_WORDS];
};

static const struct opcode_space SPACES[] = {
	{ "QRST", 0x0 }, { "LSAI", 0x2 }, { "LSCI", 0x3 }, { "MAC16", 0x4 }, { "SI", 0x6 }, { "B", 0x7 },
	{ "L32I.N", 0x8 }, { "S32I.N", 0x9 }, { "ADD.N", 0xA }, { "ADDI.N", 0xB }, { "ST2", 0xC }, { "ST3", 0xD },
	{ "reserved E", 0xE }, { "reserved F", 0xF },
};

static const uint32_t SCANNER_IMAGE[] = {
#include "ati/dsp/opcode-map.inc"
};

static struct opcode_block block;

static uint32_t context_read(const struct dsp_core *core, uint32_t offset) {
	return ati_read(core->monitor_chip_address + DSP_MAP_CONTEXT + offset);
}

static void context_write(const struct dsp_core *core, uint32_t offset, uint32_t value) {
	ati_write32(core->monitor_chip_address + DSP_MAP_CONTEXT + offset, value);
}

static void scanner_start(const struct dsp_core *core) {
	dsp_reset_assert(core);
	dsp_window_set(core, DSP_WINDOW_CW1, core->monitor_chip_address);
	for (uint32_t offset = 0; offset < DSP_MAP_BYTES; offset += 4)
		ati_write32(core->monitor_chip_address + offset, 0);
	ati_write_words(core->monitor_chip_address, SCANNER_IMAGE, ARRAY_SIZE(SCANNER_IMAGE));
	ati_mm_write(dsp_register(core, W218X_DSP0_CTRL_RUN), W218X_DSP0_CTRL_RUN_RUN);
	dsp_reset_release(core);
}

/* The scan cannot survive these: they leave the slot, stop the core or change what the scanner relies on. */
static bool instruction_is_skipped(const struct xtensa_instruction *instruction) {
	switch (instruction->class) {
		case XTENSA_CLASS_BRANCH:
		case XTENSA_CLASS_LOOP:
		case XTENSA_CLASS_WINDOW:
		case XTENSA_CLASS_EXCEPTION:
		case XTENSA_CLASS_CACHE_TAG:
		case XTENSA_CLASS_TLB:
		case XTENSA_CLASS_SPECIAL:
		case XTENSA_CLASS_WAIT:
			return true;
	}
	return false;
}

static size_t block_find_candidates(uint32_t first_code, const struct xtensa_instruction **candidates) {
	size_t count = 0;
	for (size_t i = 0; i < XTENSA_INSTRUCTION_COUNT && count < CANDIDATE_LIMIT; i++) {
		const struct xtensa_instruction *instruction = &XTENSA_INSTRUCTIONS[i];
		if (((instruction->code ^ first_code) & instruction->mask & FIXED_FIELDS) == 0)
			candidates[count++] = instruction;
	}
	return count;
}

static void block_prepare(uint32_t first_code) {
	const struct xtensa_instruction *candidates[CANDIDATE_LIMIT];
	size_t count = block_find_candidates(first_code, candidates);
	block.first_code = first_code;
	for (uint32_t word = 0; word < BLOCK_WORDS; word++) {
		uint32_t skip = 0;
		uint32_t legal = 0;
		for (uint32_t bit = 0; bit < 32; bit++) {
			uint32_t code = first_code + (word * 32 + bit) * DSP_MAP_ENCODING_STEP;
			size_t i = 0;
			while (i < count && (code & candidates[i]->mask) != candidates[i]->code)
				i++;
			if (i < count) {
				legal |= 1U << bit;
				skip |= (uint32_t) instruction_is_skipped(candidates[i]) << bit;
			} else if (hifi_has_code(code) && hifi_is_legal(code)) {
				legal |= 1U << bit;
			}
		}
		block.skip[word] = skip;
		block.legal[word] = legal;
	}
}

static void scan_start(const struct dsp_core *core, uint32_t first_index) {
	bool is_narrow = xtensa_code_get_size(block.first_code) == 2;
	ati_write_words(core->monitor_chip_address + DSP_MAP_SKIP, block.skip, BLOCK_WORDS);
	ati_write32(core->monitor_chip_address + DSP_MAP_SLOT + 4, is_narrow ? NARROW_NEXT_WORD : WIDE_NEXT_WORD);
	context_write(core, DSP_MAP_PADDING, is_narrow ? NARROW_PADDING : WIDE_PADDING);
	context_write(core, DSP_MAP_ENCODING, block.first_code + first_index * DSP_MAP_ENCODING_STEP);
	context_write(core, DSP_MAP_COUNT, BLOCK_CODES - first_index);
	context_write(core, DSP_MAP_INDEX, first_index);
	context_write(core, DSP_MAP_WORD, 0);
	context_write(core, DSP_MAP_CAUSES, 0);
	context_write(core, DSP_MAP_REQUEST, context_read(core, DSP_MAP_REQUEST) + 1);
}

static bool scan_wait(const struct dsp_core *core) {
	stopwatch_t started = stopwatch_get();
	while (context_read(core, DSP_MAP_DONE) != context_read(core, DSP_MAP_REQUEST)) {
		if (stopwatch_elapsed_us(started) > BLOCK_TIMEOUT_US)
			return false;
	}
	return true;
}

static void bitmap_merge(const struct dsp_core *core, uint32_t *legal) {
	uint32_t words[BLOCK_WORDS];
	ati_read_words(core->monitor_chip_address + DSP_MAP_BITMAP, words, BLOCK_WORDS);
	for (uint32_t word = 0; word < BLOCK_WORDS; word++)
		legal[word] |= words[word];
}

/* Waits for the end of the block. A code that stops the core is an error, the scan goes on behind it. */
static uint32_t scan_finish(const struct dsp_core *core, uint32_t *legal) {
	uint32_t stops = 0;
	while (!scan_wait(core) && stops < STOP_LIMIT) {
		uint32_t index = context_read(core, DSP_MAP_INDEX);
		printf("# %s stopped at %06lX\n", core->name, context_read(core, DSP_MAP_ENCODING));
		stops++;
		bitmap_merge(core, legal);
		scanner_start(core);
		scan_start(core, index + 1);
		test_watchdog_reset();
	}
	bitmap_merge(core, legal);
	return stops;
}

static uint32_t bitmap_count_errors(const uint32_t *legal, uint32_t *shown) {
	uint32_t errors = 0;
	for (uint32_t word = 0; word < BLOCK_WORDS; word++) {
		uint32_t difference = (legal[word] ^ block.legal[word]) & ~block.skip[word];
		if (difference == 0)
			continue;
		if (*shown < SHOWN_LIMIT) {
			printf("# codes from %06lX: expected %08lX, got %08lX, skipped %08lX\n",
				block.first_code + word * 32 * DSP_MAP_ENCODING_STEP, block.legal[word], legal[word], block.skip[word]);
			(*shown)++;
		}
		errors += __builtin_popcount(difference);
	}
	return errors;
}

static void test_space(const struct opcode_space *space) {
	uint32_t errors[ARRAY_SIZE(DSP_CORES)] = { 0 };
	uint32_t causes[ARRAY_SIZE(DSP_CORES)] = { 0 };
	uint32_t shown = 0;
	uint32_t block_count = xtensa_code_get_size(space->op0) == 2 ? 1 : UPPER_BYTES;
	for (uint32_t upper = 0; upper < block_count; upper++) {
		block_prepare((upper << 16) | space->op0);
		for (size_t i = 0; i < ARRAY_SIZE(DSP_CORES); i++)
			scan_start(&DSP_CORES[i], 0);
		for (size_t i = 0; i < ARRAY_SIZE(DSP_CORES); i++) {
			uint32_t legal[BLOCK_WORDS] = { 0 };
			errors[i] += scan_finish(&DSP_CORES[i], legal);
			errors[i] += bitmap_count_errors(legal, &shown);
			causes[i] |= context_read(&DSP_CORES[i], DSP_MAP_CAUSES);
		}
		test_watchdog_reset();
	}
	for (size_t i = 0; i < ARRAY_SIZE(DSP_CORES); i++) {
		printf("# %s, %s\n", space->name, DSP_CORES[i].name);
		test_eq_u32("legal and illegal codes", 0, errors[i]);
		test_eq_u32("other exception causes", 0, causes[i] & ~(1U << DSP_CAUSE_ILLEGAL));
	}
}

int main(void) {
	test_start("ATI media DSP opcode map");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	for (size_t i = 0; i < ARRAY_SIZE(DSP_CORES); i++)
		scanner_start(&DSP_CORES[i]);
	for (size_t i = 0; i < ARRAY_SIZE(SPACES); i++)
		test_space(&SPACES[i]);
	for (size_t i = 0; i < ARRAY_SIZE(DSP_CORES); i++)
		dsp_reset_assert(&DSP_CORES[i]);
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
