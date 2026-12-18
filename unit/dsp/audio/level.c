#include <math.h>
#include <stdlib.h>
#include <pmb887x.h>

#include "dsp/audio/level.h"

#define FULL_SCALE	32768.0f
#define PI			3.14159265f

static float amplitude_to_dbfs(float amplitude) {
	return 20.0f * log10f(amplitude / FULL_SCALE + 1e-10f);
}

struct audio_level audio_level_measure(const int16_t *samples, size_t count, uint32_t rate_hz, uint32_t tone_hz) {
	int64_t sum = 0;
	for (size_t i = 0; i < count; i++)
		sum += samples[i];
	int32_t dc_offset = sum / (int64_t) count;

	float coefficient = 2.0f * cosf(2.0f * PI * tone_hz / rate_hz);
	float previous = 0;
	float before_previous = 0;
	float energy = 0;
	for (size_t i = 0; i < count; i++) {
		float sample = samples[i] - dc_offset;
		float current = sample + coefficient * previous - before_previous;
		before_previous = previous;
		previous = current;
		energy += sample * sample;
	}

	float tone_power = previous * previous + before_previous * before_previous -
		coefficient * previous * before_previous;
	return (struct audio_level) {
		.tone_dbfs = amplitude_to_dbfs(2.0f * sqrtf(tone_power) / count),
		.rms_dbfs = amplitude_to_dbfs(sqrtf(energy / count)),
		.dc_offset = dc_offset,
	};
}

void audio_level_print_db(const char *name, float db) {
	int tenths = (int) lroundf(db * 10.0f);
	printf("%s%s%d.%d dB", name, tenths < 0 ? "-" : "", abs(tenths) / 10, abs(tenths) % 10);
}
