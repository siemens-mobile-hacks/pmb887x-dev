#pragma once

#include <pmb887x.h>

static inline __attribute__((always_inline)) bool chip_is_pmb8875(void) {
	return (SCU_CHIPID & SCU_CHIPID_CHIPD) == SCU_CHIPID_CHIPD_PMB8875;
}
