#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ati/common/ati.h"
#include "ati/dsp/core.h"
#include "ati/dsp/monitor-layout.h"

#define DSP_SCRATCH_CHIP_ADDRESS (ATI_SRAM_BASE + 0x10000U)
#define DSP_RECORD_COUNT 96U

/* Address of a register of either core block as this core sees its own block. */
#define DSP_OWN_REGISTER(offset) (DSP_CORE_REGS_BASE + ((offset) & 0xFFU))

/* The code argument and the size argument of a program from a *-code.inc file. */
#define DSP_CODE(name) DSP_CODE_##name, sizeof(DSP_CODE_##name)

enum dsp_window {
	DSP_WINDOW_CW1,
	DSP_WINDOW_CW2,
	DSP_WINDOW_CW3,
	DSP_WINDOW_CW4,
	DSP_WINDOW_NCW1,
	DSP_WINDOW_NCW2,
};

struct dsp_core {
	const char *name;
	uint32_t monitor_chip_address;
	uint32_t block_offset;
	uint32_t reset_mask;
	uint32_t interrupt_mask;
	uint32_t interrupt_status;
};

struct dsp_input {
	uint32_t ar[DSP_AR_COUNT];
	uint32_t sar;
	uint32_t hifi[DSP_HIFI_REGISTER_COUNT];
	uint32_t code;
};

struct dsp_output {
	uint32_t ar[DSP_AR_COUNT];
	uint32_t sar;
	uint32_t hifi[DSP_HIFI_REGISTER_COUNT];
	uint32_t vector;
	uint32_t cause;
	uint32_t excvaddr;
	uint32_t epc1;
	uint32_t epc2;
	uint32_t depc;
	uint32_t ps;
	uint32_t lcount;
	uint32_t windowbase;
	uint32_t windowstart;
	uint32_t window_events;
	uint32_t cycles;
	uint32_t interrupt;
	uint32_t epc3;
	uint32_t debugcause;
};

_Static_assert(offsetof(struct dsp_input, code) == DSP_RECORD_CODE, "dsp_input layout");
_Static_assert(offsetof(struct dsp_output, vector) == DSP_RECORD_VECTOR, "dsp_output layout");
_Static_assert(offsetof(struct dsp_output, debugcause) == DSP_RECORD_DEBUGCAUSE, "dsp_output layout");

extern const struct dsp_core DSP_CORES[2];

const struct dsp_core *dsp_core_get_other(const struct dsp_core *core);
/* Register of the DSP 0 block moved to the block of the core. */
uint32_t dsp_register(const struct dsp_core *core, uint32_t dsp0_offset);
void dsp_reset_assert(const struct dsp_core *core);
void dsp_reset_release(const struct dsp_core *core);
void dsp_window_set(const struct dsp_core *core, enum dsp_window window, uint32_t base);
void dsp_window_size_set(const struct dsp_core *core, enum dsp_window window, uint32_t bytes);
void dsp_monitor_load(const struct dsp_core *core);
bool dsp_monitor_start(const struct dsp_core *core);
uint32_t dsp_monitor_get_boots(const struct dsp_core *core);
uint32_t dsp_monitor_get_boot_state(const struct dsp_core *core, uint32_t offset);
void dsp_code_write(const struct dsp_core *core, const uint8_t *code, size_t size);
void dsp_run_start(const struct dsp_core *core, const struct dsp_input *inputs, size_t count, bool use_hifi);
bool dsp_run_wait(const struct dsp_core *core);
uint32_t dsp_run_get_word(const struct dsp_core *core, size_t index, uint32_t record_offset);
void dsp_run_get_output(const struct dsp_core *core, size_t index, struct dsp_output *output);
bool dsp_execute(
	const struct dsp_core *core,
	const uint8_t *code,
	size_t size,
	const struct dsp_input *input,
	struct dsp_output *output
);
