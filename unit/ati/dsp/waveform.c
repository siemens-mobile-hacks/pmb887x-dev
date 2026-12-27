#include <pmb887x.h>

#include "ati/dsp/waveform.h"
#include "test.h"

#include "ati/dsp/waveform-code.inc"

#define SAMPLES_ADDRESS (ATI_SRAM_BASE + 0x14000U)
#define SAMPLES_MAX 2048U
#define CLOCKS_MAX 1024U
#define COMPLETION_POLLS 40U
#define EMPTY_CLOCKS_MAX 8U

static struct waveform_edge samples[SAMPLES_MAX];

bool waveform_open(const struct dsp_core *core) {
	if (!dsp_monitor_start(core))
		return false;
	dsp_window_set(core, DSP_WINDOW_NCW1, ATI_SRAM_BASE);
	return true;
}

/* The first samples have the longest delay and are late while the code cache fills, which leaves the last clocks
 * empty. */
static bool sort_samples(uint32_t *values, uint32_t count) {
	static bool is_sampled[SAMPLES_MAX];
	uint32_t first_clock = samples[0].clock;
	for (uint32_t i = 0; i < count; i++) {
		first_clock = MIN(first_clock, samples[i].clock);
		is_sampled[i] = false;
	}
	uint32_t last = 0;
	for (uint32_t i = 0; i < count; i++) {
		uint32_t clock = samples[i].clock - first_clock;
		if (clock >= count)
			continue;
		values[clock] = samples[i].value;
		is_sampled[clock] = true;
		last = MAX(last, clock);
	}
	for (uint32_t clock = 0; clock < last; clock++) {
		if (!is_sampled[clock])
			return false;
	}
	for (uint32_t clock = last + 1; clock < count; clock++)
		values[clock] = values[last];
	return last + EMPTY_CLOCKS_MAX >= count;
}

static bool wait_samples(const struct dsp_core *core) {
	for (uint32_t i = 0; i < COMPLETION_POLLS; i++) {
		if (dsp_run_wait(core))
			return true;
		test_watchdog_serve();
	}
	return false;
}

static bool take_samples(const struct dsp_core *core, const struct dsp_input *input, uint32_t count) {
	dsp_run_start(core, input, 1, false);
	if (!wait_samples(core))
		return false;
	ati_read_words(SAMPLES_ADDRESS, (uint32_t *) samples, count * sizeof(samples[0]) / sizeof(uint32_t));
	return true;
}

bool waveform_capture(
	const struct dsp_core *core,
	const struct waveform_request *request,
	uint32_t *values,
	uint32_t count
) {
	if (count > SAMPLES_MAX)
		return false;
	dsp_code_write(core, DSP_CODE(WAVEFORM_SAMPLE));
	struct dsp_input input = {
		.ar = {
			[2] = DSP_MONITOR_SLOT,
			[3] = DSP_MMREG_BASE + request->trigger,
			[4] = request->trigger_value,
			[5] = DSP_NCW1_BASE + SAMPLES_ADDRESS - ATI_SRAM_BASE,
			[6] = count,
			[7] = request->first_clock + count - 1,
			[8] = request->event_clocks,
			[15] = DSP_MMREG_BASE + request->watched,
		},
	};
	if (!take_samples(core, &input, count))
		return false;
	return sort_samples(values, count);
}

bool waveform_capture_periodic(const struct dsp_core *core, uint32_t watched, uint32_t *values, uint32_t period) {
	static bool is_sampled[CLOCKS_MAX];
	if (period > CLOCKS_MAX)
		return false;
	dsp_code_write(core, DSP_CODE(WAVEFORM_FOLD));
	const struct dsp_input input = {
		.ar = {
			[2] = DSP_MMREG_BASE + watched,
			[5] = DSP_NCW1_BASE + SAMPLES_ADDRESS - ATI_SRAM_BASE,
			[6] = SAMPLES_MAX,
		},
	};
	if (!take_samples(core, &input, SAMPLES_MAX))
		return false;

	for (uint32_t clock = 0; clock < period; clock++)
		is_sampled[clock] = false;
	for (uint32_t i = 0; i < SAMPLES_MAX; i++) {
		uint32_t clock = (samples[i].clock - samples[0].clock) % period;
		values[clock] = samples[i].value;
		is_sampled[clock] = true;
	}
	for (uint32_t clock = 0; clock < period; clock++) {
		if (!is_sampled[clock])
			return false;
	}
	return true;
}

bool waveform_record_edges(
	const struct dsp_core *core,
	const struct waveform_request *request,
	uint32_t mask,
	struct waveform_edge *edges,
	uint32_t count,
	uint32_t *recorded
) {
	if (count > SAMPLES_MAX)
		return false;
	dsp_code_write(core, DSP_CODE(WAVEFORM_EDGES));
	for (uint32_t i = 0; i < count; i++)
		ati_write32(SAMPLES_ADDRESS + i * sizeof(edges[0]), 0);
	const struct dsp_input input = {
		.ar = {
			[3] = DSP_MMREG_BASE + request->trigger,
			[4] = request->trigger_value,
			[5] = DSP_NCW1_BASE + SAMPLES_ADDRESS - ATI_SRAM_BASE,
			[6] = count,
			[8] = request->event_clocks,
			[12] = mask,
			[15] = DSP_MMREG_BASE + request->watched,
		},
	};
	dsp_run_start(core, &input, 1, false);
	if (!wait_samples(core))
		return false;
	ati_read_words(SAMPLES_ADDRESS, (uint32_t *) edges, count * sizeof(edges[0]) / sizeof(uint32_t));
	*recorded = 0;
	while (*recorded < count && edges[*recorded].clock != 0)
		(*recorded)++;
	return true;
}
