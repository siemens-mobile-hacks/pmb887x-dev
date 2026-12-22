#pragma once

#include <bitops.h> // IWYU pragma: export

// MT9M111
// Micron MT9M111 1.3 megapixel SOC CMOS image sensor
#define	MT9M111_I2C_ADDR								0x5D

/* Chip version */
#define	MT9M111_CHIP_VERSION							0x000
#define	MT9M111_CHIP_VERSION_VERSION					GENMASK(15, 0)	 // Chip version
#define	MT9M111_CHIP_VERSION_VERSION_SHIFT				0
#define	MT9M111_CHIP_VERSION_VERSION_MT9M111			0x143A

/* First row of the readout window */
#define	MT9M111_ROW_START								0x001

/* First column of the readout window */
#define	MT9M111_COLUMN_START							0x002

/* Readout window height, 0x400 at reset */
#define	MT9M111_WINDOW_HEIGHT							0x003

/* Readout window width */
#define	MT9M111_WINDOW_WIDTH							0x004

/* Horizontal blanking, context B */
#define	MT9M111_HORIZONTAL_BLANKING_B					0x005

/* Vertical blanking rows, context B */
#define	MT9M111_VERTICAL_BLANKING_B						0x006

/* Horizontal blanking, context A */
#define	MT9M111_HORIZONTAL_BLANKING_A					0x007

/* Vertical blanking rows, context A */
#define	MT9M111_VERTICAL_BLANKING_A						0x008

/* Integration time in rows */
#define	MT9M111_SHUTTER_WIDTH							0x009

/* Row speed */
#define	MT9M111_ROW_SPEED								0x00A

/* Extra delay */
#define	MT9M111_EXTRA_DELAY								0x00B

/* Shutter delay */
#define	MT9M111_SHUTTER_DELAY							0x00C

/* Reset and chip enable */
#define	MT9M111_RESET									0x00D
#define	MT9M111_RESET_RESET_MODE						BIT(0)			 // Hold the sensor core in reset
#define	MT9M111_RESET_RESTART_FRAME						BIT(1)			 // Restart the frame
#define	MT9M111_RESET_ANALOG_STANDBY					BIT(2)			 // Analog standby
#define	MT9M111_RESET_CHIP_ENABLE						BIT(3)			 // Chip enable
#define	MT9M111_RESET_OUTPUT_DISABLE					BIT(4)			 // Disable the pixel outputs
#define	MT9M111_RESET_RESET_SOC							BIT(5)			 // Reset the image flow processor
#define	MT9M111_RESET_SHOW_BAD_FRAMES					BIT(8)			 // Output frames made bad by a change
#define	MT9M111_RESET_RESTART_BAD_FRAME					BIT(9)			 // Restart after a bad frame
#define	MT9M111_RESET_SYNC_CHANGES						BIT(15)			 // Hold register changes until the next frame

/* Readout mode, context B */
#define	MT9M111_READ_MODE_B								0x020
#define	MT9M111_READ_MODE_B_MIRROR_ROWS					BIT(0)			 // Mirror rows
#define	MT9M111_READ_MODE_B_MIRROR_COLS					BIT(1)			 // Mirror columns
#define	MT9M111_READ_MODE_B_ROW_SKIP_2X					BIT(2)			 // Skip every second row
#define	MT9M111_READ_MODE_B_COL_SKIP_2X					BIT(3)			 // Skip every second column
#define	MT9M111_READ_MODE_B_ROW_SKIP_4X					BIT(4)			 // Skip three of four rows
#define	MT9M111_READ_MODE_B_COL_SKIP_4X					BIT(5)			 // Skip three of four columns
#define	MT9M111_READ_MODE_B_LOW_POWER_RD				BIT(10)			 // Low-power readout

/* Readout mode, context A */
#define	MT9M111_READ_MODE_A								0x021
#define	MT9M111_READ_MODE_A_ROW_SKIP_2X					BIT(2)			 // Skip every second row
#define	MT9M111_READ_MODE_A_COL_SKIP_2X					BIT(3)			 // Skip every second column
#define	MT9M111_READ_MODE_A_ROW_SKIP_4X					BIT(4)			 // Skip three of four rows
#define	MT9M111_READ_MODE_A_COL_SKIP_4X					BIT(5)			 // Skip three of four columns
#define	MT9M111_READ_MODE_A_LOW_POWER_RD				BIT(10)			 // Low-power readout

/* Flash control */
#define	MT9M111_FLASH_CONTROL							0x023

/* Green 1 gain */
#define	MT9M111_GREEN1_GAIN								0x02B

/* Blue gain */
#define	MT9M111_BLUE_GAIN								0x02C

/* Red gain */
#define	MT9M111_RED_GAIN								0x02D

/* Green 2 gain */
#define	MT9M111_GREEN2_GAIN								0x02E

/* Global gain */
#define	MT9M111_GLOBAL_GAIN								0x02F

/* Context selection */
#define	MT9M111_CONTEXT_CONTROL							0x0C8
#define	MT9M111_CONTEXT_CONTROL_HBLANK_SEL_B			BIT(0)			 // Horizontal blanking from context B
#define	MT9M111_CONTEXT_CONTROL_VBLANK_SEL_B			BIT(1)			 // Vertical blanking from context B
#define	MT9M111_CONTEXT_CONTROL_LED_FLASH_EN			BIT(2)			 // LED flash enable
#define	MT9M111_CONTEXT_CONTROL_READ_MODE_B				BIT(3)			 // Readout mode from context B
#define	MT9M111_CONTEXT_CONTROL_XENON_EN				BIT(7)			 // Xenon flash enable
#define	MT9M111_CONTEXT_CONTROL_GAMMA_B					BIT(8)			 // Gamma from context B
#define	MT9M111_CONTEXT_CONTROL_CTRL2_B					BIT(9)			 // Output format control 2 from context B
#define	MT9M111_CONTEXT_CONTROL_RESIZE_B				BIT(10)			 // Resize from context B
#define	MT9M111_CONTEXT_CONTROL_DEFECTCOR_B				BIT(12)			 // Defect correction from context B
#define	MT9M111_CONTEXT_CONTROL_RESTART					BIT(15)			 // Restart

