#pragma once

#include <pmb887x.h>

#if defined(BOARD_SIEMENS_C81)
#define ATI_BOARD_DATA_WINDOW MMICIF_MMAP_BASE
#define ATI_BOARD_INDEX_WINDOW (MMICIF_MMAP_BASE + BIT(17))
#define ATI_BOARD_REFERENCE_KHZ 10280U
/* CP microcode in the C81 sw51 firmware image. */
#define ATI_BOARD_CP_MICROCODE ((const volatile uint32_t *) 0xA044FC44U)
#else
#error No ATI wiring for this board
#endif

enum ati_board_panel {
	ATI_BOARD_PANEL_TYPE_0,
	ATI_BOARD_PANEL_TYPE_1,
	ATI_BOARD_PANEL_TYPE_2,
	ATI_BOARD_PANEL_INVALID,
};

void ati_board_power_up(void);
enum ati_board_panel ati_board_panel_detect(void);
void ati_board_camera_power_set(bool enabled);
