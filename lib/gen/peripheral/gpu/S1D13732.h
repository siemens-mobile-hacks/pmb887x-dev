#pragma once

#include <bitops.h> // IWYU pragma: export

// S1D13732
// Epson S1D13732 Mobile Graphics Engine
/* Product Information */
#define	S1D13732_PRODUCT_INFO														0x0000
#define	S1D13732_PRODUCT_INFO_REVISION_CODE											GENMASK(1, 0)			 // Revision Code (read only)
#define	S1D13732_PRODUCT_INFO_REVISION_CODE_SHIFT									0
#define	S1D13732_PRODUCT_INFO_PRODUCT_CODE											GENMASK(7, 2)			 // Product Code (read only)
#define	S1D13732_PRODUCT_INFO_PRODUCT_CODE_SHIFT									2
#define	S1D13732_PRODUCT_INFO_DISP_BUF_SIZE											GENMASK(15, 8)			 // Display Buffer Size in units of 4 KB (read only)
#define	S1D13732_PRODUCT_INFO_DISP_BUF_SIZE_SHIFT									8

/* Configuration Pins Status */
#define	S1D13732_CFG_PINS_STATUS													0x0002
#define	S1D13732_CFG_PINS_STATUS_VALUE												GENMASK(7, 0)			 // CNF[7:0] Status (read only)
#define	S1D13732_CFG_PINS_STATUS_VALUE_SHIFT										0

/* SD Memory Card Interface Enable */
#define	S1D13732_SD_IF_EN															0x0004
#define	S1D13732_SD_IF_EN_UNK0														GENMASK(4, 0)			 // Function unknown
#define	S1D13732_SD_IF_EN_UNK0_SHIFT												0
#define	S1D13732_SD_IF_EN_UNK6														BIT(6)					 // Function unknown
#define	S1D13732_SD_IF_EN_PIN_EN													BIT(7)					 // SD Card IF Pin Enable
#define	S1D13732_SD_IF_EN_UNK8														BIT(8)					 // Function unknown

/* Bus Timeout Setting */
#define	S1D13732_BUS_TIMEOUT														0x0006
#define	S1D13732_BUS_TIMEOUT_RESET_INT_DISABLE										BIT(0)					 // Bus Timeout Reset Interrupt Disable
#define	S1D13732_BUS_TIMEOUT_RESET_DISABLE											BIT(1)					 // Bus Timeout Reset Disable
#define	S1D13732_BUS_TIMEOUT_RESET_INT_STATUS										BIT(2)					 // Bus Timeout Reset Interrupt Status (read only)
#define	S1D13732_BUS_TIMEOUT_UNK8													BIT(8)					 // Function unknown
#define	S1D13732_BUS_TIMEOUT_HOST_IF_SETUP_TIMING_CTRL								BIT(9)					 // Host I/F Setup Timing Control: 0 = 5 ns, 1 = 0 ns

/* PLL and clock setting; not in the S1D13719 specification, the firmware always writes 1027h */
#define	S1D13732_PLL_CTRL															0x000C
#define	S1D13732_PLL_CTRL_UNK5														BIT(5)					 // The PLL does not lock without this bit

/* PLL Setting 0; output = (N + 1) * (L + 1) * CLKI */
#define	S1D13732_PLL_0																0x000E
#define	S1D13732_PLL_0_V_DIVIDER													GENMASK(1, 0)			 // V-Divider
#define	S1D13732_PLL_0_V_DIVIDER_SHIFT												0
#define	S1D13732_PLL_0_L_COUNTER													GENMASK(11, 2)			 // L-Counter
#define	S1D13732_PLL_0_L_COUNTER_SHIFT												2
#define	S1D13732_PLL_0_N_COUNTER													GENMASK(15, 12)			 // N-Counter
#define	S1D13732_PLL_0_N_COUNTER_SHIFT												12

/* PLL Setting 1; differs from the S1D13719, the firmware always writes 0103h */
#define	S1D13732_PLL_1																0x0010

/* PLL Setting 2 */
#define	S1D13732_PLL_2																0x0012
#define	S1D13732_PLL_2_DISABLE														BIT(0)					 // PLL Disable: 0 = Enable PLL, 1 = Disable PLL
#define	S1D13732_PLL_2_UNK1															GENMASK(2, 1)			 // Function unknown
#define	S1D13732_PLL_2_UNK1_SHIFT													1
#define	S1D13732_PLL_2_UNK8															BIT(8)					 // Function unknown

/* Miscellaneous Configuration */
#define	S1D13732_MISC_CFG															0x0014
#define	S1D13732_MISC_CFG_POWER_SAVE_MODE											BIT(0)					 // Power Save Mode
#define	S1D13732_MISC_CFG_INTERNAL_OSC_27MHZ_EN										BIT(1)					 // Internal OSC-27MHz Enable
#define	S1D13732_MISC_CFG_INTERNAL_OSC_32KHZ_EN										BIT(2)					 // Internal OSC-32KHz Enable
#define	S1D13732_MISC_CFG_PARALLEL_BYPASS_CS_MODE									BIT(3)					 // Parallel Bypass Chip Select Mode
#define	S1D13732_MISC_CFG_BYPASS_INPUT_PUPD_CTRL									BIT(4)					 // Bypass Input Pull-up/down Control
#define	S1D13732_MISC_CFG_UNK5														BIT(5)					 // Function unknown
#define	S1D13732_MISC_CFG_MEM_POWER_SAVE_STATUS										BIT(6)					 // Memory Power Save Status: 0 = Memory Controller is powered up, 1 = Memory Controller is idling (read only)
#define	S1D13732_MISC_CFG_VNDP_STATUS												BIT(7)					 // Vertical Non-Display Period Status: 0 = In VDP, 1 = In VNDP (read only)
#define	S1D13732_MISC_CFG_LCD_BYPASS_MODE											GENMASK(11, 8)			 // LCD Bypass Mode; the firmware uses 2 for the parallel LCD1 (CX75) and 6 for the serial bypass (S65)
#define	S1D13732_MISC_CFG_LCD_BYPASS_MODE_SHIFT										8
#define	S1D13732_MISC_CFG_LCD_BYPASS_EN												BIT(12)					 // LCD Bypass Enable
#define	S1D13732_MISC_CFG_PARALLEL_BYPASS_DIR_CTRL									BIT(13)					 // Parallel Bypass Direction Control: 0 = Output, 1 = Input
#define	S1D13732_MISC_CFG_PARALLEL_BYPASS_PD_CTRL									BIT(14)					 // Parallel Bypass Pull-down Control
#define	S1D13732_MISC_CFG_UNK15														BIT(15)					 // Function unknown

/* Software Reset */
#define	S1D13732_SW_RESET															0x0016

/* System Clock Setting */
#define	S1D13732_SYSTEM_CLK															0x0018
#define	S1D13732_SYSTEM_CLK_VALUE													GENMASK(1, 0)			 // System Clock Divide: PLL output or CLKI / (value + 1)
#define	S1D13732_SYSTEM_CLK_VALUE_SHIFT												0

/* Indirect Interface Memory Rectangular Address Offset */
#define	S1D13732_MEM_RECT_OFFSET													0x0020
#define	S1D13732_MEM_RECT_OFFSET_VALUE												GENMASK(10, 0)			 // Line offset of the rectangle, (words - 1) * 2
#define	S1D13732_MEM_RECT_OFFSET_VALUE_SHIFT										0

/* Indirect Interface Memory Address 0 */
#define	S1D13732_MEM_ADDR_0															0x0022
#define	S1D13732_MEM_ADDR_0_READ_WRITE_CYCLE										BIT(0)					 // Indirect Interface Read/Write Cycle: 0 = Write Cycle, 1 = Read Cycle
#define	S1D13732_MEM_ADDR_0_VALUE													GENMASK(15, 1)			 // Indirect Interface Memory Address, low bits
#define	S1D13732_MEM_ADDR_0_VALUE_SHIFT												1

/* Indirect Interface Memory Address 1 */
#define	S1D13732_MEM_ADDR_1															0x0024
#define	S1D13732_MEM_ADDR_1_VALUE													GENMASK(2, 0)			 // Indirect Interface Memory Address, high bits
#define	S1D13732_MEM_ADDR_1_VALUE_SHIFT												0
#define	S1D13732_MEM_ADDR_1_MODE													BIT(15)					 // Indirect Interface Memory Address Mode: 0 = Linear, 1 = Rectangular

/* Indirect Interface Memory Rectangular Width */
#define	S1D13732_MEM_RECT_WIDTH														0x0026
#define	S1D13732_MEM_RECT_WIDTH_VALUE												GENMASK(10, 0)			 // Width of the rectangle, (words - 1) * 2
#define	S1D13732_MEM_RECT_WIDTH_VALUE_SHIFT											0

/* Indirect Interface Memory Access Port */
#define	S1D13732_MEM_PORT															0x0028

/* Indirect Interface JPEG Status; the clear bits of the S1D13719 do not hold here */
#define	S1D13732_IND_IF_JPEG_STATUS													0x002C
#define	S1D13732_IND_IF_JPEG_STATUS_UNK3											BIT(3)					 // Function unknown
#define	S1D13732_IND_IF_JPEG_STATUS_UNK7											BIT(7)					 // Function unknown
#define	S1D13732_IND_IF_JPEG_STATUS_UNK11											BIT(11)					 // Function unknown
#define	S1D13732_IND_IF_JPEG_STATUS_UNK15											BIT(15)					 // Function unknown

/* Function unknown; the register holds written values */
#define	S1D13732_UNK_002E															0x002E
#define	S1D13732_UNK_002E_UNK3														BIT(3)					 // Function unknown
#define	S1D13732_UNK_002E_UNK7														BIT(7)					 // Function unknown

/* LCD Interface Clock Setting */
#define	S1D13732_LCD_IF_CLK															0x0030
#define	S1D13732_LCD_IF_CLK_PIX_CLK_DIVIDE											GENMASK(3, 0)			 // Pixel Clock Divide: system clock / ((value + 1) * 2)
#define	S1D13732_LCD_IF_CLK_PIX_CLK_DIVIDE_SHIFT									0
#define	S1D13732_LCD_IF_CLK_SERIAL_CLK_DIVIDE										GENMASK(10, 8)			 // Serial Clock Divide: system clock / ((value + 1) * 2)
#define	S1D13732_LCD_IF_CLK_SERIAL_CLK_DIVIDE_SHIFT									8

/* LCD Interface Configuration */
#define	S1D13732_LCD_IF_CFG															0x0032
#define	S1D13732_LCD_IF_CFG_PANEL_TYPE												GENMASK(1, 0)			 // Panel Type
#define	S1D13732_LCD_IF_CFG_PANEL_TYPE_SHIFT										0
#define	S1D13732_LCD_IF_CFG_PANEL_TYPE_MODE_1										0x0
#define	S1D13732_LCD_IF_CFG_PANEL_TYPE_MODE_4										0x1
#define	S1D13732_LCD_IF_CFG_PANEL_TYPE_MODE_2										0x2
#define	S1D13732_LCD_IF_CFG_PANEL_TYPE_MODE_3										0x3
#define	S1D13732_LCD_IF_CFG_RGB_IF_PANEL_DATA_BUS_WIDTH								GENMASK(6, 4)			 // RGB Interface Panel Data Bus Width
#define	S1D13732_LCD_IF_CFG_RGB_IF_PANEL_DATA_BUS_WIDTH_SHIFT						4
#define	S1D13732_LCD_IF_CFG_RGB_IF_PANEL_DATA_BUS_WIDTH_BITS9						0x0
#define	S1D13732_LCD_IF_CFG_RGB_IF_PANEL_DATA_BUS_WIDTH_BITS12						0x10
#define	S1D13732_LCD_IF_CFG_RGB_IF_PANEL_DATA_BUS_WIDTH_BITS16						0x20
#define	S1D13732_LCD_IF_CFG_RGB_IF_PANEL_DATA_BUS_WIDTH_BITS18						0x30
#define	S1D13732_LCD_IF_CFG_RGB_IF_PANEL_DATA_BUS_WIDTH_BITS24						0x40
#define	S1D13732_LCD_IF_CFG_FPSHIFT_POL												BIT(7)					 // FPSHIFT Polarity: 0 = Rising edge, 1 = Falling edge
#define	S1D13732_LCD_IF_CFG_FPCS1_POL_SEL											BIT(8)					 // FPCS1 Polarity Select: 0 = Active low, 1 = Active high
#define	S1D13732_LCD_IF_CFG_RGB_TYPE_TFT_PANEL										GENMASK(15, 10)			 // RGB Type TFT Panel
#define	S1D13732_LCD_IF_CFG_RGB_TYPE_TFT_PANEL_SHIFT								10
#define	S1D13732_LCD_IF_CFG_RGB_TYPE_TFT_PANEL_GENERAL_TFT_ND_TFD					0x0
#define	S1D13732_LCD_IF_CFG_RGB_TYPE_TFT_PANEL_HR_TFT								0x400
#define	S1D13732_LCD_IF_CFG_RGB_TYPE_TFT_PANEL_CASIO_TFT							0x800
#define	S1D13732_LCD_IF_CFG_RGB_TYPE_TFT_PANEL_TFT_TYPE_2							0xC00
#define	S1D13732_LCD_IF_CFG_RGB_TYPE_TFT_PANEL_TFT_TYPE_3							0x1000
#define	S1D13732_LCD_IF_CFG_RGB_TYPE_TFT_PANEL_SAMSUNG_A_TFT						0xC000

/* LCD Interface Command */
#define	S1D13732_LCD_IF_CMD															0x0034

/* LCD Interface Parameter */
#define	S1D13732_LCD_IF_PARAM														0x0036

/* LCD Interface Status */
#define	S1D13732_LCD_IF_STATUS														0x0038
#define	S1D13732_LCD_IF_STATUS_BUSY													BIT(0)					 // LCD Interface Status: 0 = Ready, 1 = Busy (read only)

/* LCD Interface Frame Transfer */
#define	S1D13732_LCD_IF_FRAME_TRANSFER												0x003A
#define	S1D13732_LCD_IF_FRAME_TRANSFER_TRIGGER										BIT(0)					 // LCD Interface Frame Transfer Trigger

/* LCD Interface Transfer Setting */
#define	S1D13732_LCD_IF_TRANSFER													0x003C
#define	S1D13732_LCD_IF_TRANSFER_AUTO_FRAME_TRANSFER								BIT(0)					 // LCD Interface Auto Frame Transfer
#define	S1D13732_LCD_IF_TRANSFER_UNK6												BIT(6)					 // Function unknown
#define	S1D13732_LCD_IF_TRANSFER_PARAM_CMD_POL_INVERT								BIT(7)					 // Parameter/Command Polarity Invert

/* LCD1 Horizontal Total */
#define	S1D13732_LCD1_HT															0x0040
#define	S1D13732_LCD1_HT_VALUE														GENMASK(9, 0)			 // LCD1 Horizontal Total, (value + 1) * 8 pixels
#define	S1D13732_LCD1_HT_VALUE_SHIFT												0

/* LCD1 Horizontal Display Period */
#define	S1D13732_LCD1_HDP															0x0042
#define	S1D13732_LCD1_HDP_VALUE														GENMASK(8, 0)			 // LCD1 Horizontal Display Period, (value + 1) * 2 pixels
#define	S1D13732_LCD1_HDP_VALUE_SHIFT												0

/* LCD1 Horizontal Display Period Start Position */
#define	S1D13732_LCD1_HDP_START_POS													0x0044
#define	S1D13732_LCD1_HDP_START_POS_VALUE											GENMASK(9, 0)			 // LCD1 Horizontal Display Period Start Position
#define	S1D13732_LCD1_HDP_START_POS_VALUE_SHIFT										0

/* LCD1 FPLINE */
#define	S1D13732_LCD1_FPLINE														0x0046
#define	S1D13732_LCD1_FPLINE_FPLINE_PULSE_WIDTH										GENMASK(6, 0)			 // FPLINE Pulse Width
#define	S1D13732_LCD1_FPLINE_FPLINE_PULSE_WIDTH_SHIFT								0
#define	S1D13732_LCD1_FPLINE_FPLINE_PULSE_POL										BIT(7)					 // FPLINE Pulse Polarity: 0 = Active low, 1 = Active high

/* LCD1 FPLINE Pulse Position */
#define	S1D13732_LCD1_FPLINE_PULSE_POS												0x0048
#define	S1D13732_LCD1_FPLINE_PULSE_POS_VALUE										GENMASK(9, 0)			 // FPLINE Pulse Position
#define	S1D13732_LCD1_FPLINE_PULSE_POS_VALUE_SHIFT									0

/* LCD1 Vertical Total */
#define	S1D13732_LCD1_VT															0x004A
#define	S1D13732_LCD1_VT_VALUE														GENMASK(9, 0)			 // LCD1 Vertical Total, value + 1 lines
#define	S1D13732_LCD1_VT_VALUE_SHIFT												0

/* LCD1 Vertical Display Period */
#define	S1D13732_LCD1_VDP															0x004C
#define	S1D13732_LCD1_VDP_VALUE														GENMASK(9, 0)			 // LCD1 Vertical Display Period, value + 1 lines
#define	S1D13732_LCD1_VDP_VALUE_SHIFT												0

/* LCD1 Vertical Display Period Start Position */
#define	S1D13732_LCD1_VDP_START_POS													0x004E
#define	S1D13732_LCD1_VDP_START_POS_VALUE											GENMASK(9, 0)			 // LCD1 Vertical Display Period Start Position
#define	S1D13732_LCD1_VDP_START_POS_VALUE_SHIFT										0

/* LCD1 FPFRAME */
#define	S1D13732_LCD1_FPFRAME														0x0050
#define	S1D13732_LCD1_FPFRAME_FPFRAME_PULSE_WIDTH									GENMASK(2, 0)			 // FPFRAME Pulse Width
#define	S1D13732_LCD1_FPFRAME_FPFRAME_PULSE_WIDTH_SHIFT								0
#define	S1D13732_LCD1_FPFRAME_FPFRAME_PULSE_POL										BIT(7)					 // FPFRAME Pulse Polarity: 0 = Active low, 1 = Active high

/* LCD1 FPFRAME Pulse Position */
#define	S1D13732_LCD1_FPFRAME_PULSE_POS												0x0052
#define	S1D13732_LCD1_FPFRAME_PULSE_POS_VALUE										GENMASK(9, 0)			 // FPFRAME Pulse Position
#define	S1D13732_LCD1_FPFRAME_PULSE_POS_VALUE_SHIFT									0

/* LCD1 Serial Interface Setting */
#define	S1D13732_LCD1_SERIAL_IF														0x0054
#define	S1D13732_LCD1_SERIAL_IF_CLK_POL												BIT(0)					 // LCD1 Serial Clock Polarity: 0 = Active low, 1 = Active high
#define	S1D13732_LCD1_SERIAL_IF_CLK_PHASE											BIT(1)					 // LCD1 Serial Clock Phase
#define	S1D13732_LCD1_SERIAL_IF_DATA_DIR											BIT(4)					 // LCD1 Serial Data Direction: 0 = MSB first, 1 = LSB first
#define	S1D13732_LCD1_SERIAL_IF_DATA_TYPE											GENMASK(7, 5)			 // LCD1 Serial Data Type
#define	S1D13732_LCD1_SERIAL_IF_DATA_TYPE_SHIFT										5
#define	S1D13732_LCD1_SERIAL_IF_DATA_TYPE_ND_TFD_4_PINS								0x0
#define	S1D13732_LCD1_SERIAL_IF_DATA_TYPE_ND_TFD_3_PINS								0x20

/* LCD1 Parallel Interface Setting */
#define	S1D13732_LCD1_PARALLEL_IF													0x0056
#define	S1D13732_LCD1_PARALLEL_IF_DATA_FORMAT										GENMASK(3, 0)			 // LCD1 Parallel Data Format
#define	S1D13732_LCD1_PARALLEL_IF_DATA_FORMAT_SHIFT									0
#define	S1D13732_LCD1_PARALLEL_IF_DATA_FORMAT_RGB332_8BIT							0x0
#define	S1D13732_LCD1_PARALLEL_IF_DATA_FORMAT_RGB444_8BIT							0x1
#define	S1D13732_LCD1_PARALLEL_IF_DATA_FORMAT_RGB888_16BIT							0x2
#define	S1D13732_LCD1_PARALLEL_IF_DATA_FORMAT_RGB888_8BIT							0x3
#define	S1D13732_LCD1_PARALLEL_IF_DATA_FORMAT_RGB888_24BIT							0x4
#define	S1D13732_LCD1_PARALLEL_IF_DATA_FORMAT_RGB444_16BIT							0x5
#define	S1D13732_LCD1_PARALLEL_IF_DATA_FORMAT_RGB565_16BIT							0x6
#define	S1D13732_LCD1_PARALLEL_IF_DATA_FORMAT_RGB666_18BIT							0x7
#define	S1D13732_LCD1_PARALLEL_IF_DATA_FORMAT_RGB565_8BIT							0x8
#define	S1D13732_LCD1_PARALLEL_IF_CMD_PARAM_PIN										GENMASK(5, 4)			 // LCD1 Parallel Command/Parameter Pin
#define	S1D13732_LCD1_PARALLEL_IF_CMD_PARAM_PIN_SHIFT								4
#define	S1D13732_LCD1_PARALLEL_IF_CMD_PARAM_PIN_FPDAT15_0							0x0
#define	S1D13732_LCD1_PARALLEL_IF_CMD_PARAM_PIN_FPDAT17_10_FPDAT8_1					0x10
#define	S1D13732_LCD1_PARALLEL_IF_CMD_PARAM_PIN_FPDAT17_13_FPDAT11_1				0x20
#define	S1D13732_LCD1_PARALLEL_IF_TYPE												BIT(6)					 // LCD1 Parallel Type: 0 = Type 80, 1 = Type 68
#define	S1D13732_LCD1_PARALLEL_IF_VSYNC_INPUT										BIT(7)					 // LCD1 VSYNC Input
#define	S1D13732_LCD1_PARALLEL_IF_FPVIN1_PD_CTRL									BIT(8)					 // FPVIN1 Pull-down Control; bit 10 on the S1D13719
#define	S1D13732_LCD1_PARALLEL_IF_FPVIN1_POL										BIT(14)					 // FPVIN1 Polarity: 0 = Active low, 1 = Active high
#define	S1D13732_LCD1_PARALLEL_IF_FPVIN1_PIN_TYPE									BIT(15)					 // FPVIN1 Pin Type: 0 = Input, 1 = Output

/* LCD2 Horizontal Display Period */
#define	S1D13732_LCD2_HDP															0x0058
#define	S1D13732_LCD2_HDP_VALUE														GENMASK(8, 0)			 // LCD2 Horizontal Display Period, (value + 1) * 2 pixels
#define	S1D13732_LCD2_HDP_VALUE_SHIFT												0

/* LCD2 Vertical Display Period */
#define	S1D13732_LCD2_VDP															0x005A
#define	S1D13732_LCD2_VDP_VALUE														GENMASK(9, 0)			 // LCD2 Vertical Display Period, value + 1 lines
#define	S1D13732_LCD2_VDP_VALUE_SHIFT												0