/* Register page select, present on every page */
#define	MT9M111_PAGE_MAP								0x0F0
#define	MT9M111_PAGE_MAP_PAGE							GENMASK(1, 0)	 // Page of the next accesses
#define	MT9M111_PAGE_MAP_PAGE_SHIFT						0
#define	MT9M111_PAGE_MAP_PAGE_SENSOR					0x0
#define	MT9M111_PAGE_MAP_PAGE_COLORPIPE					0x1
#define	MT9M111_PAGE_MAP_PAGE_CAMERA_CONTROL			0x2

/* Byte-wise access to the previous register */
#define	MT9M111_BYTE_WISE_ADDR							0x0F1

/* Colour pipe operating mode */
#define	MT9M111_OPER_MODE_CTRL							0x106
#define	MT9M111_OPER_MODE_CTRL_AUTOWHITEBAL_EN			BIT(1)			 // Automatic white balance
#define	MT9M111_OPER_MODE_CTRL_AUTOEXPO_EN				BIT(14)			 // Automatic exposure

/* Output format */
#define	MT9M111_OUTPUT_FORMAT_CTRL						0x108
#define	MT9M111_OUTPUT_FORMAT_CTRL_SWAP_CB_CR			BIT(0)			 // Swap Cb and Cr, or R and B
#define	MT9M111_OUTPUT_FORMAT_CTRL_SWAP_C_Y				BIT(1)			 // Swap chroma and luma, or the RGB byte order
#define	MT9M111_OUTPUT_FORMAT_CTRL_AVG_CHROMA			BIT(2)			 // Average chroma
#define	MT9M111_OUTPUT_FORMAT_CTRL_SHIFT_3_UP			BIT(3)			 // Shift the output 3 bits up
#define	MT9M111_OUTPUT_FORMAT_CTRL_TST_RAMP				GENMASK(5, 4)	 // Test ramp
#define	MT9M111_OUTPUT_FORMAT_CTRL_TST_RAMP_SHIFT		4
#define	MT9M111_OUTPUT_FORMAT_CTRL_TST_RAMP_OFF			0x0
#define	MT9M111_OUTPUT_FORMAT_CTRL_TST_RAMP_COL			0x10
#define	MT9M111_OUTPUT_FORMAT_CTRL_TST_RAMP_ROW			0x20
#define	MT9M111_OUTPUT_FORMAT_CTRL_TST_RAMP_FRAME		0x30
#define	MT9M111_OUTPUT_FORMAT_CTRL_RGB_FORMAT			GENMASK(7, 6)	 // RGB format
#define	MT9M111_OUTPUT_FORMAT_CTRL_RGB_FORMAT_SHIFT		6
#define	MT9M111_OUTPUT_FORMAT_CTRL_RGB_FORMAT_RGB565	0x0
#define	MT9M111_OUTPUT_FORMAT_CTRL_RGB_FORMAT_RGB555	0x40
#define	MT9M111_OUTPUT_FORMAT_CTRL_RGB_FORMAT_RGB444X	0x80
#define	MT9M111_OUTPUT_FORMAT_CTRL_RGB_FORMAT_XRGB444	0xC0
#define	MT9M111_OUTPUT_FORMAT_CTRL_RGB					BIT(8)			 // RGB output
#define	MT9M111_OUTPUT_FORMAT_CTRL_INV_PIX_CLOCK		BIT(9)			 // Invert the pixel clock
#define	MT9M111_OUTPUT_FORMAT_CTRL_BYPASS_IFP			BIT(10)			 // Bypass the image flow processor
#define	MT9M111_OUTPUT_FORMAT_CTRL_PROCESSED_BAYER		BIT(14)			 // Processed Bayer output

/* Output format control 2, context A */
#define	MT9M111_OUTPUT_FORMAT_CTRL2_A					0x13A

/* Test pattern generator */
#define	MT9M111_TPG_CTRL								0x148
#define	MT9M111_TPG_CTRL_TPG_SEL						GENMASK(2, 0)	 // Test pattern
#define	MT9M111_TPG_CTRL_TPG_SEL_SHIFT					0

/* Output format control 2, context B */
#define	MT9M111_OUTPUT_FORMAT_CTRL2_B					0x19B

/* Horizontal zoom, context B */
#define	MT9M111_REDUCER_XZOOM_B							0x1A0

/* Horizontal output size, context B */
#define	MT9M111_REDUCER_XSIZE_B							0x1A1

/* Vertical zoom, context B */
#define	MT9M111_REDUCER_YZOOM_B							0x1A3

/* Vertical output size, context B */
#define	MT9M111_REDUCER_YSIZE_B							0x1A4

/* Horizontal zoom, context A */
#define	MT9M111_REDUCER_XZOOM_A							0x1A6

/* Horizontal output size, context A */
#define	MT9M111_REDUCER_XSIZE_A							0x1A7

/* Vertical zoom, context A */
#define	MT9M111_REDUCER_YZOOM_A							0x1A9

/* Vertical output size, context A */
#define	MT9M111_REDUCER_YSIZE_A							0x1AA

/* Special effects */
#define	MT9M111_EFFECTS_MODE							0x1E2
#define	MT9M111_EFFECTS_MODE_EFFECT						GENMASK(2, 0)	 // Effect
#define	MT9M111_EFFECTS_MODE_EFFECT_SHIFT				0
