#pragma once

#include <bitops.h> // IWYU pragma: export

// D1094XX
// Dialog Mozart and ST Twigo4 Power ASIC register superset
#define	D1094XX_I2C_ADDR								0x31

/* Device identification and revision */
#define	D1094XX_IDENTIFICATION							0x00
#define	D1094XX_IDENTIFICATION_MODEL					GENMASK(2, 0)	 // Base model code
#define	D1094XX_IDENTIFICATION_MODEL_SHIFT				0
#define	D1094XX_IDENTIFICATION_REVISION					GENMASK(6, 3)	 // Hardware revision code
#define	D1094XX_IDENTIFICATION_REVISION_SHIFT			3
#define	D1094XX_IDENTIFICATION_VENDOR					BIT(7)			 // Silicon vendor: 0 is ST Twigo4, 1 is Dialog Mozart
#define	D1094XX_IDENTIFICATION_VENDOR_ST				0x0
#define	D1094XX_IDENTIFICATION_VENDOR_DIALOG			0x80

/* First interrupt-status byte */
#define	D1094XX_IRQ_STATUS_1							0x01
#define	D1094XX_IRQ_STATUS_1_CHARGER					BIT(0)			 // Charger connected
#define	D1094XX_IRQ_STATUS_1_OVER_TEMP					BIT(2)			 // PMIC overtemperature
#define	D1094XX_IRQ_STATUS_1_CHARGE_MEASURED			BIT(3)			 // CHARGE_STATUS measurement complete
#define	D1094XX_IRQ_STATUS_1_UV_AUDIO_REGA				BIT(5)			 // Audio regulator A undervoltage

/* Second interrupt-status byte */
#define	D1094XX_IRQ_STATUS_2							0x02
#define	D1094XX_IRQ_STATUS_2_UV_SIM_REGA				BIT(0)			 // SIM regulator A undervoltage
#define	D1094XX_IRQ_STATUS_2_SUPPLY_SHORT				BIT(1)			 // Supply short circuit
#define	D1094XX_IRQ_STATUS_2_UNEXP_CHARGE				BIT(2)			 // Unexpected charging
#define	D1094XX_IRQ_STATUS_2_USB_PRESENT				BIT(4)			 // USB supply present
#define	D1094XX_IRQ_STATUS_2_VBATT_OV					BIT(5)			 // Battery overvoltage

/* First interrupt-mask byte */
#define	D1094XX_IRQ_MASK_1								0x03
#define	D1094XX_IRQ_MASK_1_VALUE						GENMASK(7, 0)	 // Interrupt mask bits
#define	D1094XX_IRQ_MASK_1_VALUE_SHIFT					0

/* Second interrupt-mask byte */
#define	D1094XX_IRQ_MASK_2								0x04
#define	D1094XX_IRQ_MASK_2_VALUE						GENMASK(7, 0)	 // Interrupt mask bits
#define	D1094XX_IRQ_MASK_2_VALUE_SHIFT					0

/* Latched shutdown reasons, cleared on read */
#define	D1094XX_TURNOFF_REASON							0x05
#define	D1094XX_TURNOFF_REASON_VBATT_OV					BIT(0)			 // Battery overvoltage
#define	D1094XX_TURNOFF_REASON_WATCHDOG_LATE			BIT(1)			 // Watchdog timeout expired
#define	D1094XX_TURNOFF_REASON_WATCHDOG_EARLY			BIT(2)			 // Watchdog serviced too early
#define	D1094XX_TURNOFF_REASON_POWEROFF					BIT(3)			 // Shutdown requested by POWER.POWEROFF
#define	D1094XX_TURNOFF_REASON_UV_VREG1					BIT(4)			 // VREG1 undervoltage
#define	D1094XX_TURNOFF_REASON_UV_VREG2A				BIT(5)			 // VREG2A undervoltage
#define	D1094XX_TURNOFF_REASON_UV_VREG3					BIT(6)			 // VREG3 undervoltage

