#pragma once

#include <bitops.h> // IWYU pragma: export

// MT9M111
// Micron MT9M111 1.3 megapixel SOC CMOS image sensor
#define	MT9M111_I2C_ADDR									0x5D

/* Chip version (read only) */
#define	MT9M111_CHIP_VERSION								0x000
#define	MT9M111_CHIP_VERSION_VERSION						GENMASK(15, 0)	 // Chip version
#define	MT9M111_CHIP_VERSION_VERSION_SHIFT					0
#define	MT9M111_CHIP_VERSION_VERSION_MT9M111				0x143A

/* First row of the readout window, 12 at reset */
#define	MT9M111_ROW_START									0x001

/* First column of the readout window, 30 at reset */
#define	MT9M111_COLUMN_START								0x002

/* Readout window height without the border, 1024 at reset */
#define	MT9M111_WINDOW_HEIGHT								0x003

/* Readout window width without the border, 1280 at reset */
#define	MT9M111_WINDOW_WIDTH								0x004

/* Horizontal blanking in sensor pixel clocks, context B, 388 at reset */
#define	MT9M111_HORIZONTAL_BLANKING_B						0x005

/* Vertical blanking rows, context B, 42 at reset */
#define	MT9M111_VERTICAL_BLANKING_B							0x006

/* Horizontal blanking in sensor pixel clocks, context A, 190 at reset */
#define	MT9M111_HORIZONTAL_BLANKING_A						0x007

/* Vertical blanking rows, context A, 17 at reset */
#define	MT9M111_VERTICAL_BLANKING_A							0x008

/* Integration time in rows, 537 at reset */
#define	MT9M111_SHUTTER_WIDTH								0x009

/* Pixel clock control */
#define	MT9M111_ROW_SPEED									0x00A
#define	MT9M111_ROW_SPEED_PIXEL_CLK_PERIOD					GENMASK(3, 0)	 // Sensor pixel clock period in sensor master clocks (CLKIN / 2); low-power readout doubles it, 0 works as 1
#define	MT9M111_ROW_SPEED_PIXEL_CLK_PERIOD_SHIFT			0
#define	MT9M111_ROW_SPEED_PIXEL_CLK_DELAY					GENMASK(7, 4)	 // Pixel clock delay in half master clocks
#define	MT9M111_ROW_SPEED_PIXEL_CLK_DELAY_SHIFT				4
#define	MT9M111_ROW_SPEED_PIXEL_CLK_INVERT					BIT(8)			 // Data and syncs change on the falling edge of the pixel clock

/* Extra blanking between frames in pixel clocks */
#define	MT9M111_EXTRA_DELAY									0x00B

/* Delay from the sampling to the pixel reset */
#define	MT9M111_SHUTTER_DELAY								0x00C

/* Reset and chip enable */
#define	MT9M111_RESET										0x00D
#define	MT9M111_RESET_RESET_MODE							BIT(0)			 // Hold the sensor core in reset
#define	MT9M111_RESET_RESTART_FRAME							BIT(1)			 // Abandon the frame and start a new one, reads 0
#define	MT9M111_RESET_ANALOG_STANDBY						BIT(2)			 // Analog standby
#define	MT9M111_RESET_CHIP_ENABLE							BIT(3)			 // Chip enable
#define	MT9M111_RESET_OUTPUT_DISABLE						BIT(4)			 // Tri-state the outputs
#define	MT9M111_RESET_RESET_SOC								BIT(5)			 // Reset the image flow processor
#define	MT9M111_RESET_SHOW_BAD_FRAMES						BIT(8)			 // Output frames made bad by a change
#define	MT9M111_RESET_RESTART_BAD_FRAME						BIT(9)			 // Restart after a bad frame
#define	MT9M111_RESET_SYNC_CHANGES							BIT(15)			 // Hold register changes until the bit is cleared

/* Readout mode, context B; bits missing in READ_MODE_A apply to both contexts */
#define	MT9M111_READ_MODE_B									0x020
#define	MT9M111_READ_MODE_B_MIRROR_ROWS						BIT(0)			 // Mirror rows
#define	MT9M111_READ_MODE_B_MIRROR_COLS						BIT(1)			 // Mirror columns
#define	MT9M111_READ_MODE_B_ROW_SKIP_2X						BIT(2)			 // Read two rows, skip two
#define	MT9M111_READ_MODE_B_COL_SKIP_2X						BIT(3)			 // Read two columns, skip two
#define	MT9M111_READ_MODE_B_ROW_SKIP_4X						BIT(4)			 // Read two rows, skip six
#define	MT9M111_READ_MODE_B_COL_SKIP_4X						BIT(5)			 // Read two columns, skip six
#define	MT9M111_READ_MODE_B_OVER_SIZED						BIT(8)			 // Add a 4-pixel border around the image
#define	MT9M111_READ_MODE_B_SHOW_BORDER						BIT(9)			 // Border pixels are active pixels, not blanking
#define	MT9M111_READ_MODE_B_LOW_POWER_RD					BIT(10)			 // Low-power readout, the pixel clock is halved
#define	MT9M111_READ_MODE_B_CONTINUOUS_LINE_VALID			BIT(14)			 // LINE_VALID also during vertical blanking
#define	MT9M111_READ_MODE_B_XOR_LINE_VALID					BIT(15)			 // LINE_VALID is continuous LINE_VALID XOR FRAME_VALID

/* Readout mode, context A */
#define	MT9M111_READ_MODE_A									0x021
#define	MT9M111_READ_MODE_A_ROW_SKIP_2X						BIT(2)			 // Read two rows, skip two
#define	MT9M111_READ_MODE_A_COL_SKIP_2X						BIT(3)			 // Read two columns, skip two
#define	MT9M111_READ_MODE_A_LOW_POWER_RD					BIT(10)			 // Low-power readout, the pixel clock is halved

/* Flash control */
#define	MT9M111_FLASH_CONTROL								0x023
#define	MT9M111_FLASH_CONTROL_XENON_COUNT					GENMASK(7, 0)	 // Xenon pulse length in 1024 master clocks
#define	MT9M111_FLASH_CONTROL_XENON_COUNT_SHIFT				0
#define	MT9M111_FLASH_CONTROL_LED_FLASH						BIT(8)			 // LED flash enable
#define	MT9M111_FLASH_CONTROL_EVERY_FRAME					BIT(9)			 // Flash every frame
#define	MT9M111_FLASH_CONTROL_END_OF_RESET					BIT(10)			 // Xenon flash after the frame reset, not after the readout
#define	MT9M111_FLASH_CONTROL_FRAME_DELAY					GENMASK(12, 11)	 // Flash delay in frames
#define	MT9M111_FLASH_CONTROL_FRAME_DELAY_SHIFT				11
#define	MT9M111_FLASH_CONTROL_XENON_FLASH					BIT(13)			 // Xenon flash enable
#define	MT9M111_FLASH_CONTROL_STROBE						BIT(15)			 // FLASH_STROBE is active (read only)

/* Green 1 gain */
#define	MT9M111_GREEN1_GAIN									0x02B
#define	MT9M111_GREEN1_GAIN_INITIAL							GENMASK(6, 0)	 // Initial gain, 0.03125 per step
#define	MT9M111_GREEN1_GAIN_INITIAL_SHIFT					0
#define	MT9M111_GREEN1_GAIN_ANALOG							GENMASK(8, 7)	 // Each bit doubles the gain
#define	MT9M111_GREEN1_GAIN_ANALOG_SHIFT					7
#define	MT9M111_GREEN1_GAIN_DIGITAL							GENMASK(10, 9)	 // Each bit doubles the gain
#define	MT9M111_GREEN1_GAIN_DIGITAL_SHIFT					9