/* LCD2 Serial Interface Setting */
#define	S1D13732_LCD2_SERIAL_IF														0x005C
#define	S1D13732_LCD2_SERIAL_IF_CLK_POL												BIT(0)					 // LCD2 Serial Clock Polarity: 0 = Active low, 1 = Active high
#define	S1D13732_LCD2_SERIAL_IF_CLK_PHASE											BIT(1)					 // LCD2 Serial Clock Phase
#define	S1D13732_LCD2_SERIAL_IF_DATA_FORMAT											GENMASK(3, 2)			 // LCD2 Serial Data Format
#define	S1D13732_LCD2_SERIAL_IF_DATA_FORMAT_SHIFT									2
#define	S1D13732_LCD2_SERIAL_IF_DATA_FORMAT_RGB332_8BIT_OR_RGB444_16BIT				0x0
#define	S1D13732_LCD2_SERIAL_IF_DATA_FORMAT_RGB444_8BIT								0x4
#define	S1D13732_LCD2_SERIAL_IF_DATA_FORMAT_RGB565_16BIT							0x8
#define	S1D13732_LCD2_SERIAL_IF_DATA_FORMAT_RGB332_16BIT							0xC
#define	S1D13732_LCD2_SERIAL_IF_DATA_DIR											BIT(4)					 // LCD2 Serial Data Direction: 0 = MSB first, 1 = LSB first
#define	S1D13732_LCD2_SERIAL_IF_DATA_TYPE											BIT(5)					 // LCD2 Serial Data Type: 0 = 4 pins (8/16-bit), 1 = 3 pins (9/17-bit)
#define	S1D13732_LCD2_SERIAL_IF_BIT_TYPE											BIT(7)					 // LCD2 Serial Bit Type: 0 = 8/9-bit, 1 = 16/17-bit

/* LCD2 Parallel Interface Setting */
#define	S1D13732_LCD2_PARALLEL_IF													0x005E
#define	S1D13732_LCD2_PARALLEL_IF_DATA_FORMAT										GENMASK(3, 0)			 // LCD2 Parallel Data Format
#define	S1D13732_LCD2_PARALLEL_IF_DATA_FORMAT_SHIFT									0
#define	S1D13732_LCD2_PARALLEL_IF_DATA_FORMAT_RGB332_8BIT							0x0
#define	S1D13732_LCD2_PARALLEL_IF_DATA_FORMAT_RGB444_8BIT							0x1
#define	S1D13732_LCD2_PARALLEL_IF_DATA_FORMAT_RGB888_16BIT							0x2
#define	S1D13732_LCD2_PARALLEL_IF_DATA_FORMAT_RGB888_8BIT							0x3
#define	S1D13732_LCD2_PARALLEL_IF_DATA_FORMAT_RGB888_24BIT							0x4
#define	S1D13732_LCD2_PARALLEL_IF_DATA_FORMAT_RGB444_16BIT							0x5
#define	S1D13732_LCD2_PARALLEL_IF_DATA_FORMAT_RGB565_16BIT							0x6
#define	S1D13732_LCD2_PARALLEL_IF_DATA_FORMAT_RGB666_18BIT							0x7
#define	S1D13732_LCD2_PARALLEL_IF_DATA_FORMAT_RGB565_8BIT							0x8
#define	S1D13732_LCD2_PARALLEL_IF_CMD_PARAM_PIN										GENMASK(5, 4)			 // LCD2 Parallel Command/Parameter Pin
#define	S1D13732_LCD2_PARALLEL_IF_CMD_PARAM_PIN_SHIFT								4
#define	S1D13732_LCD2_PARALLEL_IF_CMD_PARAM_PIN_FPDAT15_0							0x0
#define	S1D13732_LCD2_PARALLEL_IF_CMD_PARAM_PIN_FPDAT17_10_FPDAT8_1					0x10
#define	S1D13732_LCD2_PARALLEL_IF_CMD_PARAM_PIN_FPDAT17_13_FPDAT11_1				0x20
#define	S1D13732_LCD2_PARALLEL_IF_TYPE												BIT(6)					 // LCD2 Parallel Type: 0 = Type 80, 1 = Type 68
#define	S1D13732_LCD2_PARALLEL_IF_VSYNC_INPUT										BIT(7)					 // LCD2 VSYNC Input
#define	S1D13732_LCD2_PARALLEL_IF_FPVIN2_PD_CTRL									BIT(8)					 // FPVIN2 Pull-down Control
#define	S1D13732_LCD2_PARALLEL_IF_FPVIN2_POL										BIT(14)					 // FPVIN2 Polarity: 0 = Active low, 1 = Active high
#define	S1D13732_LCD2_PARALLEL_IF_FPVIN2_PIN_TYPE									BIT(15)					 // FPVIN2 Pin Type: 0 = Input, 1 = Output

/* Levels on the panel data lines while the firmware detects the panel type */
#define	S1D13732_PANEL_DETECT														0x0060
#define	S1D13732_PANEL_DETECT_UNK0													GENMASK(2, 0)			 // Function unknown
#define	S1D13732_PANEL_DETECT_UNK0_SHIFT											0
#define	S1D13732_PANEL_DETECT_UNK5													GENMASK(10, 5)			 // Function unknown
#define	S1D13732_PANEL_DETECT_UNK5_SHIFT											5

/* Function unknown; the register holds written values */
#define	S1D13732_UNK_00B0															0x00B0
#define	S1D13732_UNK_00B0_UNK0														GENMASK(9, 0)			 // Function unknown
#define	S1D13732_UNK_00B0_UNK0_SHIFT												0

/* Function unknown; the register holds written values */
#define	S1D13732_UNK_00B2															0x00B2
#define	S1D13732_UNK_00B2_UNK0														GENMASK(9, 0)			 // Function unknown
#define	S1D13732_UNK_00B2_UNK0_SHIFT												0

/* Function unknown; the register holds written values */
#define	S1D13732_UNK_00B4															0x00B4
#define	S1D13732_UNK_00B4_UNK0														GENMASK(9, 0)			 // Function unknown
#define	S1D13732_UNK_00B4_UNK0_SHIFT												0

/* Function unknown; the register holds written values */
#define	S1D13732_UNK_00B6															0x00B6
#define	S1D13732_UNK_00B6_UNK0														GENMASK(9, 0)			 // Function unknown
#define	S1D13732_UNK_00B6_UNK0_SHIFT												0

/* Function unknown; the register holds written values */
#define	S1D13732_UNK_00B8															0x00B8
#define	S1D13732_UNK_00B8_UNK0														GENMASK(2, 0)			 // Function unknown
#define	S1D13732_UNK_00B8_UNK0_SHIFT												0
#define	S1D13732_UNK_00B8_UNK8														GENMASK(10, 8)			 // Function unknown
#define	S1D13732_UNK_00B8_UNK8_SHIFT												8

/* Camera 1 Clock Setting */
#define	S1D13732_CAMERA_1_CLK														0x0100
#define	S1D13732_CAMERA_1_CLK_VALUE													GENMASK(4, 0)			 // Camera 1 Clock Divide: system clock / (value + 1)
#define	S1D13732_CAMERA_1_CLK_VALUE_SHIFT											0

/* Camera 1 Signal Setting */
#define	S1D13732_CAMERA_1_SIGNAL													0x0102
#define	S1D13732_CAMERA_1_SIGNAL_VALID_INPUT_CLK_EDGE								BIT(0)					 // Camera 1 Valid Input Clock Edge: 0 = Rising edge, 1 = Falling edge
#define	S1D13732_CAMERA_1_SIGNAL_VSYNC_ACTIVE										BIT(1)					 // Camera 1 VSYNC Active: 0 = Active low, 1 = Active high
#define	S1D13732_CAMERA_1_SIGNAL_HSYNC_ACTIVE										BIT(2)					 // Camera 1 HSYNC Active: 0 = Active low, 1 = Active high
#define	S1D13732_CAMERA_1_SIGNAL_YUV_DATA_FORMAT									GENMASK(4, 3)			 // Camera 1 YUV Data Format
#define	S1D13732_CAMERA_1_SIGNAL_YUV_DATA_FORMAT_SHIFT								3
#define	S1D13732_CAMERA_1_SIGNAL_YUV_DATA_FORMAT_UYVY								0x0
#define	S1D13732_CAMERA_1_SIGNAL_YUV_DATA_FORMAT_VYUY								0x8
#define	S1D13732_CAMERA_1_SIGNAL_YUV_DATA_FORMAT_YUYV								0x10
#define	S1D13732_CAMERA_1_SIGNAL_YUV_DATA_FORMAT_YVYU								0x18
#define	S1D13732_CAMERA_1_SIGNAL_CLK_MODE											BIT(5)					 // Camera 1 Clock Mode: 0 = External, 1 = Internal
#define	S1D13732_CAMERA_1_SIGNAL_IF													BIT(6)					 // Camera 1 Interface: 0 = YUV 4:2:2 8-bit, 1 = YUV 4:2:2 16-bit

/* Camera 2 Clock Divide Select */
#define	S1D13732_CAMERA_2_CLK_DIVIDE_SEL											0x0104
#define	S1D13732_CAMERA_2_CLK_DIVIDE_SEL_VALUE										GENMASK(4, 0)			 // Camera 2 Clock Divide
#define	S1D13732_CAMERA_2_CLK_DIVIDE_SEL_VALUE_SHIFT								0

/* Camera 2 Input Signal Format Select */
#define	S1D13732_CAMERA_2_INPUT_SIGNAL_FORMAT_SEL									0x0106
#define	S1D13732_CAMERA_2_INPUT_SIGNAL_FORMAT_SEL_VALID_INPUT_CLK_EDGE				BIT(0)					 // Camera 2 Valid Input Clock Edge: 0 = Rising edge, 1 = Falling edge
#define	S1D13732_CAMERA_2_INPUT_SIGNAL_FORMAT_SEL_VSYNC_ACTIVE						BIT(1)					 // Camera 2 VSYNC Active: 0 = Active low, 1 = Active high
#define	S1D13732_CAMERA_2_INPUT_SIGNAL_FORMAT_SEL_HSYNC_ACTIVE						BIT(2)					 // Camera 2 HSYNC Active: 0 = Active low, 1 = Active high
#define	S1D13732_CAMERA_2_INPUT_SIGNAL_FORMAT_SEL_YUV_DATA_FORMAT					GENMASK(4, 3)			 // Camera 2 YUV Data Format
#define	S1D13732_CAMERA_2_INPUT_SIGNAL_FORMAT_SEL_YUV_DATA_FORMAT_SHIFT				3
#define	S1D13732_CAMERA_2_INPUT_SIGNAL_FORMAT_SEL_YUV_DATA_FORMAT_UYVY				0x0
#define	S1D13732_CAMERA_2_INPUT_SIGNAL_FORMAT_SEL_YUV_DATA_FORMAT_VYUY				0x8
#define	S1D13732_CAMERA_2_INPUT_SIGNAL_FORMAT_SEL_YUV_DATA_FORMAT_YUYV				0x10
#define	S1D13732_CAMERA_2_INPUT_SIGNAL_FORMAT_SEL_YUV_DATA_FORMAT_YVYU				0x18
#define	S1D13732_CAMERA_2_INPUT_SIGNAL_FORMAT_SEL_CLK_MODE							BIT(5)					 // Camera 2 Clock Mode: 0 = External, 1 = Internal
#define	S1D13732_CAMERA_2_INPUT_SIGNAL_FORMAT_SEL_CLK_IF							GENMASK(7, 6)			 // Camera 2 Clock Interface
#define	S1D13732_CAMERA_2_INPUT_SIGNAL_FORMAT_SEL_CLK_IF_SHIFT						6
#define	S1D13732_CAMERA_2_INPUT_SIGNAL_FORMAT_SEL_CLK_IF_CAMERA						0x0
#define	S1D13732_CAMERA_2_INPUT_SIGNAL_FORMAT_SEL_CLK_IF_MPEG_CODEC_IF				0x40

/* Camera Mode Setting */
#define	S1D13732_CAMERA_MODE														0x0110
#define	S1D13732_CAMERA_MODE_CLK_MODULE_EN											BIT(0)					 // Clock Module Enable
#define	S1D13732_CAMERA_MODE_CLK_OUTPUT_PORT										GENMASK(3, 1)			 // Camera Clock Output Port
#define	S1D13732_CAMERA_MODE_CLK_OUTPUT_PORT_SHIFT									1
#define	S1D13732_CAMERA_MODE_CLK_OUTPUT_PORT_PORT_ACTIVE_BY_MODE					0x0
#define	S1D13732_CAMERA_MODE_CLK_OUTPUT_PORT_CAM1_PORT_ACTIVE_ONLY					0x2
#define	S1D13732_CAMERA_MODE_CLK_OUTPUT_PORT_CAM2_PORT_ACTIVE_ONLY					0x4
#define	S1D13732_CAMERA_MODE_CLK_OUTPUT_PORT_BOTH_CAM_PORTS_ACTIVE					0x6
#define	S1D13732_CAMERA_MODE_CLK_OUTPUT_PORT_CLK_OUTPUT_INACTIVE					0x8
#define	S1D13732_CAMERA_MODE_SOURCE													GENMASK(6, 4)			 // Camera Mode
#define	S1D13732_CAMERA_MODE_SOURCE_SHIFT											4
#define	S1D13732_CAMERA_MODE_SOURCE_CAMERA_1_IN										0x0
#define	S1D13732_CAMERA_MODE_SOURCE_CAMERA_2_IN										0x10
#define	S1D13732_CAMERA_MODE_SOURCE_CAMERA_1_IN_AND_CAMERA_2_OUT					0x20
#define	S1D13732_CAMERA_MODE_ITU_R_BT656_EN											BIT(7)					 // ITU-R BT656 Enable
#define	S1D13732_CAMERA_MODE_YUV_OFFSET_EN											BIT(8)					 // YUV Offset Enable: 0 = Straight binary, 1 = Offset binary
#define	S1D13732_CAMERA_MODE_UNK9													BIT(9)					 // Function unknown
#define	S1D13732_CAMERA_MODE_FAST_SAMPLING_MODE_EN									BIT(10)					 // Fast Sampling Mode Enable
#define	S1D13732_CAMERA_MODE_CAMERA_1_ACTIVE_PD_DISABLE								BIT(12)					 // Camera 1 Active Pulldown Disable
#define	S1D13732_CAMERA_MODE_CAMERA_2_ACTIVE_PD_DISABLE								BIT(13)					 // Camera 2 Active Pulldown Disable
#define	S1D13732_CAMERA_MODE_UNK15													BIT(15)					 // Function unknown

/* Camera Frame Setting */
#define	S1D13732_CAMERA_FRAME														0x0112
#define	S1D13732_CAMERA_FRAME_CAPTURE_INT_EN										BIT(0)					 // Camera Frame Capture Interrupt Enable
#define	S1D13732_CAMERA_FRAME_CAPTURE_INT_POL										BIT(1)					 // Camera Frame Capture Interrupt Polarity: 0 = IRQ when VSYNC is active, 1 = IRQ when VSYNC is inactive
#define	S1D13732_CAMERA_FRAME_FRAME_SAMPLE_CTRL										GENMASK(4, 2)			 // Frame Sample Control
#define	S1D13732_CAMERA_FRAME_FRAME_SAMPLE_CTRL_SHIFT								2
#define	S1D13732_CAMERA_FRAME_FRAME_SAMPLE_CTRL_ALL									0x0
#define	S1D13732_CAMERA_FRAME_FRAME_SAMPLE_CTRL_DIV2								0x4
#define	S1D13732_CAMERA_FRAME_FRAME_SAMPLE_CTRL_DIV3								0x8
#define	S1D13732_CAMERA_FRAME_FRAME_SAMPLE_CTRL_DIV4								0xC
#define	S1D13732_CAMERA_FRAME_FRAME_SAMPLE_CTRL_DIV5								0x10
#define	S1D13732_CAMERA_FRAME_FRAME_SAMPLE_CTRL_DIV6								0x14
#define	S1D13732_CAMERA_FRAME_CAPTURE_INT_STATUS_ALWAYS_ACTIVE						BIT(5)					 // Camera Frame Capture Interrupt Status Always Active
#define	S1D13732_CAMERA_FRAME_SINGLE_FRAME_CAPTURE_EN								BIT(6)					 // Camera Single Frame Capture Enable
#define	S1D13732_CAMERA_FRAME_CAPTURE_INT_CTRL										BIT(7)					 // Camera Frame Capture Interrupt Control: 0 = IRQ after capture, 1 = IRQ during capture

/* Camera Control */
#define	S1D13732_CAMERA_CTRL														0x0114
#define	S1D13732_CAMERA_CTRL_MODULE_SW_RESET										BIT(0)					 // Camera Module Software Reset (write only)
#define	S1D13732_CAMERA_CTRL_FRAME_INT_STATUS_CLEAR									BIT(1)					 // Camera Frame Interrupt Status Clear (write only)
#define	S1D13732_CAMERA_CTRL_FRAME_CAPTURE_START									BIT(2)					 // Camera Frame Capture Start (write only)
#define	S1D13732_CAMERA_CTRL_FRAME_CAPTURE_STOP										BIT(3)					 // Camera Frame Capture Stop (write only)
#define	S1D13732_CAMERA_CTRL_ITU_R_BT656_ERROR_FLAG_0_CLEAR							BIT(8)					 // ITU-R BT656 Error Flag 0 Clear (write only)
#define	S1D13732_CAMERA_CTRL_ITU_R_BT656_ERROR_FLAG_1_CLEAR							BIT(9)					 // ITU-R BT656 Error Flag 1 Clear (write only)

/* Camera Status */
#define	S1D13732_CAMERA_STATUS														0x0116
#define	S1D13732_CAMERA_STATUS_FRAME_CAPTURE_INT_STATUS								BIT(1)					 // Camera Frame Capture Interrupt Status (read only)
#define	S1D13732_CAMERA_STATUS_FRAME_CAPTURE_START_STOP_FLAG						BIT(2)					 // Camera Frame Capture Start/Stop Flag (read only)
#define	S1D13732_CAMERA_STATUS_FRAME_CAPTURE_BUSY_STATUS							BIT(3)					 // Camera Frame Capture Busy Status: 0 = Frames not being captured, 1 = Frames being captured (read only)
#define	S1D13732_CAMERA_STATUS_EFFECTIVE_FRAME_STATUS								BIT(4)					 // Effective Frame Status: 0 = Not occurring, 1 = Occurring (read only)
#define	S1D13732_CAMERA_STATUS_EFFECTIVE_STROBE_FRAME_STATUS						BIT(5)					 // Effective Strobe Frame Status: 0 = No valid data, 1 = Data currently forwarding (read only)
#define	S1D13732_CAMERA_STATUS_VSYNC												BIT(6)					 // Camera VSYNC input level, inverted while CAMERA_1_SIGNAL VSYNC_ACTIVE is set (read only)
#define	S1D13732_CAMERA_STATUS_ITU_R_BT656_ERROR_FLAG_0								BIT(8)					 // ITU-R BT656 Error Flag 0: 0 = No error, 1 = 1-bit error detected (read only)
#define	S1D13732_CAMERA_STATUS_ITU_R_BT656_ERROR_FLAG_1								BIT(9)					 // ITU-R BT656 Error Flag 1: 0 = No error, 1 = 2-bit error detected (read only)

/* Strobe Line Delay */
#define	S1D13732_STROBE_LINE_DELAY													0x0120

/* Strobe Pulse Width */
#define	S1D13732_STROBE_PULSE_WIDTH													0x0122

/* Strobe Control */
#define	S1D13732_STROBE_CTRL														0x0124
#define	S1D13732_STROBE_CTRL_EN														BIT(0)					 // Strobe Enable: 0 = General purpose output port, 1 = Configured for Strobe function
#define	S1D13732_STROBE_CTRL_SIGNAL_POL												BIT(1)					 // Strobe Control Signal Polarity: 0 = Active low, 1 = Active high
#define	S1D13732_STROBE_CTRL_UNK2													BIT(2)					 // Function unknown
#define	S1D13732_STROBE_CTRL_PORT_EN												BIT(3)					 // Strobe Port Enable: 0 = Disabled and CMSTROUT is Hi-Z, 1 = Enabled and CMSTROUT is actively driven
#define	S1D13732_STROBE_CTRL_CAPTURE_DELAY_CTRL										GENMASK(7, 4)			 // Strobe Capture Delay Control
#define	S1D13732_STROBE_CTRL_CAPTURE_DELAY_CTRL_SHIFT								4
#define	S1D13732_STROBE_CTRL_UNK11													BIT(11)					 // Function unknown

/* MPEG Codec Interface Height */
#define	S1D13732_MPEG_CODEC_IF_HEIGHT												0x0128
#define	S1D13732_MPEG_CODEC_IF_HEIGHT_VALUE											GENMASK(9, 0)			 // MPEG Codec Interface Height
#define	S1D13732_MPEG_CODEC_IF_HEIGHT_VALUE_SHIFT									0

/* MPEG Codec Interface Width */
#define	S1D13732_MPEG_CODEC_IF_WIDTH												0x012A
#define	S1D13732_MPEG_CODEC_IF_WIDTH_VALUE											GENMASK(9, 0)			 // MPEG Codec Interface Width
#define	S1D13732_MPEG_CODEC_IF_WIDTH_VALUE_SHIFT									0

/* Function unknown; the register holds written values */
#define	S1D13732_UNK_0140															0x0140
#define	S1D13732_UNK_0140_UNK0														GENMASK(2, 0)			 // Function unknown
#define	S1D13732_UNK_0140_UNK0_SHIFT												0
#define	S1D13732_UNK_0140_UNK4														GENMASK(12, 4)			 // Function unknown
#define	S1D13732_UNK_0140_UNK4_SHIFT												4

/* Function unknown; the register holds written values */
#define	S1D13732_UNK_0142															0x0142

/* Function unknown; the register holds written values */
#define	S1D13732_UNK_0144															0x0144
#define	S1D13732_UNK_0144_UNK0														GENMASK(9, 0)			 // Function unknown
#define	S1D13732_UNK_0144_UNK0_SHIFT												0

/* Function unknown; the register holds written values */
#define	S1D13732_UNK_0146															0x0146
#define	S1D13732_UNK_0146_UNK0														GENMASK(9, 0)			 // Function unknown
#define	S1D13732_UNK_0146_UNK0_SHIFT												0

