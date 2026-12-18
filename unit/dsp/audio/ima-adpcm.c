#include "dsp/audio/ima-adpcm.h"

#define CODE_SIGN		0x8
#define CODE_MAGNITUDE	0x7

static const uint16_t STEPS[IMA_ADPCM_STEP_INDEX_MAX + 1] = {
	7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107,
	118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963,
	1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894,
	6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794,
	32767,
};

static const int8_t STEP_INDEX_ADJUST[CODE_MAGNITUDE + 1] = { -1, -1, -1, -1, 2, 4, 6, 8 };

int16_t ima_adpcm_decode(struct ima_adpcm_decoder *decoder, uint8_t code) {
	int32_t step = STEPS[decoder->step_index];
	int32_t difference = step >> 3;
	if (code & 4)
		difference += step;
	if (code & 2)
		difference += step >> 1;
	if (code & 1)
		difference += step >> 2;

	int32_t predictor = decoder->predictor + ((code & CODE_SIGN) ? -difference : difference);
	if (predictor > INT16_MAX)
		predictor = INT16_MAX;
	if (predictor < INT16_MIN)
		predictor = INT16_MIN;

	int32_t step_index = decoder->step_index + STEP_INDEX_ADJUST[code & CODE_MAGNITUDE];
	if (step_index < 0)
		step_index = 0;
	if (step_index > IMA_ADPCM_STEP_INDEX_MAX)
		step_index = IMA_ADPCM_STEP_INDEX_MAX;

	decoder->predictor = (int16_t) predictor;
	decoder->step_index = (uint8_t) step_index;
	return decoder->predictor;
}
