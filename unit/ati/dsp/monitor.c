#include <pmb887x.h>

#include "ati/dsp/monitor.h"
#include "test.h"

#define MONITOR_TIMEOUT_US 300000U
#define WINDOW_SIZE (W218X_DSP0_PMB_CACHE_SIZE0_SIZE)
#define WINDOW_STRIDE (W218X_DSP0_PMB_CACHE_OFFSET1 - W218X_DSP0_PMB_CACHE_OFFSET0)
#define WINDOW_COUNT (DSP_WINDOW_NCW2 + 1U)
#define RECORDS_OFFSET 0x2000U
#define DSP1_MONITOR_CHIP_ADDRESS ATI_SRAM_BASE
#define DSP0_MONITOR_CHIP_ADDRESS (ATI_SRAM_BASE + 0x8000U)

/* or a1, a1, a1: the core has no 3-byte nop. */
static const uint8_t PADDING_3_BYTES[] = { 0x10, 0x11, 0x20 };
/* nop.n */
static const uint8_t PADDING_2_BYTES[] = { 0x3D, 0xF0 };

static const uint32_t MONITOR_IMAGE[] = {
#include "ati/dsp/monitor.inc"
};

const struct dsp_core DSP_CORES[2] = {
	{
		"media DSP 1",
		DSP1_MONITOR_CHIP_ADDRESS,
		W218X_DSP1_CTRL_RUN - W218X_DSP0_CTRL_RUN,
		W218X_RBBM_SOFT_RESET_DSP1,
		W218X_DSP_INT_MASK_DSP1_INT_MASK,
		W218X_GEN_INT_STATUS_DSP1_INT_STAT,
	},
	{
		"media DSP 0",
		DSP0_MONITOR_CHIP_ADDRESS,
		0,
		W218X_RBBM_SOFT_RESET_DSP0,
		W218X_DSP_INT_MASK_DSP0_INT_MASK,
		W218X_GEN_INT_STATUS_DSP0_INT_STAT,
	},
};

const struct dsp_core *dsp_core_get_other(const struct dsp_core *core) {
	return core == &DSP_CORES[0] ? &DSP_CORES[1] : &DSP_CORES[0];
}

uint32_t dsp_register(const struct dsp_core *core, uint32_t dsp0_offset) {
	return dsp0_offset + core->block_offset;
}

void dsp_reset_assert(const struct dsp_core *core) {
	ati_mm_update(W218X_RBBM_SOFT_RESET, 0, core->reset_mask);
}

void dsp_reset_release(const struct dsp_core *core) {
	ati_mm_update(W218X_RBBM_SOFT_RESET, core->reset_mask, 0);
}

void dsp_window_set(const struct dsp_core *core, enum dsp_window window, uint32_t base) {
	ati_mm_write(dsp_register(core, W218X_DSP0_PMB_CACHE_OFFSET0) + window * WINDOW_STRIDE, base);
	dsp_window_size_set(core, window, WINDOW_SIZE);
}

void dsp_window_size_set(const struct dsp_core *core, enum dsp_window window, uint32_t bytes) {
	ati_mm_write(dsp_register(core, W218X_DSP0_PMB_CACHE_SIZE0) + window * WINDOW_STRIDE, bytes);
}

void dsp_monitor_load(const struct dsp_core *core) {
	dsp_reset_assert(core);
	ati_mm_write(dsp_register(core, W218X_DSP0_CTRL_RUN), 0);
	dsp_window_set(core, DSP_WINDOW_CW1, core->monitor_chip_address);
	for (uint32_t window = DSP_WINDOW_CW2; window < WINDOW_COUNT; window++)
		dsp_window_set(core, window, 0);
	ati_write_words(core->monitor_chip_address, MONITOR_IMAGE, ARRAY_SIZE(MONITOR_IMAGE));
	for (uint32_t offset = DSP_MONITOR_CONTEXT; offset < DSP_MONITOR_BYTES; offset += 4)
		ati_write32(core->monitor_chip_address + offset, 0);
}

bool dsp_monitor_start(const struct dsp_core *core) {
	dsp_monitor_load(core);
	ati_mm_write(dsp_register(core, W218X_DSP0_CTRL_RUN), W218X_DSP0_CTRL_RUN_RUN);
	dsp_reset_release(core);
	stopwatch_t started = stopwatch_get();
	while (dsp_monitor_get_boots(core) == 0) {
		if (stopwatch_elapsed_us(started) > MONITOR_TIMEOUT_US)
			return false;
	}
	return true;
}