/* Camera I2C master control and status; layout from the CX75 firmware and tests */
#define	S1D13732_I2C_CTRL															0x0180
#define	S1D13732_I2C_CTRL_BUSY0														BIT(0)					 // Transfer in progress, second polling variant of the firmware (read only)
#define	S1D13732_I2C_CTRL_NACK														BIT(1)					 // No acknowledge from the slave (read only)
#define	S1D13732_I2C_CTRL_BUS_BUSY													BIT(2)					 // Set between a START and a STOP condition (read only)
#define	S1D13732_I2C_CTRL_BUSY														BIT(3)					 // Transfer in progress (read only)
#define	S1D13732_I2C_CTRL_SCL_STATUS												BIT(4)					 // Level of the clock line (read only)
#define	S1D13732_I2C_CTRL_SDA_STATUS												BIT(5)					 // Level of the data line (read only)
#define	S1D13732_I2C_CTRL_RX_NACK													BIT(6)					 // Answer a received byte with NACK
#define	S1D13732_I2C_CTRL_TRANSFER_EN												BIT(7)					 // Transfers run only while the bit is set; a transfer started without it waits
#define	S1D13732_I2C_CTRL_SPEED														GENMASK(10, 8)			 // Bus speed, a larger value is slower; the firmware uses 7, 6 and 4
#define	S1D13732_I2C_CTRL_SPEED_SHIFT												8
#define	S1D13732_I2C_CTRL_UNK11														BIT(11)					 // Function unknown; the firmware sets the bit before it starts the PLL; transfers also run without it
#define	S1D13732_I2C_CTRL_UNK15														BIT(15)					 // Function unknown; reads 1 after the first transfer

/* Camera I2C transfer start */
#define	S1D13732_I2C_START															0x0182
#define	S1D13732_I2C_START_TRANSFER													BIT(0)					 // Start a byte transfer; cleared by the end of the transfer
#define	S1D13732_I2C_START_RECEIVE													BIT(1)					 // Receive a byte instead of sending one
#define	S1D13732_I2C_START_LAST														BIT(2)					 // Set with the last received byte

/* Camera I2C bus condition of the next byte */
#define	S1D13732_I2C_CONDITION														0x0184
#define	S1D13732_I2C_CONDITION_EN													BIT(0)					 // Add a bus condition to the byte
#define	S1D13732_I2C_CONDITION_TYPE													BIT(1)					 // Bus condition of the byte
#define	S1D13732_I2C_CONDITION_TYPE_STOP											0x0
#define	S1D13732_I2C_CONDITION_TYPE_START											0x2
#define	S1D13732_I2C_CONDITION_WITHOUT_BYTE											BIT(2)					 // Send the condition alone; the firmware ends a failed transaction with it

/* Camera I2C received byte */
#define	S1D13732_I2C_RX_DATA														0x0186
#define	S1D13732_I2C_RX_DATA_VALUE													GENMASK(7, 0)			 // Received byte
#define	S1D13732_I2C_RX_DATA_VALUE_SHIFT											0

/* Camera I2C byte to send */
#define	S1D13732_I2C_TX_DATA														0x0188
#define	S1D13732_I2C_TX_DATA_VALUE													GENMASK(7, 0)			 // Byte to send
#define	S1D13732_I2C_TX_DATA_VALUE_SHIFT											0

/* Display Mode Setting 0 */
#define	S1D13732_DISP_MODE_0														0x0200
#define	S1D13732_DISP_MODE_0_MAIN_WIN_BPP											GENMASK(1, 0)			 // Main Window (LUT1 Path) Bits-Per-Pixel
#define	S1D13732_DISP_MODE_0_MAIN_WIN_BPP_SHIFT										0
#define	S1D13732_DISP_MODE_0_MAIN_WIN_BPP_BPP8										0x0
#define	S1D13732_DISP_MODE_0_MAIN_WIN_BPP_BPP16										0x1
#define	S1D13732_DISP_MODE_0_MAIN_WIN_BPP_BPP32										0x3
#define	S1D13732_DISP_MODE_0_PIP_WIN_BPP											GENMASK(3, 2)			 // PIP+ Window (LUT2 Path) Bits-Per-Pixel
#define	S1D13732_DISP_MODE_0_PIP_WIN_BPP_SHIFT										2
#define	S1D13732_DISP_MODE_0_PIP_WIN_BPP_BPP8										0x0
#define	S1D13732_DISP_MODE_0_PIP_WIN_BPP_BPP16										0x4
#define	S1D13732_DISP_MODE_0_PIP_WIN_BPP_BPP32										0xC
#define	S1D13732_DISP_MODE_0_LUT1_BYPASS_EN											BIT(4)					 // LUT1 Bypass Enable
#define	S1D13732_DISP_MODE_0_LUT2_BYPASS_EN											BIT(5)					 // LUT2 Bypass Enable
#define	S1D13732_DISP_MODE_0_LCD_MEM_IMAGE_JPEG_EN									BIT(6)					 // LCD Memory Image JPEG Enable
#define	S1D13732_DISP_MODE_0_LCD_SW_RESET											BIT(7)					 // LCD Software Reset (write only)
#define	S1D13732_DISP_MODE_0_DISP_MODE												GENMASK(9, 8)			 // Display Mode
#define	S1D13732_DISP_MODE_0_DISP_MODE_SHIFT										8
#define	S1D13732_DISP_MODE_0_DISP_MODE_MAIN_WIN										0x0
#define	S1D13732_DISP_MODE_0_DISP_MODE_PIP_WIN										0x100
#define	S1D13732_DISP_MODE_0_DISP_MODE_PIP_WITH_OVERLAY								0x300
#define	S1D13732_DISP_MODE_0_MEM_IMAGE_JPEG_ENCODE_BUSY								BIT(10)					 // Memory Image JPEG Encode Status (read only)
#define	S1D13732_DISP_MODE_0_DOUBLE_BUF_EN											BIT(12)					 // Double Buffer Enable
#define	S1D13732_DISP_MODE_0_DOUBLE_TRIPLE_BUF_WIN									BIT(13)					 // Double/Triple Buffer Window: 0 = PIP+ window, 1 = Main window

/* Display Mode Setting 1 */
#define	S1D13732_DISP_MODE_1														0x0202
#define	S1D13732_DISP_MODE_1_MAIN_WIN_SWIVEL_MODE									GENMASK(1, 0)			 // Main Window SwivelView Mode, counter-clockwise rotation
#define	S1D13732_DISP_MODE_1_MAIN_WIN_SWIVEL_MODE_SHIFT								0
#define	S1D13732_DISP_MODE_1_MAIN_WIN_SWIVEL_MODE_ROTATE_0							0x0
#define	S1D13732_DISP_MODE_1_MAIN_WIN_SWIVEL_MODE_ROTATE_90							0x1
#define	S1D13732_DISP_MODE_1_MAIN_WIN_SWIVEL_MODE_ROTATE_180						0x2
#define	S1D13732_DISP_MODE_1_MAIN_WIN_SWIVEL_MODE_ROTATE_270						0x3
#define	S1D13732_DISP_MODE_1_MAIN_WIN_MIRROR_EN										BIT(3)					 // Main Window Mirror Enable
#define	S1D13732_DISP_MODE_1_PIP_WIN_SWIVEL_MODE									GENMASK(5, 4)			 // PIP+ Window SwivelView Mode, counter-clockwise rotation
#define	S1D13732_DISP_MODE_1_PIP_WIN_SWIVEL_MODE_SHIFT								4
#define	S1D13732_DISP_MODE_1_PIP_WIN_SWIVEL_MODE_ROTATE_0							0x0
#define	S1D13732_DISP_MODE_1_PIP_WIN_SWIVEL_MODE_ROTATE_90							0x10
#define	S1D13732_DISP_MODE_1_PIP_WIN_SWIVEL_MODE_ROTATE_180							0x20
#define	S1D13732_DISP_MODE_1_PIP_WIN_SWIVEL_MODE_ROTATE_270							0x30
#define	S1D13732_DISP_MODE_1_OVERLAY_DATA_COMPARE									BIT(6)					 // Named in the S1D13719 register database, not in its specification
#define	S1D13732_DISP_MODE_1_PIP_WIN_MIRROR_EN										BIT(7)					 // PIP+ Window Mirror Enable
#define	S1D13732_DISP_MODE_1_BLANK													BIT(8)					 // Display Blank
#define	S1D13732_DISP_MODE_1_SW_VIDEO_INVERT										BIT(9)					 // Software Video Invert: 0 = Normal, 1 = Inverse
#define	S1D13732_DISP_MODE_1_LCD_OUTPUT_PORT										GENMASK(12, 10)			 // LCD Output Port
#define	S1D13732_DISP_MODE_1_LCD_OUTPUT_PORT_SHIFT									10
#define	S1D13732_DISP_MODE_1_LCD_OUTPUT_PORT_ALL_OFF								0x0
#define	S1D13732_DISP_MODE_1_LCD_OUTPUT_PORT_LCD1									0x400
#define	S1D13732_DISP_MODE_1_LCD_OUTPUT_PORT_LCD2									0x800
#define	S1D13732_DISP_MODE_1_ACTIVE_LCD_PORT_STATUS									GENMASK(15, 13)			 // Active LCD Port Status (read only)
#define	S1D13732_DISP_MODE_1_ACTIVE_LCD_PORT_STATUS_SHIFT							13
#define	S1D13732_DISP_MODE_1_ACTIVE_LCD_PORT_STATUS_ALL_OFF							0x0
#define	S1D13732_DISP_MODE_1_ACTIVE_LCD_PORT_STATUS_LCD1							0x2000
#define	S1D13732_DISP_MODE_1_ACTIVE_LCD_PORT_STATUS_LCD2							0x4000

/* Transparent Overlay Key Color Red Data */
#define	S1D13732_TRANSP_OVERLAY_KEY_COLOR_RED_DATA									0x0204
#define	S1D13732_TRANSP_OVERLAY_KEY_COLOR_RED_DATA_VALUE							GENMASK(7, 0)			 // Transparent Overlay Key Color Red Data
#define	S1D13732_TRANSP_OVERLAY_KEY_COLOR_RED_DATA_VALUE_SHIFT						0

/* Transparent Overlay Key Color Green Data */
#define	S1D13732_TRANSP_OVERLAY_KEY_COLOR_GREEN_DATA								0x0206
#define	S1D13732_TRANSP_OVERLAY_KEY_COLOR_GREEN_DATA_VALUE							GENMASK(7, 0)			 // Transparent Overlay Key Color Green Data
#define	S1D13732_TRANSP_OVERLAY_KEY_COLOR_GREEN_DATA_VALUE_SHIFT					0

/* Transparent Overlay Key Color Blue Data */
#define	S1D13732_TRANSP_OVERLAY_KEY_COLOR_BLUE_DATA									0x0208
#define	S1D13732_TRANSP_OVERLAY_KEY_COLOR_BLUE_DATA_VALUE							GENMASK(7, 0)			 // Transparent Overlay Key Color Blue Data
#define	S1D13732_TRANSP_OVERLAY_KEY_COLOR_BLUE_DATA_VALUE_SHIFT						0

/* Main Window Display Start Address, low bits */
#define	S1D13732_MAIN_WIN_DISP_START_ADDR_0											0x0210

/* Main Window Display Start Address, high bits */
#define	S1D13732_MAIN_WIN_DISP_START_ADDR_1											0x0212
#define	S1D13732_MAIN_WIN_DISP_START_ADDR_1_VALUE									GENMASK(2, 0)			 // Main Window Display Start Address, high bits
#define	S1D13732_MAIN_WIN_DISP_START_ADDR_1_VALUE_SHIFT								0

/* Main Window Start Address Status */
#define	S1D13732_MAIN_WIN_START_ADDR_STATUS											0x0214
#define	S1D13732_MAIN_WIN_START_ADDR_STATUS_VALUE									GENMASK(1, 0)			 // Main Window Start Address Status (read only)
#define	S1D13732_MAIN_WIN_START_ADDR_STATUS_VALUE_SHIFT								0

/* Main Window Line Address Offset */
#define	S1D13732_MAIN_WIN_LINE_ADDR_OFFSET											0x0216
#define	S1D13732_MAIN_WIN_LINE_ADDR_OFFSET_VALUE									GENMASK(11, 0)			 // Main Window Line Address Offset in bytes
#define	S1D13732_MAIN_WIN_LINE_ADDR_OFFSET_VALUE_SHIFT								0
#define	S1D13732_MAIN_WIN_LINE_ADDR_OFFSET_H_PIX_DOUBLING_EN						BIT(12)					 // Main Window Horizontal Pixel Doubling Enable
#define	S1D13732_MAIN_WIN_LINE_ADDR_OFFSET_V_PIX_DOUBLING_EN						BIT(13)					 // Main Window Vertical Pixel Doubling Enable

/* PIP+ Display Start Address, low bits */
#define	S1D13732_PIP_DISP_START_ADDR_0												0x0218

/* PIP+ Display Start Address, high bits */
#define	S1D13732_PIP_DISP_START_ADDR_1												0x021A
#define	S1D13732_PIP_DISP_START_ADDR_1_VALUE										GENMASK(2, 0)			 // PIP+ Window Display Start Address, high bits
#define	S1D13732_PIP_DISP_START_ADDR_1_VALUE_SHIFT									0

/* PIP+ Window Start Address Status */
#define	S1D13732_PIP_WIN_START_ADDR_STATUS											0x021C
#define	S1D13732_PIP_WIN_START_ADDR_STATUS_VALUE									GENMASK(1, 0)			 // PIP+ Window Start Address Status (read only)
#define	S1D13732_PIP_WIN_START_ADDR_STATUS_VALUE_SHIFT								0

/* PIP+ Window Line Address Offset */
#define	S1D13732_PIP_WIN_LINE_ADDR_OFFSET											0x021E
#define	S1D13732_PIP_WIN_LINE_ADDR_OFFSET_VALUE										GENMASK(11, 0)			 // PIP+ Window Line Address Offset in bytes
#define	S1D13732_PIP_WIN_LINE_ADDR_OFFSET_VALUE_SHIFT								0
#define	S1D13732_PIP_WIN_LINE_ADDR_OFFSET_H_PIX_DOUBLING_EN							BIT(12)					 // PIP+ Window Horizontal Pixel Doubling Enable
#define	S1D13732_PIP_WIN_LINE_ADDR_OFFSET_V_PIX_DOUBLING_EN							BIT(13)					 // PIP+ Window Vertical Pixel Doubling Enable

/* PIP+ X Start Positions */
#define	S1D13732_PIP_X_START_POSITIONS												0x0220
#define	S1D13732_PIP_X_START_POSITIONS_VALUE										GENMASK(9, 0)			 // PIP+ Window X Start Position
#define	S1D13732_PIP_X_START_POSITIONS_VALUE_SHIFT									0

/* PIP+ Y Start Positions */
#define	S1D13732_PIP_Y_START_POSITIONS												0x0222
#define	S1D13732_PIP_Y_START_POSITIONS_VALUE										GENMASK(9, 0)			 // PIP+ Window Y Start Position
#define	S1D13732_PIP_Y_START_POSITIONS_VALUE_SHIFT									0

/* PIP+ X End Positions */
#define	S1D13732_PIP_X_END_POSITIONS												0x0224
#define	S1D13732_PIP_X_END_POSITIONS_VALUE											GENMASK(9, 0)			 // PIP+ Window X End Position
#define	S1D13732_PIP_X_END_POSITIONS_VALUE_SHIFT									0

/* PIP+ Y End Positions */
#define	S1D13732_PIP_Y_END_POSITIONS												0x0226
#define	S1D13732_PIP_Y_END_POSITIONS_VALUE											GENMASK(9, 0)			 // PIP+ Window Y End Position
#define	S1D13732_PIP_Y_END_POSITIONS_VALUE_SHIFT									0

/* Back Buffer 1 Display Start Address, low bits */
#define	S1D13732_BACK_BUF_1_DISP_START_ADDR_0										0x022A

/* Back Buffer 1 Display Start Address, high bits */
#define	S1D13732_BACK_BUF_1_DISP_START_ADDR_1										0x022C
#define	S1D13732_BACK_BUF_1_DISP_START_ADDR_1_VALUE									GENMASK(2, 0)			 // Back Buffer 1 Display Start Address, high bits
#define	S1D13732_BACK_BUF_1_DISP_START_ADDR_1_VALUE_SHIFT							0

/* YUV/RGB Translate Mode; layout as in the S1D13715 */
#define	S1D13732_YRC_MODE															0x0240
#define	S1D13732_YRC_MODE_TRANSFER_MODE												GENMASK(2, 0)			 // YRC Transfer Mode
#define	S1D13732_YRC_MODE_TRANSFER_MODE_SHIFT										0
#define	S1D13732_YRC_MODE_TRANSFER_MODE_ITU_R_BT_709								0x1
#define	S1D13732_YRC_MODE_TRANSFER_MODE_ITU_R_BT_470_6_SYSTEM_M						0x4
#define	S1D13732_YRC_MODE_TRANSFER_MODE_ITU_R_BT_470_6_SYSTEM_B_G					0x5
#define	S1D13732_YRC_MODE_TRANSFER_MODE_SMPTE_170M									0x6
#define	S1D13732_YRC_MODE_TRANSFER_MODE_SMPTE_240M									0x7
#define	S1D13732_YRC_MODE_INPUT_DATA_TYPE											BIT(4)					 // YRC Input Data Type
#define	S1D13732_YRC_MODE_DOUBLE_BUF_WRITE_EN										BIT(5)					 // Write frames to start address 0 and 1 in turn; the firmware sets it together with DISP_MODE_0 DOUBLE_BUF_EN
#define	S1D13732_YRC_MODE_RECT_WRITE_EN												BIT(6)					 // YRC Rectangular Write Mode Enable
#define	S1D13732_YRC_MODE_OUTPUT_DATA_FORMAT										BIT(8)					 // Output format while the converter is bypassed: 0 = VYUY, 1 = YUYV
#define	S1D13732_YRC_MODE_UNK9														BIT(9)					 // Function unknown
#define	S1D13732_YRC_MODE_OUTPUT_BPP												GENMASK(11, 10)			 // YRC Output BPP; 1 is 16 bpp too
#define	S1D13732_YRC_MODE_OUTPUT_BPP_SHIFT											10
#define	S1D13732_YRC_MODE_OUTPUT_BPP_BPP16											0x0
#define	S1D13732_YRC_MODE_OUTPUT_BPP_BPP32											0xC00
#define	S1D13732_YRC_MODE_UV_FIX													GENMASK(13, 12)			 // YRC UV Fix
#define	S1D13732_YRC_MODE_UV_FIX_SHIFT												12
#define	S1D13732_YRC_MODE_UV_FIX_NONE												0x0
#define	S1D13732_YRC_MODE_UV_FIX_U													0x1000
#define	S1D13732_YRC_MODE_UV_FIX_V													0x2000
#define	S1D13732_YRC_MODE_UV_FIX_UV													0x3000
#define	S1D13732_YRC_MODE_RESET														BIT(14)					 // YRC Reset; the firmware sets and clears it around every change of the resizers
#define	S1D13732_YRC_MODE_BYPASS_EN													BIT(15)					 // YRC Bypass Enable

/* YUV/RGB Converter Write Start Address 0, low bits */
#define	S1D13732_YRC_WRITE_START_ADDR_0_0											0x0242

/* YUV/RGB Converter Write Start Address 0, high bits */
#define	S1D13732_YRC_WRITE_START_ADDR_0_1											0x0244
#define	S1D13732_YRC_WRITE_START_ADDR_0_1_VALUE										GENMASK(2, 0)			 // YUV/RGB Converter Write Start Address 0, high bits
#define	S1D13732_YRC_WRITE_START_ADDR_0_1_VALUE_SHIFT								0

/* YUV/RGB Converter Write Start Address 1, low bits */
#define	S1D13732_YRC_WRITE_START_ADDR_1_0											0x0246

/* YUV/RGB Converter Write Start Address 1, high bits */
#define	S1D13732_YRC_WRITE_START_ADDR_1_1											0x0248
#define	S1D13732_YRC_WRITE_START_ADDR_1_1_VALUE										GENMASK(2, 0)			 // YUV/RGB Converter Write Start Address 1, high bits
#define	S1D13732_YRC_WRITE_START_ADDR_1_1_VALUE_SHIFT								0

/* YUV/RGB Converter UV Data Fix; address as in the S1D13715 */
#define	S1D13732_YRC_UV_DATA_FIX													0x024A
#define	S1D13732_YRC_UV_DATA_FIX_V_DATA_FIX											GENMASK(7, 0)			 // YRC V Data Fix
#define	S1D13732_YRC_UV_DATA_FIX_V_DATA_FIX_SHIFT									0
#define	S1D13732_YRC_UV_DATA_FIX_U_DATA_FIX											GENMASK(15, 8)			 // YRC U Data Fix
#define	S1D13732_YRC_UV_DATA_FIX_U_DATA_FIX_SHIFT									8

/* YUV/RGB Converter Rectangular Pixel Width; address as in the S1D13715 */
#define	S1D13732_YRC_RECT_PIX_WIDTH													0x024C
#define	S1D13732_YRC_RECT_PIX_WIDTH_VALUE											GENMASK(10, 0)			 // YRC Rectangular Pixel Width
#define	S1D13732_YRC_RECT_PIX_WIDTH_VALUE_SHIFT										0

/* YUV/RGB Converter Rectangular Line Address Offset; address as in the S1D13715 */
#define	S1D13732_YRC_RECT_LINE_ADDR_OFFSET											0x024E
#define	S1D13732_YRC_RECT_LINE_ADDR_OFFSET_VALUE									GENMASK(11, 0)			 // YRC Rectangular Line Address Offset
#define	S1D13732_YRC_RECT_LINE_ADDR_OFFSET_VALUE_SHIFT								0

/* Function unknown; the register holds written values */
#define	S1D13732_UNK_025A															0x025A

/* RGB/YUV Converter Configuration */
#define	S1D13732_RYC_CFG															0x0260
#define	S1D13732_RYC_CFG_TRANSFER_MODE												GENMASK(2, 0)			 // RGB/YUV Transfer Mode
#define	S1D13732_RYC_CFG_TRANSFER_MODE_SHIFT										0
#define	S1D13732_RYC_CFG_TRANSFER_MODE_ITU_R_BT_709									0x1
#define	S1D13732_RYC_CFG_TRANSFER_MODE_ITU_R_BT_470_6_SYSTEM_M						0x4
#define	S1D13732_RYC_CFG_TRANSFER_MODE_ITU_R_BT_470_6_SYSTEM_B_G					0x5
#define	S1D13732_RYC_CFG_TRANSFER_MODE_SMPTE_170M									0x6
#define	S1D13732_RYC_CFG_TRANSFER_MODE_SMPTE_240M									0x7
#define	S1D13732_RYC_CFG_YUV_DATA_TYPE												BIT(4)					 // YUV Data Type: 0 = YUV, 1 = YCbCr
#define	S1D13732_RYC_CFG_UV_FIX														GENMASK(13, 12)			 // Named in the S1D13719 register database, not in its specification
#define	S1D13732_RYC_CFG_UV_FIX_SHIFT												12
#define	S1D13732_RYC_CFG_DISABLE													BIT(15)					 // RGB/YUV Converter (RYC) Disable

