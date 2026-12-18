#pragma once

#include <stdint.h>

#define IMA_ADPCM_STEP_INDEX_MAX	88

struct ima_adpcm_decoder {
	int16_t predictor;
	uint8_t step_index;
};

int16_t ima_adpcm_decode(struct ima_adpcm_decoder *decoder, uint8_t code);
