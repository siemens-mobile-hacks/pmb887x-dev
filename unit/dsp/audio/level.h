#pragma once

#include <stddef.h>
#include <stdint.h>

struct audio_level {
	float tone_dbfs;
	float rms_dbfs;
	int32_t dc_offset;
};

struct audio_level audio_level_measure(const int16_t *samples, size_t count, uint32_t rate_hz, uint32_t tone_hz);
void audio_level_print_db(const char *name, float db);