/* Primary regulator enables */
#define	D1094XX_SUPPLY_ENABLE_1							0x06
#define	D1094XX_SUPPLY_ENABLE_1_VREG1_EN				BIT(0)			 // Enable regulator VREG1
#define	D1094XX_SUPPLY_ENABLE_1_VREG2B_EN				BIT(1)			 // Enable regulator VREG2B
#define	D1094XX_SUPPLY_ENABLE_1_VREGMEM1_EN				BIT(2)			 // Enable memory regulator 1
#define	D1094XX_SUPPLY_ENABLE_1_VREGMEM2_EN				BIT(3)			 // Enable memory regulator 2
#define	D1094XX_SUPPLY_ENABLE_1_VSIMREGA_EN				BIT(4)			 // Enable SIM regulator A
#define	D1094XX_SUPPLY_ENABLE_1_VSIMREGB_EN				BIT(5)			 // Enable SIM regulator B
#define	D1094XX_SUPPLY_ENABLE_1_VAUDREGA_EN				BIT(6)			 // Enable audio regulator A
#define	D1094XX_SUPPLY_ENABLE_1_VAUDREGB_EN				BIT(7)			 // Enable audio regulator B

/* Auxiliary regulator enables */
#define	D1094XX_SUPPLY_ENABLE_2							0x07
#define	D1094XX_SUPPLY_ENABLE_2_VREGUSB_EN				BIT(0)			 // Enable USB regulator
#define	D1094XX_SUPPLY_ENABLE_2_USBHS1_EN				BIT(1)			 // Enable the USBHS1 output
#define	D1094XX_SUPPLY_ENABLE_2_VBOOST_EN				BIT(2)			 // Enable VBOOST supply; integrated on D1601xx
#define	D1094XX_SUPPLY_ENABLE_2_VBUCK_EN				BIT(3)			 // Enable the VBUCK step-down converter
#define	D1094XX_SUPPLY_ENABLE_2_MICBIAS_EN				BIT(4)			 // Enable the microphone bias on legacy D1094 revisions

/* RF regulator enables */
#define	D1094XX_SUPPLY_ENABLE_3							0x08
#define	D1094XX_SUPPLY_ENABLE_3_VRF1_EN					BIT(0)			 // Enable RF regulator 1 under REGISTER control
#define	D1094XX_SUPPLY_ENABLE_3_VRF2_EN					BIT(1)			 // Enable RF regulator 2 under REGISTER control
#define	D1094XX_SUPPLY_ENABLE_3_VRF3_EN					BIT(2)			 // Enable RF regulator 3 under REGISTER control
#define	D1094XX_SUPPLY_ENABLE_3_VRF1_CONTROL			BIT(3)			 // RF regulator 1 switched by the SLEEP1_N and SLEEP2_N inputs or by VRF1_EN
#define	D1094XX_SUPPLY_ENABLE_3_VRF1_CONTROL_PIN		0x0
#define	D1094XX_SUPPLY_ENABLE_3_VRF1_CONTROL_REGISTER	0x8
#define	D1094XX_SUPPLY_ENABLE_3_VRF2_CONTROL			BIT(4)			 // RF regulator 2 switched by the RF2EN input or by VRF2_EN
#define	D1094XX_SUPPLY_ENABLE_3_VRF2_CONTROL_PIN		0x0
#define	D1094XX_SUPPLY_ENABLE_3_VRF2_CONTROL_REGISTER	0x10
#define	D1094XX_SUPPLY_ENABLE_3_VRF3_CONTROL			BIT(5)			 // RF regulator 3 switched by the RF3EN input or by VRF3_EN
#define	D1094XX_SUPPLY_ENABLE_3_VRF3_CONTROL_PIN		0x0
#define	D1094XX_SUPPLY_ENABLE_3_VRF3_CONTROL_REGISTER	0x20

