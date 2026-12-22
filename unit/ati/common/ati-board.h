#pragma once

#include <pmb887x.h>

#if defined(BOARD_SIEMENS_C81)
#define ATI_BOARD_DATA_WINDOW MMICIF_MMAP_BASE
#define ATI_BOARD_INDEX_WINDOW (MMICIF_MMAP_BASE + BIT(17))
#else
#error No ATI wiring for this board
#endif

void ati_board_power_up(void);
void ati_board_camera_power_set(bool enabled);