/* Blue gain */
#define	MT9M111_BLUE_GAIN									0x02C
#define	MT9M111_BLUE_GAIN_INITIAL							GENMASK(6, 0)	 // Initial gain, 0.03125 per step
#define	MT9M111_BLUE_GAIN_INITIAL_SHIFT						0
#define	MT9M111_BLUE_GAIN_ANALOG							GENMASK(8, 7)	 // Each bit doubles the gain
#define	MT9M111_BLUE_GAIN_ANALOG_SHIFT						7
#define	MT9M111_BLUE_GAIN_DIGITAL							GENMASK(10, 9)	 // Each bit doubles the gain
#define	MT9M111_BLUE_GAIN_DIGITAL_SHIFT						9

/* Red gain */
#define	MT9M111_RED_GAIN									0x02D
#define	MT9M111_RED_GAIN_INITIAL							GENMASK(6, 0)	 // Initial gain, 0.03125 per step
#define	MT9M111_RED_GAIN_INITIAL_SHIFT						0
#define	MT9M111_RED_GAIN_ANALOG								GENMASK(8, 7)	 // Each bit doubles the gain
#define	MT9M111_RED_GAIN_ANALOG_SHIFT						7
#define	MT9M111_RED_GAIN_DIGITAL							GENMASK(10, 9)	 // Each bit doubles the gain
#define	MT9M111_RED_GAIN_DIGITAL_SHIFT						9

/* Green 2 gain */
#define	MT9M111_GREEN2_GAIN									0x02E
#define	MT9M111_GREEN2_GAIN_INITIAL							GENMASK(6, 0)	 // Initial gain, 0.03125 per step
#define	MT9M111_GREEN2_GAIN_INITIAL_SHIFT					0
#define	MT9M111_GREEN2_GAIN_ANALOG							GENMASK(8, 7)	 // Each bit doubles the gain
#define	MT9M111_GREEN2_GAIN_ANALOG_SHIFT					7
#define	MT9M111_GREEN2_GAIN_DIGITAL							GENMASK(10, 9)	 // Each bit doubles the gain
#define	MT9M111_GREEN2_GAIN_DIGITAL_SHIFT					9

/* Sets all four gains, reads GREEN1_GAIN */
#define	MT9M111_GLOBAL_GAIN									0x02F

/* Function unknown (reserved in the datasheet, written by the firmware) */
#define	MT9M111_UNK_034										0x034

/* Function unknown (reserved in the datasheet, written by the firmware) */
#define	MT9M111_UNK_041										0x041

/* Function unknown (reserved in the datasheet, written by the firmware) */
#define	MT9M111_UNK_05F										0x05F

/* Function unknown (reserved in the datasheet, written by the firmware) */
#define	MT9M111_UNK_060										0x060

/* Context selection, the sensor core bits of GLOBAL_CONTEXT_CONTROL */
#define	MT9M111_CONTEXT_CONTROL								0x0C8
#define	MT9M111_CONTEXT_CONTROL_HBLANK_SEL_B				BIT(0)			 // Horizontal blanking from context B
#define	MT9M111_CONTEXT_CONTROL_VBLANK_SEL_B				BIT(1)			 // Vertical blanking from context B
#define	MT9M111_CONTEXT_CONTROL_LED_FLASH_EN				BIT(2)			 // LED flash enable
#define	MT9M111_CONTEXT_CONTROL_READ_MODE_B					BIT(3)			 // Readout mode from context B
#define	MT9M111_CONTEXT_CONTROL_XENON_EN					BIT(7)			 // Xenon flash enable
#define	MT9M111_CONTEXT_CONTROL_RESTART						BIT(15)			 // Restart the sensor, clears itself

/* Register page select, present on every page */
#define	MT9M111_PAGE_MAP									0x0F0
#define	MT9M111_PAGE_MAP_PAGE								GENMASK(2, 0)	 // Page of the next accesses
#define	MT9M111_PAGE_MAP_PAGE_SHIFT							0
#define	MT9M111_PAGE_MAP_PAGE_SENSOR						0x0
#define	MT9M111_PAGE_MAP_PAGE_COLORPIPE						0x1
#define	MT9M111_PAGE_MAP_PAGE_CAMERA_CONTROL				0x2

/* Low byte of an 8-bit register access */
#define	MT9M111_BYTE_WISE_ADDR								0x0F1

/* Chip version again (read only), not in the datasheet; the firmware probes this register */
#define	MT9M111_CHIP_VERSION_COPY							0x0FF

/* Sharpening */
#define	MT9M111_APERTURE_CORR								0x105
#define	MT9M111_APERTURE_CORR_SHARPENING					GENMASK(2, 0)	 // Sharpening factor, 7 = 200%, otherwise 25% per step
#define	MT9M111_APERTURE_CORR_SHARPENING_SHIFT				0
#define	MT9M111_APERTURE_CORR_AUTO_REDUCTION				BIT(3)			 // Automatic sharpness reduction

/* Colour pipe operating mode */
#define	MT9M111_OPER_MODE_CTRL								0x106
#define	MT9M111_OPER_MODE_CTRL_AUTOWHITEBAL_EN				BIT(1)			 // Automatic white balance
#define	MT9M111_OPER_MODE_CTRL_BACKLIGHT					GENMASK(3, 2)	 // Automatic exposure window
#define	MT9M111_OPER_MODE_CTRL_BACKLIGHT_SHIFT				2
#define	MT9M111_OPER_MODE_CTRL_BACKLIGHT_LARGE				0x0
#define	MT9M111_OPER_MODE_CTRL_BACKLIGHT_SMALL				0x4
#define	MT9M111_OPER_MODE_CTRL_BACKLIGHT_WEIGHTED			0x8
#define	MT9M111_OPER_MODE_CTRL_COLOR_CORR_BYPASS			BIT(4)			 // Bypass the colour correction matrix
#define	MT9M111_OPER_MODE_CTRL_FLICKER_DETECT_EN			BIT(7)			 // Automatic flicker detection
#define	MT9M111_OPER_MODE_CTRL_LENS_CORR_EN					BIT(10)			 // Lens shading correction
#define	MT9M111_OPER_MODE_CTRL_COLOR_MATRIX_LOAD			BIT(11)			 // Load the colour correction matrix
#define	MT9M111_OPER_MODE_CTRL_APERTURE_CLIP				BIT(12)			 // Attenuate small aperture corrections
#define	MT9M111_OPER_MODE_CTRL_DEFECT_CORR_EN				BIT(13)			 // Defect correction
#define	MT9M111_OPER_MODE_CTRL_AUTOEXPO_EN					BIT(14)			 // Automatic exposure
#define	MT9M111_OPER_MODE_CTRL_MANUAL_WHITEBAL_EN			BIT(15)			 // Manual white balance