static uint32_t context_read(const struct dsp_core *core, uint32_t offset) {
	return ati_read(core->monitor_chip_address + DSP_MONITOR_CONTEXT + offset);
}

static void context_write(const struct dsp_core *core, uint32_t offset, uint32_t value) {
	ati_write32(core->monitor_chip_address + DSP_MONITOR_CONTEXT + offset, value);
}

uint32_t dsp_monitor_get_boots(const struct dsp_core *core) {
	return context_read(core, DSP_CONTEXT_BOOTS);
}

uint32_t dsp_monitor_get_boot_state(const struct dsp_core *core, uint32_t offset) {
	return ati_read(core->monitor_chip_address + DSP_MONITOR_BOOT_STATE + offset);
}

static uint8_t slot_get_byte(const uint8_t *code, size_t size, size_t offset) {
	if (offset < size)
		return code[offset];
	size_t padding = DSP_MONITOR_SLOT_BYTES - size;
	size_t narrow_bytes = (padding * sizeof(PADDING_2_BYTES)) % sizeof(PADDING_3_BYTES) * sizeof(PADDING_2_BYTES);
	size_t position = offset - size;
	if (position < narrow_bytes)
		return PADDING_2_BYTES[position % sizeof(PADDING_2_BYTES)];
	return PADDING_3_BYTES[(position - narrow_bytes) % sizeof(PADDING_3_BYTES)];
}

void dsp_code_write(const struct dsp_core *core, const uint8_t *code, size_t size) {
	for (size_t offset = 0; offset < DSP_MONITOR_SLOT_BYTES; offset += 4) {
		uint32_t word = 0;
		for (size_t i = 0; i < 4; i++)
			word |= (uint32_t) slot_get_byte(code, size, offset + i) << (i * 8);
		ati_write32(core->monitor_chip_address + DSP_MONITOR_SLOT + offset, word);
	}
}

static uint32_t record_get_chip_address(const struct dsp_core *core, size_t index) {
	return core->monitor_chip_address + RECORDS_OFFSET + index * DSP_RECORD_BYTES;
}

/* The monitor reads a whole input before it writes the output, so both share one record. */
void dsp_run_start(const struct dsp_core *core, const struct dsp_input *inputs, size_t count, bool use_hifi) {
	size_t input_words = (use_hifi ? sizeof(*inputs) : offsetof(struct dsp_input, hifi)) / sizeof(uint32_t);
	for (size_t index = 0; index < count; index++)
		ati_write_words(record_get_chip_address(core, index), (const uint32_t *) &inputs[index], input_words);
	context_write(core, DSP_CONTEXT_INPUT, DSP_CW1_BASE + RECORDS_OFFSET);
	context_write(core, DSP_CONTEXT_OUTPUT, DSP_CW1_BASE + RECORDS_OFFSET);
	context_write(core, DSP_CONTEXT_COUNT, count);
	context_write(core, DSP_CONTEXT_USE_HIFI, use_hifi);
	context_write(core, DSP_CONTEXT_REQUEST, context_read(core, DSP_CONTEXT_REQUEST) + 1);
}

static bool dsp_run_is_done(const struct dsp_core *core) {
	return context_read(core, DSP_CONTEXT_DONE) == context_read(core, DSP_CONTEXT_REQUEST);
}

bool dsp_run_wait(const struct dsp_core *core) {
	stopwatch_t started = stopwatch_get();
	while (!dsp_run_is_done(core)) {
		if (stopwatch_elapsed_us(started) > MONITOR_TIMEOUT_US)
			return false;
	}
	return true;
}

uint32_t dsp_run_get_word(const struct dsp_core *core, size_t index, uint32_t record_offset) {
	return ati_read(record_get_chip_address(core, index) + record_offset);
}

void dsp_run_get_output(const struct dsp_core *core, size_t index, struct dsp_output *output) {
	ati_read_words(record_get_chip_address(core, index), (uint32_t *) output, sizeof(*output) / sizeof(uint32_t));
}

bool dsp_execute(
	const struct dsp_core *core,
	const uint8_t *code,
	size_t size,
	const struct dsp_input *input,
	struct dsp_output *output
) {
	dsp_code_write(core, code, size);
	dsp_run_start(core, input, 1, false);
	if (!dsp_run_wait(core))
		return false;
	dsp_run_get_output(core, 0, output);
	return true;
}