/* RGB/YUV Converter UV Data Fix */
#define	S1D13732_RYC_UV_DATA_FIX													0x0262
#define	S1D13732_RYC_UV_DATA_FIX_U_DATA_FIX											GENMASK(7, 0)			 // RYC U Data Fix
#define	S1D13732_RYC_UV_DATA_FIX_U_DATA_FIX_SHIFT									0
#define	S1D13732_RYC_UV_DATA_FIX_V_DATA_FIX											GENMASK(15, 8)			 // RYC V Data Fix
#define	S1D13732_RYC_UV_DATA_FIX_V_DATA_FIX_SHIFT									8

/* Memory Image JPEG Encode Horizontal Display Period */
#define	S1D13732_MEM_IMAGE_JPEG_ENCODE_HDP											0x0264
#define	S1D13732_MEM_IMAGE_JPEG_ENCODE_HDP_VALUE									GENMASK(8, 0)			 // Memory Image Encode Horizontal Display Period
#define	S1D13732_MEM_IMAGE_JPEG_ENCODE_HDP_VALUE_SHIFT								0

/* Memory Image JPEG Encode Vertical Display Period */
#define	S1D13732_MEM_IMAGE_JPEG_ENCODE_VDP											0x0266
#define	S1D13732_MEM_IMAGE_JPEG_ENCODE_VDP_VALUE									GENMASK(9, 0)			 // Memory Image Encode Vertical Display Period
#define	S1D13732_MEM_IMAGE_JPEG_ENCODE_VDP_VALUE_SHIFT								0

/* Display FIFO Threshold */
#define	S1D13732_DISP_FIFO_THR														0x0268
#define	S1D13732_DISP_FIFO_THR_VALUE												GENMASK(5, 0)			 // Display FIFO Threshold
#define	S1D13732_DISP_FIFO_THR_VALUE_SHIFT											0

/* GPIO Configuration 0 */
#define	S1D13732_GPIO_CFG_0															0x0300
#define	S1D13732_GPIO_CFG_0_GPIO0_CFG												BIT(0)					 // GPIO[0] Pin IO Configuration: 0 = Input, 1 = Output
#define	S1D13732_GPIO_CFG_0_GPIO1_CFG												BIT(1)					 // GPIO[1] Pin IO Configuration: 0 = Input, 1 = Output
#define	S1D13732_GPIO_CFG_0_GPIO2_CFG												BIT(2)					 // GPIO[2] Pin IO Configuration: 0 = Input, 1 = Output
#define	S1D13732_GPIO_CFG_0_GPIO3_CFG												BIT(3)					 // GPIO[3] Pin IO Configuration: 0 = Input, 1 = Output
#define	S1D13732_GPIO_CFG_0_GPIO4_CFG												BIT(4)					 // GPIO[4] Pin IO Configuration: 0 = Input, 1 = Output
#define	S1D13732_GPIO_CFG_0_GPIO5_CFG												BIT(5)					 // GPIO[5] Pin IO Configuration: 0 = Input, 1 = Output
#define	S1D13732_GPIO_CFG_0_GPIO6_CFG												BIT(6)					 // GPIO[6] Pin IO Configuration: 0 = Input, 1 = Output
#define	S1D13732_GPIO_CFG_0_GPIO7_CFG												BIT(7)					 // GPIO[7] Pin IO Configuration: 0 = Input, 1 = Output
#define	S1D13732_GPIO_CFG_0_GPIO8_CFG												BIT(8)					 // GPIO[8] Pin IO Configuration: 0 = Input, 1 = Output
#define	S1D13732_GPIO_CFG_0_GPIO9_CFG												BIT(9)					 // GPIO[9] Pin IO Configuration: 0 = Input, 1 = Output
#define	S1D13732_GPIO_CFG_0_GPIO10_CFG												BIT(10)					 // GPIO[10] Pin IO Configuration: 0 = Input, 1 = Output
#define	S1D13732_GPIO_CFG_0_GPIO11_CFG												BIT(11)					 // GPIO[11] Pin IO Configuration: 0 = Input, 1 = Output
#define	S1D13732_GPIO_CFG_0_GPIO12_CFG												BIT(12)					 // GPIO[12] Pin IO Configuration: 0 = Input, 1 = Output
#define	S1D13732_GPIO_CFG_0_GPIO13_CFG												BIT(13)					 // GPIO[13] Pin IO Configuration: 0 = Input, 1 = Output
#define	S1D13732_GPIO_CFG_0_GPIO14_CFG												BIT(14)					 // GPIO[14] Pin IO Configuration: 0 = Input, 1 = Output
#define	S1D13732_GPIO_CFG_0_GPIO15_CFG												BIT(15)					 // GPIO[15] Pin IO Configuration: 0 = Input, 1 = Output

/* GPIO Configuration 1 */
#define	S1D13732_GPIO_CFG_1															0x0302
#define	S1D13732_GPIO_CFG_1_GPIO16_CFG												BIT(0)					 // GPIO[16] Pin IO Configuration: 0 = Input, 1 = Output
#define	S1D13732_GPIO_CFG_1_GPIO17_CFG												BIT(1)					 // GPIO[17] Pin IO Configuration: 0 = Input, 1 = Output
#define	S1D13732_GPIO_CFG_1_GPIO18_CFG												BIT(2)					 // GPIO[18] Pin IO Configuration: 0 = Input, 1 = Output
#define	S1D13732_GPIO_CFG_1_GPIO19_CFG												BIT(3)					 // GPIO[19] Pin IO Configuration: 0 = Input, 1 = Output
#define	S1D13732_GPIO_CFG_1_GPIO20_CFG												BIT(4)					 // GPIO[20] Pin IO Configuration: 0 = Input, 1 = Output
#define	S1D13732_GPIO_CFG_1_GPIO21_CFG												BIT(5)					 // GPIO[21] Pin IO Configuration: 0 = Input, 1 = Output

/* GPIO Input Enable 0 */
#define	S1D13732_GPIO_INPUT_EN_0													0x0304
#define	S1D13732_GPIO_INPUT_EN_0_GPIO0_INPUT_EN										BIT(0)					 // GPIO[0] Pin IO Input Enable
#define	S1D13732_GPIO_INPUT_EN_0_GPIO1_INPUT_EN										BIT(1)					 // GPIO[1] Pin IO Input Enable
#define	S1D13732_GPIO_INPUT_EN_0_GPIO2_INPUT_EN										BIT(2)					 // GPIO[2] Pin IO Input Enable
#define	S1D13732_GPIO_INPUT_EN_0_GPIO3_INPUT_EN										BIT(3)					 // GPIO[3] Pin IO Input Enable
#define	S1D13732_GPIO_INPUT_EN_0_GPIO4_INPUT_EN										BIT(4)					 // GPIO[4] Pin IO Input Enable
#define	S1D13732_GPIO_INPUT_EN_0_GPIO5_INPUT_EN										BIT(5)					 // GPIO[5] Pin IO Input Enable
#define	S1D13732_GPIO_INPUT_EN_0_GPIO6_INPUT_EN										BIT(6)					 // GPIO[6] Pin IO Input Enable
#define	S1D13732_GPIO_INPUT_EN_0_GPIO7_INPUT_EN										BIT(7)					 // GPIO[7] Pin IO Input Enable
#define	S1D13732_GPIO_INPUT_EN_0_GPIO8_INPUT_EN										BIT(8)					 // GPIO[8] Pin IO Input Enable
#define	S1D13732_GPIO_INPUT_EN_0_GPIO9_INPUT_EN										BIT(9)					 // GPIO[9] Pin IO Input Enable
#define	S1D13732_GPIO_INPUT_EN_0_GPIO10_INPUT_EN									BIT(10)					 // GPIO[10] Pin IO Input Enable
#define	S1D13732_GPIO_INPUT_EN_0_GPIO11_INPUT_EN									BIT(11)					 // GPIO[11] Pin IO Input Enable
#define	S1D13732_GPIO_INPUT_EN_0_GPIO12_INPUT_EN									BIT(12)					 // GPIO[12] Pin IO Input Enable
#define	S1D13732_GPIO_INPUT_EN_0_GPIO13_INPUT_EN									BIT(13)					 // GPIO[13] Pin IO Input Enable
#define	S1D13732_GPIO_INPUT_EN_0_GPIO14_INPUT_EN									BIT(14)					 // GPIO[14] Pin IO Input Enable
#define	S1D13732_GPIO_INPUT_EN_0_GPIO15_INPUT_EN									BIT(15)					 // GPIO[15] Pin IO Input Enable

/* GPIO Input Enable 1 */
#define	S1D13732_GPIO_INPUT_EN_1													0x0306
#define	S1D13732_GPIO_INPUT_EN_1_GPIO16_INPUT_EN									BIT(0)					 // GPIO[16] Pin IO Input Enable
#define	S1D13732_GPIO_INPUT_EN_1_GPIO17_INPUT_EN									BIT(1)					 // GPIO[17] Pin IO Input Enable
#define	S1D13732_GPIO_INPUT_EN_1_GPIO18_INPUT_EN									BIT(2)					 // GPIO[18] Pin IO Input Enable
#define	S1D13732_GPIO_INPUT_EN_1_GPIO19_INPUT_EN									BIT(3)					 // GPIO[19] Pin IO Input Enable
#define	S1D13732_GPIO_INPUT_EN_1_GPIO20_INPUT_EN									BIT(4)					 // GPIO[20] Pin IO Input Enable
#define	S1D13732_GPIO_INPUT_EN_1_GPIO21_INPUT_EN									BIT(5)					 // GPIO[21] Pin IO Input Enable

/* GPIO Pull Down Control 0 */
#define	S1D13732_GPIO_PULL_DOWN_CTRL_0												0x0308
#define	S1D13732_GPIO_PULL_DOWN_CTRL_0_GPIO0_PD_CTRL								BIT(0)					 // GPIO[0] Pin IO Pull-Down Control
#define	S1D13732_GPIO_PULL_DOWN_CTRL_0_GPIO1_PD_CTRL								BIT(1)					 // GPIO[1] Pin IO Pull-Down Control
#define	S1D13732_GPIO_PULL_DOWN_CTRL_0_GPIO2_PD_CTRL								BIT(2)					 // GPIO[2] Pin IO Pull-Down Control
#define	S1D13732_GPIO_PULL_DOWN_CTRL_0_GPIO3_PD_CTRL								BIT(3)					 // GPIO[3] Pin IO Pull-Down Control
#define	S1D13732_GPIO_PULL_DOWN_CTRL_0_GPIO4_PD_CTRL								BIT(4)					 // GPIO[4] Pin IO Pull-Down Control
#define	S1D13732_GPIO_PULL_DOWN_CTRL_0_GPIO5_PD_CTRL								BIT(5)					 // GPIO[5] Pin IO Pull-Down Control
#define	S1D13732_GPIO_PULL_DOWN_CTRL_0_GPIO6_PD_CTRL								BIT(6)					 // GPIO[6] Pin IO Pull-Down Control
#define	S1D13732_GPIO_PULL_DOWN_CTRL_0_GPIO7_PD_CTRL								BIT(7)					 // GPIO[7] Pin IO Pull-Down Control
#define	S1D13732_GPIO_PULL_DOWN_CTRL_0_GPIO8_PD_CTRL								BIT(8)					 // GPIO[8] Pin IO Pull-Down Control
#define	S1D13732_GPIO_PULL_DOWN_CTRL_0_GPIO9_PD_CTRL								BIT(9)					 // GPIO[9] Pin IO Pull-Down Control
#define	S1D13732_GPIO_PULL_DOWN_CTRL_0_GPIO10_PD_CTRL								BIT(10)					 // GPIO[10] Pin IO Pull-Down Control
#define	S1D13732_GPIO_PULL_DOWN_CTRL_0_GPIO11_PD_CTRL								BIT(11)					 // GPIO[11] Pin IO Pull-Down Control
#define	S1D13732_GPIO_PULL_DOWN_CTRL_0_GPIO12_PD_CTRL								BIT(12)					 // GPIO[12] Pin IO Pull-Down Control
#define	S1D13732_GPIO_PULL_DOWN_CTRL_0_GPIO13_PD_CTRL								BIT(13)					 // GPIO[13] Pin IO Pull-Down Control
#define	S1D13732_GPIO_PULL_DOWN_CTRL_0_GPIO14_PD_CTRL								BIT(14)					 // GPIO[14] Pin IO Pull-Down Control
#define	S1D13732_GPIO_PULL_DOWN_CTRL_0_GPIO15_PD_CTRL								BIT(15)					 // GPIO[15] Pin IO Pull-Down Control

/* GPIO Pull Down Control 1 */
#define	S1D13732_GPIO_PULL_DOWN_CTRL_1												0x030A
#define	S1D13732_GPIO_PULL_DOWN_CTRL_1_GPIO16_PD_CTRL								BIT(0)					 // GPIO[16] Pin IO Pull-Down Control
#define	S1D13732_GPIO_PULL_DOWN_CTRL_1_GPIO17_PD_CTRL								BIT(1)					 // GPIO[17] Pin IO Pull-Down Control
#define	S1D13732_GPIO_PULL_DOWN_CTRL_1_GPIO18_PD_CTRL								BIT(2)					 // GPIO[18] Pin IO Pull-Down Control
#define	S1D13732_GPIO_PULL_DOWN_CTRL_1_GPIO19_PD_CTRL								BIT(3)					 // GPIO[19] Pin IO Pull-Down Control
#define	S1D13732_GPIO_PULL_DOWN_CTRL_1_GPIO20_PD_CTRL								BIT(4)					 // GPIO[20] Pin IO Pull-Down Control
#define	S1D13732_GPIO_PULL_DOWN_CTRL_1_GPIO21_PD_CTRL								BIT(5)					 // GPIO[21] Pin IO Pull-Down Control

/* GPIO Status 0 */
#define	S1D13732_GPIO_STATUS_0														0x030C
#define	S1D13732_GPIO_STATUS_0_GPIO0_STATUS											BIT(0)					 // GPIO[0] Pin IO Status
#define	S1D13732_GPIO_STATUS_0_GPIO1_STATUS											BIT(1)					 // GPIO[1] Pin IO Status
#define	S1D13732_GPIO_STATUS_0_GPIO2_STATUS											BIT(2)					 // GPIO[2] Pin IO Status
#define	S1D13732_GPIO_STATUS_0_GPIO3_STATUS											BIT(3)					 // GPIO[3] Pin IO Status
#define	S1D13732_GPIO_STATUS_0_GPIO4_STATUS											BIT(4)					 // GPIO[4] Pin IO Status
#define	S1D13732_GPIO_STATUS_0_GPIO5_STATUS											BIT(5)					 // GPIO[5] Pin IO Status
#define	S1D13732_GPIO_STATUS_0_GPIO6_STATUS											BIT(6)					 // GPIO[6] Pin IO Status
#define	S1D13732_GPIO_STATUS_0_GPIO7_STATUS											BIT(7)					 // GPIO[7] Pin IO Status
#define	S1D13732_GPIO_STATUS_0_GPIO8_STATUS											BIT(8)					 // GPIO[8] Pin IO Status
#define	S1D13732_GPIO_STATUS_0_GPIO9_STATUS											BIT(9)					 // GPIO[9] Pin IO Status
#define	S1D13732_GPIO_STATUS_0_GPIO10_STATUS										BIT(10)					 // GPIO[10] Pin IO Status
#define	S1D13732_GPIO_STATUS_0_GPIO11_STATUS										BIT(11)					 // GPIO[11] Pin IO Status
#define	S1D13732_GPIO_STATUS_0_GPIO12_STATUS										BIT(12)					 // GPIO[12] Pin IO Status
#define	S1D13732_GPIO_STATUS_0_GPIO13_STATUS										BIT(13)					 // GPIO[13] Pin IO Status
#define	S1D13732_GPIO_STATUS_0_GPIO14_STATUS										BIT(14)					 // GPIO[14] Pin IO Status
#define	S1D13732_GPIO_STATUS_0_GPIO15_STATUS										BIT(15)					 // GPIO[15] Pin IO Status

/* GPIO Status 1 */
#define	S1D13732_GPIO_STATUS_1														0x030E
#define	S1D13732_GPIO_STATUS_1_GPIO16_STATUS										BIT(0)					 // GPIO[16] Pin IO Status
#define	S1D13732_GPIO_STATUS_1_GPIO17_STATUS										BIT(1)					 // GPIO[17] Pin IO Status
#define	S1D13732_GPIO_STATUS_1_GPIO18_STATUS										BIT(2)					 // GPIO[18] Pin IO Status
#define	S1D13732_GPIO_STATUS_1_GPIO19_STATUS										BIT(3)					 // GPIO[19] Pin IO Status
#define	S1D13732_GPIO_STATUS_1_GPIO20_STATUS										BIT(4)					 // GPIO[20] Pin IO Status
#define	S1D13732_GPIO_STATUS_1_GPIO21_STATUS										BIT(5)					 // GPIO[21] Pin IO Status

/* Average Overlay Key Color Red Data */
#define	S1D13732_AVG_OVERLAY_KEY_COLOR_RED_DATA										0x0310
#define	S1D13732_AVG_OVERLAY_KEY_COLOR_RED_DATA_VALUE								GENMASK(7, 0)			 // Average Overlay Key Color Red Data
#define	S1D13732_AVG_OVERLAY_KEY_COLOR_RED_DATA_VALUE_SHIFT							0

/* Average Overlay Key Color Green Data */
#define	S1D13732_AVG_OVERLAY_KEY_COLOR_GREEN_DATA									0x0312
#define	S1D13732_AVG_OVERLAY_KEY_COLOR_GREEN_DATA_VALUE								GENMASK(7, 0)			 // Average Overlay Key Color Green Data
#define	S1D13732_AVG_OVERLAY_KEY_COLOR_GREEN_DATA_VALUE_SHIFT						0

/* Average Overlay Key Color Blue Data */
#define	S1D13732_AVG_OVERLAY_KEY_COLOR_BLUE_DATA									0x0314
#define	S1D13732_AVG_OVERLAY_KEY_COLOR_BLUE_DATA_VALUE								GENMASK(7, 0)			 // Average Overlay Key Color Blue Data
#define	S1D13732_AVG_OVERLAY_KEY_COLOR_BLUE_DATA_VALUE_SHIFT						0

/* AND Overlay Key Color Red Data */
#define	S1D13732_AND_OVERLAY_KEY_COLOR_RED_DATA										0x0316
#define	S1D13732_AND_OVERLAY_KEY_COLOR_RED_DATA_VALUE								GENMASK(7, 0)			 // AND Overlay Key Color Red Data
#define	S1D13732_AND_OVERLAY_KEY_COLOR_RED_DATA_VALUE_SHIFT							0

/* AND Overlay Key Color Green Data */
#define	S1D13732_AND_OVERLAY_KEY_COLOR_GREEN_DATA									0x0318
#define	S1D13732_AND_OVERLAY_KEY_COLOR_GREEN_DATA_VALUE								GENMASK(7, 0)			 // AND Overlay Key Color Green Data
#define	S1D13732_AND_OVERLAY_KEY_COLOR_GREEN_DATA_VALUE_SHIFT						0

/* AND Overlay Key Color Blue Data */
#define	S1D13732_AND_OVERLAY_KEY_COLOR_BLUE_DATA									0x031A
#define	S1D13732_AND_OVERLAY_KEY_COLOR_BLUE_DATA_VALUE								GENMASK(7, 0)			 // AND Overlay Key Color Blue Data
#define	S1D13732_AND_OVERLAY_KEY_COLOR_BLUE_DATA_VALUE_SHIFT						0

/* OR Overlay Key Color Red Data */
#define	S1D13732_OR_OVERLAY_KEY_COLOR_RED_DATA										0x031C
#define	S1D13732_OR_OVERLAY_KEY_COLOR_RED_DATA_VALUE								GENMASK(7, 0)			 // OR Overlay Key Color Red Data
#define	S1D13732_OR_OVERLAY_KEY_COLOR_RED_DATA_VALUE_SHIFT							0

/* OR Overlay Key Color Green Data */
#define	S1D13732_OR_OVERLAY_KEY_COLOR_GREEN_DATA									0x031E
#define	S1D13732_OR_OVERLAY_KEY_COLOR_GREEN_DATA_VALUE								GENMASK(7, 0)			 // OR Overlay Key Color Green Data
#define	S1D13732_OR_OVERLAY_KEY_COLOR_GREEN_DATA_VALUE_SHIFT						0

/* OR Overlay Key Color Blue Data */
#define	S1D13732_OR_OVERLAY_KEY_COLOR_BLUE_DATA										0x0320
#define	S1D13732_OR_OVERLAY_KEY_COLOR_BLUE_DATA_VALUE								GENMASK(7, 0)			 // OR Overlay Key Color Blue Data
#define	S1D13732_OR_OVERLAY_KEY_COLOR_BLUE_DATA_VALUE_SHIFT							0

/* INV Overlay Key Color Red Data */
#define	S1D13732_INV_OVERLAY_KEY_COLOR_RED_DATA										0x0322
#define	S1D13732_INV_OVERLAY_KEY_COLOR_RED_DATA_VALUE								GENMASK(7, 0)			 // INV Overlay Key Color Red Data
#define	S1D13732_INV_OVERLAY_KEY_COLOR_RED_DATA_VALUE_SHIFT							0

/* INV Overlay Key Color Green Data */
#define	S1D13732_INV_OVERLAY_KEY_COLOR_GREEN_DATA									0x0324
#define	S1D13732_INV_OVERLAY_KEY_COLOR_GREEN_DATA_VALUE								GENMASK(7, 0)			 // INV Overlay Key Color Green Data
#define	S1D13732_INV_OVERLAY_KEY_COLOR_GREEN_DATA_VALUE_SHIFT						0

/* INV Overlay Key Color Blue Data */
#define	S1D13732_INV_OVERLAY_KEY_COLOR_BLUE_DATA									0x0326
#define	S1D13732_INV_OVERLAY_KEY_COLOR_BLUE_DATA_VALUE								GENMASK(7, 0)			 // INV Overlay Key Color Blue Data
#define	S1D13732_INV_OVERLAY_KEY_COLOR_BLUE_DATA_VALUE_SHIFT						0

/* Overlay Miscellaneous */
#define	S1D13732_OVERLAY_MISC														0x0328
#define	S1D13732_OVERLAY_MISC_TRANSP_OVERLAY_KEY_COLOR_EN							BIT(0)					 // Transparent Overlay Key Color Enable
#define	S1D13732_OVERLAY_MISC_AVG_OVERLAY_KEY_COLOR_EN								BIT(1)					 // Average Overlay Key Color Enable
#define	S1D13732_OVERLAY_MISC_AND_OVERLAY_KEY_COLOR_EN								BIT(2)					 // AND Overlay Key Color Enable
#define	S1D13732_OVERLAY_MISC_OR_OVERLAY_KEY_COLOR_EN								BIT(3)					 // OR Overlay Key Color Enable
#define	S1D13732_OVERLAY_MISC_INV_OVERLAY_KEY_COLOR_EN								BIT(4)					 // INV Overlay Key Color Enable
#define	S1D13732_OVERLAY_MISC_MAIN_WIN_BIT_SHIFT									BIT(13)					 // Overlay Main Window Bit Shift
#define	S1D13732_OVERLAY_MISC_PIP_WIN_BIT_SHIFT										BIT(15)					 // Overlay PIP+ Window Bit Shift

