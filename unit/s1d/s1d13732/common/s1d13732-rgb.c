#include "s1d13732-rgb.h"

#include "s1d13732-host.h"

void s1d13732_rgb_start(uint32_t horizontal_total, uint32_t vertical_total, uint32_t pixel_clock_divider) {
	uint32_t width = horizontal_total / 2, height = vertical_total / 2;

	s1d13732_register_write(S1D13732_LCD_IF_CLK, pixel_clock_divider / 2 - 1);
	s1d13732_register_write(S1D13732_LCD_IF_CFG, S1D13732_LCD_IF_CFG_RGB_IF_PANEL_DATA_BUS_WIDTH_BITS16);
	s1d13732_register_write(S1D13732_LCD1_HT, horizontal_total / 8 - 1);
	s1d13732_register_write(S1D13732_LCD1_HDP, width / 2 - 1);
	s1d13732_register_write(S1D13732_LCD1_HDP_START_POS, 8);
	s1d13732_register_write(S1D13732_LCD1_FPLINE, 4);
	s1d13732_register_write(S1D13732_LCD1_FPLINE_PULSE_POS, 0);
	s1d13732_register_write(S1D13732_LCD1_VT, vertical_total - 1);
	s1d13732_register_write(S1D13732_LCD1_VDP, height - 1);
	s1d13732_register_write(S1D13732_LCD1_VDP_START_POS, 8);
	s1d13732_register_write(S1D13732_LCD1_FPFRAME, 1);
	s1d13732_register_write(S1D13732_LCD1_FPFRAME_PULSE_POS, 0);
	s1d13732_register_write(S1D13732_MAIN_WIN_LINE_ADDR_OFFSET, width);
	s1d13732_register_write(
		S1D13732_DISP_MODE_0,
		S1D13732_DISP_MODE_0_LUT1_BYPASS_EN | S1D13732_DISP_MODE_0_MAIN_WIN_BPP_BPP16
	);
	s1d13732_register_write(S1D13732_DISP_MODE_1, S1D13732_DISP_MODE_1_LCD_OUTPUT_PORT_LCD1);
}