/* Output format */
#define	MT9M111_OUTPUT_FORMAT_CTRL							0x108
#define	MT9M111_OUTPUT_FORMAT_CTRL_BAYER_COL_SHIFT			BIT(0)			 // Red or blue comes first in a row
#define	MT9M111_OUTPUT_FORMAT_CTRL_BAYER_ROW_SHIFT			BIT(1)			 // The row with blue comes first
#define	MT9M111_OUTPUT_FORMAT_CTRL_CR_DISABLE				BIT(2)			 // Force Cr to 128 or red to 0
#define	MT9M111_OUTPUT_FORMAT_CTRL_Y_DISABLE				BIT(3)			 // Force Y to 128 or green to 0
#define	MT9M111_OUTPUT_FORMAT_CTRL_CB_DISABLE				BIT(4)			 // Force Cb to 128 or blue to 0
#define	MT9M111_OUTPUT_FORMAT_CTRL_MONOCHROME				BIT(5)			 // Y or green on all channels
#define	MT9M111_OUTPUT_FORMAT_CTRL_BT656_PROTECTION			BIT(7)			 // Correct protection bits in the BT.656 codes
#define	MT9M111_OUTPUT_FORMAT_CTRL_FLIP_BAYER_ROW			BIT(8)			 // Flip the rows of processed Bayer data
#define	MT9M111_OUTPUT_FORMAT_CTRL_FLIP_BAYER_COL			BIT(9)			 // Flip the columns of processed Bayer data

/* Colour saturation */
#define	MT9M111_COLOR_SATURATION							0x125
#define	MT9M111_COLOR_SATURATION_HIGH_LUMA					GENMASK(2, 0)	 // Attenuation at high luminance
#define	MT9M111_COLOR_SATURATION_HIGH_LUMA_SHIFT			0
#define	MT9M111_COLOR_SATURATION_ATTENUATION				GENMASK(5, 3)	 // Overall attenuation
#define	MT9M111_COLOR_SATURATION_ATTENUATION_SHIFT			3
#define	MT9M111_COLOR_SATURATION_ATTENUATION_SAT_100		0x0
#define	MT9M111_COLOR_SATURATION_ATTENUATION_SAT_75			0x8
#define	MT9M111_COLOR_SATURATION_ATTENUATION_SAT_50			0x10
#define	MT9M111_COLOR_SATURATION_ATTENUATION_SAT_37			0x18
#define	MT9M111_COLOR_SATURATION_ATTENUATION_SAT_25			0x20
#define	MT9M111_COLOR_SATURATION_ATTENUATION_SAT_150		0x28
#define	MT9M111_COLOR_SATURATION_ATTENUATION_MONOCHROME		0x30

/* Luma offset */
#define	MT9M111_LUMA_OFFSET									0x134
#define	MT9M111_LUMA_OFFSET_RGB								GENMASK(7, 0)	 // Offset in RGB mode
#define	MT9M111_LUMA_OFFSET_RGB_SHIFT						0
#define	MT9M111_LUMA_OFFSET_Y								GENMASK(15, 8)	 // Y offset in YCbCr mode
#define	MT9M111_LUMA_OFFSET_Y_SHIFT							8

/* Luma limits */
#define	MT9M111_LUMA_CLIP									0x135
#define	MT9M111_LUMA_CLIP_MIN								GENMASK(7, 0)	 // Lowest output luma
#define	MT9M111_LUMA_CLIP_MIN_SHIFT							0
#define	MT9M111_LUMA_CLIP_MAX								GENMASK(15, 8)	 // Highest output luma
#define	MT9M111_LUMA_CLIP_MAX_SHIFT							8

/* Output format control 2, context A */
#define	MT9M111_OUTPUT_FORMAT_CTRL2_A						0x13A
#define	MT9M111_OUTPUT_FORMAT_CTRL2_A_SWAP_CB_CR			BIT(0)			 // Swap Cb and Cr, or R and B
#define	MT9M111_OUTPUT_FORMAT_CTRL2_A_SWAP_C_Y				BIT(1)			 // Swap chroma and luma, or the RGB byte order
#define	MT9M111_OUTPUT_FORMAT_CTRL2_A_AVG_CHROMA			BIT(2)			 // Average two nearby chroma bytes
#define	MT9M111_OUTPUT_FORMAT_CTRL2_A_SHIFT_3_UP			BIT(3)			 // Shift the output 3 bits up
#define	MT9M111_OUTPUT_FORMAT_CTRL2_A_TST_RAMP				GENMASK(5, 4)	 // Test ramp
#define	MT9M111_OUTPUT_FORMAT_CTRL2_A_TST_RAMP_SHIFT		4
#define	MT9M111_OUTPUT_FORMAT_CTRL2_A_TST_RAMP_OFF			0x0
#define	MT9M111_OUTPUT_FORMAT_CTRL2_A_TST_RAMP_COL			0x10
#define	MT9M111_OUTPUT_FORMAT_CTRL2_A_TST_RAMP_ROW			0x20
#define	MT9M111_OUTPUT_FORMAT_CTRL2_A_TST_RAMP_FRAME		0x30
#define	MT9M111_OUTPUT_FORMAT_CTRL2_A_RGB_FORMAT			GENMASK(7, 6)	 // RGB format
#define	MT9M111_OUTPUT_FORMAT_CTRL2_A_RGB_FORMAT_SHIFT		6
#define	MT9M111_OUTPUT_FORMAT_CTRL2_A_RGB_FORMAT_RGB565		0x0
#define	MT9M111_OUTPUT_FORMAT_CTRL2_A_RGB_FORMAT_RGB555		0x40
#define	MT9M111_OUTPUT_FORMAT_CTRL2_A_RGB_FORMAT_RGB444X	0x80
#define	MT9M111_OUTPUT_FORMAT_CTRL2_A_RGB_FORMAT_XRGB444	0xC0
#define	MT9M111_OUTPUT_FORMAT_CTRL2_A_RGB					BIT(8)			 // RGB output
#define	MT9M111_OUTPUT_FORMAT_CTRL2_A_INV_PIX_CLOCK			BIT(9)			 // Data changes on the falling edge of the pixel clock
#define	MT9M111_OUTPUT_FORMAT_CTRL2_A_BYPASS_IFP			BIT(10)			 // Bypass the image flow processor
#define	MT9M111_OUTPUT_FORMAT_CTRL2_A_BT656_CODES			BIT(11)			 // Embed BT.656 synchronization codes
#define	MT9M111_OUTPUT_FORMAT_CTRL2_A_PROCESSED_BAYER		BIT(14)			 // Processed Bayer output

/* Lens correction parameter 1 */
#define	MT9M111_LENS_CORR_1									0x13B

/* Lens correction parameter 2 */
#define	MT9M111_LENS_CORR_2									0x13C

/* Test pattern generator */
#define	MT9M111_TPG_CTRL									0x148
#define	MT9M111_TPG_CTRL_TPG_SEL							GENMASK(2, 0)	 // Test pattern, 1-6 = flat areas of different brightness
#define	MT9M111_TPG_CTRL_TPG_SEL_SHIFT						0
#define	MT9M111_TPG_CTRL_TPG_SEL_OFF						0x0
#define	MT9M111_TPG_CTRL_TPG_SEL_COLOR_BARS					0x7
#define	MT9M111_TPG_CTRL_UNITY_WB_GAIN						BIT(7)			 // Force the white balance gains to 1.0

/* Defect correction, context A */
#define	MT9M111_DEFECT_CORR_A								0x14C
#define	MT9M111_DEFECT_CORR_A_CORR_2D_EN					BIT(0)			 // 2D defect correction