/* LUT1 Data 0 */
#define	S1D13732_LUT1_DATA_0(n)														(0x0400 + ((n) * 0x4))
#define	S1D13732_LUT1_DATA_0_RED_DATA												GENMASK(7, 0)			 // LUT1 Red Data
#define	S1D13732_LUT1_DATA_0_RED_DATA_SHIFT											0
#define	S1D13732_LUT1_DATA_0_GREEN_DATA												GENMASK(15, 8)			 // LUT1 Green Data
#define	S1D13732_LUT1_DATA_0_GREEN_DATA_SHIFT										8

/* LUT1 Data 1 */
#define	S1D13732_LUT1_DATA_1(n)														(0x0402 + ((n) * 0x4))
#define	S1D13732_LUT1_DATA_1_VALUE													GENMASK(7, 0)			 // LUT1 Blue Data
#define	S1D13732_LUT1_DATA_1_VALUE_SHIFT											0

/* LUT2 Data 0 */
#define	S1D13732_LUT2_DATA_0(n)														(0x0800 + ((n) * 0x4))
#define	S1D13732_LUT2_DATA_0_RED_DATA												GENMASK(7, 0)			 // LUT2 Red Data
#define	S1D13732_LUT2_DATA_0_RED_DATA_SHIFT											0
#define	S1D13732_LUT2_DATA_0_GREEN_DATA												GENMASK(15, 8)			 // LUT2 Green Data
#define	S1D13732_LUT2_DATA_0_GREEN_DATA_SHIFT										8

/* LUT2 Data 1 */
#define	S1D13732_LUT2_DATA_1(n)														(0x0802 + ((n) * 0x4))
#define	S1D13732_LUT2_DATA_1_VALUE													GENMASK(7, 0)			 // LUT2 Blue Data
#define	S1D13732_LUT2_DATA_1_VALUE_SHIFT											0

/* Global Resize Control */
#define	S1D13732_GLOBAL_RESIZE_CTRL													0x0930
#define	S1D13732_GLOBAL_RESIZE_CTRL_CAMERA_DISP_CTRL								GENMASK(1, 0)			 // Camera Display Control
#define	S1D13732_GLOBAL_RESIZE_CTRL_CAMERA_DISP_CTRL_SHIFT							0
#define	S1D13732_GLOBAL_RESIZE_CTRL_OUTPUT_SRC_SEL_TO_YRC							BIT(3)					 // Output Source Select to YRC: 0 = View resizer, 1 = Capture resizer
#define	S1D13732_GLOBAL_RESIZE_CTRL_CAPTURED_DATA_INPUT								BIT(4)					 // Captured Data Input: 0 = From camera, 1 = From RYC (write only)
#define	S1D13732_GLOBAL_RESIZE_CTRL_RESIZER_FRAME_REDUCTION							BIT(10)					 // Resizer Frame Reduction: 0 = No reduction, 1 = By half (write only)

/* Resizer Interrupt Enable */
#define	S1D13732_RESIZER_INT_EN														0x093E
#define	S1D13732_RESIZER_INT_EN_UNK0												GENMASK(1, 0)			 // Function unknown
#define	S1D13732_RESIZER_INT_EN_UNK0_SHIFT											0

/* View Resize Control */
#define	S1D13732_VIEW_RESIZE_CTRL													0x0940
#define	S1D13732_VIEW_RESIZE_CTRL_EN												BIT(0)					 // View Resize Enable
#define	S1D13732_VIEW_RESIZE_CTRL_UPDATE_VSYNC										BIT(1)					 // View Resize Register Update VSYNC: 0 = Immediate, 1 = Synchronous to VSYNC
#define	S1D13732_VIEW_RESIZE_CTRL_INDEPENDENT_H_V_SCALING							BIT(2)					 // View Resize Independent Horizontal/Vertical Scaling
#define	S1D13732_VIEW_RESIZE_CTRL_UNK3												GENMASK(4, 3)			 // Function unknown
#define	S1D13732_VIEW_RESIZE_CTRL_UNK3_SHIFT										3
#define	S1D13732_VIEW_RESIZE_CTRL_SW_RESET											BIT(7)					 // View Resize Software Reset (write only)

/* View Resize Start X Position */
#define	S1D13732_VIEW_RESIZE_START_X_POS											0x0944
#define	S1D13732_VIEW_RESIZE_START_X_POS_VALUE										GENMASK(10, 0)			 // View Resize Start X Position
#define	S1D13732_VIEW_RESIZE_START_X_POS_VALUE_SHIFT								0

/* View Resize Start Y Position */
#define	S1D13732_VIEW_RESIZE_START_Y_POS											0x0946
#define	S1D13732_VIEW_RESIZE_START_Y_POS_VALUE										GENMASK(10, 0)			 // View Resize Start Y Position
#define	S1D13732_VIEW_RESIZE_START_Y_POS_VALUE_SHIFT								0

/* View Resize End X Position */
#define	S1D13732_VIEW_RESIZE_END_X_POS												0x0948
#define	S1D13732_VIEW_RESIZE_END_X_POS_VALUE										GENMASK(10, 0)			 // View Resize End X Position
#define	S1D13732_VIEW_RESIZE_END_X_POS_VALUE_SHIFT									0

/* View Resize End Y Position */
#define	S1D13732_VIEW_RESIZE_END_Y_POS												0x094A
#define	S1D13732_VIEW_RESIZE_END_Y_POS_VALUE										GENMASK(10, 0)			 // View Resize End Y Position
#define	S1D13732_VIEW_RESIZE_END_Y_POS_VALUE_SHIFT									0

/* View Resize Operation Setting 0 */
#define	S1D13732_VIEW_RESIZE_OP_0													0x094C
#define	S1D13732_VIEW_RESIZE_OP_0_H_SCALING_RATE									GENMASK(5, 0)			 // View Resize Horizontal Scaling Rate, 1/N
#define	S1D13732_VIEW_RESIZE_OP_0_H_SCALING_RATE_SHIFT								0
#define	S1D13732_VIEW_RESIZE_OP_0_V_SCALING_RATE									GENMASK(13, 8)			 // View Resize Vertical Scaling Rate, 1/N
#define	S1D13732_VIEW_RESIZE_OP_0_V_SCALING_RATE_SHIFT								8

/* View Resize Operation Setting 1 */
#define	S1D13732_VIEW_RESIZE_OP_1													0x094E
#define	S1D13732_VIEW_RESIZE_OP_1_VALUE												GENMASK(1, 0)			 // View Resize Scaling Mode
#define	S1D13732_VIEW_RESIZE_OP_1_VALUE_SHIFT										0
#define	S1D13732_VIEW_RESIZE_OP_1_VALUE_NONE										0x0
#define	S1D13732_VIEW_RESIZE_OP_1_VALUE_REDUCTION									0x1
#define	S1D13732_VIEW_RESIZE_OP_1_VALUE_REDUCTION_H_AVG								0x2

/* Function unknown; the register holds written values */
#define	S1D13732_UNK_0950															0x0950

/* Capture Resize Control */
#define	S1D13732_CAPTURE_RESIZE_CTRL												0x0960
#define	S1D13732_CAPTURE_RESIZE_CTRL_EN												BIT(0)					 // Capture Resize Enable
#define	S1D13732_CAPTURE_RESIZE_CTRL_UPDATE_VSYNC									BIT(1)					 // Capture Resize Register Update VSYNC: 0 = Immediate, 1 = Synchronous to VSYNC
#define	S1D13732_CAPTURE_RESIZE_CTRL_INDEPENDENT_H_V_SCALING						BIT(2)					 // Capture Resize Independent Horizontal/Vertical Scaling
#define	S1D13732_CAPTURE_RESIZE_CTRL_UNK3											GENMASK(4, 3)			 // Function unknown
#define	S1D13732_CAPTURE_RESIZE_CTRL_UNK3_SHIFT										3
#define	S1D13732_CAPTURE_RESIZE_CTRL_SW_RESET										BIT(7)					 // Capture Resize Software Reset (write only)

/* Capture Resize Start X Position */
#define	S1D13732_CAPTURE_RESIZE_START_X_POS											0x0964
#define	S1D13732_CAPTURE_RESIZE_START_X_POS_VALUE									GENMASK(10, 0)			 // Capture Resize Start X Position
#define	S1D13732_CAPTURE_RESIZE_START_X_POS_VALUE_SHIFT								0

/* Capture Resize Start Y Position */
#define	S1D13732_CAPTURE_RESIZE_START_Y_POS											0x0966
#define	S1D13732_CAPTURE_RESIZE_START_Y_POS_VALUE									GENMASK(10, 0)			 // Capture Resize Start Y Position
#define	S1D13732_CAPTURE_RESIZE_START_Y_POS_VALUE_SHIFT								0

/* Capture Resize End X Position */
#define	S1D13732_CAPTURE_RESIZE_END_X_POS											0x0968
#define	S1D13732_CAPTURE_RESIZE_END_X_POS_VALUE										GENMASK(10, 0)			 // Capture Resize End X Position
#define	S1D13732_CAPTURE_RESIZE_END_X_POS_VALUE_SHIFT								0

/* Capture Resize End Y Position */
#define	S1D13732_CAPTURE_RESIZE_END_Y_POS											0x096A
#define	S1D13732_CAPTURE_RESIZE_END_Y_POS_VALUE										GENMASK(10, 0)			 // Capture Resize End Y Position
#define	S1D13732_CAPTURE_RESIZE_END_Y_POS_VALUE_SHIFT								0

/* Capture Resize Operation Setting 0 */
#define	S1D13732_CAPTURE_RESIZE_OP_0												0x096C
#define	S1D13732_CAPTURE_RESIZE_OP_0_H_SCALING_RATE									GENMASK(5, 0)			 // Capture Resize Horizontal Scaling Rate, 1/N
#define	S1D13732_CAPTURE_RESIZE_OP_0_H_SCALING_RATE_SHIFT							0
#define	S1D13732_CAPTURE_RESIZE_OP_0_V_SCALING_RATE									GENMASK(13, 8)			 // Capture Resize Vertical Scaling Rate, 1/N
#define	S1D13732_CAPTURE_RESIZE_OP_0_V_SCALING_RATE_SHIFT							8

/* Capture Resize Operation Setting 1 */
#define	S1D13732_CAPTURE_RESIZE_OP_1												0x096E
#define	S1D13732_CAPTURE_RESIZE_OP_1_VALUE											GENMASK(1, 0)			 // Capture Resize Scaling Mode
#define	S1D13732_CAPTURE_RESIZE_OP_1_VALUE_SHIFT									0
#define	S1D13732_CAPTURE_RESIZE_OP_1_VALUE_NONE										0x0
#define	S1D13732_CAPTURE_RESIZE_OP_1_VALUE_REDUCTION								0x1
#define	S1D13732_CAPTURE_RESIZE_OP_1_VALUE_REDUCTION_H_AVG							0x2

/* Function unknown; the register holds written values */
#define	S1D13732_UNK_0970															0x0970

/* JPEG Control */
#define	S1D13732_JPEG_CTRL															0x0980
#define	S1D13732_JPEG_CTRL_MODULE_EN												BIT(0)					 // JPEG Module Enable
#define	S1D13732_JPEG_CTRL_DATA_CTRL												GENMASK(3, 1)			 // JPEG Data Control
#define	S1D13732_JPEG_CTRL_DATA_CTRL_SHIFT											1
#define	S1D13732_JPEG_CTRL_DATA_CTRL_CODEC											0x0
#define	S1D13732_JPEG_CTRL_DATA_CTRL_YUV422_FROM_HOST								0x2
#define	S1D13732_JPEG_CTRL_DATA_CTRL_YUV422_TO_HOST									0x6
#define	S1D13732_JPEG_CTRL_DATA_CTRL_HOST_CODEC										0x8
#define	S1D13732_JPEG_CTRL_DATA_CTRL_YUV420_FROM_HOST								0xA
#define	S1D13732_JPEG_CTRL_DATA_CTRL_YUV420_TO_HOST									0xE
#define	S1D13732_JPEG_CTRL_YUV_OUTPUT_DATA_RANGE									BIT(4)					 // JPEG YUV Output Data Range
#define	S1D13732_JPEG_CTRL_MCU_DECODE_MODE											BIT(5)					 // Named in the S1D13719 register database, not in its specification
#define	S1D13732_JPEG_CTRL_UNK6														BIT(6)					 // Function unknown
#define	S1D13732_JPEG_CTRL_SW_RESET													BIT(7)					 // JPEG Software Reset (write only)
#define	S1D13732_JPEG_CTRL_JPEG_180_DEGREE_ROTATION									BIT(8)					 // JPEG 180 Degree Rotation
#define	S1D13732_JPEG_CTRL_UNK9														BIT(9)					 // Function unknown

/* JPEG Status Flag */
#define	S1D13732_JPEG_STATUS_FLAG													0x0982
#define	S1D13732_JPEG_STATUS_FLAG_LINE_BUF_EMPTY_INT_FLAG							BIT(0)					 // JPEG Line Buffer Empty Interrupt Flag (read only)
#define	S1D13732_JPEG_STATUS_FLAG_CODEC_INT_FLAG									BIT(1)					 // JPEG Codec Interrupt Flag, cleared by reading JPEG_CODEC_OP_STATUS (read only)
#define	S1D13732_JPEG_STATUS_FLAG_LINE_BUF_OVERFLOW_FLAG							BIT(2)					 // JPEG Line Buffer Overflow Flag (read only)
#define	S1D13732_JPEG_STATUS_FLAG_DECODE_MARKER_READ_FLAG							BIT(4)					 // JPEG Decode Marker Read Flag: 0 = Not finished, 1 = Finished
#define	S1D13732_JPEG_STATUS_FLAG_DECODE_COMPLETE_FLAG								BIT(5)					 // JPEG Decode Complete Flag: 0 = Not finished, 1 = Finished
#define	S1D13732_JPEG_STATUS_FLAG_FIFO_BUF_EMPTY_FLAG								BIT(8)					 // JPEG FIFO Buffer Empty Flag: 0 = Not empty, 1 = Empty
#define	S1D13732_JPEG_STATUS_FLAG_FIFO_BUF_FULL_FLAG								BIT(9)					 // JPEG FIFO Buffer Full Flag: 0 = Not full, 1 = Full
#define	S1D13732_JPEG_STATUS_FLAG_FIFO_THR_TRIGGER_FLAG								BIT(10)					 // JPEG FIFO Threshold Trigger Flag: 0 = Below the threshold, 1 = Threshold reached
#define	S1D13732_JPEG_STATUS_FLAG_ENCODE_SIZE_LIMIT_VIOLATION_FLAG					BIT(11)					 // JPEG Encode Size Limit Violation Flag: 0 = Under size limit, 1 = Over size limit
#define	S1D13732_JPEG_STATUS_FLAG_FIFO_THR_STATUS									GENMASK(13, 12)			 // JPEG FIFO Threshold Status (read only)
#define	S1D13732_JPEG_STATUS_FLAG_FIFO_THR_STATUS_SHIFT								12
#define	S1D13732_JPEG_STATUS_FLAG_FIFO_THR_STATUS_NO_DATA							0x0
#define	S1D13732_JPEG_STATUS_FLAG_FIFO_THR_STATUS_MORE_THAN_4_BYTES					0x1000
#define	S1D13732_JPEG_STATUS_FLAG_FIFO_THR_STATUS_MORE_THAN_1_4_FIFO				0x2000
#define	S1D13732_JPEG_STATUS_FLAG_FIFO_THR_STATUS_MORE_THAN_1_2_FIFO				0x3000
#define	S1D13732_JPEG_STATUS_FLAG_CODEC_FILE_OUT_STATUS								BIT(14)					 // JPEG Codec File Out Status (read only)

/* JPEG Raw Status Flag */
#define	S1D13732_JPEG_RAW_STATUS_FLAG												0x0984
#define	S1D13732_JPEG_RAW_STATUS_FLAG_LINE_BUF_EMPTY_INT_FLAG						BIT(0)					 // Raw JPEG Line Buffer Empty Interrupt Flag (read only)
#define	S1D13732_JPEG_RAW_STATUS_FLAG_CODEC_INT_FLAG								BIT(1)					 // Raw JPEG Codec Interrupt Flag, cleared by reading JPEG_CODEC_OP_STATUS (read only)
#define	S1D13732_JPEG_RAW_STATUS_FLAG_LINE_BUF_OVERFLOW_FLAG						BIT(2)					 // Raw JPEG Line Buffer Overflow Flag (read only)
#define	S1D13732_JPEG_RAW_STATUS_FLAG_DECODE_MARKER_READ_FLAG						BIT(4)					 // Raw JPEG Decode Marker Read Flag (read only)
#define	S1D13732_JPEG_RAW_STATUS_FLAG_DECODE_COMPLETE_FLAG							BIT(5)					 // Raw JPEG Decode Complete Flag (read only)
#define	S1D13732_JPEG_RAW_STATUS_FLAG_FIFO_BUF_EMPTY_FLAG							BIT(8)					 // Raw JPEG FIFO Buffer Empty Flag (read only)
#define	S1D13732_JPEG_RAW_STATUS_FLAG_FIFO_BUF_FULL_FLAG							BIT(9)					 // Raw JPEG FIFO Buffer Full Flag (read only)
#define	S1D13732_JPEG_RAW_STATUS_FLAG_FIFO_THR_TRIGGER_FLAG							BIT(10)					 // Raw JPEG FIFO Threshold Trigger Flag (read only)
#define	S1D13732_JPEG_RAW_STATUS_FLAG_ENCODE_SIZE_LIMIT_VIOLATION_FLAG				BIT(11)					 // Raw JPEG Encode Size Limit Violation Flag (read only)
#define	S1D13732_JPEG_RAW_STATUS_FLAG_FIFO_THR_STATUS								GENMASK(13, 12)			 // Raw JPEG FIFO Threshold Status (read only)
#define	S1D13732_JPEG_RAW_STATUS_FLAG_FIFO_THR_STATUS_SHIFT							12
#define	S1D13732_JPEG_RAW_STATUS_FLAG_FIFO_THR_STATUS_NO_DATA						0x0
#define	S1D13732_JPEG_RAW_STATUS_FLAG_FIFO_THR_STATUS_MORE_THAN_4_BYTES				0x1000
#define	S1D13732_JPEG_RAW_STATUS_FLAG_FIFO_THR_STATUS_MORE_THAN_1_4_FIFO			0x2000
#define	S1D13732_JPEG_RAW_STATUS_FLAG_FIFO_THR_STATUS_MORE_THAN_1_2_FIFO			0x3000
#define	S1D13732_JPEG_RAW_STATUS_FLAG_CODEC_FILE_OUT_STATUS							BIT(14)					 // Raw JPEG Codec File Out Status (read only)

/* JPEG Interrupt Control */
#define	S1D13732_JPEG_INT_CTRL														0x0986
#define	S1D13732_JPEG_INT_CTRL_LINE_BUF_EMPTY_INT_EN								BIT(0)					 // JPEG Line Buffer Empty Interrupt Enable
#define	S1D13732_JPEG_INT_CTRL_CODEC_INT_EN											BIT(1)					 // JPEG Codec Interrupt Enable
#define	S1D13732_JPEG_INT_CTRL_LINE_BUF_OVERFLOW_INT_EN								BIT(2)					 // JPEG Line Buffer Overflow Interrupt Enable
#define	S1D13732_JPEG_INT_CTRL_SIZE_MISMATCH_INT_EN									BIT(3)					 // Named in the S1D13719 register database, not in its specification
#define	S1D13732_JPEG_INT_CTRL_DECODE_MARKER_READ_INT_EN							BIT(4)					 // JPEG Decode Marker Read Interrupt Enable
#define	S1D13732_JPEG_INT_CTRL_DECODE_COMPLETE_INT_EN								BIT(5)					 // JPEG Decode Complete Interrupt Enable
#define	S1D13732_JPEG_INT_CTRL_UNK6													BIT(6)					 // Function unknown
#define	S1D13732_JPEG_INT_CTRL_FIFO_BUF_EMPTY_INT_EN								BIT(8)					 // JPEG FIFO Buffer Empty Interrupt Enable
#define	S1D13732_JPEG_INT_CTRL_FIFO_BUF_FULL_INT_EN									BIT(9)					 // JPEG FIFO Buffer Full Interrupt Enable
#define	S1D13732_JPEG_INT_CTRL_FIFO_THR_TRIGGER_INT_EN								BIT(10)					 // JPEG FIFO Threshold Trigger Interrupt Enable
#define	S1D13732_JPEG_INT_CTRL_ENCODE_SIZE_LIMIT_VIOLATION_INT_EN					BIT(11)					 // JPEG Encode Size Limit Violation Interrupt Enable

/* JPEG Code Start/Stop Control */
#define	S1D13732_JPEG_CODE_START_STOP_CTRL											0x098A
#define	S1D13732_JPEG_CODE_START_STOP_CTRL_START									BIT(0)					 // JPEG Start/Stop Control (write only)

/* JPEG Vertical Adjust */
#define	S1D13732_JPEG_V_ADJUST														0x098E

/* JPEG FIFO Control */
#define	S1D13732_JPEG_FIFO_CTRL														0x09A0
#define	S1D13732_JPEG_FIFO_CTRL_DIR													BIT(1)					 // JPEG FIFO Direction: 0 = Receive, 1 = Transmit (read only)
#define	S1D13732_JPEG_FIFO_CTRL_CLEAR												BIT(2)					 // JPEG FIFO Clear
#define	S1D13732_JPEG_FIFO_CTRL_TRIGGER_THR											GENMASK(5, 4)			 // JPEG FIFO Trigger Threshold
#define	S1D13732_JPEG_FIFO_CTRL_TRIGGER_THR_SHIFT									4
#define	S1D13732_JPEG_FIFO_CTRL_TRIGGER_THR_NO_TRIGGER								0x0
#define	S1D13732_JPEG_FIFO_CTRL_TRIGGER_THR_MORE_THAN_4_BYTES						0x10
#define	S1D13732_JPEG_FIFO_CTRL_TRIGGER_THR_MORE_THAN_1_4_FIFO						0x20
#define	S1D13732_JPEG_FIFO_CTRL_TRIGGER_THR_MORE_THAN_1_2_FIFO						0x30

/* JPEG FIFO Status */
#define	S1D13732_JPEG_FIFO_STATUS													0x09A2
#define	S1D13732_JPEG_FIFO_STATUS_BUF_EMPTY_STATUS									BIT(0)					 // JPEG FIFO Buffer Empty Status (read only)
#define	S1D13732_JPEG_FIFO_STATUS_BUF_FULL_STATUS									BIT(1)					 // JPEG FIFO Buffer Full Status (read only)
#define	S1D13732_JPEG_FIFO_STATUS_THR_STATUS										GENMASK(3, 2)			 // JPEG FIFO Threshold Status (read only)
#define	S1D13732_JPEG_FIFO_STATUS_THR_STATUS_SHIFT									2
#define	S1D13732_JPEG_FIFO_STATUS_THR_STATUS_NO_DATA								0x0
#define	S1D13732_JPEG_FIFO_STATUS_THR_STATUS_MORE_THAN_4_BYTES						0x4
#define	S1D13732_JPEG_FIFO_STATUS_THR_STATUS_MORE_THAN_1_4_FIFO						0x8
#define	S1D13732_JPEG_FIFO_STATUS_THR_STATUS_MORE_THAN_1_2_FIFO						0xC

