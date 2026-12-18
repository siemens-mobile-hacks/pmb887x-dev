#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "dsp/hle/user-rom.h"

#define DSP_RECORDER_SAMPLE_RATE_HZ	8000

void dsp_recorder_reset(const struct dsp_recorder *recorder);
size_t dsp_recorder_get_block_frames(const struct dsp_recorder *recorder);
bool dsp_recorder_read(const struct dsp_recorder *recorder, int16_t *samples);
