#pragma once

#include <bitops.h> // IWYU pragma: export

// OV9650
// OmniVision OV9650 1.3 megapixel CMOS image sensor
#define	OV9650_I2C_ADDR					0x30

/* AGC gain control */
#define	OV9650_GAIN						0x00

/* AWB blue channel gain */
#define	OV9650_BLUE						0x01

/* AWB red channel gain */
#define	OV9650_RED						0x02

/* Vertical frame control */
#define	OV9650_VREF						0x03

/* Common control 1 */
#define	OV9650_COM1						0x04
#define	OV9650_COM1_AEC					GENMASK(1, 0)	 // Exposure AEC[1:0]
#define	OV9650_COM1_AEC_SHIFT			0

/* U/B average level */
#define	OV9650_BAVE						0x05

/* Y/Gb average level */
#define	OV9650_GEAVE					0x06

/* V/R average level */
#define	OV9650_RAVE						0x08

/* Common control 2 */
#define	OV9650_COM2						0x09

/* Product ID MSB */
#define	OV9650_PID						0x0A

/* Product ID LSB */
#define	OV9650_VER						0x0B

/* Common control 3 */
#define	OV9650_COM3						0x0C

/* Common control 4 */
#define	OV9650_COM4						0x0D

/* Common control 5 */
#define	OV9650_COM5						0x0E

/* Common control 6 */
#define	OV9650_COM6						0x0F

/* Exposure value AEC[9:2] */
#define	OV9650_AECH						0x10

/* Internal clock */
#define	OV9650_CLKRC					0x11
#define	OV9650_CLKRC_PRESCALER			GENMASK(5, 0)	 // Internal clock divider minus one
#define	OV9650_CLKRC_PRESCALER_SHIFT	0
#define	OV9650_CLKRC_DIRECT				BIT(6)			 // Use the input clock directly
#define	OV9650_CLKRC_DOUBLE				BIT(7)			 // Double clock option

/* Common control 7 */
#define	OV9650_COM7						0x12
#define	OV9650_COM7_RAW					BIT(0)			 // Raw RGB output
#define	OV9650_COM7_RGB					BIT(2)			 // RGB output
#define	OV9650_COM7_QCIF				BIT(3)			 // QCIF output
#define	OV9650_COM7_QVGA				BIT(4)			 // QVGA output
#define	OV9650_COM7_CIF					BIT(5)			 // CIF output
#define	OV9650_COM7_VGA					BIT(6)			 // VGA output
#define	OV9650_COM7_RESET				BIT(7)			 // Reset all registers

/* Common control 8 */
#define	OV9650_COM8						0x13
#define	OV9650_COM8_AEC					BIT(0)			 // AEC enable
#define	OV9650_COM8_AWB					BIT(1)			 // AWB enable
#define	OV9650_COM8_AGC					BIT(2)			 // AGC enable
#define	OV9650_COM8_BANDING				BIT(5)			 // Banding filter enable
#define	OV9650_COM8_AEC_STEP			BIT(6)			 // Unlimited AEC step
#define	OV9650_COM8_FAST				BIT(7)			 // Fast AGC/AEC

/* Common control 9 */
#define	OV9650_COM9						0x14

/* Common control 10 */
#define	OV9650_COM10					0x15
#define	OV9650_COM10_HSYNC_NEG			BIT(0)			 // HSYNC negative
#define	OV9650_COM10_VSYNC_NEG			BIT(1)			 // VSYNC negative
#define	OV9650_COM10_HREF_REV			BIT(3)			 // HREF reverse
#define	OV9650_COM10_PCLK_REV			BIT(4)			 // PCLK reverse
#define	OV9650_COM10_PCLK_GATED			BIT(5)			 // No PCLK in horizontal blanking
#define	OV9650_COM10_HSYNC				BIT(6)			 // HSYNC instead of HREF

/* Horizontal frame start */
#define	OV9650_HSTART					0x17

/* Horizontal frame end */
#define	OV9650_HSTOP					0x18

/* Vertical frame start */
#define	OV9650_VSTRT					0x19

/* Vertical frame end */
#define	OV9650_VSTOP					0x1A

/* Data format pixel delay */
#define	OV9650_PSHFT					0x1B

/* Manufacturer ID high */
#define	OV9650_MIDH						0x1C

/* Manufacturer ID low */
#define	OV9650_MIDL						0x1D

/* Mirror and vertical flip */
#define	OV9650_MVFP						0x1E
#define	OV9650_MVFP_VFLIP				BIT(4)			 // Vertical flip
#define	OV9650_MVFP_MIRROR				BIT(5)			 // Mirror image

/* Reserved */
#define	OV9650_LAEC						0x1F

/* B channel ADC offset */
#define	OV9650_BOS						0x20

/* Gb channel ADC offset */
#define	OV9650_GBOS						0x21

/* Gr channel ADC offset */
#define	OV9650_GROS						0x22

/* R channel ADC offset */
#define	OV9650_ROS						0x23

/* AGC/AEC stable region upper limit */
#define	OV9650_AEW						0x24

/* AGC/AEC stable region lower limit */
#define	OV9650_AEB						0x25

/* AGC/AEC fast mode region */
#define	OV9650_VPT						0x26

/* B channel output bias */
#define	OV9650_BBIAS					0x27

/* Gb channel output bias */
#define	OV9650_GBBIAS					0x28