/* JPEG FIFO Size */
#define	S1D13732_JPEG_FIFO_SIZE														0x09A4
#define	S1D13732_JPEG_FIFO_SIZE_VALUE												GENMASK(6, 0)			 // JPEG FIFO Size in units of 4 KB minus 1
#define	S1D13732_JPEG_FIFO_SIZE_VALUE_SHIFT											0

/* JPEG FIFO Read/Write */
#define	S1D13732_JPEG_FIFO_READ_WRITE												0x09A6

/* JPEG FIFO Valid Data Size in 32-bit entries, without the two entries prefetched for reading */
#define	S1D13732_JPEG_FIFO_VALID_DATA_SIZE											0x09A8

/* JPEG FIFO Read Pointer */
#define	S1D13732_JPEG_FIFO_READ_POINTER												0x09AA

/* JPEG FIFO Write Pointer */
#define	S1D13732_JPEG_FIFO_WRITE_POINTER											0x09AC

/* JPEG FIFO Extend */
#define	S1D13732_JPEG_FIFO_EXTEND													0x09AE
#define	S1D13732_JPEG_FIFO_EXTEND_VALID_DATA_SIZE_HIGH								GENMASK(9, 8)			 // JPEG FIFO Valid Data Size, high bits (read only)
#define	S1D13732_JPEG_FIFO_EXTEND_VALID_DATA_SIZE_HIGH_SHIFT						8

/* Encode Size Limit, low bits */
#define	S1D13732_ENCODE_SIZE_LIMIT_0												0x09B0

/* Encode Size Limit, high bits */
#define	S1D13732_ENCODE_SIZE_LIMIT_1												0x09B2
#define	S1D13732_ENCODE_SIZE_LIMIT_1_VALUE											GENMASK(7, 0)			 // JPEG Encode Size Limit, high bits
#define	S1D13732_ENCODE_SIZE_LIMIT_1_VALUE_SHIFT									0

/* Encode Size Result, low bits */
#define	S1D13732_ENCODE_SIZE_RESULT_0												0x09B4

/* Encode Size Result, high bits */
#define	S1D13732_ENCODE_SIZE_RESULT_1												0x09B6
#define	S1D13732_ENCODE_SIZE_RESULT_1_VALUE											GENMASK(7, 0)			 // JPEG Encode Size Result, high bits (read only)
#define	S1D13732_ENCODE_SIZE_RESULT_1_VALUE_SHIFT									0

/* JPEG File Size, low bits */
#define	S1D13732_JPEG_FILE_SIZE_0													0x09B8

/* JPEG File Size, high bits */
#define	S1D13732_JPEG_FILE_SIZE_1													0x09BA
#define	S1D13732_JPEG_FILE_SIZE_1_VALUE												GENMASK(7, 0)			 // JPEG File Size, high bits
#define	S1D13732_JPEG_FILE_SIZE_1_VALUE_SHIFT										0

/* JPEG FIFO Address Offset */
#define	S1D13732_JPEG_FIFO_ADDR_OFFSET												0x09BC
#define	S1D13732_JPEG_FIFO_ADDR_OFFSET_VALUE										GENMASK(8, 0)			 // JPEG FIFO start address in units of 1 KB
#define	S1D13732_JPEG_FIFO_ADDR_OFFSET_VALUE_SHIFT									0

/* JPEG Line Buffer Status Flag */
#define	S1D13732_JPEG_LINE_BUF_STATUS_FLAG											0x09C0
#define	S1D13732_JPEG_LINE_BUF_STATUS_FLAG_EMPTY_FLAG								BIT(0)					 // JPEG Line Buffer Empty Flag: 0 = Not empty, 1 = Empty
#define	S1D13732_JPEG_LINE_BUF_STATUS_FLAG_HALF_FULL_FLAG							BIT(1)					 // JPEG Line Buffer Half Full Flag: 0 = Not half full, 1 = Half full
#define	S1D13732_JPEG_LINE_BUF_STATUS_FLAG_FULL_FLAG								BIT(2)					 // JPEG Line Buffer Full Flag: 0 = Not full, 1 = Full

/* JPEG Line Buffer Raw Status Flag */
#define	S1D13732_JPEG_LINE_BUF_RAW_STATUS_FLAG										0x09C2
#define	S1D13732_JPEG_LINE_BUF_RAW_STATUS_FLAG_EMPTY_FLAG							BIT(0)					 // JPEG Raw Line Buffer Empty Flag (read only)
#define	S1D13732_JPEG_LINE_BUF_RAW_STATUS_FLAG_HALF_FULL_FLAG						BIT(1)					 // JPEG Raw Line Buffer Half Full Flag (read only)
#define	S1D13732_JPEG_LINE_BUF_RAW_STATUS_FLAG_FULL_FLAG							BIT(2)					 // JPEG Raw Line Buffer Full Flag (read only)

/* JPEG Line Buffer Raw Current Status */
#define	S1D13732_JPEG_LINE_BUF_RAW_CURRENT_STATUS									0x09C4
#define	S1D13732_JPEG_LINE_BUF_RAW_CURRENT_STATUS_EMPTY_CURRENT_STATUS				BIT(0)					 // JPEG Raw Line Buffer Empty Current Status (read only)
#define	S1D13732_JPEG_LINE_BUF_RAW_CURRENT_STATUS_HALF_FULL_CURRENT_STATUS			BIT(1)					 // JPEG Raw Line Buffer Half Full Current Status (read only)
#define	S1D13732_JPEG_LINE_BUF_RAW_CURRENT_STATUS_FULL_CURRENT_STATUS				BIT(2)					 // JPEG Raw Line Buffer Full Current Status (read only)

/* JPEG Line Buffer Interrupt Control */
#define	S1D13732_JPEG_LINE_BUF_INT_CTRL												0x09C6
#define	S1D13732_JPEG_LINE_BUF_INT_CTRL_EMPTY_INT_EN								BIT(0)					 // JPEG Line Buffer Empty Interrupt Enable
#define	S1D13732_JPEG_LINE_BUF_INT_CTRL_HALF_FULL_INT_EN							BIT(1)					 // JPEG Line Buffer Half Full Interrupt Enable
#define	S1D13732_JPEG_LINE_BUF_INT_CTRL_FULL_INT_EN									BIT(2)					 // JPEG Line Buffer Full Interrupt Enable

/* JPEG Line Buffer Configuration */
#define	S1D13732_JPEG_LINE_BUF_CFG													0x09D0
#define	S1D13732_JPEG_LINE_BUF_CFG_H_PIX_SIZE										GENMASK(2, 0)			 // JPEG Line Buffer Horizontal Pixel Size
#define	S1D13732_JPEG_LINE_BUF_CFG_H_PIX_SIZE_SHIFT									0
#define	S1D13732_JPEG_LINE_BUF_CFG_H_PIX_SIZE_WIDTH640								0x0
#define	S1D13732_JPEG_LINE_BUF_CFG_H_PIX_SIZE_WIDTH800								0x1
#define	S1D13732_JPEG_LINE_BUF_CFG_H_PIX_SIZE_WIDTH1024								0x2
#define	S1D13732_JPEG_LINE_BUF_CFG_H_PIX_SIZE_WIDTH1280								0x3
#define	S1D13732_JPEG_LINE_BUF_CFG_H_PIX_SIZE_WIDTH1600								0x4
#define	S1D13732_JPEG_LINE_BUF_CFG_H_PIX_SIZE_WIDTH2047								0x5
#define	S1D13732_JPEG_LINE_BUF_CFG_RAW_H_PIX_SIZE									GENMASK(14, 4)			 // JPEG Line Buffer Raw Horizontal Pixel Size (bits 11 and 13 read 1 in the reset state)
#define	S1D13732_JPEG_LINE_BUF_CFG_RAW_H_PIX_SIZE_SHIFT								4

/* JPEG Line Buffer Address Offset */
#define	S1D13732_JPEG_LINE_BUF_ADDR_OFFSET											0x09D2
#define	S1D13732_JPEG_LINE_BUF_ADDR_OFFSET_VALUE									GENMASK(6, 0)			 // JPEG Line Buffer Start Address, low bits, in units of 1 KB
#define	S1D13732_JPEG_LINE_BUF_ADDR_OFFSET_VALUE_SHIFT								0

/* JPEG Line Buffer Write Port */
#define	S1D13732_JPEG_LINE_BUF_WRITE_PORT											0x09E0

/* Interrupt Status, requests after the INT_CTRL_0 mask */
#define	S1D13732_INT_STATUS															0x0A00
#define	S1D13732_INT_STATUS_DEBUG_INT_STATUS										BIT(0)					 // Debug Interrupt Status (read only)
#define	S1D13732_INT_STATUS_BITBLT_INT_STATUS										BIT(1)					 // BitBLT Interrupt Status (read only)
#define	S1D13732_INT_STATUS_JPEG_INT_STATUS											BIT(2)					 // JPEG Interrupt Status (read only)
#define	S1D13732_INT_STATUS_CAMERA_INT_STATUS										BIT(3)					 // Camera Interrupt Status (read only)
#define	S1D13732_INT_STATUS_HOST_INT_STATUS											BIT(4)					 // Host Interrupt Status (read only)
#define	S1D13732_INT_STATUS_SD_INT_STATUS											BIT(7)					 // SD Card Interrupt Status (read only)

/* Interrupt Control 0 */
#define	S1D13732_INT_CTRL_0															0x0A02
#define	S1D13732_INT_CTRL_0_DEBUG_INT_EN											BIT(0)					 // Debug Interrupt Enable
#define	S1D13732_INT_CTRL_0_BITBLT_INT_EN											BIT(1)					 // BitBLT Interrupt Enable
#define	S1D13732_INT_CTRL_0_JPEG_INT_EN												BIT(2)					 // JPEG Interrupt Enable
#define	S1D13732_INT_CTRL_0_CAMERA_INT_EN											BIT(3)					 // Camera Interrupt Enable
#define	S1D13732_INT_CTRL_0_HOST_INT_EN												BIT(4)					 // Host Interrupt Enable
#define	S1D13732_INT_CTRL_0_UNK5													GENMASK(6, 5)			 // Raises INT like the other bits; source unknown
#define	S1D13732_INT_CTRL_0_UNK5_SHIFT												5
#define	S1D13732_INT_CTRL_0_SD_INT_EN												BIT(7)					 // SD Card Interrupt Enable
#define	S1D13732_INT_CTRL_0_UNK8													BIT(8)					 // Raises INT like the other bits; source unknown

/* Interrupt Control 1 */
#define	S1D13732_INT_CTRL_1															0x0A04
#define	S1D13732_INT_CTRL_1_DEBUG_MANUAL_INT										BIT(0)					 // Debug Manual Interrupt
#define	S1D13732_INT_CTRL_1_BITBLT_MANUAL_INT										BIT(1)					 // BitBLT Manual Interrupt
#define	S1D13732_INT_CTRL_1_JPEG_MANUAL_INT											BIT(2)					 // JPEG Manual Interrupt
#define	S1D13732_INT_CTRL_1_CAMERA_MANUAL_INT										BIT(3)					 // Camera Manual Interrupt
#define	S1D13732_INT_CTRL_1_HOST_MANUAL_INT											BIT(4)					 // Host Manual Interrupt
#define	S1D13732_INT_CTRL_1_UNK5													GENMASK(6, 5)			 // Raises INT like the other bits; source unknown
#define	S1D13732_INT_CTRL_1_UNK5_SHIFT												5
#define	S1D13732_INT_CTRL_1_SD_MANUAL_INT											BIT(7)					 // SD Card Manual Interrupt
#define	S1D13732_INT_CTRL_1_UNK8													BIT(8)					 // Raises INT like the other bits; source unknown

/* Debug Status */
#define	S1D13732_DEBUG_STATUS														0x0A06
#define	S1D13732_DEBUG_STATUS_YRC_WRITE_BUF_OVERFLOW_FLAG							BIT(0)					 // YUV/RGB Write Buffer Overflow Flag: 0 = Not overflowed, 1 = Overflowed
#define	S1D13732_DEBUG_STATUS_DISP_FIFO_EMPTY_FLAG									BIT(1)					 // Display FIFO Empty Flag: 0 = Not empty, 1 = Empty
#define	S1D13732_DEBUG_STATUS_LCD_IF_COMPLETE_FLAG									BIT(2)					 // LCD Interface Complete Flag: 0 = Not complete, 1 = Complete
#define	S1D13732_DEBUG_STATUS_YRC_MEM_WRITE_COMPLETE_FLAG							BIT(3)					 // YRC Memory Write Complete Flag: 0 = Not complete, 1 = Complete

/* Interrupt Control for Debug */
#define	S1D13732_INT_CTRL_DEBUG														0x0A08
#define	S1D13732_INT_CTRL_DEBUG_YRC_WRITE_BUF_OVERFLOW_INT_EN						BIT(0)					 // YUV/RGB Write Buffer Overflow Interrupt Enable
#define	S1D13732_INT_CTRL_DEBUG_DISP_FIFO_EMPTY_INT_EN								BIT(1)					 // Display FIFO Empty Interrupt Enable
#define	S1D13732_INT_CTRL_DEBUG_LCD_IF_INT_EN										BIT(2)					 // LCD Interface Interrupt Enable
#define	S1D13732_INT_CTRL_DEBUG_YRC_MEM_WRITE_COMPLETE_INT_EN						BIT(3)					 // YRC Memory Write Complete Interrupt Enable
#define	S1D13732_INT_CTRL_DEBUG_LCD_VNDP_POL										BIT(14)					 // LCD VNDP Polarity: 0 = VNDP rising / FPFRAME falling edge, 1 = VNDP falling / FPFRAME rising edge
#define	S1D13732_INT_CTRL_DEBUG_LCD_VNDP_INT										BIT(15)					 // LCD VNDP Interrupt: 0 = FPFRAME, 1 = VNDP

/* Host Cycle Interrupt Status */
#define	S1D13732_HOST_CYCLE_INT_STATUS												0x0A0A
#define	S1D13732_HOST_CYCLE_INT_STATUS_TIME_OUT										BIT(15)					 // Cycle Time Out Interrupt Status

/* Host Cycle Interrupt Control */
#define	S1D13732_HOST_CYCLE_INT_CTRL												0x0A0C
#define	S1D13732_HOST_CYCLE_INT_CTRL_UNK0											BIT(0)					 // Function unknown
#define	S1D13732_HOST_CYCLE_INT_CTRL_JPEG_FIFO_WRITE_EN								BIT(1)					 // JPEG FIFO Terminate Write Cycle Interrupt Enable
#define	S1D13732_HOST_CYCLE_INT_CTRL_JPEG_LINE_BUF_READ_EN							BIT(2)					 // JPEG Line Buffer Terminate Read Cycle Interrupt Enable
#define	S1D13732_HOST_CYCLE_INT_CTRL_JPEG_LINE_BUF_WRITE_EN							BIT(3)					 // JPEG Line Buffer Terminate Write Cycle Interrupt Enable
#define	S1D13732_HOST_CYCLE_INT_CTRL_BITBLT_FIFO_READ_EN							BIT(4)					 // BitBLT FIFO Terminate Read Cycle Interrupt Enable
#define	S1D13732_HOST_CYCLE_INT_CTRL_BITBLT_FIFO_WRITE_EN							BIT(5)					 // BitBLT FIFO Terminate Write Cycle Interrupt Enable
#define	S1D13732_HOST_CYCLE_INT_CTRL_UNK6											GENMASK(7, 6)			 // Function unknown
#define	S1D13732_HOST_CYCLE_INT_CTRL_UNK6_SHIFT										6
#define	S1D13732_HOST_CYCLE_INT_CTRL_TIME_OUT_EN									BIT(15)					 // Cycle Time Out Interrupt Enable

/* Cycle Time Out Control */
#define	S1D13732_CYCLE_TIME_OUT_CTRL												0x0A0E
#define	S1D13732_CYCLE_TIME_OUT_CTRL_VALUE											GENMASK(4, 0)			 // Time Out Value
#define	S1D13732_CYCLE_TIME_OUT_CTRL_VALUE_SHIFT									0
#define	S1D13732_CYCLE_TIME_OUT_CTRL_IMMEDIATE_TERMINATE_EN							BIT(7)					 // Named in the S1D13719 register database, not in its specification
#define	S1D13732_CYCLE_TIME_OUT_CTRL_UNK8											GENMASK(12, 8)			 // Function unknown
#define	S1D13732_CYCLE_TIME_OUT_CTRL_UNK8_SHIFT										8

/* Debug */
#define	S1D13732_DEBUG																0x0A10

/* Function unknown; the register holds written values */
#define	S1D13732_UNK_0A12															0x0A12
#define	S1D13732_UNK_0A12_UNK0														BIT(0)					 // Function unknown

/* Indirect Interface Interrupt Status */
#define	S1D13732_IND_IF_INT_STATUS													0x0A20
#define	S1D13732_IND_IF_INT_STATUS_MEM_WRITE_ERROR_INT_FLAG							BIT(0)					 // Memory Write Error Interrupt Flag: 0 = Not occurred, 1 = Occurred
#define	S1D13732_IND_IF_INT_STATUS_MEM_READ_ERROR_INT_FLAG							BIT(1)					 // Memory Read Error Interrupt Flag: 0 = Not occurred, 1 = Occurred
#define	S1D13732_IND_IF_INT_STATUS_JPEG_FIFO_WRITE_ERROR_INT_FLAG					BIT(8)					 // JPEG FIFO Write Error Interrupt Flag: 0 = Not occurred, 1 = Occurred
#define	S1D13732_IND_IF_INT_STATUS_JPEG_FIFO_READ_ERROR_INT_FLAG					BIT(9)					 // JPEG FIFO Read Error Interrupt Flag: 0 = Not occurred, 1 = Occurred
#define	S1D13732_IND_IF_INT_STATUS_JPEG_LINE_BUF_WRITE_ERROR_INT_FLAG				BIT(10)					 // JPEG Line Buffer Write Error Interrupt Flag: 0 = Not occurred, 1 = Occurred
#define	S1D13732_IND_IF_INT_STATUS_JPEG_LINE_BUF_READ_ERROR_INT_FLAG				BIT(11)					 // JPEG Line Buffer Read Error Interrupt Flag: 0 = Not occurred, 1 = Occurred

/* Indirect Interface Interrupt Control */
#define	S1D13732_IND_IF_INT_CTRL													0x0A22
#define	S1D13732_IND_IF_INT_CTRL_MEM_WRITE_ERROR_INT_EN								BIT(0)					 // Memory Write Error Interrupt Enable
#define	S1D13732_IND_IF_INT_CTRL_MEM_READ_ERROR_INT_EN								BIT(1)					 // Memory Read Error Interrupt Enable
#define	S1D13732_IND_IF_INT_CTRL_JPEG_FIFO_WRITE_ERROR_INT_EN						BIT(8)					 // JPEG FIFO Write Error Interrupt Enable
#define	S1D13732_IND_IF_INT_CTRL_JPEG_FIFO_READ_ERROR_INT_EN						BIT(9)					 // JPEG FIFO Read Error Interrupt Enable
#define	S1D13732_IND_IF_INT_CTRL_JPEG_LINE_BUF_WRITE_ERROR_INT_EN					BIT(10)					 // JPEG Line Buffer Write Error Interrupt Enable
#define	S1D13732_IND_IF_INT_CTRL_JPEG_LINE_BUF_READ_ERROR_INT_EN					BIT(11)					 // JPEG Line Buffer Read Error Interrupt Enable
#define	S1D13732_IND_IF_INT_CTRL_UNK12												GENMASK(13, 12)			 // Function unknown
#define	S1D13732_IND_IF_INT_CTRL_UNK12_SHIFT										12

/* Interrupt Request Status, requests before the INT_CTRL_0 mask */
#define	S1D13732_INT_REQ_STATUS														0x0A40
#define	S1D13732_INT_REQ_STATUS_DEBUG_INT_REQ_STATUS								BIT(0)					 // Debug Interrupt Request Status (read only)
#define	S1D13732_INT_REQ_STATUS_BITBLT_INT_REQ_STATUS								BIT(1)					 // 2D BitBLT Interrupt Request Status (read only)
#define	S1D13732_INT_REQ_STATUS_JPEG_INT_REQ_STATUS									BIT(2)					 // JPEG Interrupt Request Status (read only)
#define	S1D13732_INT_REQ_STATUS_CAMERA_INT_REQ_STATUS								BIT(3)					 // Camera Interrupt Request Status (read only)
#define	S1D13732_INT_REQ_STATUS_HOST_INT_REQ_STATUS									BIT(4)					 // Host Interrupt Request Status (read only)
#define	S1D13732_INT_REQ_STATUS_SD_INT_REQ_STATUS									BIT(7)					 // SD Card Interrupt Request Status (read only)

/* JPEG Encode Performance */
#define	S1D13732_JPEG_ENCODE_PERF													0x0F00
#define	S1D13732_JPEG_ENCODE_PERF_FIXED_TABLE_MODE									BIT(0)					 // JPEG Encode Fixed Table Mode: 0 = Fixed table mode, 1 = Standard mode
#define	S1D13732_JPEG_ENCODE_PERF_UNK1												GENMASK(4, 1)			 // Function unknown; the firmware sets bits 1-3 for encoding, the decoder stalls when one of them is set
#define	S1D13732_JPEG_ENCODE_PERF_UNK1_SHIFT										1

/* JPEG Extend Address */
#define	S1D13732_JPEG_EXTEND_ADDR													0x0F02
#define	S1D13732_JPEG_EXTEND_ADDR_VALUE												GENMASK(2, 0)			 // JPEG Line Buffer Start Address, high bits
#define	S1D13732_JPEG_EXTEND_ADDR_VALUE_SHIFT										0
#define	S1D13732_JPEG_EXTEND_ADDR_UNK8												GENMASK(10, 8)			 // Function unknown
#define	S1D13732_JPEG_EXTEND_ADDR_UNK8_SHIFT										8

/* JPEG encode quality; not in the S1D13719 specification, the firmware writes 32h, 8Fh or C4h by picture quality */
#define	S1D13732_JPEG_ENCODE_QUALITY												0x0F04
#define	S1D13732_JPEG_ENCODE_QUALITY_VALUE											GENMASK(6, 0)			 // Quality: 1 = 50 times the quantization table, 50 = nearly the table itself, 100 and above = 1/64 of it
#define	S1D13732_JPEG_ENCODE_QUALITY_VALUE_SHIFT									0
#define	S1D13732_JPEG_ENCODE_QUALITY_SCALING_EN										BIT(7)					 // Quantization Table Scaling: 0 = Table written as loaded, 1 = Table scaled by the quality