/* Primary regulator voltages */
#define	D1094XX_SUPPLY_VOLTAGE_1						0x09
#define	D1094XX_SUPPLY_VOLTAGE_1_VREG1					BIT(0)			 // VREG1 voltage
#define	D1094XX_SUPPLY_VOLTAGE_1_VREG1_2650MV			0x0
#define	D1094XX_SUPPLY_VOLTAGE_1_VREG1_2900MV			0x1
#define	D1094XX_SUPPLY_VOLTAGE_1_VREG2B					GENMASK(3, 1)	 // VREG2B voltage
#define	D1094XX_SUPPLY_VOLTAGE_1_VREG2B_SHIFT			1
#define	D1094XX_SUPPLY_VOLTAGE_1_VREG2B_1300MV			0x2
#define	D1094XX_SUPPLY_VOLTAGE_1_VREG2B_1400MV			0x4
#define	D1094XX_SUPPLY_VOLTAGE_1_VREG2B_1500MV			0x6
#define	D1094XX_SUPPLY_VOLTAGE_1_VREG2A					GENMASK(6, 4)	 // VREG2A voltage
#define	D1094XX_SUPPLY_VOLTAGE_1_VREG2A_SHIFT			4
#define	D1094XX_SUPPLY_VOLTAGE_1_VREG2A_1300MV			0x10
#define	D1094XX_SUPPLY_VOLTAGE_1_VREG2A_1400MV			0x20
#define	D1094XX_SUPPLY_VOLTAGE_1_VREG2A_1500MV			0x30
#define	D1094XX_SUPPLY_VOLTAGE_1_VREG3					BIT(7)			 // VREG3 voltage
#define	D1094XX_SUPPLY_VOLTAGE_1_VREG3_2500MV			0x0
#define	D1094XX_SUPPLY_VOLTAGE_1_VREG3_2650MV			0x80

/* Secondary regulator voltages */
#define	D1094XX_SUPPLY_VOLTAGE_2						0x0A
#define	D1094XX_SUPPLY_VOLTAGE_2_VREGMEM1				BIT(0)			 // Memory regulator 1 voltage
#define	D1094XX_SUPPLY_VOLTAGE_2_VREGMEM1_1800MV		0x0
#define	D1094XX_SUPPLY_VOLTAGE_2_VREGMEM1_2500MV		0x1
#define	D1094XX_SUPPLY_VOLTAGE_2_VSIMREGA				BIT(1)			 // SIM regulator A voltage
#define	D1094XX_SUPPLY_VOLTAGE_2_VSIMREGA_1800MV		0x0
#define	D1094XX_SUPPLY_VOLTAGE_2_VSIMREGA_2900MV		0x2
#define	D1094XX_SUPPLY_VOLTAGE_2_VSIMREGB				BIT(2)			 // SIM regulator B voltage
#define	D1094XX_SUPPLY_VOLTAGE_2_VSIMREGB_1800MV		0x0
#define	D1094XX_SUPPLY_VOLTAGE_2_VSIMREGB_2900MV		0x4
#define	D1094XX_SUPPLY_VOLTAGE_2_VBUCK					BIT(3)			 // VBUCK step-down converter voltage
#define	D1094XX_SUPPLY_VOLTAGE_2_VBUCK_1500MV			0x0
#define	D1094XX_SUPPLY_VOLTAGE_2_VBUCK_2100MV			0x8