/* Dummy pixel insert MSB */
#define	OV9650_EXHCH					0x2A
#define	OV9650_EXHCH_HSYNC_RISE			GENMASK(1, 0)	 // HSYNC rising edge delay MSB
#define	OV9650_EXHCH_HSYNC_RISE_SHIFT	0
#define	OV9650_EXHCH_HSYNC_FALL			GENMASK(3, 2)	 // HSYNC falling edge delay MSB
#define	OV9650_EXHCH_HSYNC_FALL_SHIFT	2
#define	OV9650_EXHCH_DUMMY				GENMASK(6, 4)	 // Dummy pixel insert MSB
#define	OV9650_EXHCH_DUMMY_SHIFT		4

/* Dummy pixel insert LSB */
#define	OV9650_EXHCL					0x2B

/* R channel output bias */
#define	OV9650_RBIAS					0x2C

/* Dummy line insert LSB */
#define	OV9650_ADVFL					0x2D

/* Dummy line insert MSB */
#define	OV9650_ADVFH					0x2E

/* Y/G channel average */
#define	OV9650_YAVE						0x2F

/* HSYNC rising edge delay */
#define	OV9650_HSYST					0x30

/* HSYNC falling edge delay */
#define	OV9650_HSYEN					0x31

/* HREF control */
#define	OV9650_HREF						0x32

/* Reserved */
#define	OV9650_CHLF						0x33

/* Reserved */
#define	OV9650_ARBLM					0x34

/* Reserved */
#define	OV9650_ADC						0x37

/* Reserved */
#define	OV9650_ACOM						0x38

/* ADC offset control */
#define	OV9650_OFON						0x39

/* Line buffer test option */
#define	OV9650_TSLB						0x3A

/* Common control 11 */
#define	OV9650_COM11					0x3B

/* Common control 12 */
#define	OV9650_COM12					0x3C

/* Common control 13 */
#define	OV9650_COM13					0x3D

/* Common control 14 */
#define	OV9650_COM14					0x3E

/* Edge enhancement */
#define	OV9650_EDGE						0x3F

/* Common control 15 */
#define	OV9650_COM15					0x40

/* Common control 16 */
#define	OV9650_COM16					0x41

/* Common control 17 */
#define	OV9650_COM17					0x42

/* Matrix coefficient 1 */
#define	OV9650_MTX1						0x4F

/* Matrix coefficient 2 */
#define	OV9650_MTX2						0x50

/* Matrix coefficient 3 */
#define	OV9650_MTX3						0x51

/* Matrix coefficient 4 */
#define	OV9650_MTX4						0x52

/* Matrix coefficient 5 */
#define	OV9650_MTX5						0x53

/* Matrix coefficient 6 */
#define	OV9650_MTX6						0x54

/* Matrix coefficient 7 */
#define	OV9650_MTX7						0x55

/* Matrix coefficient 8 */
#define	OV9650_MTX8						0x56

/* Matrix coefficient 9 */
#define	OV9650_MTX9						0x57

/* Matrix coefficient signs */
#define	OV9650_MTXS						0x58

/* Lens correction 1 */
#define	OV9650_LCC1						0x62

/* Lens correction 2 */
#define	OV9650_LCC2						0x63

/* Lens correction 3 */
#define	OV9650_LCC3						0x64

/* Lens correction 4 */
#define	OV9650_LCC4						0x65

/* Lens correction 5 */
#define	OV9650_LCC5						0x66

/* Manual U value */
#define	OV9650_MANU						0x67

/* Manual V value */
#define	OV9650_MANV						0x68

/* Manual banding and pre-gain */
#define	OV9650_HV						0x69

/* Manual banding filter value */
#define	OV9650_MBD						0x6A

/* PLL control */
#define	OV9650_DBLV						0x6B

/* Common control 21 */
#define	OV9650_COM21					0x8B

/* Common control 22 */
#define	OV9650_COM22					0x8C

/* Common control 23 */
#define	OV9650_COM23					0x8D
#define	OV9650_COM23_COLOR_GAIN			BIT(1)			 // Digital colour gain enable
#define	OV9650_COM23_COLOR_BAR			BIT(4)			 // Colour bar test mode

/* Common control 24 */
#define	OV9650_COM24					0x8E

/* Digital BLC offset sign */
#define	OV9650_DBLC1					0x8F

/* Digital BLC B offset */
#define	OV9650_DBLC_B					0x90

/* Digital BLC R offset */
#define	OV9650_DBLC_R					0x91

/* Dummy line LSB */
#define	OV9650_DM_LNL					0x92

/* Dummy line MSB */
#define	OV9650_DM_LNH					0x93

/* Lens correction B control */
#define	OV9650_LCCFB					0x9D

/* Lens correction R control */
#define	OV9650_LCCFR					0x9E

/* Exposure value AEC[15:10] */
#define	OV9650_AECHM					0xA1
#define	OV9650_AECHM_AEC				GENMASK(5, 0)	 // Exposure AEC[15:10]
#define	OV9650_AECHM_AEC_SHIFT			0

/* 50 Hz banding step */
#define	OV9650_BD50ST					0xA2

/* 60 Hz banding step */
#define	OV9650_BD60ST					0xA3

/* Common control 25 */
#define	OV9650_COM25					0xA4

/* Common control 26 */
#define	OV9650_COM26					0xA5

/* Reserved */
#define	OV9650_G_GAIN					0xA6

/* Reserved */
#define	OV9650_VGA_ST					0xA7