/* Operation Mode Setting */
#define	S1D13732_JPEG_CODEC_OP_MODE													0x1000
#define	S1D13732_JPEG_CODEC_OP_MODE_YUV_FORMAT										GENMASK(1, 0)			 // JPEG Codec YUV Format
#define	S1D13732_JPEG_CODEC_OP_MODE_YUV_FORMAT_SHIFT								0
#define	S1D13732_JPEG_CODEC_OP_MODE_YUV_FORMAT_YUV444								0x0
#define	S1D13732_JPEG_CODEC_OP_MODE_YUV_FORMAT_YUV422								0x1
#define	S1D13732_JPEG_CODEC_OP_MODE_YUV_FORMAT_YUV420								0x2
#define	S1D13732_JPEG_CODEC_OP_MODE_YUV_FORMAT_YUV411								0x3
#define	S1D13732_JPEG_CODEC_OP_MODE_DECODE											BIT(2)					 // JPEG Codec Operation: 0 = Encode, 1 = Decode
#define	S1D13732_JPEG_CODEC_OP_MODE_MARKER_INSERT_EN								BIT(3)					 // JPEG Codec Marker Insert Enable: 0 = Marker not inserted, 1 = Marker inserted
#define	S1D13732_JPEG_CODEC_OP_MODE_UNK4											BIT(4)					 // Function unknown
#define	S1D13732_JPEG_CODEC_OP_MODE_UNK7											BIT(7)					 // Function unknown

/* Command Setting */
#define	S1D13732_JPEG_CODEC_CMD														0x1002
#define	S1D13732_JPEG_CODEC_CMD_OP_START											BIT(0)					 // JPEG Codec Operation Start (write only)
#define	S1D13732_JPEG_CODEC_CMD_SW_RESET											BIT(7)					 // JPEG Codec Software Reset (write only)

/* JPEG Operation Status */
#define	S1D13732_JPEG_CODEC_OP_STATUS												0x1004
#define	S1D13732_JPEG_CODEC_OP_STATUS_BUSY											BIT(0)					 // JPEG Codec Operation Status: 0 = Idle, 1 = Busy (read only)

/* Quantization Table Number */
#define	S1D13732_JPEG_CODEC_QUANT_TABLE_NUM											0x1006
#define	S1D13732_JPEG_CODEC_QUANT_TABLE_NUM_COLOR_1_TABLE							BIT(0)					 // JPEG Codec Color 1 Table: 0 = No.0 table, 1 = No.1 table
#define	S1D13732_JPEG_CODEC_QUANT_TABLE_NUM_COLOR_2_TABLE							BIT(1)					 // JPEG Codec Color 2 Table: 0 = No.0 table, 1 = No.1 table
#define	S1D13732_JPEG_CODEC_QUANT_TABLE_NUM_COLOR_3_TABLE							BIT(2)					 // JPEG Codec Color 3 Table: 0 = No.0 table, 1 = No.1 table
#define	S1D13732_JPEG_CODEC_QUANT_TABLE_NUM_UNK3									GENMASK(5, 3)			 // Function unknown
#define	S1D13732_JPEG_CODEC_QUANT_TABLE_NUM_UNK3_SHIFT								3

/* Huffman Table Number */
#define	S1D13732_JPEG_CODEC_HUFFMAN_TABLE_NUM										0x1008
#define	S1D13732_JPEG_CODEC_HUFFMAN_TABLE_NUM_DC_COLOR_1_TABLE						BIT(0)					 // JPEG Codec DC Color 1 Table: 0 = No.0 table, 1 = No.1 table
#define	S1D13732_JPEG_CODEC_HUFFMAN_TABLE_NUM_AC_COLOR_1_TABLE						BIT(1)					 // JPEG Codec AC Color 1 Table: 0 = No.0 table, 1 = No.1 table
#define	S1D13732_JPEG_CODEC_HUFFMAN_TABLE_NUM_DC_COLOR_2_TABLE						BIT(2)					 // JPEG Codec DC Color 2 Table: 0 = No.0 table, 1 = No.1 table
#define	S1D13732_JPEG_CODEC_HUFFMAN_TABLE_NUM_AC_COLOR_2_TABLE						BIT(3)					 // JPEG Codec AC Color 2 Table: 0 = No.0 table, 1 = No.1 table
#define	S1D13732_JPEG_CODEC_HUFFMAN_TABLE_NUM_DC_COLOR_3_TABLE						BIT(4)					 // JPEG Codec DC Color 3 Table: 0 = No.0 table, 1 = No.1 table
#define	S1D13732_JPEG_CODEC_HUFFMAN_TABLE_NUM_AC_COLOR_3_TABLE						BIT(5)					 // JPEG Codec AC Color 3 Table: 0 = No.0 table, 1 = No.1 table

/* DRI Setting 0 */
#define	S1D13732_JPEG_CODEC_DRI_0													0x100A
#define	S1D13732_JPEG_CODEC_DRI_0_VALUE												GENMASK(7, 0)			 // JPEG Codec DRI Value, high bits
#define	S1D13732_JPEG_CODEC_DRI_0_VALUE_SHIFT										0

/* DRI Setting 1 */
#define	S1D13732_JPEG_CODEC_DRI_1													0x100C
#define	S1D13732_JPEG_CODEC_DRI_1_VALUE												GENMASK(7, 0)			 // JPEG Codec DRI Value, low bits
#define	S1D13732_JPEG_CODEC_DRI_1_VALUE_SHIFT										0

/* Vertical Pixel Size 0 */
#define	S1D13732_JPEG_CODEC_V_PIX_SIZE_0											0x100E
#define	S1D13732_JPEG_CODEC_V_PIX_SIZE_0_VALUE										GENMASK(7, 0)			 // JPEG Codec Y Pixel Size, high bits
#define	S1D13732_JPEG_CODEC_V_PIX_SIZE_0_VALUE_SHIFT								0

/* Vertical Pixel Size 1 */
#define	S1D13732_JPEG_CODEC_V_PIX_SIZE_1											0x1010
#define	S1D13732_JPEG_CODEC_V_PIX_SIZE_1_VALUE										GENMASK(7, 0)			 // JPEG Codec Y Pixel Size, low bits
#define	S1D13732_JPEG_CODEC_V_PIX_SIZE_1_VALUE_SHIFT								0

/* Horizontal Pixel Size 0 */
#define	S1D13732_JPEG_CODEC_H_PIX_SIZE_0											0x1012
#define	S1D13732_JPEG_CODEC_H_PIX_SIZE_0_VALUE										GENMASK(7, 0)			 // JPEG Codec X Pixel Size, high bits
#define	S1D13732_JPEG_CODEC_H_PIX_SIZE_0_VALUE_SHIFT								0

/* Horizontal Pixel Size 1 */
#define	S1D13732_JPEG_CODEC_H_PIX_SIZE_1											0x1014
#define	S1D13732_JPEG_CODEC_H_PIX_SIZE_1_VALUE										GENMASK(7, 0)			 // JPEG Codec X Pixel Size, low bits
#define	S1D13732_JPEG_CODEC_H_PIX_SIZE_1_VALUE_SHIFT								0

/* RST Marker Operation Setting */
#define	S1D13732_JPEG_CODEC_RST_MARKER_OP											0x101C
#define	S1D13732_JPEG_CODEC_RST_MARKER_OP_VALUE										GENMASK(1, 0)			 // JPEG Codec RST Marker
#define	S1D13732_JPEG_CODEC_RST_MARKER_OP_VALUE_SHIFT								0
#define	S1D13732_JPEG_CODEC_RST_MARKER_OP_VALUE_OFF									0x0
#define	S1D13732_JPEG_CODEC_RST_MARKER_OP_VALUE_ERROR_DETECT						0x1
#define	S1D13732_JPEG_CODEC_RST_MARKER_OP_VALUE_DATA_REVISE							0x2

/* RST Marker Operation Status */
#define	S1D13732_JPEG_CODEC_RST_MARKER_STATUS										0x101E
#define	S1D13732_JPEG_CODEC_RST_MARKER_STATUS_ERROR_STATUS							GENMASK(6, 3)			 // JPEG Codec Error Status (read only)
#define	S1D13732_JPEG_CODEC_RST_MARKER_STATUS_ERROR_STATUS_SHIFT					3
#define	S1D13732_JPEG_CODEC_RST_MARKER_STATUS_ERROR_STATUS_NO_ERROR					0x0
#define	S1D13732_JPEG_CODEC_RST_MARKER_STATUS_ERROR_STATUS_RESTART_INTERVAL_ERROR	0x58
#define	S1D13732_JPEG_CODEC_RST_MARKER_STATUS_ERROR_STATUS_IMAGE_SIZE_ERROR			0x60
#define	S1D13732_JPEG_CODEC_RST_MARKER_STATUS_REVISE_CODE							BIT(7)					 // JPEG Codec Revise Code: 0 = Not done, 1 = Done (read only)

/* Insertion Marker Data */
#define	S1D13732_JPEG_CODEC_INSERT_MARKER(n)										(0x1020 + ((n) * 0x2))
#define	S1D13732_JPEG_CODEC_INSERT_MARKER_VALUE										GENMASK(7, 0)			 // JPEG Codec Insert Marker Code Type
#define	S1D13732_JPEG_CODEC_INSERT_MARKER_VALUE_SHIFT								0

/* Quantization Table 0 */
#define	S1D13732_JPEG_QUANT_TABLE_0(n)												(0x1200 + ((n) * 0x2))
#define	S1D13732_JPEG_QUANT_TABLE_0_VALUE											GENMASK(7, 0)			 // JPEG Codec Quantization Table No.0 (write only)
#define	S1D13732_JPEG_QUANT_TABLE_0_VALUE_SHIFT										0

/* Quantization Table 1 */
#define	S1D13732_JPEG_QUANT_TABLE_1(n)												(0x1280 + ((n) * 0x2))
#define	S1D13732_JPEG_QUANT_TABLE_1_VALUE											GENMASK(7, 0)			 // JPEG Codec Quantization Table No.1 (write only)
#define	S1D13732_JPEG_QUANT_TABLE_1_VALUE_SHIFT										0

/* DC Huffman Table 0: number of codes of each length, 1 to 16 bits */
#define	S1D13732_JPEG_DC_HUFFMAN_0_COUNTS(n)										(0x1400 + ((n) * 0x2))
#define	S1D13732_JPEG_DC_HUFFMAN_0_COUNTS_VALUE										GENMASK(7, 0)			 // Number of codes (write only)
#define	S1D13732_JPEG_DC_HUFFMAN_0_COUNTS_VALUE_SHIFT								0

/* DC Huffman Table 0: symbols in the order of their codes */
#define	S1D13732_JPEG_DC_HUFFMAN_0_VALUES(n)										(0x1420 + ((n) * 0x2))
#define	S1D13732_JPEG_DC_HUFFMAN_0_VALUES_VALUE										GENMASK(7, 0)			 // Symbol (write only)
#define	S1D13732_JPEG_DC_HUFFMAN_0_VALUES_VALUE_SHIFT								0

/* AC Huffman Table 0: number of codes of each length, 1 to 16 bits */
#define	S1D13732_JPEG_AC_HUFFMAN_0_COUNTS(n)										(0x1440 + ((n) * 0x2))
#define	S1D13732_JPEG_AC_HUFFMAN_0_COUNTS_VALUE										GENMASK(7, 0)			 // Number of codes (write only)
#define	S1D13732_JPEG_AC_HUFFMAN_0_COUNTS_VALUE_SHIFT								0

/* AC Huffman Table 0: symbols in the order of their codes */
#define	S1D13732_JPEG_AC_HUFFMAN_0_VALUES(n)										(0x1460 + ((n) * 0x2))
#define	S1D13732_JPEG_AC_HUFFMAN_0_VALUES_VALUE										GENMASK(7, 0)			 // Symbol (write only)
#define	S1D13732_JPEG_AC_HUFFMAN_0_VALUES_VALUE_SHIFT								0

/* DC Huffman Table 1: number of codes of each length, 1 to 16 bits */
#define	S1D13732_JPEG_DC_HUFFMAN_1_COUNTS(n)										(0x1600 + ((n) * 0x2))
#define	S1D13732_JPEG_DC_HUFFMAN_1_COUNTS_VALUE										GENMASK(7, 0)			 // Number of codes (write only)
#define	S1D13732_JPEG_DC_HUFFMAN_1_COUNTS_VALUE_SHIFT								0

/* DC Huffman Table 1: symbols in the order of their codes */
#define	S1D13732_JPEG_DC_HUFFMAN_1_VALUES(n)										(0x1620 + ((n) * 0x2))
#define	S1D13732_JPEG_DC_HUFFMAN_1_VALUES_VALUE										GENMASK(7, 0)			 // Symbol (write only)
#define	S1D13732_JPEG_DC_HUFFMAN_1_VALUES_VALUE_SHIFT								0

/* AC Huffman Table 1: number of codes of each length, 1 to 16 bits */
#define	S1D13732_JPEG_AC_HUFFMAN_1_COUNTS(n)										(0x1640 + ((n) * 0x2))
#define	S1D13732_JPEG_AC_HUFFMAN_1_COUNTS_VALUE										GENMASK(7, 0)			 // Number of codes (write only)
#define	S1D13732_JPEG_AC_HUFFMAN_1_COUNTS_VALUE_SHIFT								0

/* AC Huffman Table 1: symbols in the order of their codes */
#define	S1D13732_JPEG_AC_HUFFMAN_1_VALUES(n)										(0x1660 + ((n) * 0x2))
#define	S1D13732_JPEG_AC_HUFFMAN_1_VALUES_VALUE										GENMASK(7, 0)			 // Symbol (write only)
#define	S1D13732_JPEG_AC_HUFFMAN_1_VALUES_VALUE_SHIFT								0

/* MPEG-4 assist register; function unknown, the firmware writes 0 */
#define	S1D13732_MPEG4_2000															0x2000
#define	S1D13732_MPEG4_2000_UNK0													GENMASK(13, 0)			 // Function unknown
#define	S1D13732_MPEG4_2000_UNK0_SHIFT												0
#define	S1D13732_MPEG4_2000_UNK15													BIT(15)					 // Function unknown

/* MPEG-4 assist register; function unknown, the firmware writes 10h */
#define	S1D13732_MPEG4_2002															0x2002
#define	S1D13732_MPEG4_2002_UNK0													GENMASK(10, 0)			 // Function unknown
#define	S1D13732_MPEG4_2002_UNK0_SHIFT												0
#define	S1D13732_MPEG4_2002_UNK12													GENMASK(13, 12)			 // Function unknown
#define	S1D13732_MPEG4_2002_UNK12_SHIFT												12
#define	S1D13732_MPEG4_2002_UNK15													BIT(15)					 // Function unknown

/* MPEG-4 assist register; function unknown; the register holds written values */
#define	S1D13732_MPEG4_2022															0x2022
#define	S1D13732_MPEG4_2022_UNK0													GENMASK(5, 0)			 // Function unknown
#define	S1D13732_MPEG4_2022_UNK0_SHIFT												0

/* MPEG-4 assist register; function unknown, read only */
#define	S1D13732_MPEG4_2028															0x2028

/* MPEG-4 assist register; function unknown, the firmware writes 280h */
#define	S1D13732_MPEG4_2030															0x2030
#define	S1D13732_MPEG4_2030_UNK0													GENMASK(14, 0)			 // Function unknown
#define	S1D13732_MPEG4_2030_UNK0_SHIFT												0

/* MPEG-4 assist register; function unknown; the register holds written values */
#define	S1D13732_MPEG4_2038															0x2038
#define	S1D13732_MPEG4_2038_UNK0													GENMASK(14, 0)			 // Function unknown
#define	S1D13732_MPEG4_2038_UNK0_SHIFT												0

/* MPEG-4 assist register; function unknown, the firmware writes 304h */
#define	S1D13732_MPEG4_2050															0x2050
#define	S1D13732_MPEG4_2050_UNK4													GENMASK(11, 4)			 // Function unknown
#define	S1D13732_MPEG4_2050_UNK4_SHIFT												4
#define	S1D13732_MPEG4_2050_UNK15													BIT(15)					 // Function unknown

/* MPEG-4 assist register; function unknown, the firmware writes 0 */
#define	S1D13732_MPEG4_2060															0x2060
#define	S1D13732_MPEG4_2060_UNK0													BIT(0)					 // Function unknown
#define	S1D13732_MPEG4_2060_UNK2													GENMASK(10, 2)			 // Function unknown
#define	S1D13732_MPEG4_2060_UNK2_SHIFT												2
#define	S1D13732_MPEG4_2060_UNK14													GENMASK(15, 14)			 // Function unknown
#define	S1D13732_MPEG4_2060_UNK14_SHIFT												14

/* MPEG-4 assist register; function unknown; the register holds written values */
#define	S1D13732_MPEG4_2062															0x2062
#define	S1D13732_MPEG4_2062_UNK0													GENMASK(14, 0)			 // Function unknown
#define	S1D13732_MPEG4_2062_UNK0_SHIFT												0

/* MPEG-4 assist register; function unknown; the register holds written values */
#define	S1D13732_MPEG4_2064															0x2064
#define	S1D13732_MPEG4_2064_UNK0													GENMASK(14, 0)			 // Function unknown
#define	S1D13732_MPEG4_2064_UNK0_SHIFT												0

/* MPEG-4 assist register; function unknown; the register holds written values */
#define	S1D13732_MPEG4_2066															0x2066
#define	S1D13732_MPEG4_2066_UNK0													GENMASK(14, 0)			 // Function unknown
#define	S1D13732_MPEG4_2066_UNK0_SHIFT												0

/* MPEG-4 assist register; function unknown; the register holds written values */
#define	S1D13732_MPEG4_2068															0x2068
#define	S1D13732_MPEG4_2068_UNK0													GENMASK(4, 0)			 // Function unknown
#define	S1D13732_MPEG4_2068_UNK0_SHIFT												0
#define	S1D13732_MPEG4_2068_UNK8													GENMASK(12, 8)			 // Function unknown
#define	S1D13732_MPEG4_2068_UNK8_SHIFT												8

/* MPEG-4 assist register; function unknown; the register holds written values */
#define	S1D13732_MPEG4_206A															0x206A
#define	S1D13732_MPEG4_206A_UNK0													GENMASK(5, 0)			 // Function unknown
#define	S1D13732_MPEG4_206A_UNK0_SHIFT												0
#define	S1D13732_MPEG4_206A_UNK8													GENMASK(13, 8)			 // Function unknown
#define	S1D13732_MPEG4_206A_UNK8_SHIFT												8

/* MPEG-4 assist register; function unknown; the register holds written values */
#define	S1D13732_MPEG4_2070															0x2070

/* MPEG-4 assist register; function unknown; the register holds written values */
#define	S1D13732_MPEG4_2080															0x2080

/* MPEG-4 assist register; function unknown, the firmware writes 0 */
#define	S1D13732_MPEG4_2088															0x2088
#define	S1D13732_MPEG4_2088_UNK0													GENMASK(7, 0)			 // Function unknown
#define	S1D13732_MPEG4_2088_UNK0_SHIFT												0
#define	S1D13732_MPEG4_2088_UNK15													BIT(15)					 // Function unknown

/* MPEG-4 assist register; function unknown; the register holds written values */
#define	S1D13732_MPEG4_208A															0x208A
#define	S1D13732_MPEG4_208A_UNK8													GENMASK(9, 8)			 // Function unknown
#define	S1D13732_MPEG4_208A_UNK8_SHIFT												8

/* MPEG-4 assist register; function unknown; the register holds written values */
#define	S1D13732_MPEG4_2090															0x2090
#define	S1D13732_MPEG4_2090_UNK0													GENMASK(2, 0)			 // Function unknown
#define	S1D13732_MPEG4_2090_UNK0_SHIFT												0
#define	S1D13732_MPEG4_2090_UNK4													BIT(4)					 // Function unknown
#define	S1D13732_MPEG4_2090_UNK12													GENMASK(15, 12)			 // Function unknown
#define	S1D13732_MPEG4_2090_UNK12_SHIFT												12

/* MPEG-4 assist register; function unknown; the register holds written values */
#define	S1D13732_MPEG4_2092															0x2092

/* MPEG-4 assist register; function unknown; the register holds written values */
#define	S1D13732_MPEG4_2100															0x2100
#define	S1D13732_MPEG4_2100_UNK0													GENMASK(2, 0)			 // Function unknown
#define	S1D13732_MPEG4_2100_UNK0_SHIFT												0

/* MPEG-4 assist register; function unknown; the register holds written values */
#define	S1D13732_MPEG4_2102															0x2102
#define	S1D13732_MPEG4_2102_UNK0													BIT(0)					 // Function unknown

/* MPEG-4 assist register; function unknown, read only */
#define	S1D13732_MPEG4_2106															0x2106

/* MPEG-4 assist register; function unknown, the firmware writes F3Fh */
#define	S1D13732_MPEG4_210A															0x210A
#define	S1D13732_MPEG4_210A_UNK0													GENMASK(5, 0)			 // Function unknown
#define	S1D13732_MPEG4_210A_UNK0_SHIFT												0
#define	S1D13732_MPEG4_210A_UNK8													GENMASK(11, 8)			 // Function unknown
#define	S1D13732_MPEG4_210A_UNK8_SHIFT												8

/* MPEG-4 assist register; function unknown; the register holds written values */
#define	S1D13732_MPEG4_210C															0x210C
#define	S1D13732_MPEG4_210C_UNK2													GENMASK(15, 2)			 // Function unknown
#define	S1D13732_MPEG4_210C_UNK2_SHIFT												2

/* MPEG-4 assist register; function unknown; the register holds written values */
#define	S1D13732_MPEG4_210E															0x210E
#define	S1D13732_MPEG4_210E_UNK0													GENMASK(1, 0)			 // Function unknown
#define	S1D13732_MPEG4_210E_UNK0_SHIFT												0

/* MPEG-4 assist register; function unknown; the register holds written values */
#define	S1D13732_MPEG4_2110															0x2110
#define	S1D13732_MPEG4_2110_UNK2													GENMASK(15, 2)			 // Function unknown
#define	S1D13732_MPEG4_2110_UNK2_SHIFT												2

/* MPEG-4 assist register; function unknown; the register holds written values */
#define	S1D13732_MPEG4_2112															0x2112
#define	S1D13732_MPEG4_2112_UNK0													GENMASK(2, 0)			 // Function unknown
#define	S1D13732_MPEG4_2112_UNK0_SHIFT												0

/* MPEG-4 assist register; function unknown; the register holds written values */
#define	S1D13732_MPEG4_2114															0x2114
#define	S1D13732_MPEG4_2114_UNK2													GENMASK(15, 2)			 // Function unknown
#define	S1D13732_MPEG4_2114_UNK2_SHIFT												2

/* MPEG-4 assist register; function unknown; the register holds written values */
#define	S1D13732_MPEG4_2116															0x2116
#define	S1D13732_MPEG4_2116_UNK0													GENMASK(1, 0)			 // Function unknown
#define	S1D13732_MPEG4_2116_UNK0_SHIFT												0

