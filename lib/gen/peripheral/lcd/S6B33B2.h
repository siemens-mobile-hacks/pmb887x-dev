#pragma once

#include <bitops.h> // IWYU pragma: export

// S6B33B2
// Samsung S6B33B2 132x162 65k-color STN LCD driver
/* Non operation */
#define	S6B33B2_NOP										0x00

/* Oscillator mode */
#define	S6B33B2_OSCILLATION_MODE						0x02
#define	S6B33B2_OSCILLATION_MODE_OSC					BIT(0)			 // Internal oscillator enable
#define	S6B33B2_OSCILLATION_MODE_EXT					BIT(1)			 // External clock select

/* Display direction and duty */
#define	S6B33B2_DRIVER_OUTPUT_MODE						0x10
#define	S6B33B2_DRIVER_OUTPUT_MODE_SWP					BIT(1)			 // SEGA and SEGC output swap
#define	S6B33B2_DRIVER_OUTPUT_MODE_SDIR					BIT(2)			 // Segment driver direction
#define	S6B33B2_DRIVER_OUTPUT_MODE_DLN					GENMASK(5, 4)	 // Display line number
#define	S6B33B2_DRIVER_OUTPUT_MODE_DLN_SHIFT			4
#define	S6B33B2_DRIVER_OUTPUT_MODE_DLN_DUTY_132			0x0
#define	S6B33B2_DRIVER_OUTPUT_MODE_DLN_DUTY_144			0x10
#define	S6B33B2_DRIVER_OUTPUT_MODE_DLN_DUTY_162			0x20
#define	S6B33B2_DRIVER_OUTPUT_MODE_DLN_DUTY_96			0x30

/* First booster step-up factor */
#define	S6B33B2_DCDC_SELECT								0x20
#define	S6B33B2_DCDC_SELECT_DC1							GENMASK(1, 0)	 // Step-up in normal mode and partial mode 0
#define	S6B33B2_DCDC_SELECT_DC1_SHIFT					0
#define	S6B33B2_DCDC_SELECT_DC2							GENMASK(3, 2)	 // Step-up in partial mode 1
#define	S6B33B2_DCDC_SELECT_DC2_SHIFT					2

/* Bias and second booster step-up */
#define	S6B33B2_BIAS									0x22
#define	S6B33B2_BIAS_BIAS1								GENMASK(1, 0)	 // Bias in normal mode and partial mode 0
#define	S6B33B2_BIAS_BIAS1_SHIFT						0
#define	S6B33B2_BIAS_BIAS2								GENMASK(5, 4)	 // Bias in partial mode 1
#define	S6B33B2_BIAS_BIAS2_SHIFT						4

/* Booster clock division ratio */
#define	S6B33B2_DCDC_CLOCK_DIVISION						0x24
#define	S6B33B2_DCDC_CLOCK_DIVISION_DIV1				GENMASK(1, 0)	 // Division in normal mode and partial mode 0
#define	S6B33B2_DCDC_CLOCK_DIVISION_DIV1_SHIFT			0
#define	S6B33B2_DCDC_CLOCK_DIVISION_DIV2				GENMASK(5, 4)	 // Division in partial mode 1
#define	S6B33B2_DCDC_CLOCK_DIVISION_DIV2_SHIFT			4

/* Booster and op-amp enable */
#define	S6B33B2_DCDC_AMP_ONOFF							0x26
#define	S6B33B2_DCDC_AMP_ONOFF_DCDC1					BIT(0)			 // First booster enable
#define	S6B33B2_DCDC_AMP_ONOFF_DCDC2					BIT(1)			 // Second booster enable
#define	S6B33B2_DCDC_AMP_ONOFF_DCDC3					BIT(2)			 // Third booster enable
#define	S6B33B2_DCDC_AMP_ONOFF_AMP						BIT(3)			 // Op-amp enable

/* Driving voltage temperature slope */
#define	S6B33B2_TEMPERATURE_COMPENSATION				0x28
#define	S6B33B2_TEMPERATURE_COMPENSATION_TCS			GENMASK(1, 0)	 // Temperature compensation slope
#define	S6B33B2_TEMPERATURE_COMPENSATION_TCS_SHIFT		0