/* RF regulator voltages */
#define	D1094XX_SUPPLY_VOLTAGE_3						0x0B
#define	D1094XX_SUPPLY_VOLTAGE_3_VRF1					GENMASK(1, 0)	 // RF regulator 1 voltage
#define	D1094XX_SUPPLY_VOLTAGE_3_VRF1_SHIFT				0
#define	D1094XX_SUPPLY_VOLTAGE_3_VRF1_2500MV			0x0
#define	D1094XX_SUPPLY_VOLTAGE_3_VRF1_2700MV			0x1
#define	D1094XX_SUPPLY_VOLTAGE_3_VRF1_2850MV			0x2
#define	D1094XX_SUPPLY_VOLTAGE_3_VRF2					GENMASK(3, 2)	 // RF regulator 2 voltage
#define	D1094XX_SUPPLY_VOLTAGE_3_VRF2_SHIFT				2
#define	D1094XX_SUPPLY_VOLTAGE_3_VRF2_1500MV			0x0
#define	D1094XX_SUPPLY_VOLTAGE_3_VRF2_2700MV			0x4
#define	D1094XX_SUPPLY_VOLTAGE_3_VRF2_2850MV			0x8
#define	D1094XX_SUPPLY_VOLTAGE_3_VRF3					GENMASK(5, 4)	 // RF regulator 3 voltage
#define	D1094XX_SUPPLY_VOLTAGE_3_VRF3_SHIFT				4
#define	D1094XX_SUPPLY_VOLTAGE_3_VRF3_1800MV			0x0
#define	D1094XX_SUPPLY_VOLTAGE_3_VRF3_2700MV			0x10
#define	D1094XX_SUPPLY_VOLTAGE_3_VRF3_2850MV			0x20

/* LED channel enables */
#define	D1094XX_LIGHT_ENABLE							0x0C
#define	D1094XX_LIGHT_ENABLE_LED1_EN					BIT(0)			 // Enable LED channel 1
#define	D1094XX_LIGHT_ENABLE_LED2_EN					BIT(1)			 // Enable LED channel 2
#define	D1094XX_LIGHT_ENABLE_LED3_EN					BIT(2)			 // Enable LED channel 3

/* Watchdog and shutdown control */
#define	D1094XX_POWER									0x0E
#define	D1094XX_POWER_WDT_TIME							GENMASK(1, 0)	 // Watchdog timeout
#define	D1094XX_POWER_WDT_TIME_SHIFT					0
#define	D1094XX_POWER_WDT_TIME_3S						0x0
#define	D1094XX_POWER_WDT_TIME_6S						0x1
#define	D1094XX_POWER_WDT_TIME_12S						0x2
#define	D1094XX_POWER_WDT_TIME_24S						0x3
#define	D1094XX_POWER_POWEROFF							BIT(2)			 // Request system shutdown

/* Battery-charger control */
#define	D1094XX_CHARGE_CONTROL							0x10
#define	D1094XX_CHARGE_CONTROL_CURRENT					GENMASK(1, 0)	 // Charge current
#define	D1094XX_CHARGE_CONTROL_CURRENT_SHIFT			0
#define	D1094XX_CHARGE_CONTROL_CURRENT_75MA				0x0
#define	D1094XX_CHARGE_CONTROL_CURRENT_150MA			0x1
#define	D1094XX_CHARGE_CONTROL_CURRENT_300MA			0x2
#define	D1094XX_CHARGE_CONTROL_CURRENT_400MA			0x3
#define	D1094XX_CHARGE_CONTROL_CHARGE_EN				BIT(3)			 // Enable battery charging
#define	D1094XX_CHARGE_CONTROL_CURRENT_EN				BIT(7)			 // Enable programmed charge current

/* Charge-current measurement */
#define	D1094XX_CHARGE_STATUS							0x11
#define	D1094XX_CHARGE_STATUS_CURRENT					GENMASK(7, 0)	 // Raw current; firmware maps <0x1F to 0, otherwise ((value >> 5) + 1) x 200 mA
#define	D1094XX_CHARGE_STATUS_CURRENT_SHIFT				0

/* Light PWM channel 1 level */
#define	D1094XX_LIGHT_PWM1								0x12
#define	D1094XX_LIGHT_PWM1_LEVEL						GENMASK(6, 0)	 // PWM level from 0 to 80
#define	D1094XX_LIGHT_PWM1_LEVEL_SHIFT					0

/* Light PWM channel 2 level */
#define	D1094XX_LIGHT_PWM2								0x13
#define	D1094XX_LIGHT_PWM2_LEVEL						GENMASK(6, 0)	 // PWM level from 0 to 80
#define	D1094XX_LIGHT_PWM2_LEVEL_SHIFT					0