/* Defect correction, context B */
#define	MT9M111_DEFECT_CORR_B								0x14D
#define	MT9M111_DEFECT_CORR_B_CORR_2D_EN					BIT(0)			 // 2D defect correction

/* Gamma correction parameter 1 */
#define	MT9M111_GAMMA_CORR_1								0x153

/* Gamma correction parameter 2 */
#define	MT9M111_GAMMA_CORR_2								0x154

/* Gamma correction parameter 3 */
#define	MT9M111_GAMMA_CORR_3								0x155

/* Gamma correction parameter 4 */
#define	MT9M111_GAMMA_CORR_4								0x156

/* Gamma correction parameter 5 */
#define	MT9M111_GAMMA_CORR_5								0x157

/* Gamma correction parameter 6 */
#define	MT9M111_GAMMA_CORR_6								0x158

/* Lens correction parameter 3 */
#define	MT9M111_LENS_CORR_3									0x180

/* Lens correction parameter 4 */
#define	MT9M111_LENS_CORR_4									0x181

/* Lens correction parameter 5 */
#define	MT9M111_LENS_CORR_5									0x182

/* Lens correction parameter 6 */
#define	MT9M111_LENS_CORR_6									0x183

/* Lens correction parameter 7 */
#define	MT9M111_LENS_CORR_7									0x184

/* Lens correction parameter 8 */
#define	MT9M111_LENS_CORR_8									0x185

/* Lens correction parameter 9 */
#define	MT9M111_LENS_CORR_9									0x186

/* Lens correction parameter 10 */
#define	MT9M111_LENS_CORR_10								0x187

/* Lens correction parameter 11 */
#define	MT9M111_LENS_CORR_11								0x188

/* Lens correction parameter 12 */
#define	MT9M111_LENS_CORR_12								0x189

/* Lens correction parameter 13 */
#define	MT9M111_LENS_CORR_13								0x18A

/* Lens correction parameter 14 */
#define	MT9M111_LENS_CORR_14								0x18B

/* Lens correction parameter 15 */
#define	MT9M111_LENS_CORR_15								0x18C

/* Lens correction parameter 16 */
#define	MT9M111_LENS_CORR_16								0x18D

/* Lens correction parameter 17 */
#define	MT9M111_LENS_CORR_17								0x18E

/* Lens correction parameter 18 */
#define	MT9M111_LENS_CORR_18								0x18F

/* Lens correction parameter 19 */
#define	MT9M111_LENS_CORR_19								0x190

/* Lens correction parameter 20 */
#define	MT9M111_LENS_CORR_20								0x191

/* Lens correction parameter 21 */
#define	MT9M111_LENS_CORR_21								0x192

/* Lens correction parameter 22 */
#define	MT9M111_LENS_CORR_22								0x193

/* Lens correction parameter 23 */
#define	MT9M111_LENS_CORR_23								0x194

/* Lens correction parameter 24 */
#define	MT9M111_LENS_CORR_24								0x195

/* Line being output (read only) */
#define	MT9M111_LINE_COUNTER								0x199
#define	MT9M111_LINE_COUNTER_COUNT							GENMASK(12, 0)	 // Line number
#define	MT9M111_LINE_COUNTER_COUNT_SHIFT					0

/* Frame being output (read only) */
#define	MT9M111_FRAME_COUNTER								0x19A

/* Output format control 2, context B */
#define	MT9M111_OUTPUT_FORMAT_CTRL2_B						0x19B
#define	MT9M111_OUTPUT_FORMAT_CTRL2_B_SWAP_CB_CR			BIT(0)			 // Swap Cb and Cr, or R and B
#define	MT9M111_OUTPUT_FORMAT_CTRL2_B_SWAP_C_Y				BIT(1)			 // Swap chroma and luma, or the RGB byte order
#define	MT9M111_OUTPUT_FORMAT_CTRL2_B_AVG_CHROMA			BIT(2)			 // Average two nearby chroma bytes
#define	MT9M111_OUTPUT_FORMAT_CTRL2_B_SHIFT_3_UP			BIT(3)			 // Shift the output 3 bits up
#define	MT9M111_OUTPUT_FORMAT_CTRL2_B_TST_RAMP				GENMASK(5, 4)	 // Test ramp
#define	MT9M111_OUTPUT_FORMAT_CTRL2_B_TST_RAMP_SHIFT		4
#define	MT9M111_OUTPUT_FORMAT_CTRL2_B_TST_RAMP_OFF			0x0
#define	MT9M111_OUTPUT_FORMAT_CTRL2_B_TST_RAMP_COL			0x10
#define	MT9M111_OUTPUT_FORMAT_CTRL2_B_TST_RAMP_ROW			0x20
#define	MT9M111_OUTPUT_FORMAT_CTRL2_B_TST_RAMP_FRAME		0x30
#define	MT9M111_OUTPUT_FORMAT_CTRL2_B_RGB_FORMAT			GENMASK(7, 6)	 // RGB format
#define	MT9M111_OUTPUT_FORMAT_CTRL2_B_RGB_FORMAT_SHIFT		6
#define	MT9M111_OUTPUT_FORMAT_CTRL2_B_RGB_FORMAT_RGB565		0x0
#define	MT9M111_OUTPUT_FORMAT_CTRL2_B_RGB_FORMAT_RGB555		0x40
#define	MT9M111_OUTPUT_FORMAT_CTRL2_B_RGB_FORMAT_RGB444X	0x80
#define	MT9M111_OUTPUT_FORMAT_CTRL2_B_RGB_FORMAT_XRGB444	0xC0
#define	MT9M111_OUTPUT_FORMAT_CTRL2_B_RGB					BIT(8)			 // RGB output
#define	MT9M111_OUTPUT_FORMAT_CTRL2_B_INV_PIX_CLOCK			BIT(9)			 // Data changes on the falling edge of the pixel clock
#define	MT9M111_OUTPUT_FORMAT_CTRL2_B_BYPASS_IFP			BIT(10)			 // Bypass the image flow processor
#define	MT9M111_OUTPUT_FORMAT_CTRL2_B_BT656_CODES			BIT(11)			 // Embed BT.656 synchronization codes
#define	MT9M111_OUTPUT_FORMAT_CTRL2_B_PROCESSED_BAYER		BIT(14)			 // Processed Bayer output

/* Horizontal pan, context B */
#define	MT9M111_REDUCER_XPAN_B								0x19F
#define	MT9M111_REDUCER_XPAN_B_OFFSET						GENMASK(10, 0)	 // Offset from the origin
#define	MT9M111_REDUCER_XPAN_B_OFFSET_SHIFT					0
#define	MT9M111_REDUCER_XPAN_B_CENTERED						BIT(14)			 // Origin in the middle of the frame

/* Horizontal size of the zoom window, context B */
#define	MT9M111_REDUCER_XZOOM_B								0x1A0

/* Horizontal output size, context B */
#define	MT9M111_REDUCER_XSIZE_B								0x1A1

/* Vertical pan, context B */
#define	MT9M111_REDUCER_YPAN_B								0x1A2
#define	MT9M111_REDUCER_YPAN_B_OFFSET						GENMASK(10, 0)	 // Offset from the origin
#define	MT9M111_REDUCER_YPAN_B_OFFSET_SHIFT					0
#define	MT9M111_REDUCER_YPAN_B_CENTERED						BIT(14)			 // Origin in the middle of the frame

