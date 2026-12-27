#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "ati/dsp/monitor.h"

/*
 * A write of @trigger_value to @trigger starts the watched event, which must be over after @event_clocks.
 * waveform_capture() takes its first value @first_clock clocks after the trigger.
 */
struct waveform_request {
	uint32_t watched;
	uint32_t trigger;
	uint32_t trigger_value;
	uint32_t event_clocks;
	uint32_t first_clock;
};

struct waveform_edge {
	uint32_t clock;
	uint32_t value;
};

bool waveform_open(const struct dsp_core *core);
/*
 * Starts the event and records every change of the register bits in @mask during @request->event_clocks. Two reads are
 * about 70 clocks apart. Stores the number of recorded changes in @recorded.
 */
bool waveform_record_edges(
	const struct dsp_core *core,
	const struct waveform_request *request,
	uint32_t mask,
	struct waveform_edge *edges,
	uint32_t count,
	uint32_t *recorded
);
/* Fills @values with one period of a register that repeats its values, one value per DSP clock from any phase. Fails
 * when a clock of the period got no sample. */
bool waveform_capture_periodic(const struct dsp_core *core, uint32_t watched, uint32_t *values, uint32_t period);
/* Fills @values with the watched register, one value per DSP clock. */
bool waveform_capture(
	const struct dsp_core *core,
	const struct waveform_request *request,
	uint32_t *values,
	uint32_t count
);