/* LED outputs and PWM control */
#define	D1094XX_LIGHT_CONTROL							0x14
#define	D1094XX_LIGHT_CONTROL_LED1_EN					BIT(0)			 // Enable LED output 1
#define	D1094XX_LIGHT_CONTROL_LED_PATTERN_EN			BIT(1)			 // Drive the LED outputs from LED_PATTERN_1..5
#define	D1094XX_LIGHT_CONTROL_LED2_EN					BIT(2)			 // Enable LED output 2
#define	D1094XX_LIGHT_CONTROL_PWM1_EN					BIT(3)			 // Enable light PWM channel 1
#define	D1094XX_LIGHT_CONTROL_PWM2_EN					BIT(4)			 // Enable light PWM channel 2
#define	D1094XX_LIGHT_CONTROL_MASTER_EN					BIT(5)			 // Light enable that firmware sets alone on old revisions; D1094ED drives LIGHT_PWM1 without it

/* D1601xx LED1/LED2 blink-pattern byte 1 */
#define	D1094XX_LED_PATTERN_1							0x15
#define	D1094XX_LED_PATTERN_1_VALUE						GENMASK(7, 0)	 // Pattern bits
#define	D1094XX_LED_PATTERN_1_VALUE_SHIFT				0

/* D1601xx LED1/LED2 blink-pattern byte 2 */
#define	D1094XX_LED_PATTERN_2							0x16
#define	D1094XX_LED_PATTERN_2_VALUE						GENMASK(7, 0)	 // Pattern bits
#define	D1094XX_LED_PATTERN_2_VALUE_SHIFT				0

/* D1601xx LED1/LED2 blink-pattern byte 3 */
#define	D1094XX_LED_PATTERN_3							0x17
#define	D1094XX_LED_PATTERN_3_VALUE						GENMASK(7, 0)	 // Pattern bits
#define	D1094XX_LED_PATTERN_3_VALUE_SHIFT				0

/* D1601xx LED1/LED2 blink-pattern byte 4 */
#define	D1094XX_LED_PATTERN_4							0x18
#define	D1094XX_LED_PATTERN_4_VALUE						GENMASK(7, 0)	 // Pattern bits
#define	D1094XX_LED_PATTERN_4_VALUE_SHIFT				0

/* D1601xx LED1/LED2 blink-pattern byte 5 */
#define	D1094XX_LED_PATTERN_5							0x19
#define	D1094XX_LED_PATTERN_5_VALUE						GENMASK(7, 0)	 // Pattern bits
#define	D1094XX_LED_PATTERN_5_VALUE_SHIFT				0

/* Dynamic-power-supply control */
#define	D1094XX_DDPS_CONTROL							0x20
#define	D1094XX_DDPS_CONTROL_VALUE						GENMASK(7, 0)	 // Raw control value
#define	D1094XX_DDPS_CONTROL_VALUE_SHIFT				0

/* Amplifier path 0 gain */
#define	D1094XX_AMPLIFIER_GAIN_0						0x40
#define	D1094XX_AMPLIFIER_GAIN_0_LEVEL					GENMASK(7, 0)	 // Gain code
#define	D1094XX_AMPLIFIER_GAIN_0_LEVEL_SHIFT			0

/* Amplifier path 1 gain */
#define	D1094XX_AMPLIFIER_GAIN_1						0x41
#define	D1094XX_AMPLIFIER_GAIN_1_LEVEL					GENMASK(7, 0)	 // Gain code
#define	D1094XX_AMPLIFIER_GAIN_1_LEVEL_SHIFT			0

/* Mono audio-path control */
#define	D1094XX_MONO_CONTROL							0x42
#define	D1094XX_MONO_CONTROL_RINGIN						BIT(2)			 // Route the RINGIN ringer input
#define	D1094XX_MONO_CONTROL_KEY_CLICK_EN				BIT(3)			 // Enable key-click generator