/* Vertical size of the zoom window, context B */
#define	MT9M111_REDUCER_YZOOM_B								0x1A3

/* Vertical output size, context B */
#define	MT9M111_REDUCER_YSIZE_B								0x1A4

/* Horizontal pan, context A */
#define	MT9M111_REDUCER_XPAN_A								0x1A5
#define	MT9M111_REDUCER_XPAN_A_OFFSET						GENMASK(10, 0)	 // Offset from the origin
#define	MT9M111_REDUCER_XPAN_A_OFFSET_SHIFT					0
#define	MT9M111_REDUCER_XPAN_A_CENTERED						BIT(14)			 // Origin in the middle of the frame

/* Horizontal size of the zoom window, context A */
#define	MT9M111_REDUCER_XZOOM_A								0x1A6

/* Horizontal output size, context A */
#define	MT9M111_REDUCER_XSIZE_A								0x1A7

/* Vertical pan, context A */
#define	MT9M111_REDUCER_YPAN_A								0x1A8
#define	MT9M111_REDUCER_YPAN_A_OFFSET						GENMASK(10, 0)	 // Offset from the origin
#define	MT9M111_REDUCER_YPAN_A_OFFSET_SHIFT					0
#define	MT9M111_REDUCER_YPAN_A_CENTERED						BIT(14)			 // Origin in the middle of the frame

/* Vertical size of the zoom window, context A */
#define	MT9M111_REDUCER_YZOOM_A								0x1A9

/* Vertical output size, context A */
#define	MT9M111_REDUCER_YSIZE_A								0x1AA

/* Current width of the zoom window (read only) */
#define	MT9M111_REDUCER_XZOOM_CURRENT						0x1AB
#define	MT9M111_REDUCER_XZOOM_CURRENT_VALUE					GENMASK(10, 0)	 // Width
#define	MT9M111_REDUCER_XZOOM_CURRENT_VALUE_SHIFT			0

/* Current height of the zoom window (read only) */
#define	MT9M111_REDUCER_YZOOM_CURRENT						0x1AC
#define	MT9M111_REDUCER_YZOOM_CURRENT_VALUE					GENMASK(10, 0)	 // Height
#define	MT9M111_REDUCER_YZOOM_CURRENT_VALUE_SHIFT			0

/* Zoom step */
#define	MT9M111_REDUCER_ZOOM_STEP							0x1AE
#define	MT9M111_REDUCER_ZOOM_STEP_Y							GENMASK(7, 0)	 // Vertical step
#define	MT9M111_REDUCER_ZOOM_STEP_Y_SHIFT					0
#define	MT9M111_REDUCER_ZOOM_STEP_X							GENMASK(15, 8)	 // Horizontal step
#define	MT9M111_REDUCER_ZOOM_STEP_X_SHIFT					8

/* Zoom control */
#define	MT9M111_REDUCER_ZOOM_CTRL							0x1AF
#define	MT9M111_REDUCER_ZOOM_CTRL_AUTO_CLASSIC				BIT(3)			 // Classic interpolation at full resolution
#define	MT9M111_REDUCER_ZOOM_CTRL_ZOOM_IN					BIT(8)			 // Start the automatic zoom in
#define	MT9M111_REDUCER_ZOOM_CTRL_ZOOM_OUT					BIT(9)			 // Start the automatic zoom out

/* Clock control */
#define	MT9M111_CLOCK_CTRL									0x1B3
#define	MT9M111_CLOCK_CTRL_SOC_STANDBY						BIT(0)			 // Standby of the image flow processor
#define	MT9M111_CLOCK_CTRL_STANDBY_TRISTATE					BIT(1)			 // Tri-state the pins in standby

/* Uniform clocking control parameter */
#define	MT9M111_UNIFORM_CLOCKING							0x1B5

/* Lens correction parameter 25 */
#define	MT9M111_LENS_CORR_25								0x1B6

/* Lens correction parameter 26 */
#define	MT9M111_LENS_CORR_26								0x1B7

/* Lens correction parameter 27 */
#define	MT9M111_LENS_CORR_27								0x1B8

/* Lens correction parameter 28 */
#define	MT9M111_LENS_CORR_28								0x1B9

/* Lens correction parameter 29 */
#define	MT9M111_LENS_CORR_29								0x1BA

/* Lens correction parameter 30 */
#define	MT9M111_LENS_CORR_30								0x1BB

/* Lens correction parameter 31 */
#define	MT9M111_LENS_CORR_31								0x1BC

/* Lens correction parameter 32 */
#define	MT9M111_LENS_CORR_32								0x1BD

/* Lens correction parameter 33 */
#define	MT9M111_LENS_CORR_33								0x1BE

/* Lens correction parameter 34 */
#define	MT9M111_LENS_CORR_34								0x1BF

/* Lens correction parameter 35 */
#define	MT9M111_LENS_CORR_35								0x1C0

/* Lens correction parameter 36 */
#define	MT9M111_LENS_CORR_36								0x1C1

/* Lens correction parameter 37 */
#define	MT9M111_LENS_CORR_37								0x1C2

/* Lens correction parameter 38 */
#define	MT9M111_LENS_CORR_38								0x1C3

/* Lens correction parameter 39 */
#define	MT9M111_LENS_CORR_39								0x1C4

/* Gamma correction parameter 7 */
#define	MT9M111_GAMMA_CORR_7								0x1DC

/* Gamma correction parameter 8 */
#define	MT9M111_GAMMA_CORR_8								0x1DD

/* Gamma correction parameter 9 */
#define	MT9M111_GAMMA_CORR_9								0x1DE

/* Gamma correction parameter 10 */
#define	MT9M111_GAMMA_CORR_10								0x1DF

/* Gamma correction parameter 11 */
#define	MT9M111_GAMMA_CORR_11								0x1E0

/* Gamma correction parameter 12 */
#define	MT9M111_GAMMA_CORR_12								0x1E1

/* Special effects */
#define	MT9M111_EFFECTS_MODE								0x1E2
#define	MT9M111_EFFECTS_MODE_EFFECT							GENMASK(2, 0)	 // Effect
#define	MT9M111_EFFECTS_MODE_EFFECT_SHIFT					0
#define	MT9M111_EFFECTS_MODE_EFFECT_NONE					0x0
#define	MT9M111_EFFECTS_MODE_EFFECT_MONOCHROME				0x1
#define	MT9M111_EFFECTS_MODE_EFFECT_SEPIA					0x2
#define	MT9M111_EFFECTS_MODE_EFFECT_NEGATIVE				0x3
#define	MT9M111_EFFECTS_MODE_EFFECT_SOLARIZE				0x4
#define	MT9M111_EFFECTS_MODE_EFFECT_SOLARIZE2				0x5
#define	MT9M111_EFFECTS_MODE_SOLARIZE_THR					GENMASK(15, 8)	 // Solarization threshold
#define	MT9M111_EFFECTS_MODE_SOLARIZE_THR_SHIFT				8

/* Sepia chroma, sign and magnitude */
#define	MT9M111_EFFECTS_SEPIA								0x1E3
#define	MT9M111_EFFECTS_SEPIA_CR							GENMASK(7, 0)	 // Cr
#define	MT9M111_EFFECTS_SEPIA_CR_SHIFT						0
#define	MT9M111_EFFECTS_SEPIA_CB							GENMASK(15, 8)	 // Cb
#define	MT9M111_EFFECTS_SEPIA_CB_SHIFT						8

