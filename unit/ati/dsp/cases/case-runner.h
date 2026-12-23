#pragma once

#include "ati/dsp/cases/case-stream.h"
#include "ati/dsp/monitor.h"

/* Loads the state monitor and starts the core. */
bool case_monitor_start(const struct dsp_core *core);
/* Copies a case into a slot; its AR registers are in physical order. */
void case_write(const struct dsp_core *core, size_t slot, const struct dsp_case *test);
/* Runs the cases of the first slots; on a timeout *stopped is the slot that did not end. */
bool case_run(const struct dsp_core *core, size_t count, size_t *stopped);
/* Reads the normalized final state of a slot. */
void case_read_result(const struct dsp_core *core, size_t slot, const struct dsp_case *test, uint32_t *words);
