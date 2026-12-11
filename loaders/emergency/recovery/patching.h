#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "flashing.h"
#include "vkp.h"

enum patching_direction {
	PATCHING_APPLY,
	PATCHING_REVERT,
};

typedef struct patching_check_t patching_check_t;

struct patching_check_t {
	uint32_t changes;
	uint32_t conflicts;
	uint32_t conflict_address;
	uint32_t conflict_line;
	bool is_bootcore_changed;
};

void patching_check(const vkp_patch_t *patch, enum patching_direction direction, patching_check_t *check);
flashing_result_t patching_execute(
	const vkp_patch_t *patch,
	enum patching_direction direction,
	flashing_progress_t progress,
	void (*start_verify)(void)
);