/* Colour correction parameter 1 */
#define	MT9M111_COLOR_CORR_1								0x202

/* Colour correction parameter 2 */
#define	MT9M111_COLOR_CORR_2								0x203

/* Colour correction parameter 3 */
#define	MT9M111_COLOR_CORR_3								0x204

/* Colour correction parameter 4 */
#define	MT9M111_COLOR_CORR_4								0x209

/* Colour correction parameter 5 */
#define	MT9M111_COLOR_CORR_5								0x20A

/* Colour correction parameter 6 */
#define	MT9M111_COLOR_CORR_6								0x20B

/* Colour correction parameter 7 */
#define	MT9M111_COLOR_CORR_7								0x20C

/* Colour correction parameter 8 */
#define	MT9M111_COLOR_CORR_8								0x20D

/* Colour correction parameter 9 */
#define	MT9M111_COLOR_CORR_9								0x20E

/* Colour correction parameter 10 */
#define	MT9M111_COLOR_CORR_10								0x20F

/* Colour correction parameter 11 */
#define	MT9M111_COLOR_CORR_11								0x210

/* Colour correction parameter 12 */
#define	MT9M111_COLOR_CORR_12								0x211

/* Colour correction parameter 13 */
#define	MT9M111_COLOR_CORR_13								0x212

/* Colour correction parameter 14 */
#define	MT9M111_COLOR_CORR_14								0x213

/* Colour correction parameter 15 */
#define	MT9M111_COLOR_CORR_15								0x214

/* Colour correction parameter 16 */
#define	MT9M111_COLOR_CORR_16								0x215

/* Colour correction parameter 17 */
#define	MT9M111_COLOR_CORR_17								0x216

/* Colour correction parameter 18 */
#define	MT9M111_COLOR_CORR_18								0x217

/* Colour correction parameter 19 */
#define	MT9M111_COLOR_CORR_19								0x218

/* Colour correction parameter 20 */
#define	MT9M111_COLOR_CORR_20								0x219

/* Colour correction parameter 21 */
#define	MT9M111_COLOR_CORR_21								0x21A

/* Colour correction parameter 22 */
#define	MT9M111_COLOR_CORR_22								0x21B

/* Colour correction parameter 23 */
#define	MT9M111_COLOR_CORR_23								0x21C

/* Colour correction parameter 24 */
#define	MT9M111_COLOR_CORR_24								0x21D

/* Colour correction parameter 25 */
#define	MT9M111_COLOR_CORR_25								0x21E

/* AWB parameter 1 */
#define	MT9M111_AWB_1										0x21F

/* AWB parameter 2 */
#define	MT9M111_AWB_2										0x220

/* AWB parameter 3 */
#define	MT9M111_AWB_3										0x221

/* AWB parameter 4 */
#define	MT9M111_AWB_4										0x222

/* AWB parameter 5 */
#define	MT9M111_AWB_5										0x223

/* AWB parameter 6 */
#define	MT9M111_AWB_6										0x224

/* Automatic exposure window, horizontal */
#define	MT9M111_AE_WINDOW_H									0x226
#define	MT9M111_AE_WINDOW_H_LEFT							GENMASK(7, 0)	 // Left edge, 128 = full frame size
#define	MT9M111_AE_WINDOW_H_LEFT_SHIFT						0
#define	MT9M111_AE_WINDOW_H_RIGHT							GENMASK(15, 8)	 // Right edge, 128 = full frame size
#define	MT9M111_AE_WINDOW_H_RIGHT_SHIFT						8

/* Automatic exposure window, vertical */
#define	MT9M111_AE_WINDOW_V									0x227
#define	MT9M111_AE_WINDOW_V_TOP								GENMASK(7, 0)	 // Top edge, 128 = full frame size
#define	MT9M111_AE_WINDOW_V_TOP_SHIFT						0
#define	MT9M111_AE_WINDOW_V_BOTTOM							GENMASK(15, 8)	 // Bottom edge, 128 = full frame size
#define	MT9M111_AE_WINDOW_V_BOTTOM_SHIFT					8

/* AWB parameter 7 */
#define	MT9M111_AWB_7										0x228

/* AWB parameter 8 */
#define	MT9M111_AWB_8										0x229

/* AWB parameter 9 */
#define	MT9M111_AWB_9										0x22A

/* Automatic exposure centre window, horizontal */
#define	MT9M111_AE_CENTER_WINDOW_H							0x22B
#define	MT9M111_AE_CENTER_WINDOW_H_LEFT						GENMASK(7, 0)	 // Left edge, 128 = full frame size
#define	MT9M111_AE_CENTER_WINDOW_H_LEFT_SHIFT				0
#define	MT9M111_AE_CENTER_WINDOW_H_RIGHT					GENMASK(15, 8)	 // Right edge, 128 = full frame size
#define	MT9M111_AE_CENTER_WINDOW_H_RIGHT_SHIFT				8

/* Automatic exposure centre window, vertical */
#define	MT9M111_AE_CENTER_WINDOW_V							0x22C
#define	MT9M111_AE_CENTER_WINDOW_V_TOP						GENMASK(7, 0)	 // Top edge, 128 = full frame size
#define	MT9M111_AE_CENTER_WINDOW_V_TOP_SHIFT				0
#define	MT9M111_AE_CENTER_WINDOW_V_BOTTOM					GENMASK(15, 8)	 // Bottom edge, 128 = full frame size
#define	MT9M111_AE_CENTER_WINDOW_V_BOTTOM_SHIFT				8

/* White balance window */
#define	MT9M111_AWB_WINDOW									0x22D
#define	MT9M111_AWB_WINDOW_LEFT								GENMASK(3, 0)	 // Left edge
#define	MT9M111_AWB_WINDOW_LEFT_SHIFT						0
#define	MT9M111_AWB_WINDOW_RIGHT							GENMASK(7, 4)	 // Right edge
#define	MT9M111_AWB_WINDOW_RIGHT_SHIFT						4
#define	MT9M111_AWB_WINDOW_TOP								GENMASK(11, 8)	 // Top edge
#define	MT9M111_AWB_WINDOW_TOP_SHIFT						8
#define	MT9M111_AWB_WINDOW_BOTTOM							GENMASK(15, 12)	 // Bottom edge
#define	MT9M111_AWB_WINDOW_BOTTOM_SHIFT						12

/* Automatic exposure target */
#define	MT9M111_AE_TARGET									0x22E
#define	MT9M111_AE_TARGET_LUMA								GENMASK(7, 0)	 // Target luma
#define	MT9M111_AE_TARGET_LUMA_SHIFT						0
#define	MT9M111_AE_TARGET_RANGE								GENMASK(15, 8)	 // Half of the range around the target without adjustment
#define	MT9M111_AE_TARGET_RANGE_SHIFT						8

/* Automatic exposure speed, context A */
#define	MT9M111_AE_SPEED_A									0x22F
#define	MT9M111_AE_SPEED_A_SMOOTHING						GENMASK(2, 0)	 // Luma averaging, 1 / 2^n of the current luma
#define	MT9M111_AE_SPEED_A_SMOOTHING_SHIFT					0
#define	MT9M111_AE_SPEED_A_UPDATE_PERIOD					GENMASK(4, 3)	 // Luma update period in frames
#define	MT9M111_AE_SPEED_A_UPDATE_PERIOD_SHIFT				3
#define	MT9M111_AE_SPEED_A_SPEED							GENMASK(8, 6)	 // Step towards the target
#define	MT9M111_AE_SPEED_A_SPEED_SHIFT						6