/* Stereo audio-path control */
#define	D1094XX_STEREO_CONTROL							0x43
#define	D1094XX_STEREO_CONTROL_RINGIN					BIT(2)			 // Route the RINGIN ringer input

/* Amplifier path 2 and tone level */
#define	D1094XX_AMPLIFIER_GAIN_2						0x44
#define	D1094XX_AMPLIFIER_GAIN_2_GAIN					GENMASK(5, 0)	 // Amplifier gain code
#define	D1094XX_AMPLIFIER_GAIN_2_GAIN_SHIFT				0
#define	D1094XX_AMPLIFIER_GAIN_2_TONE_LEVEL				GENMASK(7, 6)	 // Key-click and ringing tone level
#define	D1094XX_AMPLIFIER_GAIN_2_TONE_LEVEL_SHIFT		6

/* Amplifier path 3 gain */
#define	D1094XX_AMPLIFIER_GAIN_3						0x45
#define	D1094XX_AMPLIFIER_GAIN_3_LEVEL					GENMASK(7, 0)	 // Gain code
#define	D1094XX_AMPLIFIER_GAIN_3_LEVEL_SHIFT			0

/* Key-click and ringing tone generator control */
#define	D1094XX_TONE_CONTROL							0x46
#define	D1094XX_TONE_CONTROL_DURATION					GENMASK(4, 0)	 // Key-click duration code
#define	D1094XX_TONE_CONTROL_DURATION_SHIFT				0
#define	D1094XX_TONE_CONTROL_MODULATION					GENMASK(6, 5)	 // Tone modulation mode
#define	D1094XX_TONE_CONTROL_MODULATION_SHIFT			5

/* Vibra drive level */
#define	D1094XX_VIBRA									0x47
#define	D1094XX_VIBRA_LEVEL								GENMASK(7, 0)	 // Drive level code
#define	D1094XX_VIBRA_LEVEL_SHIFT						0

/* First push-pull amplifier route */
#define	D1094XX_PP_AMPLIFIER_1							0x48
#define	D1094XX_PP_AMPLIFIER_1_PATH_1_GAIN				GENMASK(2, 0)	 // First path gain code from 0 to 4, 6 dB per step
#define	D1094XX_PP_AMPLIFIER_1_PATH_1_GAIN_SHIFT		0
#define	D1094XX_PP_AMPLIFIER_1_PATH_1_EN				BIT(3)			 // Enable first path
#define	D1094XX_PP_AMPLIFIER_1_PATH_2_GAIN				GENMASK(6, 4)	 // Second path gain code from 0 to 4
#define	D1094XX_PP_AMPLIFIER_1_PATH_2_GAIN_SHIFT		4
#define	D1094XX_PP_AMPLIFIER_1_PATH_2_EN				BIT(7)			 // Enable second path

/* Audio switch-mux path 1 */
#define	D1094XX_SWITCH_MUX_1							0x49
#define	D1094XX_SWITCH_MUX_1_PATH_1_INPUT				GENMASK(3, 0)	 // First push-pull path input
#define	D1094XX_SWITCH_MUX_1_PATH_1_INPUT_SHIFT			0
#define	D1094XX_SWITCH_MUX_1_PATH_1_INPUT_MIC1			0x2
#define	D1094XX_SWITCH_MUX_1_PATH_2_INPUT				GENMASK(7, 4)	 // Second push-pull path input
#define	D1094XX_SWITCH_MUX_1_PATH_2_INPUT_SHIFT			4
#define	D1094XX_SWITCH_MUX_1_PATH_2_INPUT_MIC1			0x20

/* First push-pull route selection */
#define	D1094XX_PP_ROUTE_1								0x4A
#define	D1094XX_PP_ROUTE_1_VALUE						GENMASK(3, 0)	 // Gain code from 0 to 8, 3 dB per step
#define	D1094XX_PP_ROUTE_1_VALUE_SHIFT					0

/* Audio ADC control */
#define	D1094XX_ADC_CONTROL								0x4B
#define	D1094XX_ADC_CONTROL_EN							BIT(6)			 // Enable the ADC