/* Contrast in normal mode and partial mode 0 */
#define	S6B33B2_CONTRAST_CONTROL_1						0x2A

/* Contrast in partial mode 1 */
#define	S6B33B2_CONTRAST_CONTROL_2						0x2B

/* Leave standby mode */
#define	S6B33B2_STANDBY_MODE_OFF						0x2C

/* Enter standby mode */
#define	S6B33B2_STANDBY_MODE_ON							0x2D

/* Display RAM burst interface off */
#define	S6B33B2_DDRAM_BURST_MODE_OFF					0x2E

/* Display RAM burst interface on */
#define	S6B33B2_DDRAM_BURST_MODE_ON						0x2F

/* Gray scale mode and sub-group inversion */
#define	S6B33B2_ADDRESSING_MODE							0x30
#define	S6B33B2_ADDRESSING_MODE_SGM						BIT(0)			 // Sub-group inversion enable
#define	S6B33B2_ADDRESSING_MODE_SGP						GENMASK(2, 1)	 // Sub-group phase
#define	S6B33B2_ADDRESSING_MODE_SGP_SHIFT				1
#define	S6B33B2_ADDRESSING_MODE_SGP_SAME				0x0
#define	S6B33B2_ADDRESSING_MODE_SGP_PIXEL_1				0x2
#define	S6B33B2_ADDRESSING_MODE_SGP_PIXEL_2				0x4
#define	S6B33B2_ADDRESSING_MODE_SGP_PIXEL_4				0x6
#define	S6B33B2_ADDRESSING_MODE_SGF						BIT(3)			 // Sub-group frame inversion enable
#define	S6B33B2_ADDRESSING_MODE_DSG						BIT(4)			 // No dummy sub-group
#define	S6B33B2_ADDRESSING_MODE_GSM						GENMASK(6, 5)	 // Gray scale mode
#define	S6B33B2_ADDRESSING_MODE_GSM_SHIFT				5
#define	S6B33B2_ADDRESSING_MODE_GSM_COLOR_65536			0x0
#define	S6B33B2_ADDRESSING_MODE_GSM_COLOR_4096			0x20
#define	S6B33B2_ADDRESSING_MODE_GSM_COLOR_256			0x40
#define	S6B33B2_ADDRESSING_MODE_GSM_COLOR_256_ALT		0x60

/* Row vector sequence */
#define	S6B33B2_ROW_VECTOR_MODE							0x32
#define	S6B33B2_ROW_VECTOR_MODE_VEC						BIT(0)			 // Row vector sequence
#define	S6B33B2_ROW_VECTOR_MODE_INC						GENMASK(3, 1)	 // Row vector increment period
#define	S6B33B2_ROW_VECTOR_MODE_INC_SHIFT				1

/* Polarity inversion period */
#define	S6B33B2_N_BLOCK_INVERSION						0x34
#define	S6B33B2_N_BLOCK_INVERSION_N_BLOCK				GENMASK(4, 0)	 // Inversion period in blocks
#define	S6B33B2_N_BLOCK_INVERSION_N_BLOCK_SHIFT			0
#define	S6B33B2_N_BLOCK_INVERSION_FIP					BIT(6)			 // Two-frame forced inversion period
#define	S6B33B2_N_BLOCK_INVERSION_FIM					BIT(7)			 // Forced inversion enable

/* Frame frequency */
#define	S6B33B2_FRAME_FREQUENCY							0x36
#define	S6B33B2_FRAME_FREQUENCY_LFS						BIT(0)			 // Halved frame frequency

/* Display RAM access mode */
#define	S6B33B2_ENTRY_MODE								0x40
#define	S6B33B2_ENTRY_MODE_RMW							BIT(0)			 // Read-modify-write enable
#define	S6B33B2_ENTRY_MODE_X_Y							BIT(1)			 // X address counter mode
#define	S6B33B2_ENTRY_MODE_MDI							BIT(2)			 // Memory data inversion
#define	S6B33B2_ENTRY_MODE_HL							BIT(3)			 // High and low byte exchange in 256-color 16-bit mode

/* X start and end addresses */
#define	S6B33B2_X_ADDRESS_AREA							0x42

/* Y start and end addresses */
#define	S6B33B2_Y_ADDRESS_AREA							0x43