/* AWB parameter 10 */
#define	MT9M111_AWB_10										0x230

/* AWB parameter 11 */
#define	MT9M111_AWB_11										0x231

/* AWB parameter 12 */
#define	MT9M111_AWB_12										0x232

/* Auto exposure parameter 1 */
#define	MT9M111_AUTO_EXPOSURE_1								0x233

/* Auto exposure parameter 2 */
#define	MT9M111_AUTO_EXPOSURE_2								0x236

/* Auto exposure parameter 3 */
#define	MT9M111_AUTO_EXPOSURE_3								0x237

/* Auto exposure parameter 4 */
#define	MT9M111_AUTO_EXPOSURE_4								0x238

/* Auto exposure parameter 5 */
#define	MT9M111_AUTO_EXPOSURE_5								0x239

/* Auto exposure parameter 6 */
#define	MT9M111_AUTO_EXPOSURE_6								0x23A

/* Auto exposure parameter 7 */
#define	MT9M111_AUTO_EXPOSURE_7								0x23B

/* Auto exposure parameter 8 */
#define	MT9M111_AUTO_EXPOSURE_8								0x23C

/* Auto exposure parameter 9 */
#define	MT9M111_AUTO_EXPOSURE_9								0x23D

/* AWB parameter 13 */
#define	MT9M111_AWB_13										0x23E

/* Auto exposure parameter 10 */
#define	MT9M111_AUTO_EXPOSURE_10							0x23F

/* Auto exposure parameter 11 */
#define	MT9M111_AUTO_EXPOSURE_11							0x246

/* Auto exposure parameter 12 */
#define	MT9M111_AUTO_EXPOSURE_12							0x24C

/* Auto exposure parameter 13 */
#define	MT9M111_AUTO_EXPOSURE_13							0x24D

/* Auto exposure parameter 14 */
#define	MT9M111_AUTO_EXPOSURE_14							0x257

/* Auto exposure parameter 15 */
#define	MT9M111_AUTO_EXPOSURE_15							0x258

/* Auto exposure parameter 16 */
#define	MT9M111_AUTO_EXPOSURE_16							0x259

/* Auto exposure parameter 17 */
#define	MT9M111_AUTO_EXPOSURE_17							0x25A

/* Flicker control */
#define	MT9M111_FLICKER_CTRL								0x25B
#define	MT9M111_FLICKER_CTRL_MANUAL							BIT(0)			 // Manual mode
#define	MT9M111_FLICKER_CTRL_MANUAL_60HZ					BIT(1)			 // Avoid 60 Hz flicker in manual mode, 0 = 50 Hz
#define	MT9M111_FLICKER_CTRL_DETECTED_60HZ					BIT(15)			 // 60 Hz detected, 0 = 50 Hz (read only)

/* Function unknown (reserved in the datasheet, written by the firmware) */
#define	MT9M111_UNK_25C										0x25C

/* Function unknown (reserved in the datasheet, written by the firmware) */
#define	MT9M111_UNK_25D										0x25D

/* Colour correction parameter 26 */
#define	MT9M111_COLOR_CORR_26								0x25E

/* Colour correction parameter 27 */
#define	MT9M111_COLOR_CORR_27								0x25F

/* Colour correction parameter 28 */
#define	MT9M111_COLOR_CORR_28								0x260

/* Automatic exposure digital gains, writable with automatic exposure off */
#define	MT9M111_AE_DIGITAL_GAIN								0x262
#define	MT9M111_AE_DIGITAL_GAIN_PRE_LENS					GENMASK(7, 0)	 // Gain before the lens correction
#define	MT9M111_AE_DIGITAL_GAIN_PRE_LENS_SHIFT				0
#define	MT9M111_AE_DIGITAL_GAIN_POST_LENS					GENMASK(15, 8)	 // Gain after the lens correction
#define	MT9M111_AE_DIGITAL_GAIN_POST_LENS_SHIFT				8

/* Function unknown (reserved in the datasheet, written by the firmware) */
#define	MT9M111_UNK_264										0x264

/* Auto exposure parameter 18 */
#define	MT9M111_AUTO_EXPOSURE_18							0x265

/* Limits of the digital gains, 16 = 1.0 */
#define	MT9M111_AE_DIGITAL_GAIN_LIMIT						0x267
#define	MT9M111_AE_DIGITAL_GAIN_LIMIT_PRE_LENS				GENMASK(7, 0)	 // Gain before the lens correction
#define	MT9M111_AE_DIGITAL_GAIN_LIMIT_PRE_LENS_SHIFT		0
#define	MT9M111_AE_DIGITAL_GAIN_LIMIT_POST_LENS				GENMASK(15, 8)	 // Gain after the lens correction
#define	MT9M111_AE_DIGITAL_GAIN_LIMIT_POST_LENS_SHIFT		8

/* Auto exposure parameter 19 */
#define	MT9M111_AUTO_EXPOSURE_19							0x282

/* Auto exposure parameter 20 */
#define	MT9M111_AUTO_EXPOSURE_20							0x283

/* Auto exposure parameter 21 */
#define	MT9M111_AUTO_EXPOSURE_21							0x284

/* Auto exposure parameter 22 */
#define	MT9M111_AUTO_EXPOSURE_22							0x285

/* Auto exposure parameter 23 */
#define	MT9M111_AUTO_EXPOSURE_23							0x286

/* Auto exposure parameter 24 */
#define	MT9M111_AUTO_EXPOSURE_24							0x287

/* Auto exposure parameter 25 */
#define	MT9M111_AUTO_EXPOSURE_25							0x288

/* Auto exposure parameter 26 */
#define	MT9M111_AUTO_EXPOSURE_26							0x289

/* Auto exposure parameter 27 */
#define	MT9M111_AUTO_EXPOSURE_27							0x28A

/* Auto exposure parameter 28 */
#define	MT9M111_AUTO_EXPOSURE_28							0x28B

/* Auto exposure parameter 29 */
#define	MT9M111_AUTO_EXPOSURE_29							0x28C

/* Auto exposure parameter 30 */
#define	MT9M111_AUTO_EXPOSURE_30							0x28D

/* Auto exposure parameter 31 */
#define	MT9M111_AUTO_EXPOSURE_31							0x28E

/* Auto exposure parameter 32 */
#define	MT9M111_AUTO_EXPOSURE_32							0x28F

/* Auto exposure parameter 33 */
#define	MT9M111_AUTO_EXPOSURE_33							0x290

/* Auto exposure parameter 34 */
#define	MT9M111_AUTO_EXPOSURE_34							0x291

/* Auto exposure parameter 35 */
#define	MT9M111_AUTO_EXPOSURE_35							0x292

/* Auto exposure parameter 36 */
#define	MT9M111_AUTO_EXPOSURE_36							0x293

/* Auto exposure parameter 37 */
#define	MT9M111_AUTO_EXPOSURE_37							0x294

/* Auto exposure parameter 38 */
#define	MT9M111_AUTO_EXPOSURE_38							0x295

