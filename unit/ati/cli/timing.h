#pragma once

#include <stdint.h>

#include "ati/common/ati.h"

#define CLI_TIMING_DEFAULT \
	{ .phase_setup = 1, .cs_high = 1, .cs_setup = 1, .cs_hold = 1, .write_low = 1, .write_high = 2 }

/* Fields of CLI_SIGNAL_ADJUST in clocks, minus one for the strobe. TFT_CLI_SIGNAL_ADJUST has the same layout. */
struct cli_timing {
	uint32_t phase_setup;
	uint32_t cs_high;
	uint32_t cs_setup;
	uint32_t cs_hold;
	uint32_t write_low;
	uint32_t write_high;
	uint32_t data_delay;
};

static inline uint32_t cli_timing_encode(const struct cli_timing *timing) {
	return (timing->phase_setup << W218X_CLI_SIGNAL_ADJUST_PHASE_SETUP_SHIFT) |
		(timing->cs_high << W218X_CLI_SIGNAL_ADJUST_CS_HIGH_SHIFT) |
		(timing->cs_setup << W218X_CLI_SIGNAL_ADJUST_CS_SETUP_SHIFT) |
		(timing->cs_hold << W218X_CLI_SIGNAL_ADJUST_CS_HOLD_SHIFT) |
		(timing->write_low << W218X_CLI_SIGNAL_ADJUST_WRITE_LOW_SHIFT) |
		(timing->write_high << W218X_CLI_SIGNAL_ADJUST_WRITE_HIGH_SHIFT) |
		(timing->data_delay << W218X_CLI_SIGNAL_ADJUST_DATA_DELAY_SHIFT);
}