/* Y address range skipped by the counter */
#define	S6B33B2_RAM_SKIP_AREA							0x45
#define	S6B33B2_RAM_SKIP_AREA_RSK						GENMASK(1, 0)	 // Skipped Y range
#define	S6B33B2_RAM_SKIP_AREA_RSK_SHIFT					0
#define	S6B33B2_RAM_SKIP_AREA_RSK_NONE					0x0
#define	S6B33B2_RAM_SKIP_AREA_RSK_Y_40_43				0x1
#define	S6B33B2_RAM_SKIP_AREA_RSK_Y_3C_47				0x2

/* Display off */
#define	S6B33B2_DISPLAY_OFF								0x50

/* Display on */
#define	S6B33B2_DISPLAY_ON								0x51

/* Display pattern */
#define	S6B33B2_SPECIFIED_DISPLAY_PATTERN				0x53
#define	S6B33B2_SPECIFIED_DISPLAY_PATTERN_SDP			GENMASK(1, 0)	 // Display pattern
#define	S6B33B2_SPECIFIED_DISPLAY_PATTERN_SDP_SHIFT		0
#define	S6B33B2_SPECIFIED_DISPLAY_PATTERN_SDP_NORMAL	0x0
#define	S6B33B2_SPECIFIED_DISPLAY_PATTERN_SDP_REVERSE	0x1
#define	S6B33B2_SPECIFIED_DISPLAY_PATTERN_SDP_ALL_OFF	0x2
#define	S6B33B2_SPECIFIED_DISPLAY_PATTERN_SDP_ALL_ON	0x3

/* Partial display mode */
#define	S6B33B2_PARTIAL_DISPLAY_MODE					0x55
#define	S6B33B2_PARTIAL_DISPLAY_MODE_PT					BIT(0)			 // Partial display enable
#define	S6B33B2_PARTIAL_DISPLAY_MODE_PDM				BIT(1)			 // Partial mode 1

/* Partial display start line */
#define	S6B33B2_PARTIAL_DISPLAY_START_LINE				0x56

/* Partial display end line */
#define	S6B33B2_PARTIAL_DISPLAY_END_LINE				0x57

/* Scroll mode, area lines, and lower fixed lines */
#define	S6B33B2_AREA_SCROLL_MODE						0x59
#define	S6B33B2_AREA_SCROLL_MODE_SCM					GENMASK(1, 0)	 // Scroll mode
#define	S6B33B2_AREA_SCROLL_MODE_SCM_SHIFT				0
#define	S6B33B2_AREA_SCROLL_MODE_SCM_ENTIRE				0x0
#define	S6B33B2_AREA_SCROLL_MODE_SCM_UPPER				0x1
#define	S6B33B2_AREA_SCROLL_MODE_SCM_LOWER				0x2
#define	S6B33B2_AREA_SCROLL_MODE_SCM_CENTER				0x3

/* Scroll start line */
#define	S6B33B2_SCROLL_START_LINE						0x5A

/* 4096-color data format A */
#define	S6B33B2_DATA_FORMAT_A							0x60

/* 4096-color data format B */
#define	S6B33B2_DATA_FORMAT_B							0x61

/* OTP mode off */
#define	S6B33B2_OTP_MODE_OFF							0xEA

/* OTP mode on */
#define	S6B33B2_OTP_MODE_ON								0xEB

/* Offset volume */
#define	S6B33B2_OFFSET_VOLUME							0xED

/* OTP write enable */
#define	S6B33B2_OTP_WRITE_ENABLE						0xEF

/* Test mode 6 */
#define	S6B33B2_TEST_MODE_6								0xF9

/* Test mode 5 */
#define	S6B33B2_TEST_MODE_5								0xFA

/* Test mode 4 */
#define	S6B33B2_TEST_MODE_4								0xFB

/* Display data byte count for 3-pin SPI */
#define	S6B33B2_SET_DISPLAY_DATA_LENGTH					0xFC

/* Test mode 3 */
#define	S6B33B2_TEST_MODE_3								0xFD

/* Test mode 2 */
#define	S6B33B2_TEST_MODE_2								0xFE

/* Test mode 1 */
#define	S6B33B2_TEST_MODE_1								0xFF