/* Function unknown (reserved in the datasheet, written by the firmware) */
#define	MT9M111_UNK_296										0x296

/* Function unknown (reserved in the datasheet, written by the firmware) */
#define	MT9M111_UNK_298										0x298

/* Automatic exposure speed, context B */
#define	MT9M111_AE_SPEED_B									0x29C
#define	MT9M111_AE_SPEED_B_SMOOTHING						GENMASK(2, 0)	 // Luma averaging, 1 / 2^n of the current luma
#define	MT9M111_AE_SPEED_B_SMOOTHING_SHIFT					0
#define	MT9M111_AE_SPEED_B_UPDATE_PERIOD					GENMASK(4, 3)	 // Luma update period in frames
#define	MT9M111_AE_SPEED_B_UPDATE_PERIOD_SHIFT				3
#define	MT9M111_AE_SPEED_B_SPEED							GENMASK(8, 6)	 // Step towards the target
#define	MT9M111_AE_SPEED_B_SPEED_SHIFT						6

/* Context selection of the whole chip */
#define	MT9M111_GLOBAL_CONTEXT_CONTROL						0x2C8
#define	MT9M111_GLOBAL_CONTEXT_CONTROL_HBLANK_SEL_B			BIT(0)			 // Horizontal blanking from context B
#define	MT9M111_GLOBAL_CONTEXT_CONTROL_VBLANK_SEL_B			BIT(1)			 // Vertical blanking from context B
#define	MT9M111_GLOBAL_CONTEXT_CONTROL_LED_FLASH_EN			BIT(2)			 // LED flash enable
#define	MT9M111_GLOBAL_CONTEXT_CONTROL_READ_MODE_B			BIT(3)			 // Readout mode from context B
#define	MT9M111_GLOBAL_CONTEXT_CONTROL_BLANK_FRAMES			BIT(6)			 // Do not output frames
#define	MT9M111_GLOBAL_CONTEXT_CONTROL_XENON_EN				BIT(7)			 // Arm the Xenon flash
#define	MT9M111_GLOBAL_CONTEXT_CONTROL_GAMMA_B				BIT(8)			 // Gamma from context B
#define	MT9M111_GLOBAL_CONTEXT_CONTROL_CTRL2_B				BIT(9)			 // Output format control 2 from context B
#define	MT9M111_GLOBAL_CONTEXT_CONTROL_RESIZE_B				BIT(10)			 // Resize from context B
#define	MT9M111_GLOBAL_CONTEXT_CONTROL_UNK11				BIT(11)			 // Set by sequencer program 4 (ati-i2c)
#define	MT9M111_GLOBAL_CONTEXT_CONTROL_DEFECTCOR_B			BIT(12)			 // Defect correction from context B
#define	MT9M111_GLOBAL_CONTEXT_CONTROL_UNK13				BIT(13)			 // Set by sequencer program 4 (ati-i2c)
#define	MT9M111_GLOBAL_CONTEXT_CONTROL_RESTART				BIT(15)			 // Restart the sensor, clears itself

/* Camera control sequencer parameter 1 */
#define	MT9M111_SEQUENCER_1									0x2C9

/* Camera control sequencer parameter 2 */
#define	MT9M111_SEQUENCER_2									0x2CA

/* Camera control sequencer parameter 3 */
#define	MT9M111_SEQUENCER_3									0x2CB
#define	MT9M111_SEQUENCER_3_START							BIT(0)			 // Run the program; clears itself when program 4 has switched the contexts (ati-i2c)

/* Camera control sequencer parameter 4 */
#define	MT9M111_SEQUENCER_4									0x2CC
#define	MT9M111_SEQUENCER_4_PROGRAM							GENMASK(2, 0)	 // Sequencer program
#define	MT9M111_SEQUENCER_4_PROGRAM_SHIFT					0
#define	MT9M111_SEQUENCER_4_PROGRAM_FULL_FRAME				0x4

/* Camera control sequencer parameter 5 */
#define	MT9M111_SEQUENCER_5									0x2CD

/* Camera control sequencer parameter 6 */
#define	MT9M111_SEQUENCER_6									0x2CE

/* Camera control sequencer parameter 7 */
#define	MT9M111_SEQUENCER_7									0x2CF

/* Camera control sequencer parameter 8 */
#define	MT9M111_SEQUENCER_8									0x2D0

/* Camera control sequencer parameter 9 */
#define	MT9M111_SEQUENCER_9									0x2D1

/* Parts that program 4 switches to context B (ati-i2c) */
#define	MT9M111_SEQUENCER_10								0x2D2
#define	MT9M111_SEQUENCER_10_SWITCH_SENSOR					BIT(0)			 // Blanking and readout mode
#define	MT9M111_SEQUENCER_10_SWITCH_GAMMA					BIT(1)			 // Gamma
#define	MT9M111_SEQUENCER_10_SWITCH_CTRL2					BIT(2)			 // Output format control 2
#define	MT9M111_SEQUENCER_10_SWITCH_RESIZE					BIT(3)			 // Resize
#define	MT9M111_SEQUENCER_10_SWITCH_UNK11					BIT(4)			 // GLOBAL_CONTEXT_CONTROL.UNK11
#define	MT9M111_SEQUENCER_10_SWITCH_DEFECTCOR				BIT(5)			 // Defect correction
#define	MT9M111_SEQUENCER_10_UNK6							BIT(6)			 // Set by the firmware; no effect on GLOBAL_CONTEXT_CONTROL (ati-i2c)
#define	MT9M111_SEQUENCER_10_SWITCH_UNK13					BIT(7)			 // GLOBAL_CONTEXT_CONTROL.UNK13

/* Context control parameter 1 */
#define	MT9M111_CONTEXT_CONTROL_PARAM_1						0x2D3

/* Camera control sequencer parameter 11 */
#define	MT9M111_SEQUENCER_11								0x2D4

/* Camera control sequencer parameter 12 */
#define	MT9M111_SEQUENCER_12								0x2D5

/* AWB parameter 14 */
#define	MT9M111_AWB_14										0x2EF

/* AWB parameter 15 */
#define	MT9M111_AWB_15										0x2F2

/* Colour correction parameter 29 */
#define	MT9M111_COLOR_CORR_29								0x2F4

/* Colour correction parameter 30 */
#define	MT9M111_COLOR_CORR_30								0x2F5

/* Colour correction parameter 31 */
#define	MT9M111_COLOR_CORR_31								0x2F6

/* Colour correction parameter 32 */
#define	MT9M111_COLOR_CORR_32								0x2F7

/* Colour correction parameter 33 */
#define	MT9M111_COLOR_CORR_33								0x2F8

/* Colour correction parameter 34 */
#define	MT9M111_COLOR_CORR_34								0x2F9

/* Colour correction parameter 35 */
#define	MT9M111_COLOR_CORR_35								0x2FA

/* Colour correction parameter 36 */
#define	MT9M111_COLOR_CORR_36								0x2FB

/* Colour correction parameter 37 */
#define	MT9M111_COLOR_CORR_37								0x2FC

/* Colour correction parameter 38 */
#define	MT9M111_COLOR_CORR_38								0x2FD

/* Colour correction parameter 39 */
#define	MT9M111_COLOR_CORR_39								0x2FE

/* Colour correction parameter 40 */
#define	MT9M111_COLOR_CORR_40								0x2FF