/* Second push-pull amplifier route */
#define	D1094XX_PP_AMPLIFIER_2							0x4C
#define	D1094XX_PP_AMPLIFIER_2_PATH_1_GAIN				GENMASK(2, 0)	 // First path gain code from 0 to 4
#define	D1094XX_PP_AMPLIFIER_2_PATH_1_GAIN_SHIFT		0
#define	D1094XX_PP_AMPLIFIER_2_PATH_1_EN				BIT(3)			 // Enable first path
#define	D1094XX_PP_AMPLIFIER_2_PATH_2_GAIN				GENMASK(6, 4)	 // Second path gain code from 0 to 4
#define	D1094XX_PP_AMPLIFIER_2_PATH_2_GAIN_SHIFT		4
#define	D1094XX_PP_AMPLIFIER_2_PATH_2_EN				BIT(7)			 // Enable second path

/* Audio switch-mux path 2 */
#define	D1094XX_SWITCH_MUX_2							0x4D
#define	D1094XX_SWITCH_MUX_2_VALUE						GENMASK(5, 0)	 // Mux control value
#define	D1094XX_SWITCH_MUX_2_VALUE_SHIFT				0
#define	D1094XX_SWITCH_MUX_2_MICBIAS_EN					BIT(6)			 // Enable the microphone bias on later revisions

/* Second push-pull route selection */
#define	D1094XX_PP_ROUTE_2								0x4E
#define	D1094XX_PP_ROUTE_2_VALUE						GENMASK(3, 0)	 // Gain code from 0 to 8
#define	D1094XX_PP_ROUTE_2_VALUE_SHIFT					0

/* DAC-to-mono-output routing */
#define	D1094XX_SWITCH_MUX_4							0x4F
#define	D1094XX_SWITCH_MUX_4_SECOND_WORD				BIT(0)			 // Route the second I2S word to MONO
#define	D1094XX_SWITCH_MUX_4_FIRST_WORD					BIT(1)			 // Route the first I2S word to MONO
#define	D1094XX_SWITCH_MUX_4_SECOND_WORD_MUX			BIT(2)			 // Route the second I2S word to MONO through MUX_INPUT

/* Amplifier paths 4 and 5 gain */
#define	D1094XX_AMPLIFIER_GAIN_4_5						0x50
#define	D1094XX_AMPLIFIER_GAIN_4_5_GAIN					GENMASK(6, 0)	 // Amplifier gain code
#define	D1094XX_AMPLIFIER_GAIN_4_5_GAIN_SHIFT			0
#define	D1094XX_AMPLIFIER_GAIN_4_5_PATH_4_SELECT		BIT(7)			 // Select amplifier path 4

/* Amplifier path 6 gain */
#define	D1094XX_AMPLIFIER_GAIN_6						0x51
#define	D1094XX_AMPLIFIER_GAIN_6_LEVEL					GENMASK(7, 0)	 // Gain code
#define	D1094XX_AMPLIFIER_GAIN_6_LEVEL_SHIFT			0

/* Audio DAC control */
#define	D1094XX_DAC_CONTROL								0x52
#define	D1094XX_DAC_CONTROL_SECOND_EN					BIT(4)			 // Enable the DAC of the second I2S word
#define	D1094XX_DAC_CONTROL_EN							BIT(6)			 // Enable the DACs of both I2S words

/* Amplifier paths 7 and 8 gain */
#define	D1094XX_AMPLIFIER_GAIN_7_8						0x53
#define	D1094XX_AMPLIFIER_GAIN_7_8_GAIN					GENMASK(6, 0)	 // Amplifier gain code
#define	D1094XX_AMPLIFIER_GAIN_7_8_GAIN_SHIFT			0
#define	D1094XX_AMPLIFIER_GAIN_7_8_PATH_7_SELECT		BIT(7)			 // Select amplifier path 7

