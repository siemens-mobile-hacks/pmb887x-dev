#pragma once

#include <stdint.h>

enum board_hwid {
	BOARD_HWID_S68 = 0x24,
	BOARD_HWID_EL71 = 0x28,
	BOARD_HWID_E71 = 0x2D,
};

uint8_t board_read_hwid(void);
const char *board_get_model_name(uint8_t hwid);
