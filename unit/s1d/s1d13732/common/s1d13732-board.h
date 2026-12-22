#pragma once

#include <pmb887x.h>

#include "lcd/lcd-controller.h"

struct s1d13732_panel_detect_result {
	enum lcd_controller_type controller_type;
	uint8_t sampled_patterns;
	uint8_t high_patterns;
};

void s1d13732_board_reset(void);
void s1d13732_board_clock_enable(void);
void s1d13732_board_clock_disable(void);
void s1d13732_board_panel_select(bool selected);
void s1d13732_board_panel_reset(void);
void s1d13732_board_release_fpdat(void);
struct s1d13732_panel_detect_result s1d13732_board_panel_detect(void);