/* Amplifier path 9 gain */
#define	D1094XX_AMPLIFIER_GAIN_9						0x54
#define	D1094XX_AMPLIFIER_GAIN_9_GAIN					GENMASK(6, 0)	 // Amplifier gain code
#define	D1094XX_AMPLIFIER_GAIN_9_GAIN_SHIFT				0

/* DAC-to-stereo-output routing */
#define	D1094XX_SWITCH_MUX_5							0x55
#define	D1094XX_SWITCH_MUX_5_VALUE						GENMASK(5, 0)	 // Route mask
#define	D1094XX_SWITCH_MUX_5_VALUE_SHIFT				0
#define	D1094XX_SWITCH_MUX_5_SECOND_EN					BIT(6)			 // Enable the DAC of the second I2S word together with DAC_CONTROL.SECOND_EN

/* Audio-mux input selection */
#define	D1094XX_MUX_INPUT								0x56
#define	D1094XX_MUX_INPUT_VALUE							GENMASK(7, 0)	 // Input code
#define	D1094XX_MUX_INPUT_VALUE_SHIFT					0
#define	D1094XX_MUX_INPUT_VALUE_SECOND_WORD				0x1

/* LINEA/LINEB output routing */
#define	D1094XX_SWITCH_MUX_3							0x57
#define	D1094XX_SWITCH_MUX_3_VALUE						GENMASK(7, 0)	 // Route mask
#define	D1094XX_SWITCH_MUX_3_VALUE_SHIFT				0

/* OUTPORT control */
#define	D1094XX_OUTPORT_CONTROL							0x58
#define	D1094XX_OUTPORT_CONTROL_MODE					GENMASK(1, 0)	 // OUTPORT operating mode
#define	D1094XX_OUTPORT_CONTROL_MODE_SHIFT				0
#define	D1094XX_OUTPORT_CONTROL_MODE_OUTPUT				0x2
#define	D1094XX_OUTPORT_CONTROL_LEVEL					BIT(2)			 // OUTPORT output level

/* Audio ADC and DAC sample rates */
#define	D1094XX_SAMPLE_RATE								0x59
#define	D1094XX_SAMPLE_RATE_ADC							GENMASK(3, 0)	 // ADC sample-rate code from 0 to 8
#define	D1094XX_SAMPLE_RATE_ADC_SHIFT					0
#define	D1094XX_SAMPLE_RATE_DAC							GENMASK(7, 4)	 // DAC sample-rate code from 0 to 8
#define	D1094XX_SAMPLE_RATE_DAC_SHIFT					4

/* Stereo audio operating mode */
#define	D1094XX_STEREO_MODE								0x5A
#define	D1094XX_STEREO_MODE_UNK0						BIT(0)			 // Set by the firmware
#define	D1094XX_STEREO_MODE_TX_EXT_CLOCK				BIT(1)			 // Take TXCLO and TXWAO from outside; 0 makes the PMIC drive them at the ADC rate (ati-audio-output)
#define	D1094XX_STEREO_MODE_UNK2						GENMASK(7, 2)
#define	D1094XX_STEREO_MODE_UNK2_SHIFT					2

/* I2S receive-path control */
#define	D1094XX_I2S_RX_CONTROL							0x5B
#define	D1094XX_I2S_RX_CONTROL_VALUE					GENMASK(7, 0)	 // Receive control bits
#define	D1094XX_I2S_RX_CONTROL_VALUE_SHIFT				0

/* I2S transmit-path control */
#define	D1094XX_I2S_TX_CONTROL							0x5C
#define	D1094XX_I2S_TX_CONTROL_VALUE					GENMASK(7, 0)	 // Transmit control bits
#define	D1094XX_I2S_TX_CONTROL_VALUE_SHIFT				0

/* Additional audio-path control */
#define	D1094XX_AUDIO_CONTROL_2							0x5D
#define	D1094XX_AUDIO_CONTROL_2_VALUE					GENMASK(7, 0)	 // Raw control value
#define	D1094XX_AUDIO_CONTROL_2_VALUE_SHIFT				0