/* SD Memory Card Configuration 0 */
#define	S1D13732_SD_CFG_0															0x6000
#define	S1D13732_SD_CFG_0_IF_EN														BIT(0)					 // SD Memory Card Interface Enable
#define	S1D13732_SD_CFG_0_UNK1														GENMASK(2, 1)			 // Function unknown
#define	S1D13732_SD_CFG_0_UNK1_SHIFT												1
#define	S1D13732_SD_CFG_0_SW_RESET													BIT(3)					 // SD Memory Card Software Reset (write only)
#define	S1D13732_SD_CFG_0_UNK8														BIT(8)					 // Function unknown

/* SD Memory Card Configuration 1; not in the S1D13719 specification, the firmware writes E2h before it powers the card and FEh after it cuts the supply */
#define	S1D13732_SD_CFG_1															0x6002
#define	S1D13732_SD_CFG_1_UNK0														GENMASK(7, 0)			 // Function unknown
#define	S1D13732_SD_CFG_1_UNK0_SHIFT												0

/* SD Memory Card Configuration 2 */
#define	S1D13732_SD_CFG_2															0x6004
#define	S1D13732_SD_CFG_2_SDCD_STATUS												BIT(0)					 // SDCD# Status: 0 = Card inserted (read only)
#define	S1D13732_SD_CFG_2_SDWP_STATUS												BIT(1)					 // SDWP Status (read only)
#define	S1D13732_SD_CFG_2_SDCLK_STATUS												BIT(2)					 // SDCLK Status
#define	S1D13732_SD_CFG_2_SDCMD_STATUS												BIT(3)					 // SDCMD Status
#define	S1D13732_SD_CFG_2_SDDAT0_STATUS												BIT(4)					 // SDDAT0 Status
#define	S1D13732_SD_CFG_2_SDDAT1_STATUS												BIT(5)					 // SDDAT1 Status
#define	S1D13732_SD_CFG_2_SDDAT2_STATUS												BIT(6)					 // SDDAT2 Status
#define	S1D13732_SD_CFG_2_SDDAT3_STATUS												BIT(7)					 // SDDAT3 Status

/* SD Memory Card Interrupt Flag */
#define	S1D13732_SD_INT_FLAG														0x6008
#define	S1D13732_SD_INT_FLAG_SYNC_RESET_INT_FLAG									BIT(0)					 // Synchronous Reset Interrupt Flag: 0 = Not occurred, 1 = Occurred (read only)
#define	S1D13732_SD_INT_FLAG_SEND_8_CLK_INT_FLAG									BIT(1)					 // Send 8 Clock Interrupt Flag: 0 = Not occurred, 1 = Occurred (read only)
#define	S1D13732_SD_INT_FLAG_SEND_DATA_INT_FLAG										BIT(2)					 // Send Data Interrupt Flag: 0 = Not occurred, 1 = Occurred (read only)
#define	S1D13732_SD_INT_FLAG_RECEIVE_DATA_INT_FLAG									BIT(3)					 // Receive Data Interrupt Flag: 0 = Not occurred, 1 = Occurred (read only)
#define	S1D13732_SD_INT_FLAG_WAIT_BUSY_INT_FLAG										BIT(4)					 // Wait Busy Interrupt Flag: 0 = Not occurred, 1 = Occurred (read only)
#define	S1D13732_SD_INT_FLAG_RECEIVE_RESP_INT_FLAG									BIT(5)					 // Receive Response Interrupt Flag: 0 = Not occurred, 1 = Occurred (read only)
#define	S1D13732_SD_INT_FLAG_SEND_CMD_INT_FLAG										BIT(6)					 // Send Command Interrupt Flag: 0 = Not occurred, 1 = Occurred (read only)
#define	S1D13732_SD_INT_FLAG_SDCLK_CHANGE_INT_FLAG									BIT(7)					 // SDCLK Change Interrupt Flag: 0 = Not occurred, 1 = Occurred (read only)
#define	S1D13732_SD_INT_FLAG_DETECT_INT_FLAG										BIT(8)					 // SD Card Detect Interrupt Flag: 0 = Not occurred, 1 = Occurred (read only)
#define	S1D13732_SD_INT_FLAG_SDCD_RAW_STATUS										BIT(9)					 // SDCD# Raw Status: 0 = Low input, 1 = High input (read only)

/* SD Memory Card Interrupt Enable */
#define	S1D13732_SD_INT_EN															0x600A
#define	S1D13732_SD_INT_EN_SYNC_RESET_INT_EN										BIT(0)					 // Synchronous Reset Interrupt Enable
#define	S1D13732_SD_INT_EN_SEND_8_CLK_INT_EN										BIT(1)					 // Send 8 Clock Interrupt Enable
#define	S1D13732_SD_INT_EN_SEND_DATA_INT_EN											BIT(2)					 // Send Data Interrupt Enable
#define	S1D13732_SD_INT_EN_RECEIVE_DATA_INT_EN										BIT(3)					 // Receive Data Interrupt Enable
#define	S1D13732_SD_INT_EN_WAIT_BUSY_INT_EN											BIT(4)					 // Wait Busy Interrupt Enable
#define	S1D13732_SD_INT_EN_RECEIVE_RESP_INT_EN										BIT(5)					 // Receive Response Interrupt Enable
#define	S1D13732_SD_INT_EN_SEND_CMD_INT_EN											BIT(6)					 // Send Command Interrupt Enable
#define	S1D13732_SD_INT_EN_SDCLK_CHANGE_INT_EN										BIT(7)					 // SDCLK Change Interrupt Enable
#define	S1D13732_SD_INT_EN_DETECT_INT_EN											BIT(8)					 // SD Card Detect Interrupt Enable

/* SD Memory Card Interrupt Clear */
#define	S1D13732_SD_INT_CLEAR														0x600C
#define	S1D13732_SD_INT_CLEAR_SYNC_RESET_INT_CLEAR									BIT(0)					 // Synchronous Reset Interrupt Clear (write only)
#define	S1D13732_SD_INT_CLEAR_SEND_8_CLK_INT_CLEAR									BIT(1)					 // Send 8 Clock Interrupt Clear (write only)
#define	S1D13732_SD_INT_CLEAR_SEND_DATA_INT_CLEAR									BIT(2)					 // Send Data Interrupt Clear (write only)
#define	S1D13732_SD_INT_CLEAR_RECEIVE_DATA_INT_CLEAR								BIT(3)					 // Receive Data Interrupt Clear (write only)
#define	S1D13732_SD_INT_CLEAR_WAIT_BUSY_INT_CLEAR									BIT(4)					 // Wait Busy Interrupt Clear (write only)
#define	S1D13732_SD_INT_CLEAR_RECEIVE_RESP_INT_CLEAR								BIT(5)					 // Receive Response Interrupt Clear (write only)
#define	S1D13732_SD_INT_CLEAR_SEND_CMD_INT_CLEAR									BIT(6)					 // Send Command Interrupt Clear (write only)
#define	S1D13732_SD_INT_CLEAR_SDCLK_CHANGE_INT_CLEAR								BIT(7)					 // SDCLK Change Interrupt Clear (write only)
#define	S1D13732_SD_INT_CLEAR_DETECT_INT_CLEAR										BIT(8)					 // SD Card Detect Interrupt Clear (write only)

/* SD Memory Card Control 0 */
#define	S1D13732_SD_CTRL_0															0x6100
#define	S1D13732_SD_CTRL_0_INT_FLAG													BIT(0)					 // SD Card Interrupt Flag: 0 = Interrupt has not occurred, 1 = Interrupt has occurred
#define	S1D13732_SD_CTRL_0_INT_EN													BIT(1)					 // SD Card Interrupt Enable
#define	S1D13732_SD_CTRL_0_SDCLK_DIVIDE												GENMASK(7, 4)			 // SDCLK Divide Select, the ratios are measured; 0 hangs the controller
#define	S1D13732_SD_CTRL_0_SDCLK_DIVIDE_SHIFT										4
#define	S1D13732_SD_CTRL_0_SDCLK_DIVIDE_DIV2										0x10
#define	S1D13732_SD_CTRL_0_SDCLK_DIVIDE_DIV3										0x20
#define	S1D13732_SD_CTRL_0_SDCLK_DIVIDE_DIV4										0x30
#define	S1D13732_SD_CTRL_0_SDCLK_DIVIDE_DIV61										0x40
#define	S1D13732_SD_CTRL_0_SDCLK_DIVIDE_DIV62										0x50
#define	S1D13732_SD_CTRL_0_SDCLK_DIVIDE_DIV63										0x60
#define	S1D13732_SD_CTRL_0_SDCLK_DIVIDE_DIV64										0x70
#define	S1D13732_SD_CTRL_0_SDCLK_DIVIDE_DIV129										0x80
#define	S1D13732_SD_CTRL_0_SDCLK_DIVIDE_DIV130										0x90
#define	S1D13732_SD_CTRL_0_SDCLK_DIVIDE_DIV131										0xA0
#define	S1D13732_SD_CTRL_0_SDCLK_DIVIDE_DIV132										0xB0
#define	S1D13732_SD_CTRL_0_SDCLK_DIVIDE_DIV253										0xC0
#define	S1D13732_SD_CTRL_0_SDCLK_DIVIDE_DIV254										0xD0
#define	S1D13732_SD_CTRL_0_SDCLK_DIVIDE_DIV255										0xE0
#define	S1D13732_SD_CTRL_0_SDCLK_DIVIDE_DIV256										0xF0

/* SD Memory Card Control 1 */
#define	S1D13732_SD_CTRL_1															0x6102
#define	S1D13732_SD_CTRL_1_DATA_BUS_WIDTH											BIT(0)					 // Data Bus Width: 0 = 4, 1 = 1 bit
#define	S1D13732_SD_CTRL_1_MULTI_BLOCK_EN											BIT(1)					 // Multi Block Enable
#define	S1D13732_SD_CTRL_1_RESP_DATA_LENGTH											BIT(2)					 // Response Data Length: 0 = Response length 48, 1 = Response length 136
#define	S1D13732_SD_CTRL_1_SDGPO_INVERTED_DATA										BIT(6)					 // SDGPO Inverted Data: 0 = SDGPO forced high, 1 = SDGPO forced low; the output switches the card supply
#define	S1D13732_SD_CTRL_1_SDWP_STATUS												BIT(7)					 // SDWP Status (read only)

/* SD Memory Card Function */
#define	S1D13732_SD_FUNC															0x6104
#define	S1D13732_SD_FUNC_SYNC_RESET_START											BIT(0)					 // Synchronous Reset Start
#define	S1D13732_SD_FUNC_SEND_8_CLK_START											BIT(1)					 // Send 8 Clock Start
#define	S1D13732_SD_FUNC_SEND_DATA_START											BIT(2)					 // Send Data Start
#define	S1D13732_SD_FUNC_RECEIVE_DATA_START											BIT(3)					 // Receive Data Start
#define	S1D13732_SD_FUNC_WAIT_BUSY_START											BIT(4)					 // Wait Busy Start
#define	S1D13732_SD_FUNC_RECEIVE_RESP_START											BIT(5)					 // Receive Response Start
#define	S1D13732_SD_FUNC_SEND_CMD_START												BIT(6)					 // Send Command Start
#define	S1D13732_SD_FUNC_SDCLK_CHANGE_START											BIT(7)					 // SDCLK Change Start

/* SD Memory Card Status */
#define	S1D13732_SD_STATUS															0x6106
#define	S1D13732_SD_STATUS_TIME_OVER_ERROR											BIT(0)					 // Time Over Error (read only)
#define	S1D13732_SD_STATUS_RESP_CRC_ERROR											BIT(1)					 // Response CRC Error (read only)
#define	S1D13732_SD_STATUS_RESP_OVER_ERROR											BIT(2)					 // Response Over Error (read only)
#define	S1D13732_SD_STATUS_DATA_CRC_ERROR											BIT(3)					 // Data CRC Error (read only)
#define	S1D13732_SD_STATUS_DATA_READABLE											BIT(4)					 // Data Readable (read only)
#define	S1D13732_SD_STATUS_DATA_WRITABLE											BIT(5)					 // Data Writable (read only)
#define	S1D13732_SD_STATUS_SDCD_STATUS												BIT(6)					 // SDCD# Status (sampled) (read only)

/* SD Memory Card Data Length 0 */
#define	S1D13732_SD_DATA_LENGTH_0													0x6108
#define	S1D13732_SD_DATA_LENGTH_0_VALUE												GENMASK(1, 0)			 // SD Memory Card Data Length, high bits
#define	S1D13732_SD_DATA_LENGTH_0_VALUE_SHIFT										0
#define	S1D13732_SD_DATA_LENGTH_0_UNK2												GENMASK(7, 2)			 // Function unknown
#define	S1D13732_SD_DATA_LENGTH_0_UNK2_SHIFT										2

/* SD Memory Card Data Length 1 */
#define	S1D13732_SD_DATA_LENGTH_1													0x610A
#define	S1D13732_SD_DATA_LENGTH_1_VALUE												GENMASK(7, 0)			 // SD Memory Card Data Length, low bits
#define	S1D13732_SD_DATA_LENGTH_1_VALUE_SHIFT										0

/* SD Memory Card Command */
#define	S1D13732_SD_CMD																0x610C
#define	S1D13732_SD_CMD_VALUE														GENMASK(5, 0)			 // SD Memory Card Command
#define	S1D13732_SD_CMD_VALUE_SHIFT													0
#define	S1D13732_SD_CMD_UNK6														GENMASK(7, 6)			 // Function unknown
#define	S1D13732_SD_CMD_UNK6_SHIFT													6

/* SD Memory Card Timer */
#define	S1D13732_SD_TIMER															0x610E
#define	S1D13732_SD_TIMER_VALUE														GENMASK(7, 0)			 // Data timeout in units of 32768 SDCLK periods, 0 = 256 units
#define	S1D13732_SD_TIMER_VALUE_SHIFT												0

/* SD Memory Card Parameter 0 */
#define	S1D13732_SD_PARAM_0															0x6110
#define	S1D13732_SD_PARAM_0_VALUE													GENMASK(7, 0)			 // SD Memory Card Parameter 0
#define	S1D13732_SD_PARAM_0_VALUE_SHIFT												0

/* SD Memory Card Parameter 1 */
#define	S1D13732_SD_PARAM_1															0x6112
#define	S1D13732_SD_PARAM_1_VALUE													GENMASK(7, 0)			 // SD Memory Card Parameter 1
#define	S1D13732_SD_PARAM_1_VALUE_SHIFT												0

/* SD Memory Card Parameter 2 */
#define	S1D13732_SD_PARAM_2															0x6114
#define	S1D13732_SD_PARAM_2_VALUE													GENMASK(7, 0)			 // SD Memory Card Parameter 2
#define	S1D13732_SD_PARAM_2_VALUE_SHIFT												0

/* SD Memory Card Parameter 3 */
#define	S1D13732_SD_PARAM_3															0x6116
#define	S1D13732_SD_PARAM_3_VALUE													GENMASK(7, 0)			 // SD Memory Card Parameter 3
#define	S1D13732_SD_PARAM_3_VALUE_SHIFT												0

/* SD Memory Card Data */
#define	S1D13732_SD_DATA(n)															(0x6118 + ((n) * 0x2))
#define	S1D13732_SD_DATA_VALUE														GENMASK(7, 0)			 // SD Memory Card Read Write Data
#define	S1D13732_SD_DATA_VALUE_SHIFT												0

/* SD Memory Card Response; a 48-bit response takes the last six registers, the first byte is the start of the response (read only) */
#define	S1D13732_SD_RESP(n)															(0x6120 + ((n) * 0x2))
#define	S1D13732_SD_RESP_VALUE														GENMASK(7, 0)			 // Response byte
#define	S1D13732_SD_RESP_VALUE_SHIFT												0

/* BitBLT Control 0 */
#define	S1D13732_BITBLT_CTRL_0														0x8000
#define	S1D13732_BITBLT_CTRL_0_EN													BIT(0)					 // BitBLT Enable (write only)
#define	S1D13732_BITBLT_CTRL_0_RESET												BIT(7)					 // BitBLT Reset (write only)

/* BitBLT Control 1 */
#define	S1D13732_BITBLT_CTRL_1														0x8002
#define	S1D13732_BITBLT_CTRL_1_SRC_LINEAR											BIT(0)					 // BitBLT Source Linear: 0 = Rectangular, 1 = Linear
#define	S1D13732_BITBLT_CTRL_1_DST_LINEAR											BIT(1)					 // BitBLT Destination Linear: 0 = Rectangular, 1 = Linear
#define	S1D13732_BITBLT_CTRL_1_COLOR_FORMAT											BIT(2)					 // BitBLT Color Format: 0 = 8, 1 = 16
#define	S1D13732_BITBLT_CTRL_1_MEM_PRIORITY											BIT(8)					 // Named in the S1D13719 register database, not in its specification
#define	S1D13732_BITBLT_CTRL_1_MEM_ACCESS_CTRL										GENMASK(11, 9)			 // Named in the S1D13719 register database, not in its specification
#define	S1D13732_BITBLT_CTRL_1_MEM_ACCESS_CTRL_SHIFT								9
#define	S1D13732_BITBLT_CTRL_1_UNK12												GENMASK(15, 12)			 // Function unknown
#define	S1D13732_BITBLT_CTRL_1_UNK12_SHIFT											12

/* BitBLT Status 0 */
#define	S1D13732_BITBLT_STATUS_0													0x8004
#define	S1D13732_BITBLT_STATUS_0_BUSY_STATUS										BIT(0)					 // BitBLT Busy Status: 0 = Not busy, 1 = Busy (read only)
#define	S1D13732_BITBLT_STATUS_0_FIFO_FULL_STATUS									BIT(4)					 // BitBLT FIFO Full Status: 0 = Not full, 1 = Full (read only)
#define	S1D13732_BITBLT_STATUS_0_FIFO_HALF_FULL_STATUS								BIT(5)					 // BitBLT FIFO Half Full Status: 0 = Less than half, 1 = Half full or more (read only)
#define	S1D13732_BITBLT_STATUS_0_FIFO_NOT_EMPTY_STATUS								BIT(6)					 // BitBLT FIFO Not Empty Status: 0 = Empty, 1 = Data exists (read only)

/* BitBLT Status 1 */
#define	S1D13732_BITBLT_STATUS_1													0x8006
#define	S1D13732_BITBLT_STATUS_1_FIFO_FREE											GENMASK(4, 0)			 // Free entries of the BitBLT FIFO (read only)
#define	S1D13732_BITBLT_STATUS_1_FIFO_FREE_SHIFT									0

/* BitBLT Command 0 */
#define	S1D13732_BITBLT_CMD_0														0x8008
#define	S1D13732_BITBLT_CMD_0_VALUE													GENMASK(3, 0)			 // BitBLT Operation Code
#define	S1D13732_BITBLT_CMD_0_VALUE_SHIFT											0
#define	S1D13732_BITBLT_CMD_0_VALUE_READ											0x1
#define	S1D13732_BITBLT_CMD_0_VALUE_MOVE_POSITIVE									0x2
#define	S1D13732_BITBLT_CMD_0_VALUE_MOVE_NEGATIVE									0x3
#define	S1D13732_BITBLT_CMD_0_VALUE_TRANSP_MOVE										0x5
#define	S1D13732_BITBLT_CMD_0_VALUE_PATTERN_FILL									0x6
#define	S1D13732_BITBLT_CMD_0_VALUE_TRANSP_PATTERN_FILL								0x7
#define	S1D13732_BITBLT_CMD_0_VALUE_MOVE_COLOR_EXPAND								0xA
#define	S1D13732_BITBLT_CMD_0_VALUE_TRANSP_MOVE_COLOR_EXPAND						0xB
#define	S1D13732_BITBLT_CMD_0_VALUE_SOLID_FILL										0xC

/* BitBLT Command 1 */
#define	S1D13732_BITBLT_CMD_1														0x800A
#define	S1D13732_BITBLT_CMD_1_VALUE													GENMASK(3, 0)			 // BitBLT Raster Operation Code; color expansion ignores it and starts at bit 7, unlike the S1D13719
#define	S1D13732_BITBLT_CMD_1_VALUE_SHIFT											0

/* BitBLT Source Start Address, low bits */
#define	S1D13732_BITBLT_SRC_START_ADDR_0											0x800C

/* BitBLT Source Start Address, high bits */
#define	S1D13732_BITBLT_SRC_START_ADDR_1											0x800E
#define	S1D13732_BITBLT_SRC_START_ADDR_1_VALUE										GENMASK(4, 0)			 // BitBLT Source Start Address, high bits
#define	S1D13732_BITBLT_SRC_START_ADDR_1_VALUE_SHIFT								0

/* BitBLT Destination Start Address, low bits */
#define	S1D13732_BITBLT_DST_START_ADDR_0											0x8010

/* BitBLT Destination Start Address, high bits */
#define	S1D13732_BITBLT_DST_START_ADDR_1											0x8012
#define	S1D13732_BITBLT_DST_START_ADDR_1_VALUE										GENMASK(4, 0)			 // BitBLT Destination Start Address, high bits
#define	S1D13732_BITBLT_DST_START_ADDR_1_VALUE_SHIFT								0

/* BitBLT Memory Address Offset */
#define	S1D13732_BITBLT_MEM_ADDR_OFFSET												0x8014
#define	S1D13732_BITBLT_MEM_ADDR_OFFSET_VALUE										GENMASK(10, 0)			 // BitBLT Memory Address Offset
#define	S1D13732_BITBLT_MEM_ADDR_OFFSET_VALUE_SHIFT									0

/* BitBLT Width */
#define	S1D13732_BITBLT_WIDTH														0x8018
#define	S1D13732_BITBLT_WIDTH_VALUE													GENMASK(9, 0)			 // BitBLT Width
#define	S1D13732_BITBLT_WIDTH_VALUE_SHIFT											0

/* BitBLT Height */
#define	S1D13732_BITBLT_HEIGHT														0x801C
#define	S1D13732_BITBLT_HEIGHT_VALUE												GENMASK(9, 0)			 // BitBLT Height
#define	S1D13732_BITBLT_HEIGHT_VALUE_SHIFT											0

/* BitBLT Background Color */
#define	S1D13732_BITBLT_BG_COLOR													0x8020

/* BitBLT Foreground Color */
#define	S1D13732_BITBLT_FG_COLOR													0x8024

/* BitBLT Interrupt Status */
#define	S1D13732_BITBLT_INT_STATUS													0x8030
#define	S1D13732_BITBLT_INT_STATUS_OP_COMPLETE										BIT(0)					 // BitBLT Operation Complete: 0 = Not finished, 1 = Finished

/* BitBLT Interrupt Control */
#define	S1D13732_BITBLT_INT_CTRL													0x8032
#define	S1D13732_BITBLT_INT_CTRL_OP_COMPLETE_EN										BIT(0)					 // BitBLT Operation Complete Interrupt Enable
