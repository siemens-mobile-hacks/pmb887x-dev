#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "ati/image-path/image-path.h"

#define REFERENCE_MCU_LUMA 256U
#define REFERENCE_MCU_CHROMA 64U
#define REFERENCE_MCU_BYTES (REFERENCE_MCU_LUMA + 2 * REFERENCE_MCU_CHROMA)

struct reference_memory {
	uint32_t base;
	uint32_t size;
	uint8_t *bytes;
};

/* Computes what the path writes to @output for an image that is copied without scaling. */
void reference_copy(
	const struct ati_image_path *path,
	const struct reference_memory *source,
	struct reference_memory *output
);
