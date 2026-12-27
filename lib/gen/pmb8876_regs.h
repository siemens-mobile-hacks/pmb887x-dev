#pragma once
// IWYU pragma: private, include <pmb887x.h>
#include <pmb887x.h>

// GPIO numbers
#define	GPIO_KP_IN0			0
#define	GPIO_KP_IN1			1
#define	GPIO_KP_IN2			2
#define	GPIO_KP_IN3			3
#define	GPIO_KP_IN4			4
#define	GPIO_KP_IN5			5
#define	GPIO_KP_IN6			6
#define	GPIO_KP_OUT0		7
#define	GPIO_KP_OUT1		8
#define	GPIO_KP_OUT2		9
#define	GPIO_KP_OUT3		10
#define	GPIO_USART0_RXD		11
#define	GPIO_USART0_TXD		12
#define	GPIO_USART0_RTS		13
#define	GPIO_USART0_CTS		14
#define	GPIO_DSPOUT0		15
#define	GPIO_USART1_RXD		16
#define	GPIO_USART1_TXD		17
#define	GPIO_USART1_RTS		18
#define	GPIO_USART1_CTS		19
#define	GPIO_SSC1_SCLK		20
#define	GPIO_SSC1_MTSR		21
#define	GPIO_SSC1_MRST		22
#define	GPIO_DIF_D2			23
#define	GPIO_DIF_D0			24
#define	GPIO_DIF_CD			25
#define	GPIO_DIF_CS1		26
#define	GPIO_DIF_RESET1		27
#define	GPIO_I2C_SCL		28
#define	GPIO_I2C_SDA		29
#define	GPIO_DIF_D1			30
#define	GPIO_I2S2_CLK0		31
#define	GPIO_I2S2_RX		32
#define	GPIO_I2S2_TX		33
#define	GPIO_I2S2_WA0		34
#define	GPIO_I2S1_CLK0		35
#define	GPIO_I2S1_RX		36
#define	GPIO_I2S1_TX		37
#define	GPIO_I2S1_WA0		38
#define	GPIO_MMCI_DAT1		39
#define	GPIO_MMCI_DAT2		40
#define	GPIO_MMCI_DAT3		41
#define	GPIO_PIN42			42
#define	GPIO_T_OUT0			43
#define	GPIO_T_OUT1			44
#define	GPIO_T_OUT2			45
#define	GPIO_T_OUT3			46
#define	GPIO_T_OUT4			47
#define	GPIO_T_OUT5			48
#define	GPIO_T_OUT6			49
#define	GPIO_T_OUT7			50
#define	GPIO_T_OUT8			51
#define	GPIO_T_OUT9			52
#define	GPIO_T_OUT10		53
#define	GPIO_T_OUT11		54
#define	GPIO_T_OUT12		55
#define	GPIO_RF_STR0		56
#define	GPIO_RF_STR1		57
#define	GPIO_CLKOUT0		58
#define	GPIO_RF_CLK			59
#define	GPIO_PIN60			60
#define	GPIO_DSPIN0			61
#define	GPIO_DSPOUT1		62
#define	GPIO_DSPIN1			63
#define	GPIO_PIN64			64
#define	GPIO_PIN65			65
#define	GPIO_PIPESTAT2		66
#define	GPIO_PIPESTAT1		67
#define	GPIO_PIPESTAT0		68
#define	GPIO_TRACEPKT0		69
#define	GPIO_TRACEPKT1		70
#define	GPIO_TRACEPKT2		71
#define	GPIO_TRACEPKT3		72
#define	GPIO_TRACEPKT4		73
#define	GPIO_PIN74			74
#define	GPIO_PIN75			75
#define	GPIO_PIN76			76
#define	GPIO_FCDP_RB		77
#define	GPIO_CIF_D0			78
#define	GPIO_CIF_D1			79
#define	GPIO_CIF_D2			80
#define	GPIO_CIF_D3			81
#define	GPIO_CIF_D4			82
#define	GPIO_CIF_D5			83
#define	GPIO_CIF_D6			84
#define	GPIO_CIF_D7			85
#define	GPIO_CIF_PCLK		86
#define	GPIO_CIF_HSYNC		87
#define	GPIO_CIF_VSYNC		88
#define	GPIO_CLKOUT2		89
#define	GPIO_CIF_RESET		90
#define	GPIO_DIF_D3			91
#define	GPIO_DIF_D4			92
#define	GPIO_DIF_D5			93
#define	GPIO_DIF_D6			94
#define	GPIO_DIF_D7			95
#define	GPIO_DIF_CS2		96
#define	GPIO_DIF_WR			97
#define	GPIO_DIF_RD			98
#define	GPIO_DIF_HD			99
#define	GPIO_DIF_VD			100
#define	GPIO_DIF_RESET2		101
#define	GPIO_I2S2_CLK1		102
#define	GPIO_I2S2_WA1		103
#define	GPIO_MMCI_CMD		104
#define	GPIO_MMCI_DAT0		105
#define	GPIO_MMCI_CLK		106
#define	GPIO_USIF_TXD_MTSR	107
#define	GPIO_USIF_RXD_MRST	108
#define	GPIO_USIF_SCLK		109
#define	GPIO_IRDA_TX		110
#define	GPIO_IRDA_RX		111
#define	GPIO_I2S1_CLK1		112
#define	GPIO_CIF_PD			113


// IRQ numbers
#define	VIC_USART0_TX_IRQ			4
#define	VIC_USART0_TBUF_IRQ			5
#define	VIC_USART0_RX_IRQ			6
#define	VIC_USART0_ERR_IRQ			7
#define	VIC_USART0_ABSTART_IRQ		8
#define	VIC_USART0_ABDET_IRQ		9
#define	VIC_USART0_CTS_IRQ			10
#define	VIC_USART0_TMO_IRQ			11
#define	VIC_SSC_TX_IRQ				12
#define	VIC_SSC_RX_IRQ				13
#define	VIC_SSC_ERR_IRQ				14
#define	VIC_SSC_TMO_IRQ				15
#define	VIC_SIM_ERR_IRQ				22
#define	VIC_SIM_IN_IRQ				23
#define	VIC_SIM_OK_IRQ				24
#define	VIC_USB_IRQ					25
#define	VIC_USART1_TX_IRQ			26
#define	VIC_USART1_TBUF_IRQ			27
#define	VIC_USART1_RX_IRQ			28
#define	VIC_USART1_ERR_IRQ			29
#define	VIC_USART1_ABSTART_IRQ		30
#define	VIC_USART1_ABDET_IRQ		31
#define	VIC_USART1_CTS_IRQ			32
#define	VIC_USART1_TMO_IRQ			33
#define	VIC_DMAC_ERR_IRQ			35
#define	VIC_DMAC_CH0_IRQ			36
#define	VIC_DMAC_CH1_IRQ			37
#define	VIC_DMAC_CH2_IRQ			38
#define	VIC_DMAC_CH3_IRQ			39
#define	VIC_DMAC_CH4_IRQ			40
#define	VIC_DMAC_CH5_IRQ			41
#define	VIC_DMAC_CH6_IRQ			42
#define	VIC_DMAC_CH7_IRQ			43
#define	VIC_RTC_IRQ					46
#define	VIC_SCU_EXTI0_IRQ			48
#define	VIC_SCU_EXTI1_IRQ			49
#define	VIC_SCU_EXTI2_IRQ			50
#define	VIC_SCU_EXTI3_IRQ			51
#define	VIC_SCU_EXTI4_IRQ			52
#define	VIC_SCU_EXTI5_IRQ			53
#define	VIC_SCU_EXTI6_IRQ			54
#define	VIC_SCU_EXTI7_IRQ			55
#define	VIC_SCU_PM_INT_IRQ			56
#define	VIC_SCU_DSP0_IRQ			57
#define	VIC_SCU_DSP1_IRQ			58
#define	VIC_SCU_DSP2_IRQ			59
#define	VIC_SCU_DSP3_IRQ			60
#define	VIC_SCU_UNK0_IRQ			61
#define	VIC_SCU_UNK1_IRQ			62
#define	VIC_SCU_UNK2_IRQ			63
#define	VIC_SCCU_WAKE_IRQ			64
#define	VIC_CGU_IRQ					65
#define	VIC_ADC_INT0_IRQ			70
#define	VIC_ADC_INT1_IRQ			71
#define	VIC_CAPCOM0_T0_IRQ			72
#define	VIC_CAPCOM0_T1_IRQ			73
#define	VIC_CAPCOM0_CC0_IRQ			74
#define	VIC_CAPCOM0_CC1_IRQ			75
#define	VIC_CAPCOM0_CC2_IRQ			76
#define	VIC_CAPCOM0_CC3_IRQ			77
#define	VIC_CAPCOM0_CC4_IRQ			78
#define	VIC_CAPCOM0_CC5_IRQ			79
#define	VIC_CAPCOM0_CC6_IRQ			80
#define	VIC_CAPCOM0_CC7_IRQ			81
#define	VIC_CAPCOM1_T0_IRQ			82
#define	VIC_CAPCOM1_T1_IRQ			83
#define	VIC_CAPCOM1_CC0_IRQ			84
#define	VIC_CAPCOM1_CC1_IRQ			85
#define	VIC_CAPCOM1_CC2_IRQ			86
#define	VIC_CAPCOM1_CC3_IRQ			87
#define	VIC_CAPCOM1_CC4_IRQ			88
#define	VIC_CAPCOM1_CC5_IRQ			89
#define	VIC_CAPCOM1_CC6_IRQ			90
#define	VIC_CAPCOM1_CC7_IRQ			91
#define	VIC_GPTU0_SRC7_IRQ			92
#define	VIC_GPTU0_SRC6_IRQ			93
#define	VIC_GPTU0_SRC5_IRQ			94
#define	VIC_GPTU0_SRC4_IRQ			95
#define	VIC_GPTU0_SRC3_IRQ			96
#define	VIC_GPTU0_SRC2_IRQ			97
#define	VIC_GPTU0_SRC1_IRQ			98
#define	VIC_GPTU0_SRC0_IRQ			99
#define	VIC_GPTU1_SRC7_IRQ			100
#define	VIC_GPTU1_SRC6_IRQ			101
#define	VIC_GPTU1_SRC5_IRQ			102
#define	VIC_GPTU1_SRC4_IRQ			103
#define	VIC_GPTU1_SRC3_IRQ			104
#define	VIC_GPTU1_SRC2_IRQ			105
#define	VIC_GPTU1_SRC1_IRQ			106
#define	VIC_GPTU1_SRC0_IRQ			107
#define	VIC_KEYPAD_INT0_IRQ			108
#define	VIC_KEYPAD_INT1_IRQ			109
#define	VIC_KEYPAD_INT2_IRQ			110
#define	VIC_KEYPAD_INT3_IRQ			111
#define	VIC_TPU_INT_GP0_IRQ			113
#define	VIC_TPU_INT_GP1_IRQ			114
#define	VIC_TPU_INT_GP2_IRQ			115
#define	VIC_TPU_INT_GP3_IRQ			116
#define	VIC_TPU_INT_GP4_IRQ			117
#define	VIC_TPU_INT_GP5_IRQ			118
#define	VIC_TPU_INT0_IRQ			119
#define	VIC_TPU_INT1_IRQ			120
#define	VIC_GPRSCU_INT0_IRQ			121
#define	VIC_GPRSCU_INT1_IRQ			122
#define	VIC_USIF_RX_SINGLE_IRQ		128
#define	VIC_USIF_RX_BURST_IRQ		129
#define	VIC_USIF_TX_IRQ				130
#define	VIC_USIF_AB_IRQ				131
#define	VIC_USIF_ERR_IRQ			132
#define	VIC_USIF_PIRQ_IRQ			133
#define	VIC_DIF_RX_SINGLE_IRQ		134
#define	VIC_DIF_RX_BURST_IRQ		135
#define	VIC_DIF_TX_IRQ				136
#define	VIC_DIF_ERR_IRQ				137
#define	VIC_CIF_MBL_IRQ				138
#define	VIC_CIF_FRAME_IRQ			139
#define	VIC_CIF_ERR_IRQ				140
#define	VIC_MMICIF_SINGLE_REQ_IRQ	141
#define	VIC_MMICIF_BURST_REQ_IRQ	142
#define	VIC_MMICIF_ERROR_IRQ		143
#define	VIC_MCI_INTR0_IRQ			148
#define	VIC_MCI_INTR1_IRQ			149
#define	VIC_I2C_SINGLE_REQ_IRQ		155
#define	VIC_I2C_BURST_REQ_IRQ		156
#define	VIC_I2C_ERROR_IRQ			157
#define	VIC_I2C_PROTOCOL_IRQ		158
#define	VIC_IRQ_COUNT				170


// DMA requests
#define	DMAC_HAS_REQUEST_SELECTOR	1
#define	DIF_DMA_TX_REQUEST			4
#define	DIF_DMA_TX_SELECT			0
#define	DIF_DMA_TX_AHB				DMAC_CH_CONTROL_D_AHB2
#define	DIF_DMA_RX_REQUEST			5
#define	DIF_DMA_RX_SELECT			0
#define	DIF_DMA_RX_AHB				DMAC_CH_CONTROL_S_AHB2
#define	I2C_DMA_TX_REQUEST			9
#define	I2C_DMA_TX_SELECT			1
#define	I2C_DMA_TX_AHB				DMAC_CH_CONTROL_D_AHB2
#define	I2C_DMA_RX_REQUEST			9
#define	I2C_DMA_RX_SELECT			1
#define	I2C_DMA_RX_AHB				DMAC_CH_CONTROL_S_AHB2
#define	MCI_DMA_TX_REQUEST			13
#define	MCI_DMA_TX_SELECT			1
#define	MCI_DMA_TX_AHB				DMAC_CH_CONTROL_D_AHB2
#define	MCI_DMA_RX_REQUEST			6
#define	MCI_DMA_RX_SELECT			1
#define	MCI_DMA_RX_AHB				DMAC_CH_CONTROL_S_AHB2
#define	MMICIF_DMA_TX_REQUEST		4
#define	MMICIF_DMA_TX_SELECT		1
#define	MMICIF_DMA_TX_AHB			DMAC_CH_CONTROL_D_AHB2
#define	MMICIF_DMA_RX_REQUEST		4
#define	MMICIF_DMA_RX_SELECT		1
#define	MMICIF_DMA_RX_AHB			DMAC_CH_CONTROL_S_AHB2
#define	SIM_DMA_TX_REQUEST			8
#define	SIM_DMA_TX_SELECT			0
#define	SIM_DMA_TX_AHB				DMAC_CH_CONTROL_D_AHB1
#define	SIM_DMA_RX_REQUEST			8
#define	SIM_DMA_RX_SELECT			0
#define	SIM_DMA_RX_AHB				DMAC_CH_CONTROL_S_AHB1
#define	SSC_DMA_TX_REQUEST			2
#define	SSC_DMA_TX_SELECT			0
#define	SSC_DMA_TX_AHB				DMAC_CH_CONTROL_D_AHB1
#define	SSC_DMA_RX_REQUEST			3
#define	SSC_DMA_RX_SELECT			0
#define	SSC_DMA_RX_AHB				DMAC_CH_CONTROL_S_AHB1
#define	USART0_DMA_TX_REQUEST		0
#define	USART0_DMA_TX_SELECT		0
#define	USART0_DMA_TX_AHB			DMAC_CH_CONTROL_D_AHB1
#define	USART0_DMA_RX_REQUEST		1
#define	USART0_DMA_RX_SELECT		0
#define	USART0_DMA_RX_AHB			DMAC_CH_CONTROL_S_AHB1
#define	USART1_DMA_TX_REQUEST		6
#define	USART1_DMA_TX_SELECT		0
#define	USART1_DMA_TX_AHB			DMAC_CH_CONTROL_D_AHB1
#define	USART1_DMA_RX_REQUEST		7
#define	USART1_DMA_RX_SELECT		0
#define	USART1_DMA_RX_AHB			DMAC_CH_CONTROL_S_AHB1
#define	USB_DMA_EP1_REQUEST			9
#define	USB_DMA_EP1_SELECT			0
#define	USB_DMA_EP1_AHB				DMAC_CH_CONTROL_D_AHB1
#define	USB_DMA_EP2_REQUEST			10
#define	USB_DMA_EP2_SELECT			0
#define	USB_DMA_EP2_AHB				DMAC_CH_CONTROL_S_AHB1
#define	USB_DMA_EP3_REQUEST			11
#define	USB_DMA_EP3_SELECT			0
#define	USB_DMA_EP3_AHB				DMAC_CH_CONTROL_D_AHB1
#define	USB_DMA_EP4_REQUEST			12
#define	USB_DMA_EP4_SELECT			0
#define	USB_DMA_EP4_AHB				DMAC_CH_CONTROL_S_AHB1
#define	USIF_DMA_TX_REQUEST			10
#define	USIF_DMA_TX_SELECT			1
#define	USIF_DMA_TX_AHB				DMAC_CH_CONTROL_D_AHB2
#define	USIF_DMA_RX_REQUEST			5
#define	USIF_DMA_RX_SELECT			1
#define	USIF_DMA_RX_AHB				DMAC_CH_CONTROL_S_AHB2


// Common regs for all modules
/* Clock Control Register */
#define	MOD_CLC_DISR						BIT(0)			 // Module Disable Request Bit
#define	MOD_CLC_DISS						BIT(1)			 // Module Disable Status Bit
#define	MOD_CLC_SPEN						BIT(2)			 // Module Suspend Enable Bit
#define	MOD_CLC_EDIS						BIT(3)			 // Module External Request Disable
#define	MOD_CLC_SBWE						BIT(4)			 // Module Suspend Bit Write Enable
#define	MOD_CLC_FSOE						BIT(5)			 // Module Fast Shut-Off Enable.
#define	MOD_CLC_RMC							GENMASK(15, 8)	 // Module Clock Divider for Normal Mode
#define	MOD_CLC_RMC_SHIFT					8

/* Module Identifier Register */
#define	MOD_ID_REV							GENMASK(7, 0)
#define	MOD_ID_REV_SHIFT					0
#define	MOD_ID_32B							GENMASK(15, 8)
#define	MOD_ID_32B_SHIFT					8
#define	MOD_ID_NUMBER						GENMASK(31, 16)
#define	MOD_ID_NUMBER_SHIFT					16

/* Service Routing Control Register */
#define	MOD_SRC_SRPN						GENMASK(7, 0)	 // IRQ priority number
#define	MOD_SRC_SRPN_SHIFT					0
#define	MOD_SRC_TOS							GENMASK(11, 10)	 // Type of service for node
#define	MOD_SRC_TOS_SHIFT					10
#define	MOD_SRC_SRE							BIT(12)			 // IRQ enable
#define	MOD_SRC_SRR							BIT(13)			 // IRQ Service Request Bit
#define	MOD_SRC_CLRR						BIT(14)			 // IRQ Request Clear Bit
#define	MOD_SRC_SETR						BIT(15)			 // IRQ Request Set Bit

#define	AMBA_PERIPH_ID0_PARTNUMBER0			GENMASK(7, 0)
#define	AMBA_PERIPH_ID0_PARTNUMBER0_SHIFT	0

#define	AMBA_PERIPH_ID1_PARTNUMBER1			GENMASK(3, 0)
#define	AMBA_PERIPH_ID1_PARTNUMBER1_SHIFT	0
#define	AMBA_PERIPH_ID1_DESIGNER0			GENMASK(11, 4)
#define	AMBA_PERIPH_ID1_DESIGNER0_SHIFT		4

#define	AMBA_PERIPH_ID2_DESIGNER1			GENMASK(3, 0)
#define	AMBA_PERIPH_ID2_DESIGNER1_SHIFT		0
#define	AMBA_PERIPH_ID2_REVISION			GENMASK(11, 4)
#define	AMBA_PERIPH_ID2_REVISION_SHIFT		4

#define	AMBA_PERIPH_ID3_CONFIGURATION		GENMASK(7, 0)
#define	AMBA_PERIPH_ID3_CONFIGURATION_SHIFT	0



// EBU [MOD_NUM=0014, MOD_REV=05, MOD_32BIT=C0]
// External Bus Unit (see EBU in XMC4500)
#define	EBU_BASE								0xF0000000
/* Clock Control Register */
#define	EBU_CLC									MMIO32(EBU_BASE + 0x00)

/* Module Identifier Register */
#define	EBU_ID									MMIO32(EBU_BASE + 0x08)

/* EBU Configuration Register */
#define	EBU_CON									MMIO32(EBU_BASE + 0x10)
#define	EBU_CON_EXTRECON						BIT(1)									 // External master can reconfigure EXTCON
#define	EBU_CON_EXTSVM							BIT(2)									 // External accesses to the FPI bus in supervisor mode
#define	EBU_CON_EXTACC							BIT(3)									 // External device access to the FPI bus
#define	EBU_CON_EXTLOCK							BIT(4)									 // Lock the external bus after gaining ownership
#define	EBU_CON_ARBSYNC							BIT(5)									 // Arbitration inputs are asynchronous
#define	EBU_CON_ARBMODE							GENMASK(7, 6)							 // Arbitration mode
#define	EBU_CON_ARBMODE_SHIFT					6
#define	EBU_CON_ARBMODE_DISABLED				0x0
#define	EBU_CON_ARBMODE_EXTERNAL_MASTER			0x40
#define	EBU_CON_ARBMODE_EXTERNAL_SLAVE			0x80
#define	EBU_CON_ARBMODE_SOLE_MASTER				0xC0
#define	EBU_CON_TOUTC							GENMASK(15, 8)							 // Bus time-out in units of 8 clock cycles, 0 disables it
#define	EBU_CON_TOUTC_SHIFT						8
#define	EBU_CON_GLOBALCS						GENMASK(23, 16)							 // Chip selects that also assert CSglb
#define	EBU_CON_GLOBALCS_SHIFT					16
#define	EBU_CON_BUSCLK							GENMASK(25, 24)							 // EBU clock divider from the LMB clock
#define	EBU_CON_BUSCLK_SHIFT					24
#define	EBU_CON_BUSCLK_LMB						0x0
#define	EBU_CON_BUSCLK_LMB_DIV2					0x1000000
#define	EBU_CON_BUSCLK_LMB_DIV4					0x2000000
#define	EBU_CON_SDCMSEL							BIT(26)									 // SDRAM Clock Mode Select
#define	EBU_CON_CS0FAM							BIT(27)									 // CS0 Fills Address Map
#define	EBU_CON_EMUFAM							BIT(28)									 // CSEMU Fills Address Map
#define	EBU_CON_BFSSS							BIT(29)									 // Burst FLASH Single Stage Synchronization

/* EBU Burst Flash Control Register */
#define	EBU_BFCON								MMIO32(EBU_BASE + 0x20)
#define	EBU_BFCON_FETBLEN0						GENMASK(3, 0)							 // Fetch Burst Length for Burst FLASH Type 0
#define	EBU_BFCON_FETBLEN0_SHIFT				0
#define	EBU_BFCON_FETBLEN0_1					0x0
#define	EBU_BFCON_FETBLEN0_2					0x1
#define	EBU_BFCON_FETBLEN0_4					0x2
#define	EBU_BFCON_FETBLEN0_8					0x3
#define	EBU_BFCON_FBBMSEL0						BIT(4)									 // FLASH Burst Buffer Mode Select for Burst FLASH Type 0
#define	EBU_BFCON_WAITFUNC0						BIT(5)									 // Function of WAIT Input for Burst FLASH Type 0
#define	EBU_BFCON_EXTCLOCK						GENMASK(7, 6)							 // Frequency of external clock
#define	EBU_BFCON_EXTCLOCK_SHIFT				6
#define	EBU_BFCON_EXTCLOCK_LMB					0x0
#define	EBU_BFCON_EXTCLOCK_LMB_DIV2				0x40
#define	EBU_BFCON_EXTCLOCK_LMB_DIV3				0x80
#define	EBU_BFCON_EXTCLOCK_LMB_DIV4				0xC0
#define	EBU_BFCON_BFCMSEL						BIT(8)									 // Burst FLASH Clock Mode Select
#define	EBU_BFCON_EBSE0							BIT(9)									 // Early Burst Signal Enable for Burst FLASH Type 0
#define	EBU_BFCON_DBA0							BIT(10)									 // Disable Burst Address Wrapping
#define	EBU_BFCON_FDBKEN						BIT(11)									 // Burst FLASH Clock Feedback Enable
#define	EBU_BFCON_DTALTNCY						GENMASK(15, 12)							 // Read latency with clock feedback, 2 * (EXTCLOCK + 1)
#define	EBU_BFCON_DTALTNCY_SHIFT				12
#define	EBU_BFCON_FETBLEN1						GENMASK(19, 16)							 // Fetch Burst Length for Burst FLASH Type 1
#define	EBU_BFCON_FETBLEN1_SHIFT				16
#define	EBU_BFCON_FETBLEN1_1					0x0
#define	EBU_BFCON_FETBLEN1_2					0x10000
#define	EBU_BFCON_FETBLEN1_4					0x20000
#define	EBU_BFCON_FETBLEN1_8					0x30000
#define	EBU_BFCON_FBBMSEL1						BIT(20)									 // FLASH Burst Buffer Mode Select for Burst FLASH Type 1
#define	EBU_BFCON_WAITFUNC1						BIT(21)									 // Function of WAIT Input for Burst FLASH Type 1
#define	EBU_BFCON_EBSE1							BIT(25)									 // Early Burst Signal Enable for Burst FLASH Type 1
#define	EBU_BFCON_DBA1							BIT(26)									 // Disable Burst Address Wrapping for Burst FLASH Type 1

/* EBU SDRAM Refresh Register */
#define	EBU_SDRMREF(n)							MMIO32(EBU_BASE + 0x40 + ((n) * 0x8))
#define	EBU_SDRMREF_REFRESHC					GENMASK(5, 0)							 // Refresh period in units of 64 clock cycles, 0 disables refresh
#define	EBU_SDRMREF_REFRESHC_SHIFT				0
#define	EBU_SDRMREF_REFRESHR					GENMASK(8, 6)							 // Additional refresh commands per refresh
#define	EBU_SDRMREF_REFRESHR_SHIFT				6
#define	EBU_SDRMREF_SELFREXST					BIT(9)									 // Self refresh exit command was issued
#define	EBU_SDRMREF_SELFREX						BIT(10)									 // Issue the self refresh exit command
#define	EBU_SDRMREF_SELFRENST					BIT(11)									 // Self refresh entry command was issued
#define	EBU_SDRMREF_SELFREN						BIT(12)									 // Issue the self refresh entry command
#define	EBU_SDRMREF_AUTOSELFR					BIT(13)									 // Self refresh while the EBU gives up the external bus

/* EBU SDRAM Control Register */
#define	EBU_SDRMCON(n)							MMIO32(EBU_BASE + 0x50 + ((n) * 0x8))
#define	EBU_SDRMCON_CRAS						GENMASK(3, 0)							 // Clock cycles from row activate to precharge
#define	EBU_SDRMCON_CRAS_SHIFT					0
#define	EBU_SDRMCON_CRFSH						GENMASK(7, 4)							 // Refresh commands during power-up initialization
#define	EBU_SDRMCON_CRFSH_SHIFT					4
#define	EBU_SDRMCON_CRSC						GENMASK(9, 8)							 // NOP cycles after a mode register set command
#define	EBU_SDRMCON_CRSC_SHIFT					8
#define	EBU_SDRMCON_CRP							GENMASK(11, 10)							 // NOP cycles after a precharge command
#define	EBU_SDRMCON_CRP_SHIFT					10
#define	EBU_SDRMCON_AWIDTH						GENMASK(13, 12)							 // Column address width, depends on the port width
#define	EBU_SDRMCON_AWIDTH_SHIFT				12
#define	EBU_SDRMCON_CRCD						GENMASK(15, 14)							 // NOP cycles between row and column address
#define	EBU_SDRMCON_CRCD_SHIFT					14
#define	EBU_SDRMCON_CRC							GENMASK(18, 16)							 // NOP cycles between refresh commands during power-up initialization
#define	EBU_SDRMCON_CRC_SHIFT					16
#define	EBU_SDRMCON_PAGEM						GENMASK(21, 19)							 // Mask for page tag
#define	EBU_SDRMCON_PAGEM_SHIFT					19
#define	EBU_SDRMCON_PAGEM_ALWAYS_MISS			0x0
#define	EBU_SDRMCON_PAGEM_BITS_26_9				0x80000
#define	EBU_SDRMCON_PAGEM_BITS_26_10			0x100000
#define	EBU_SDRMCON_PAGEM_BITS_26_11			0x180000
#define	EBU_SDRMCON_PAGEM_BITS_26_12			0x200000
#define	EBU_SDRMCON_PAGEM_BITS_26_13			0x280000
#define	EBU_SDRMCON_BANKM						GENMASK(24, 22)							 // Mask for bank tag
#define	EBU_SDRMCON_BANKM_SHIFT					22
#define	EBU_SDRMCON_BANKM_ALWAYS_MISS			0x0
#define	EBU_SDRMCON_BANKM_BITS_26_20			0x400000
#define	EBU_SDRMCON_BANKM_BITS_26_21			0x800000
#define	EBU_SDRMCON_BANKM_BITS_26_22			0xC00000
#define	EBU_SDRMCON_BANKM_BITS_26_23			0x1000000
#define	EBU_SDRMCON_BANKM_BITS_26_24			0x1400000
#define	EBU_SDRMCON_BANKM_BITS_26_25			0x1800000
#define	EBU_SDRMCON_BANKM_BIT_26				0x1C00000
#define	EBU_SDRMCON_CRCE						BIT(25)									 // Row cycle time counter extension
#define	EBU_SDRMCON_DIV2RD						BIT(29)									 // Read data capture for SDRAM clocked at half the EBU clock, needed with BUSCLK LMB_DIV2

/* EBU SDRAM Mode Register */
#define	EBU_SDRMOD(n)							MMIO32(EBU_BASE + 0x60 + ((n) * 0x8))
#define	EBU_SDRMOD_BURSTL						GENMASK(2, 0)							 // Locations accessed by a single command
#define	EBU_SDRMOD_BURSTL_SHIFT					0
#define	EBU_SDRMOD_BURSTL_1						0x0
#define	EBU_SDRMOD_BURSTL_8						0x3
#define	EBU_SDRMOD_BTYP							BIT(3)									 // Burst type
#define	EBU_SDRMOD_CASLAT						GENMASK(6, 4)							 // Clocks from a READ command to valid data
#define	EBU_SDRMOD_CASLAT_SHIFT					4
#define	EBU_SDRMOD_CASLAT_1						0x10
#define	EBU_SDRMOD_CASLAT_2						0x20
#define	EBU_SDRMOD_CASLAT_3						0x30
#define	EBU_SDRMOD_OPMODE						GENMASK(13, 7)							 // Operation mode
#define	EBU_SDRMOD_OPMODE_SHIFT					7

/* EBU SDRAM Status Register */
#define	EBU_SDRSTAT(n)							MMIO32(EBU_BASE + 0x70 + ((n) * 0x8))
#define	EBU_SDRSTAT_REFERR						BIT(0)									 // Refresh request collided with a pending refresh
#define	EBU_SDRSTAT_SDRM_BUSY					BIT(1)									 // Power-up initialization sequence is running
#define	EBU_SDRSTAT_UNK8						BIT(8)									 // Undocumented status bit, reads as one

/* EBU Address Select Register */
#define	EBU_ADDRSEL(n)							MMIO32(EBU_BASE + 0x80 + ((n) * 0x8))
#define	EBU_ADDRSEL_REGENAB						BIT(0)									 // Memory region enable
#define	EBU_ADDRSEL_ALTENAB						BIT(1)									 // Compare the alternate segment
#define	EBU_ADDRSEL_MASK						GENMASK(7, 4)							 // Number of base address bits from bit 26 included in the comparison
#define	EBU_ADDRSEL_MASK_SHIFT					4
#define	EBU_ADDRSEL_ALTSEG						GENMASK(11, 8)							 // Alternate segment compared with address bits 31-28
#define	EBU_ADDRSEL_ALTSEG_SHIFT				8
#define	EBU_ADDRSEL_BASE						GENMASK(31, 12)							 // Memory region base address
#define	EBU_ADDRSEL_BASE_SHIFT					12

/* EBU Bus Configuration Register */
#define	EBU_BUSCON(n)							MMIO32(EBU_BASE + 0xC0 + ((n) * 0x8))
#define	EBU_BUSCON_MULTMAP						GENMASK(6, 0)							 // Delay cycle fields that use the CMULT multiplier
#define	EBU_BUSCON_MULTMAP_SHIFT				0
#define	EBU_BUSCON_UNK7							BIT(7)									 // Undocumented writable field
#define	EBU_BUSCON_WPRE							BIT(8)									 // A data access can abort a running prefetch
#define	EBU_BUSCON_AALIGN						BIT(9)									 // Align the address to the port width
#define	EBU_BUSCON_CTYPE						GENMASK(11, 10)							 // Address and data bus multiplexing for burst flash
#define	EBU_BUSCON_CTYPE_SHIFT					10
#define	EBU_BUSCON_CTYPE_NON_MULTIPLEXED		0x0
#define	EBU_BUSCON_CTYPE_MULTIPLEXED			0x400
#define	EBU_BUSCON_CTYPE_TWIN_16BIT_MULTIPLEXED	0x800
#define	EBU_BUSCON_CMULT						GENMASK(15, 13)							 // Multiplier for the delay cycles selected by MULTMAP
#define	EBU_BUSCON_CMULT_SHIFT					13
#define	EBU_BUSCON_CMULT_1						0x0
#define	EBU_BUSCON_CMULT_4						0x2000
#define	EBU_BUSCON_CMULT_8						0x4000
#define	EBU_BUSCON_CMULT_16						0x6000
#define	EBU_BUSCON_CMULT_32						0x8000
#define	EBU_BUSCON_ENDIAN						BIT(16)									 // Big endian access mode
#define	EBU_BUSCON_DLOAD						BIT(17)									 // Data accesses always come from the external bus, not the write buffer
#define	EBU_BUSCON_PRE							BIT(18)									 // Code accesses use the prefetch buffer
#define	EBU_BUSCON_WAITINV						BIT(19)									 // WAIT input is active high
#define	EBU_BUSCON_BCGEN						GENMASK(21, 20)							 // Byte control signal timing
#define	EBU_BUSCON_BCGEN_SHIFT					20
#define	EBU_BUSCON_BCGEN_CS						0x0
#define	EBU_BUSCON_BCGEN_CONTROL				0x100000
#define	EBU_BUSCON_BCGEN_WRITE_ENABLE			0x200000
#define	EBU_BUSCON_BCGEN_DQM					0x300000
#define	EBU_BUSCON_PORTW						GENMASK(23, 22)							 // Port width
#define	EBU_BUSCON_PORTW_SHIFT					22
#define	EBU_BUSCON_PORTW_16BIT					0x400000
#define	EBU_BUSCON_PORTW_32BIT					0x800000
#define	EBU_BUSCON_WAIT							GENMASK(25, 24)							 // External wait state input
#define	EBU_BUSCON_WAIT_SHIFT					24
#define	EBU_BUSCON_WAIT_OFF						0x0
#define	EBU_BUSCON_WAIT_ASYNC					0x1000000
#define	EBU_BUSCON_WAIT_SYNC					0x2000000
#define	EBU_BUSCON_XCMDDELAY					GENMASK(27, 26)							 // External command delay input
#define	EBU_BUSCON_XCMDDELAY_SHIFT				26
#define	EBU_BUSCON_XCMDDELAY_OFF				0x0
#define	EBU_BUSCON_XCMDDELAY_ASYNC				0x4000000
#define	EBU_BUSCON_XCMDDELAY_SYNC				0x8000000
#define	EBU_BUSCON_AGEN							GENMASK(30, 28)							 // Address generation
#define	EBU_BUSCON_AGEN_SHIFT					28
#define	EBU_BUSCON_AGEN_ASYNC_DEMULTIPLEXED		0x0
#define	EBU_BUSCON_AGEN_ASYNC_MULTIPLEXED		0x10000000
#define	EBU_BUSCON_AGEN_BURST_FLASH_0			0x20000000
#define	EBU_BUSCON_AGEN_SDRAM_0					0x30000000
#define	EBU_BUSCON_AGEN_SDRAM_1					0x40000000
#define	EBU_BUSCON_AGEN_BURST_FLASH_1			0x50000000
#define	EBU_BUSCON_WRITE						BIT(31)									 // Memory region write protection

/* EBU Bus Access Parameter Register */
#define	EBU_BUSAP(n)							MMIO32(EBU_BASE + 0x100 + ((n) * 0x8))
#define	EBU_BUSAP_DTACS							GENMASK(3, 0)							 // Recovery cycles between accesses to different regions
#define	EBU_BUSAP_DTACS_SHIFT					0
#define	EBU_BUSAP_DTARDWR						GENMASK(7, 4)							 // Recovery cycles between read and write accesses
#define	EBU_BUSAP_DTARDWR_SHIFT					4
#define	EBU_BUSAP_WRRECOVC						GENMASK(10, 8)							 // Recovery cycles after write accesses
#define	EBU_BUSAP_WRRECOVC_SHIFT				8
#define	EBU_BUSAP_RDRECOVC						GENMASK(13, 11)							 // Recovery cycles after read accesses
#define	EBU_BUSAP_RDRECOVC_SHIFT				11
#define	EBU_BUSAP_DATAC							GENMASK(15, 14)							 // Data hold cycles for write accesses
#define	EBU_BUSAP_DATAC_SHIFT					14
#define	EBU_BUSAP_BURSTC						GENMASK(18, 16)							 // Data cycles during burst accesses
#define	EBU_BUSAP_BURSTC_SHIFT					16
#define	EBU_BUSAP_WAITWRC						GENMASK(21, 19)							 // Wait states for write accesses
#define	EBU_BUSAP_WAITWRC_SHIFT					19
#define	EBU_BUSAP_WAITRDC						GENMASK(24, 22)							 // Wait states for read accesses
#define	EBU_BUSAP_WAITRDC_SHIFT					22
#define	EBU_BUSAP_CMDDELAY						GENMASK(27, 25)							 // Command delay cycles
#define	EBU_BUSAP_CMDDELAY_SHIFT				25
#define	EBU_BUSAP_AHOLDC						GENMASK(29, 28)							 // Address hold cycles for multiplexed accesses
#define	EBU_BUSAP_AHOLDC_SHIFT					28
#define	EBU_BUSAP_ADDRC							GENMASK(31, 30)							 // Address phase cycles
#define	EBU_BUSAP_ADDRC_SHIFT					30

/* EBU Emulator Address Select Register */
#define	EBU_EMUAS								MMIO32(EBU_BASE + 0x160)
#define	EBU_EMUAS_REGENAB						BIT(0)									 // Memory region enable
#define	EBU_EMUAS_ALTENAB						BIT(1)									 // Compare the alternate segment
#define	EBU_EMUAS_MASK							GENMASK(7, 4)							 // Number of base address bits from bit 26 included in the comparison
#define	EBU_EMUAS_MASK_SHIFT					4
#define	EBU_EMUAS_ALTSEG						GENMASK(11, 8)							 // Alternate segment compared with address bits 31-28
#define	EBU_EMUAS_ALTSEG_SHIFT					8
#define	EBU_EMUAS_BASE							GENMASK(31, 12)							 // Memory region base address
#define	EBU_EMUAS_BASE_SHIFT					12

/* EBU Emulator Bus Configuration Register */
#define	EBU_EMUBC								MMIO32(EBU_BASE + 0x168)
#define	EBU_EMUBC_MULTMAP						GENMASK(6, 0)							 // Delay cycle fields that use the CMULT multiplier
#define	EBU_EMUBC_MULTMAP_SHIFT					0
#define	EBU_EMUBC_UNK7							BIT(7)									 // Undocumented writable field
#define	EBU_EMUBC_WPRE							BIT(8)									 // A data access can abort a running prefetch
#define	EBU_EMUBC_AALIGN						BIT(9)									 // Align the address to the port width
#define	EBU_EMUBC_CTYPE							GENMASK(11, 10)							 // Address and data bus multiplexing for burst flash
#define	EBU_EMUBC_CTYPE_SHIFT					10
#define	EBU_EMUBC_CTYPE_NON_MULTIPLEXED			0x0
#define	EBU_EMUBC_CTYPE_MULTIPLEXED				0x400
#define	EBU_EMUBC_CTYPE_TWIN_16BIT_MULTIPLEXED	0x800
#define	EBU_EMUBC_CMULT							GENMASK(15, 13)							 // Multiplier for the delay cycles selected by MULTMAP
#define	EBU_EMUBC_CMULT_SHIFT					13
#define	EBU_EMUBC_CMULT_1						0x0
#define	EBU_EMUBC_CMULT_4						0x2000
#define	EBU_EMUBC_CMULT_8						0x4000
#define	EBU_EMUBC_CMULT_16						0x6000
#define	EBU_EMUBC_CMULT_32						0x8000
#define	EBU_EMUBC_ENDIAN						BIT(16)									 // Big endian access mode
#define	EBU_EMUBC_DLOAD							BIT(17)									 // Data accesses always come from the external bus, not the write buffer
#define	EBU_EMUBC_PRE							BIT(18)									 // Code accesses use the prefetch buffer
#define	EBU_EMUBC_WAITINV						BIT(19)									 // WAIT input is active high
#define	EBU_EMUBC_BCGEN							GENMASK(21, 20)							 // Byte control signal timing
#define	EBU_EMUBC_BCGEN_SHIFT					20
#define	EBU_EMUBC_BCGEN_CS						0x0
#define	EBU_EMUBC_BCGEN_CONTROL					0x100000
#define	EBU_EMUBC_BCGEN_WRITE_ENABLE			0x200000
#define	EBU_EMUBC_BCGEN_DQM						0x300000
#define	EBU_EMUBC_PORTW							GENMASK(23, 22)							 // Port width
#define	EBU_EMUBC_PORTW_SHIFT					22
#define	EBU_EMUBC_PORTW_16BIT					0x400000
#define	EBU_EMUBC_PORTW_32BIT					0x800000
#define	EBU_EMUBC_WAIT							GENMASK(25, 24)							 // External wait state input
#define	EBU_EMUBC_WAIT_SHIFT					24
#define	EBU_EMUBC_WAIT_OFF						0x0
#define	EBU_EMUBC_WAIT_ASYNC					0x1000000
#define	EBU_EMUBC_WAIT_SYNC						0x2000000
#define	EBU_EMUBC_XCMDDELAY						GENMASK(27, 26)							 // External command delay input
#define	EBU_EMUBC_XCMDDELAY_SHIFT				26
#define	EBU_EMUBC_XCMDDELAY_OFF					0x0
#define	EBU_EMUBC_XCMDDELAY_ASYNC				0x4000000
#define	EBU_EMUBC_XCMDDELAY_SYNC				0x8000000
#define	EBU_EMUBC_AGEN							GENMASK(30, 28)							 // Address generation
#define	EBU_EMUBC_AGEN_SHIFT					28
#define	EBU_EMUBC_AGEN_ASYNC_DEMULTIPLEXED		0x0
#define	EBU_EMUBC_AGEN_ASYNC_MULTIPLEXED		0x10000000
#define	EBU_EMUBC_AGEN_BURST_FLASH_0			0x20000000
#define	EBU_EMUBC_AGEN_SDRAM_0					0x30000000
#define	EBU_EMUBC_AGEN_SDRAM_1					0x40000000
#define	EBU_EMUBC_AGEN_BURST_FLASH_1			0x50000000
#define	EBU_EMUBC_WRITE							BIT(31)									 // Memory region write protection

/* EBU Emulator Bus Access Parameter Register */
#define	EBU_EMUBAP								MMIO32(EBU_BASE + 0x170)
#define	EBU_EMUBAP_DTACS						GENMASK(3, 0)							 // Recovery cycles between accesses to different regions
#define	EBU_EMUBAP_DTACS_SHIFT					0
#define	EBU_EMUBAP_DTARDWR						GENMASK(7, 4)							 // Recovery cycles between read and write accesses
#define	EBU_EMUBAP_DTARDWR_SHIFT				4
#define	EBU_EMUBAP_WRRECOVC						GENMASK(10, 8)							 // Recovery cycles after write accesses
#define	EBU_EMUBAP_WRRECOVC_SHIFT				8
#define	EBU_EMUBAP_RDRECOVC						GENMASK(13, 11)							 // Recovery cycles after read accesses
#define	EBU_EMUBAP_RDRECOVC_SHIFT				11
#define	EBU_EMUBAP_DATAC						GENMASK(15, 14)							 // Data hold cycles for write accesses
#define	EBU_EMUBAP_DATAC_SHIFT					14
#define	EBU_EMUBAP_BURSTC						GENMASK(18, 16)							 // Data cycles during burst accesses
#define	EBU_EMUBAP_BURSTC_SHIFT					16
#define	EBU_EMUBAP_WAITWRC						GENMASK(21, 19)							 // Wait states for write accesses
#define	EBU_EMUBAP_WAITWRC_SHIFT				19
#define	EBU_EMUBAP_WAITRDC						GENMASK(24, 22)							 // Wait states for read accesses
#define	EBU_EMUBAP_WAITRDC_SHIFT				22
#define	EBU_EMUBAP_CMDDELAY						GENMASK(27, 25)							 // Command delay cycles
#define	EBU_EMUBAP_CMDDELAY_SHIFT				25
#define	EBU_EMUBAP_AHOLDC						GENMASK(29, 28)							 // Address hold cycles for multiplexed accesses
#define	EBU_EMUBAP_AHOLDC_SHIFT					28
#define	EBU_EMUBAP_ADDRC						GENMASK(31, 30)							 // Address phase cycles
#define	EBU_EMUBAP_ADDRC_SHIFT					30

/* EBU Emulator Overlay Register */
#define	EBU_EMUOVL								MMIO32(EBU_BASE + 0x178)
#define	EBU_EMUOVL_OVERLAY						GENMASK(7, 0)							 // Chip selects that also assert CSovl
#define	EBU_EMUOVL_OVERLAY_SHIFT				0

/* EBU Test/Control Configuration Register */
#define	EBU_USERCON								MMIO32(EBU_BASE + 0x190)


// USART0 [MOD_NUM=0044, MOD_REV=F1, MOD_32BIT=00]
// USART interface (see ASCx in TC1766 datasheet)
#define	USART0_BASE						0xF1000000
#define	USART0							0xF1000000

#define	USART1_BASE						0xF1800000
#define	USART1							0xF1800000

/* Clock Control Register */
#define	USART_CLC(base)					MMIO32((base) + 0x00)

#define	USART_PISEL(base)				MMIO32((base) + 0x04)

/* Module Identifier Register */
#define	USART_ID(base)					MMIO32((base) + 0x08)

#define	USART_CON(base)					MMIO32((base) + 0x10)
#define	USART_CON_M						GENMASK(2, 0)			 // ASC Mode Control.
#define	USART_CON_M_SHIFT				0
#define	USART_CON_M_SYNC_8BIT			0x0
#define	USART_CON_M_ASYNC_8BIT			0x1
#define	USART_CON_M_ASYNC_IRDA_8BIT		0x2
#define	USART_CON_M_ASYNC_PARITY_7BIT	0x3
#define	USART_CON_M_ASYNC_9BIT			0x4
#define	USART_CON_M_ASYNC_WAKE_UP_8BIT	0x5
#define	USART_CON_M_ASYNC_PARITY_8BIT	0x7
#define	USART_CON_STP					BIT(3)					 // Number of stop bits (0: 1 stop bit; 1: two stop bits)
#define	USART_CON_STP_ONE				0x0
#define	USART_CON_STP_TWO				0x8
#define	USART_CON_REN					BIT(4)					 // Receiver bit enable (0: disable; 1: enable)
#define	USART_CON_PEN					BIT(5)					 // Parity check enable (0: ignore; 1: check)
#define	USART_CON_FEN					BIT(6)					 // Framing error check (0: ignore; 1: check)
#define	USART_CON_OEN					BIT(7)					 // Overrun check enable (0: ignore; 1: check)
#define	USART_CON_PE					BIT(8)					 // Parity error flag
#define	USART_CON_FE					BIT(9)					 // Framing error flag
#define	USART_CON_OE					BIT(10)					 // Overrun error flag
#define	USART_CON_FDE					BIT(11)					 // Fraction divider enable (0: disable; 1: enable)
#define	USART_CON_ODD					BIT(12)					 // Parity selection (0: even; 1: odd)
#define	USART_CON_BRS					BIT(13)					 // Baudrate selection (0: Pre-scaler /2; 1: Pre-scaler / 3)
#define	USART_CON_LB					BIT(14)					 // Loopback mode (0: disable; 1: enable)
#define	USART_CON_CON_R					BIT(15)					 // Baud rate generator run control (0: disable; 1: enable)

#define	USART_BG(base)					MMIO32((base) + 0x14)

#define	USART_FDV(base)					MMIO32((base) + 0x18)

#define	USART_PMW(base)					MMIO32((base) + 0x1C)
#define	USART_PMW_PW_VALUE				GENMASK(7, 0)			 // IrDA Pulse Width Value
#define	USART_PMW_PW_VALUE_SHIFT		0
#define	USART_PMW_IRPW					BIT(8)					 // IrDA Pulse Width Selection

#define	USART_TXB(base)					MMIO32((base) + 0x20)

#define	USART_RXB(base)					MMIO32((base) + 0x24)

#define	USART_ABCON(base)				MMIO32((base) + 0x30)
#define	USART_ABCON_ABEN				BIT(0)					 // Autobaud detection enable
#define	USART_ABCON_AUREN				BIT(1)					 // Auto control of CON.REN (too complex for here)
#define	USART_ABCON_ABSTEN				BIT(2)					 // Start of autobaud detect interrupt (0: dis; 1: en)
#define	USART_ABCON_ABDETEN				BIT(3)					 // Autobaud detection interrupt enable (0: dis; 1: en)
#define	USART_ABCON_FCDETEN				BIT(4)					 // Fir char of two byte frame detect
#define	USART_ABCON_ABEM_ECHO_DET		BIT(8)					 // Autobaud echo mode enabled during detection
#define	USART_ABCON_ABEM_ECHO_ALWAYS	BIT(9)					 // Autobaud echo mode always enabled
#define	USART_ABCON_TXINV				BIT(10)					 // Transmit invert enable (0: disable; 1: enable)
#define	USART_ABCON_RXINV				BIT(11)					 // Receive invert enable (0: disable; 1: enable)

#define	USART_ABSTAT(base)				MMIO32((base) + 0x34)
#define	USART_ABSTAT_FCSDET				BIT(0)					 // First character with small letter detected
#define	USART_ABSTAT_FCCDET				BIT(1)					 // First character with capital letter detected
#define	USART_ABSTAT_SCSDET				BIT(2)					 // Second character with small letter detected
#define	USART_ABSTAT_SCCDET				BIT(3)					 // Second character with capital letter detected
#define	USART_ABSTAT_DETWAIT			BIT(4)					 // Autobaud detect is waiting

#define	USART_RXFCON(base)				MMIO32((base) + 0x40)
#define	USART_RXFCON_RXFEN				BIT(0)					 // Receive FIFO enable
#define	USART_RXFCON_RXFFLU				BIT(1)					 // Receive FIFO flush
#define	USART_RXFCON_RXTMEN				BIT(2)					 // Receive FIFO transparent mode enable
#define	USART_RXFCON_RXFITL				GENMASK(11, 8)			 // Receive FIFO interrupt trigger level
#define	USART_RXFCON_RXFITL_SHIFT		8

#define	USART_TXFCON(base)				MMIO32((base) + 0x44)
#define	USART_TXFCON_TXFEN				BIT(0)					 // Transmit FIFO enable
#define	USART_TXFCON_TXFFLU				BIT(1)					 // Transmit FIFO flush
#define	USART_TXFCON_TXTMEN				BIT(2)					 // Transmit FIFO transparent mode enable
#define	USART_TXFCON_TXFITL				GENMASK(11, 8)			 // Transmit FIFO interrupt trigger level
#define	USART_TXFCON_TXFITL_SHIFT		8

#define	USART_FSTAT(base)				MMIO32((base) + 0x48)
#define	USART_FSTAT_RXFFL				GENMASK(3, 0)			 // Receive FIFO filling level mask
#define	USART_FSTAT_RXFFL_SHIFT			0
#define	USART_FSTAT_TXFFL				GENMASK(11, 8)			 // Transmit FIFO filling level mask
#define	USART_FSTAT_TXFFL_SHIFT			8

#define	USART_WHBCON(base)				MMIO32((base) + 0x50)
#define	USART_WHBCON_CLRREN				BIT(4)					 // Clear receiver enable bit
#define	USART_WHBCON_SETREN				BIT(5)					 // Set receiver enable bit
#define	USART_WHBCON_CLRPE				BIT(8)					 // Clear parity error flag
#define	USART_WHBCON_CLRFE				BIT(9)					 // Clear framing error flag
#define	USART_WHBCON_CLROE				BIT(10)					 // Clear overrun error flag
#define	USART_WHBCON_SETPE				BIT(11)					 // Set parity error flag
#define	USART_WHBCON_SETFE				BIT(12)					 // Set framing error flag
#define	USART_WHBCON_SETOE				BIT(13)					 // Set overrun error flag

#define	USART_WHBABCON(base)			MMIO32((base) + 0x54)
#define	USART_WHBABCON_CLRABEN			BIT(0)					 // Clear autobaud detection enable
#define	USART_WHBABCON_SETABEN			BIT(1)					 // Set autobaud detection enable

#define	USART_WHBABSTAT(base)			MMIO32((base) + 0x58)
#define	USART_WHBABSTAT_CLRFCSDET		BIT(0)					 // Clear first small character detected flag
#define	USART_WHBABSTAT_CLRFCCDET		BIT(1)					 // Clear first capital character detected flag
#define	USART_WHBABSTAT_CLRSCSDET		BIT(2)					 // Clear second small character detected flag
#define	USART_WHBABSTAT_CLRSCCDET		BIT(3)					 // Clear second capital character detected flag
#define	USART_WHBABSTAT_CLRDETWAIT		BIT(4)					 // Clear autobaud detection waiting flag
#define	USART_WHBABSTAT_SETFCSDET		BIT(5)					 // Set first small character detected flag
#define	USART_WHBABSTAT_SETFCCDET		BIT(6)					 // Set first capital character detected flag
#define	USART_WHBABSTAT_SETSCSDET		BIT(7)					 // Set second small character detected flag
#define	USART_WHBABSTAT_SETSCCDET		BIT(8)					 // Set second capital character detected flag
#define	USART_WHBABSTAT_SETDETWAIT		BIT(9)					 // Set autobaud detection waiting flag

#define	USART_FCCON(base)				MMIO32((base) + 0x5C)
#define	USART_FCCON_RTSEN				BIT(0)					 // RTS enable (0: disable; 1: enable)
#define	USART_FCCON_CTSEN				BIT(1)					 // CTS enable (0: disable; 1: enable)
#define	USART_FCCON_RTS					BIT(4)					 // RTS control bit
#define	USART_FCCON_RTS_TRIGGER			GENMASK(13, 8)			 // RTS receive FIFO trigger level
#define	USART_FCCON_RTS_TRIGGER_SHIFT	8

#define	USART_FCSTAT(base)				MMIO32((base) + 0x60)
#define	USART_FCSTAT_CTS				BIT(0)					 // CTS Status (0: inactive; 1: active)

#define	USART_IMSC(base)				MMIO32((base) + 0x64)
#define	USART_IMSC_TX					BIT(0)					 // Transmit interrupt mask
#define	USART_IMSC_TB					BIT(1)					 // Transmit buffer interrupt mask
#define	USART_IMSC_RX					BIT(2)					 // Receive interrupt mask
#define	USART_IMSC_ERR					BIT(3)					 // Error interrupt mask
#define	USART_IMSC_ABSTART				BIT(4)					 // Autobaud start interrupt mask
#define	USART_IMSC_ABDET				BIT(5)					 // Autobaud detected interrupt mask
#define	USART_IMSC_CTS					BIT(6)					 // CTS change interrupt mask
#define	USART_IMSC_TMO					BIT(7)					 // RX timeout interrupt mask

#define	USART_RIS(base)					MMIO32((base) + 0x68)
#define	USART_RIS_TX					BIT(0)					 // Transmit interrupt mask
#define	USART_RIS_TB					BIT(1)					 // Transmit buffer interrupt mask
#define	USART_RIS_RX					BIT(2)					 // Receive interrupt mask
#define	USART_RIS_ERR					BIT(3)					 // Error interrupt mask
#define	USART_RIS_ABSTART				BIT(4)					 // Autobaud start raw interrupt status
#define	USART_RIS_ABDET					BIT(5)					 // Autobaud detected raw interrupt status
#define	USART_RIS_CTS					BIT(6)					 // CTS change raw interrupt status
#define	USART_RIS_TMO					BIT(7)					 // RX timeout interrupt mask

#define	USART_MIS(base)					MMIO32((base) + 0x6C)
#define	USART_MIS_TX					BIT(0)					 // Transmit interrupt mask
#define	USART_MIS_TB					BIT(1)					 // Transmit buffer interrupt mask
#define	USART_MIS_RX					BIT(2)					 // Receive interrupt mask
#define	USART_MIS_ERR					BIT(3)					 // Error interrupt mask
#define	USART_MIS_ABSTART				BIT(4)					 // Autobaud start masked interrupt status
#define	USART_MIS_ABDET					BIT(5)					 // Autobaud detected masked interrupt status
#define	USART_MIS_CTS					BIT(6)					 // CTS change masked interrupt status
#define	USART_MIS_TMO					BIT(7)					 // RX timeout interrupt mask

#define	USART_ICR(base)					MMIO32((base) + 0x70)
#define	USART_ICR_TX					BIT(0)					 // Transmit interrupt mask
#define	USART_ICR_TB					BIT(1)					 // Transmit buffer interrupt mask
#define	USART_ICR_RX					BIT(2)					 // Receive interrupt mask
#define	USART_ICR_ERR					BIT(3)					 // Error interrupt mask
#define	USART_ICR_ABSTART				BIT(4)					 // Autobaud start interrupt clear
#define	USART_ICR_ABDET					BIT(5)					 // Autobaud detected interrupt clear
#define	USART_ICR_CTS					BIT(6)					 // CTS change interrupt clear
#define	USART_ICR_TMO					BIT(7)					 // RX timeout interrupt mask

#define	USART_ISR(base)					MMIO32((base) + 0x74)
#define	USART_ISR_TX					BIT(0)					 // Transmit interrupt mask
#define	USART_ISR_TB					BIT(1)					 // Transmit buffer interrupt mask
#define	USART_ISR_RX					BIT(2)					 // Receive interrupt mask
#define	USART_ISR_ERR					BIT(3)					 // Error interrupt mask
#define	USART_ISR_ABSTART				BIT(4)					 // Autobaud start interrupt set
#define	USART_ISR_ABDET					BIT(5)					 // Autobaud detected interrupt set
#define	USART_ISR_CTS					BIT(6)					 // CTS change interrupt set
#define	USART_ISR_TMO					BIT(7)					 // RX timeout interrupt mask

#define	USART_DMAE(base)				MMIO32((base) + 0x78)
#define	USART_DMAE_TX					BIT(0)					 // Transmit DMA Enable. If this bit is set to 1, DMA for the transmit FIFO is enabled
#define	USART_DMAE_RX					BIT(1)					 // Receive DMA Enable. If this bit is set to 1, DMA for the receive FIFO is enabled.

#define	USART_TMO(base)					MMIO32((base) + 0x7C)


// SSC [MOD_NUM=0045, MOD_REV=31, MOD_32BIT=00]
// SSC, an SPI controller (see SSC0 in lantiq)
#define	SSC_BASE				0xF1100000
/* Clock Control Register */
#define	SSC_CLC					MMIO32(SSC_BASE + 0x00)

/* Port Input Select Register */
#define	SSC_PISEL				MMIO32(SSC_BASE + 0x04)
#define	SSC_PISEL_MRIS			BIT(0)					 // Master Mode Receive Input Select
#define	SSC_PISEL_SRIS			BIT(1)					 // Slave Mode Receive Input Select
#define	SSC_PISEL_SCIS			BIT(2)					 // Slave Mode Clock Input Select
#define	SSC_PISEL_SLSIS			GENMASK(5, 3)			 // Slave Mode Slave Select Input Selection
#define	SSC_PISEL_SLSIS_SHIFT	3
#define	SSC_PISEL_STIP			BIT(8)					 // Slave Transmit Idle State Polarity

/* Module Identifier Register */
#define	SSC_ID					MMIO32(SSC_BASE + 0x08)

/* Control Register */
#define	SSC_CON					MMIO32(SSC_BASE + 0x10)
#define	SSC_CON_BC				GENMASK(3, 0)			 // Bit Count Status
#define	SSC_CON_BC_SHIFT		0
#define	SSC_CON_BM				GENMASK(3, 0)			 // Data Width Selection
#define	SSC_CON_BM_SHIFT		0
#define	SSC_CON_BM_1			0x0
#define	SSC_CON_BM_2			0x1
#define	SSC_CON_BM_3			0x2
#define	SSC_CON_BM_4			0x3
#define	SSC_CON_BM_5			0x4
#define	SSC_CON_BM_6			0x5
#define	SSC_CON_BM_7			0x6
#define	SSC_CON_BM_8			0x7
#define	SSC_CON_BM_9			0x8
#define	SSC_CON_BM_10			0x9
#define	SSC_CON_BM_11			0xA
#define	SSC_CON_BM_12			0xB
#define	SSC_CON_BM_13			0xC
#define	SSC_CON_BM_14			0xD
#define	SSC_CON_BM_15			0xE
#define	SSC_CON_BM_16			0xF
#define	SSC_CON_HB				BIT(4)					 // Heading Bit Control
#define	SSC_CON_HB_LSB			0x0
#define	SSC_CON_HB_MSB			0x10
#define	SSC_CON_PH				BIT(5)					 // Clock Phase Control (CPHA)
#define	SSC_CON_PH_0			0x0
#define	SSC_CON_PH_1			0x20
#define	SSC_CON_PO				BIT(6)					 // Clock Polarity Control (CPOL)
#define	SSC_CON_PO_0			0x0
#define	SSC_CON_PO_1			0x40
#define	SSC_CON_LB				BIT(7)					 // Loop-Back Control
#define	SSC_CON_TE				BIT(8)					 // Transmit Error Flag
#define	SSC_CON_TEN				BIT(8)					 // Transmit Error Enable
#define	SSC_CON_RE				BIT(9)					 // Receive Error Flag
#define	SSC_CON_REN				BIT(9)					 // Receive Error Enable
#define	SSC_CON_PE				BIT(10)					 // Phase Error Flag
#define	SSC_CON_PEN				BIT(10)					 // Phase Error Enable
#define	SSC_CON_BE				BIT(11)					 // Baud Rate Error Flag
#define	SSC_CON_BEN				BIT(11)					 // Baud Rate Error Enable
#define	SSC_CON_AREN			BIT(12)					 // Automatic Reset Enable
#define	SSC_CON_BSY				BIT(12)					 // Busy Flag
#define	SSC_CON_LOCK			BIT(13)					 // Lock bit for the 8 MSB bits of the Transmist data register
#define	SSC_CON_MS				BIT(14)					 // Master Select
#define	SSC_CON_MS_SLAVE		0x0
#define	SSC_CON_MS_MASTER		0x4000
#define	SSC_CON_EN				BIT(15)					 // Enable Bit

/* Baud Rate Timer Reload Register */
#define	SSC_BR					MMIO32(SSC_BASE + 0x14)
#define	SSC_BR_BR_VALUE			GENMASK(15, 0)			 // Baud Rate Timer/Reload Register Value
#define	SSC_BR_BR_VALUE_SHIFT	0

/* Transmit Buffer Register */
#define	SSC_TB					MMIO32(SSC_BASE + 0x20)
#define	SSC_TB_TB_VALUE			GENMASK(15, 0)			 // Transmit Data Register Value
#define	SSC_TB_TB_VALUE_SHIFT	0

/* Receive Buffer Register */
#define	SSC_RB					MMIO32(SSC_BASE + 0x24)
#define	SSC_RB_RB_VALUE			GENMASK(15, 0)			 // Receive Data Register Value
#define	SSC_RB_RB_VALUE_SHIFT	0

/* Receive FIFO Control Register */
#define	SSC_RXFCON				MMIO32(SSC_BASE + 0x30)
#define	SSC_RXFCON_RXFEN		BIT(0)					 // Receive FIFO Enable
#define	SSC_RXFCON_RXFLU		BIT(1)					 // Receive FIFO Flush
#define	SSC_RXFCON_RXTMEN		BIT(2)					 // Receive FIFO Transparent Mode Enable
#define	SSC_RXFCON_RXFITL		GENMASK(13, 8)			 // Receive FIFO Interrupt Trigger Level
#define	SSC_RXFCON_RXFITL_SHIFT	8

#define	SSC_TXFCON				MMIO32(SSC_BASE + 0x34)
#define	SSC_TXFCON_TXFEN		BIT(0)					 // Receive FIFO Enable
#define	SSC_TXFCON_TXFLU		BIT(1)					 // Receive FIFO Flush
#define	SSC_TXFCON_TXTMEN		BIT(2)					 // Receive FIFO Transparent Mode Enable
#define	SSC_TXFCON_TXFITL		GENMASK(13, 8)			 // Receive FIFO Interrupt Trigger Level
#define	SSC_TXFCON_TXFITL_SHIFT	8

#define	SSC_FSTAT				MMIO32(SSC_BASE + 0x38)
#define	SSC_FSTAT_RXFFL			GENMASK(5, 0)			 // Receive FIFO Filling Level
#define	SSC_FSTAT_RXFFL_SHIFT	0
#define	SSC_FSTAT_TXFFL			GENMASK(13, 8)			 // Transmit FIFO Filling Level
#define	SSC_FSTAT_TXFFL_SHIFT	8

/* Write Hardware-Modified Control Register */
#define	SSC_WHBCON				MMIO32(SSC_BASE + 0x40)
#define	SSC_WHBCON_CLRTE		BIT(8)					 // Clear Transmit Error Flag
#define	SSC_WHBCON_CLRRE		BIT(9)					 // Clear Receive Error Flag
#define	SSC_WHBCON_CLRPE		BIT(10)					 // Clear Phase Error Flag
#define	SSC_WHBCON_CLRBE		BIT(11)					 // Clear Baud Rate Error Flag
#define	SSC_WHBCON_SETTE		BIT(12)					 // Set Transmit Error Flag
#define	SSC_WHBCON_SETRE		BIT(13)					 // Set Receive Error Flag
#define	SSC_WHBCON_SETPE		BIT(14)					 // Set Phase Error Flag
#define	SSC_WHBCON_SETBE		BIT(15)					 // Set Baud Rate Error Flag

#define	SSC_UNK1				MMIO32(SSC_BASE + 0x44)

#define	SSC_IMSC				MMIO32(SSC_BASE + 0x48)
#define	SSC_IMSC_TX				BIT(0)					 // Transmit interrupt mask
#define	SSC_IMSC_RX				BIT(1)					 // Receive interrupt mask
#define	SSC_IMSC_ERR			BIT(2)					 // Error interrupt mask

#define	SSC_RIS					MMIO32(SSC_BASE + 0x4C)
#define	SSC_RIS_TX				BIT(0)					 // Transmit interrupt raw status
#define	SSC_RIS_RX				BIT(1)					 // Receive interrupt raw status
#define	SSC_RIS_ERR				BIT(2)					 // Error interrupt raw status

#define	SSC_MIS					MMIO32(SSC_BASE + 0x50)
#define	SSC_MIS_TX				BIT(0)					 // Transmit interrupt status
#define	SSC_MIS_RX				BIT(1)					 // Receive interrupt status
#define	SSC_MIS_ERR				BIT(2)					 // Error interrupt status

#define	SSC_ICR					MMIO32(SSC_BASE + 0x54)
#define	SSC_ICR_TX				BIT(0)					 // Transmit interrupt mask
#define	SSC_ICR_RX				BIT(1)					 // Receive interrupt mask
#define	SSC_ICR_ERR				BIT(2)					 // Error interrupt mask

#define	SSC_ISR					MMIO32(SSC_BASE + 0x58)
#define	SSC_ISR_TX				BIT(0)					 // Transmit interrupt set
#define	SSC_ISR_RX				BIT(1)					 // Receive interrupt set
#define	SSC_ISR_ERR				BIT(2)					 // Error interrupt set

#define	SSC_DMAE				MMIO32(SSC_BASE + 0x5C)
#define	SSC_DMAE_TX				BIT(0)					 // Transmit interrupt mask
#define	SSC_DMAE_RX				BIT(1)					 // Receive interrupt mask

#define	SSC_UNK2				MMIO32(SSC_BASE + 0x60)


// SIM [MOD_NUM=F000, MOD_REV=32, MOD_32BIT=C0]
// SIM Card Interface
#define	SIM_BASE					0xF1300000
/* Clock Control Register */
#define	SIM_CLC						MMIO32(SIM_BASE + 0x00)

/* Module Identifier Register */
#define	SIM_ID						MMIO32(SIM_BASE + 0x08)

/* SIM Control Register */
#define	SIM_CON						MMIO32(SIM_BASE + 0x20)
#define	SIM_CON_INCON				BIT(0)					 // Character convention (0: direct; 1: inverse)
#define	SIM_CON_SIMT0				BIT(1)					 // Protocol mode (0: character; 1: hardware T=0)
#define	SIM_CON_SIMIOL				BIT(2)					 // SIM I/O line enable
#define	SIM_CON_SIMEN				BIT(3)					 // SIM interface enable
#define	SIM_CON_SIMVCC				BIT(4)					 // SIM supply voltage enable
#define	SIM_CON_SIMRST				BIT(5)					 // SIM reset output level
#define	SIM_CON_ERROFF				BIT(6)					 // Disable error signalling
#define	SIM_CON_RPTOFF				BIT(7)					 // Disable character retransmission
#define	SIM_CON_APDWN				BIT(8)					 // Automatic power-down enable
#define	SIM_CON_SIMPDWN				BIT(9)					 // Force automatic power-down
#define	SIM_CON_SIMON				BIT(10)					 // SIM clock enable
#define	SIM_CON_CLKSEL				BIT(11)					 // SIM clock selection
#define	SIM_CON_CLKHIGH				BIT(12)					 // Clock-stop level selection
#define	SIM_CON_UARTON				BIT(13)					 // UART and protocol clock enable
#define	SIM_CON_SMCSWACT			BIT(14)					 // Smart-card interface data switch
#define	SIM_CON_SIMT1				BIT(15)					 // Hardware T=1 / DMA transfer mode enable

/* SIM Baud Rate Factor Register */
#define	SIM_BRF						MMIO32(SIM_BASE + 0x24)
#define	SIM_BRF_BRF					GENMASK(6, 0)			 // Baud-rate factor F / (4D)
#define	SIM_BRF_BRF_SHIFT			0

/* Status Register */
#define	SIM_STAT					MMIO32(SIM_BASE + 0x28)
#define	SIM_STAT_UARTOK				BIT(0)					 // A byte was received or transmitted successfully
#define	SIM_STAT_PARINT				BIT(1)					 // Parity error
#define	SIM_STAT_OVRRUN				BIT(2)					 // Transmit or receive overrun
#define	SIM_STAT_T0END				BIT(3)					 // Hardware T=0 instruction completed
#define	SIM_STAT_SIMDET				BIT(4)					 // SIM presence input state
#define	SIM_STAT_CHTIMEOUT			BIT(5)					 // Character timer expired
#define	SIM_STAT_UNK6				BIT(6)
#define	SIM_STAT_UNK7				BIT(7)
#define	SIM_STAT_UNK8				BIT(8)

/* SIM Event Enable Register */
#define	SIM_IRQEN					MMIO32(SIM_BASE + 0x2C)
#define	SIM_IRQEN_ENOKINT			BIT(0)					 // UARTOK event enable
#define	SIM_IRQEN_ENPAR				BIT(1)					 // PARINT event enable
#define	SIM_IRQEN_ENOVR				BIT(2)					 // OVRRUN event enable
#define	SIM_IRQEN_ENT0END			BIT(3)					 // T0END event enable
#define	SIM_IRQEN_ENCHTIMER			BIT(4)					 // Character timer event enable
#define	SIM_IRQEN_ENBWTTIMER		BIT(5)					 // Block waiting timer event enable
#define	SIM_IRQEN_UNK6				BIT(6)

/* Receive Spacing Register */
#define	SIM_RXSPC					MMIO32(SIM_BASE + 0x30)
#define	SIM_RXSPC_RXSPC				GENMASK(7, 0)			 // RX-to-TX spacing in 1/16 ETU
#define	SIM_RXSPC_RXSPC_SHIFT		0

/* Transmit Spacing Register */
#define	SIM_TXSPC					MMIO32(SIM_BASE + 0x34)
#define	SIM_TXSPC_TXSPC				GENMASK(7, 0)			 // Extra TX-to-TX spacing in ETU
#define	SIM_TXSPC_TXSPC_SHIFT		0

/* Character Timer Register */
#define	SIM_CHTIMER					MMIO32(SIM_BASE + 0x38)
#define	SIM_CHTIMER_CHTIMER			GENMASK(23, 0)			 // Character wait timeout in ETU
#define	SIM_CHTIMER_CHTIMER_SHIFT	0

#define	SIM_UNK3C					MMIO32(SIM_BASE + 0x3C)
#define	SIM_UNK3C_VALUE				GENMASK(4, 0)
#define	SIM_UNK3C_VALUE_SHIFT		0

#define	SIM_UNK40					MMIO32(SIM_BASE + 0x40)
#define	SIM_UNK40_VALUE				GENMASK(10, 0)
#define	SIM_UNK40_VALUE_SHIFT		0

/* Block Waiting Timer Register */
#define	SIM_BWT						MMIO32(SIM_BASE + 0x44)
#define	SIM_BWT_BWT					GENMASK(23, 0)			 // Block wait timeout in ETU
#define	SIM_BWT_BWT_SHIFT			0

/* Transmit Buffer Register */
#define	SIM_TXB						MMIO32(SIM_BASE + 0x50)
#define	SIM_TXB_VALUE				GENMASK(7, 0)
#define	SIM_TXB_VALUE_SHIFT			0

/* Receive Buffer Register */
#define	SIM_RXB						MMIO32(SIM_BASE + 0x54)
#define	SIM_RXB_VALUE				GENMASK(7, 0)
#define	SIM_RXB_VALUE_SHIFT			0

/* T=0 Instruction Class Register */
#define	SIM_INS						MMIO32(SIM_BASE + 0x58)
#define	SIM_INS_INS					GENMASK(7, 0)			 // Instruction byte
#define	SIM_INS_INS_SHIFT			0
#define	SIM_INS_INSDIR				BIT(8)					 // Instruction direction (0: transmit; 1: receive)

/* T=0 Parameter 3 Register */
#define	SIM_P3						MMIO32(SIM_BASE + 0x5C)
#define	SIM_P3_P3					GENMASK(7, 0)			 // Number of bytes to transmit or receive
#define	SIM_P3_P3_SHIFT				0

/* T=0 Status Word 1 Register */
#define	SIM_SW1						MMIO32(SIM_BASE + 0x60)
#define	SIM_SW1_SW1					GENMASK(7, 0)
#define	SIM_SW1_SW1_SHIFT			0

/* T=0 Status Word 2 Register */
#define	SIM_SW2						MMIO32(SIM_BASE + 0x64)
#define	SIM_SW2_SW2					GENMASK(7, 0)
#define	SIM_SW2_SW2_SHIFT			0

/* Interrupt Mask Control Register */
#define	SIM_IMSC					MMIO32(SIM_BASE + 0x70)
#define	SIM_IMSC_ERR				BIT(0)					 // Status/error interrupt
#define	SIM_IMSC_IN					BIT(1)					 // SIM presence interrupt
#define	SIM_IMSC_OK					BIT(2)					 // Successful character interrupt

/* Raw Interrupt Status Register */
#define	SIM_RIS						MMIO32(SIM_BASE + 0x74)
#define	SIM_RIS_ERR					BIT(0)					 // Status/error interrupt
#define	SIM_RIS_IN					BIT(1)					 // SIM presence interrupt
#define	SIM_RIS_OK					BIT(2)					 // Successful character interrupt

/* Masked Interrupt Status Register */
#define	SIM_MIS						MMIO32(SIM_BASE + 0x78)
#define	SIM_MIS_ERR					BIT(0)					 // Status/error interrupt
#define	SIM_MIS_IN					BIT(1)					 // SIM presence interrupt
#define	SIM_MIS_OK					BIT(2)					 // Successful character interrupt

/* Interrupt Clear Register */
#define	SIM_ICR						MMIO32(SIM_BASE + 0x7C)
#define	SIM_ICR_ERR					BIT(0)					 // Status/error interrupt
#define	SIM_ICR_IN					BIT(1)					 // SIM presence interrupt
#define	SIM_ICR_OK					BIT(2)					 // Successful character interrupt

/* Interrupt Set Register */
#define	SIM_ISR						MMIO32(SIM_BASE + 0x80)
#define	SIM_ISR_ERR					BIT(0)					 // Status/error interrupt
#define	SIM_ISR_IN					BIT(1)					 // SIM presence interrupt
#define	SIM_ISR_OK					BIT(2)					 // Successful character interrupt

/* DMA Enable Register */
#define	SIM_DMAE					MMIO32(SIM_BASE + 0x84)
#define	SIM_DMAE_OK					BIT(0)					 // Successful-character DMA request enable


// USB [MOD_NUM=F047, MOD_REV=12, MOD_32BIT=C0]
// sci-worx USB device controller
#define	USB_BASE												0xF2200000
/* Endpoint Enable Register, endpoints 0-7 */
#define	USB_EP_ENABLE_LOW										MMIO32(USB_BASE + 0x00)
#define	USB_EP_ENABLE_LOW_ENDPOINTS								GENMASK(7, 0)							 // Bit n enables endpoint n
#define	USB_EP_ENABLE_LOW_ENDPOINTS_SHIFT						0

/* Endpoint Enable Register, endpoints 8-10 */
#define	USB_EP_ENABLE_HIGH										MMIO32(USB_BASE + 0x04)
#define	USB_EP_ENABLE_HIGH_ENDPOINTS							GENMASK(2, 0)							 // Bit n enables endpoint n + 8
#define	USB_EP_ENABLE_HIGH_ENDPOINTS_SHIFT						0

/* USB Device Address Register (bus reset clears ADDRESS) */
#define	USB_DEVICE_ADDRESS										MMIO32(USB_BASE + 0x08)
#define	USB_DEVICE_ADDRESS_ADDRESS								GENMASK(6, 0)							 // USB device address
#define	USB_DEVICE_ADDRESS_ADDRESS_SHIFT						0
#define	USB_DEVICE_ADDRESS_ENABLE								BIT(7)									 // Enable the device function

/* USB Frame Number High Register */
#define	USB_FRAME_NUMBER_HIGH									MMIO32(USB_BASE + 0x0C)
#define	USB_FRAME_NUMBER_HIGH_VALUE								GENMASK(3, 0)							 // Frame number bits 10:7
#define	USB_FRAME_NUMBER_HIGH_VALUE_SHIFT						0

/* USB Frame Number Low Register */
#define	USB_FRAME_NUMBER_LOW									MMIO32(USB_BASE + 0x10)
#define	USB_FRAME_NUMBER_LOW_VALUE								GENMASK(6, 0)							 // Frame number bits 6:0
#define	USB_FRAME_NUMBER_LOW_VALUE_SHIFT						0

/* USB Core Control Register */
#define	USB_CONTROL												MMIO32(USB_BASE + 0x18)
#define	USB_CONTROL_ENABLE										BIT(0)									 // Enable the core; 0 resets configuration, interrupts and timers, core registers read 0

/* Setup Packet Byte Register */
#define	USB_SETUP_PACKET(n)										MMIO32(USB_BASE + 0x1C + ((n) * 0x4))
#define	USB_SETUP_PACKET_DATA									GENMASK(7, 0)							 // SETUP packet byte
#define	USB_SETUP_PACKET_DATA_SHIFT								0

/* Endpoint Configuration Register; slot 0 = EP0 OUT, 1 = EP0 IN, n + 1 = EPn */
#define	USB_EP_CONFIG(n)										MMIO32(USB_BASE + 0x3C + ((n) * 0x4))
#define	USB_EP_CONFIG_ZLP										BIT(0)									 // IN: send a zero-length packet; OUT: zero-length packet received
#define	USB_EP_CONFIG_ISO										BIT(1)									 // Isochronous endpoint (EP1-EP10); bits 5:4 read as zero while set
#define	USB_EP_CONFIG_CONTROL									BIT(2)									 // Control endpoint (read-only)
#define	USB_EP_CONFIG_IN										BIT(3)									 // IN endpoint (read-only)
#define	USB_EP_CONFIG_TOGGLE									BIT(4)									 // Data toggle of a non-isochronous endpoint
#define	USB_EP_CONFIG_NAK										BIT(5)									 // Slot not armed; set when a transfer completes
#define	USB_EP_CONFIG_STALL										BIT(6)									 // Answer tokens with STALL
#define	USB_EP_CONFIG_SETUP										BIT(7)									 // EP0 OUT received a SETUP packet

/* Endpoint Maximum Packet Size High Register, endpoints 0-10 */
#define	USB_EP_MAX_PACKET_HIGH(n)								MMIO32(USB_BASE + 0x80 + ((n) * 0x10))
#define	USB_EP_MAX_PACKET_HIGH_VALUE							GENMASK(2, 0)							 // Maximum packet size bits 10:8
#define	USB_EP_MAX_PACKET_HIGH_VALUE_SHIFT						0

/* Endpoint Maximum Packet Size Low Register, endpoints 0-10 */
#define	USB_EP_MAX_PACKET_LOW(n)								MMIO32(USB_BASE + 0x84 + ((n) * 0x10))
#define	USB_EP_MAX_PACKET_LOW_VALUE								GENMASK(7, 0)							 // Maximum packet size bits 7:0
#define	USB_EP_MAX_PACKET_LOW_VALUE_SHIFT						0

/* Global Interrupt Status Register (write one to clear) */
#define	USB_GLOBAL_INT_STATUS									MMIO32(USB_BASE + 0x180)
#define	USB_GLOBAL_INT_STATUS_SOF								BIT(0)									 // Start of frame received
#define	USB_GLOBAL_INT_STATUS_EP0_OUT							BIT(1)									 // EP0 OUT or SETUP packet received
#define	USB_GLOBAL_INT_STATUS_EP0_IN							BIT(2)									 // EP0 IN packet sent
#define	USB_GLOBAL_INT_STATUS_DMA0								BIT(3)									 // Enabled DMA event of endpoints 1-8
#define	USB_GLOBAL_INT_STATUS_DMA1								BIT(4)									 // Enabled DMA event of endpoints 9-10
#define	USB_GLOBAL_INT_STATUS_EVENT								BIT(5)									 // Enabled USB event latched
#define	USB_GLOBAL_INT_STATUS_EP_READY_LOW						BIT(6)									 // Enabled FIFO ready event of endpoints 0-7
#define	USB_GLOBAL_INT_STATUS_EP_READY_HIGH						BIT(7)									 // Enabled FIFO ready event of endpoints 8-10

/* Global Interrupt Enable Register (gates the IRQ line) */
#define	USB_GLOBAL_INT_ENABLE									MMIO32(USB_BASE + 0x184)
#define	USB_GLOBAL_INT_ENABLE_EP0_OUT							BIT(1)									 // EP0 OUT or SETUP packet received
#define	USB_GLOBAL_INT_ENABLE_EP0_IN							BIT(2)									 // EP0 IN packet sent
#define	USB_GLOBAL_INT_ENABLE_EVENT								BIT(5)									 // Enabled USB event latched
#define	USB_GLOBAL_INT_ENABLE_EP_READY_LOW						BIT(6)									 // Enabled FIFO ready event of endpoints 0-7
#define	USB_GLOBAL_INT_ENABLE_EP_READY_HIGH						BIT(7)									 // Enabled FIFO ready event of endpoints 8-10

/* DMA Channel Group 0 Interrupt Status Register (write one to clear) */
#define	USB_DMA0_INT_STATUS										MMIO32(USB_BASE + 0x188)
#define	USB_DMA0_INT_STATUS_SOURCES								GENMASK(7, 0)
#define	USB_DMA0_INT_STATUS_SOURCES_SHIFT						0

/* DMA Channel Group 0 Interrupt Enable Register */
#define	USB_DMA0_INT_ENABLE										MMIO32(USB_BASE + 0x18C)
#define	USB_DMA0_INT_ENABLE_SOURCES								GENMASK(7, 0)
#define	USB_DMA0_INT_ENABLE_SOURCES_SHIFT						0

/* DMA Channel Group 1 Interrupt Status Register (write one to clear) */
#define	USB_DMA1_INT_STATUS										MMIO32(USB_BASE + 0x190)
#define	USB_DMA1_INT_STATUS_SOURCES								GENMASK(1, 0)
#define	USB_DMA1_INT_STATUS_SOURCES_SHIFT						0

/* DMA Channel Group 1 Interrupt Enable Register */
#define	USB_DMA1_INT_ENABLE										MMIO32(USB_BASE + 0x194)
#define	USB_DMA1_INT_ENABLE_SOURCES								GENMASK(1, 0)
#define	USB_DMA1_INT_ENABLE_SOURCES_SHIFT						0

/* USB Event Interrupt Status Register (write one to clear) */
#define	USB_EVENT_INT_STATUS									MMIO32(USB_BASE + 0x198)
#define	USB_EVENT_INT_STATUS_WAKEUP_DONE						BIT(0)									 // Remote wakeup signalling finished
#define	USB_EVENT_INT_STATUS_SUSPEND							BIT(1)									 // Bus idle for 3 ms
#define	USB_EVENT_INT_STATUS_IDLE								BIT(2)									 // Bus idle for 5 ms (2 ms after SUSPEND)
#define	USB_EVENT_INT_STATUS_RESET								BIT(3)									 // Bus reset (SE0) detected
#define	USB_EVENT_INT_STATUS_RESUME								BIT(4)									 // Resume signalling from the host
#define	USB_EVENT_INT_STATUS_SETUP								BIT(5)									 // SETUP packet received
#define	USB_EVENT_INT_STATUS_EP_DONE_LOW						BIT(6)									 // Transfer done event of endpoints 0-7
#define	USB_EVENT_INT_STATUS_EP_DONE_HIGH						BIT(7)									 // Transfer done event of endpoints 8-10

/* USB Event Interrupt Enable Register (gates GLOBAL_INT_STATUS.EVENT) */
#define	USB_EVENT_INT_ENABLE									MMIO32(USB_BASE + 0x19C)
#define	USB_EVENT_INT_ENABLE_WAKEUP_DONE						BIT(0)									 // Remote wakeup signalling finished
#define	USB_EVENT_INT_ENABLE_SUSPEND							BIT(1)									 // Bus idle for 3 ms
#define	USB_EVENT_INT_ENABLE_IDLE								BIT(2)									 // Bus idle for 5 ms (2 ms after SUSPEND)
#define	USB_EVENT_INT_ENABLE_RESET								BIT(3)									 // Bus reset (SE0) detected
#define	USB_EVENT_INT_ENABLE_RESUME								BIT(4)									 // Resume signalling from the host
#define	USB_EVENT_INT_ENABLE_SETUP								BIT(5)									 // SETUP packet received
#define	USB_EVENT_INT_ENABLE_EP_DONE_LOW						BIT(6)									 // Transfer done event of endpoints 0-7
#define	USB_EVENT_INT_ENABLE_EP_DONE_HIGH						BIT(7)									 // Transfer done event of endpoints 8-10

/* Endpoint FIFO Ready Status Register, endpoints 0-7 (write one to clear) */
#define	USB_EP_READY_INT_STATUS_LOW								MMIO32(USB_BASE + 0x1A0)
#define	USB_EP_READY_INT_STATUS_LOW_ENDPOINTS					GENMASK(7, 0)							 // Bit n reports endpoint n
#define	USB_EP_READY_INT_STATUS_LOW_ENDPOINTS_SHIFT				0

/* Endpoint FIFO Ready Enable Register, endpoints 0-7 */
#define	USB_EP_READY_INT_ENABLE_LOW								MMIO32(USB_BASE + 0x1A4)
#define	USB_EP_READY_INT_ENABLE_LOW_ENDPOINTS					GENMASK(7, 0)							 // Bit n enables endpoint n
#define	USB_EP_READY_INT_ENABLE_LOW_ENDPOINTS_SHIFT				0

/* Endpoint FIFO Ready Status Register, endpoints 8-10 (write one to clear) */
#define	USB_EP_READY_INT_STATUS_HIGH							MMIO32(USB_BASE + 0x1A8)
#define	USB_EP_READY_INT_STATUS_HIGH_ENDPOINTS					GENMASK(2, 0)							 // Bit n reports endpoint n + 8
#define	USB_EP_READY_INT_STATUS_HIGH_ENDPOINTS_SHIFT			0

/* Endpoint FIFO Ready Enable Register, endpoints 8-10 */
#define	USB_EP_READY_INT_ENABLE_HIGH							MMIO32(USB_BASE + 0x1AC)
#define	USB_EP_READY_INT_ENABLE_HIGH_ENDPOINTS					GENMASK(2, 0)							 // Bit n enables endpoint n + 8
#define	USB_EP_READY_INT_ENABLE_HIGH_ENDPOINTS_SHIFT			0

/* Endpoint Transfer Done Status Register, endpoints 0-7 (write one to clear) */
#define	USB_EP_DONE_INT_STATUS_LOW								MMIO32(USB_BASE + 0x1B0)
#define	USB_EP_DONE_INT_STATUS_LOW_ENDPOINTS					GENMASK(7, 0)							 // Bit n reports endpoint n
#define	USB_EP_DONE_INT_STATUS_LOW_ENDPOINTS_SHIFT				0

/* Endpoint Transfer Done Enable Register, endpoints 0-7 */
#define	USB_EP_DONE_INT_ENABLE_LOW								MMIO32(USB_BASE + 0x1B4)
#define	USB_EP_DONE_INT_ENABLE_LOW_ENDPOINTS					GENMASK(7, 0)							 // Bit n enables endpoint n
#define	USB_EP_DONE_INT_ENABLE_LOW_ENDPOINTS_SHIFT				0

/* Endpoint Transfer Done Status Register, endpoints 8-10 (write one to clear) */
#define	USB_EP_DONE_INT_STATUS_HIGH								MMIO32(USB_BASE + 0x1B8)
#define	USB_EP_DONE_INT_STATUS_HIGH_ENDPOINTS					GENMASK(2, 0)							 // Bit n reports endpoint n + 8
#define	USB_EP_DONE_INT_STATUS_HIGH_ENDPOINTS_SHIFT				0

/* Endpoint Transfer Done Enable Register, endpoints 8-10 */
#define	USB_EP_DONE_INT_ENABLE_HIGH								MMIO32(USB_BASE + 0x1BC)
#define	USB_EP_DONE_INT_ENABLE_HIGH_ENDPOINTS					GENMASK(2, 0)							 // Bit n enables endpoint n + 8
#define	USB_EP_DONE_INT_ENABLE_HIGH_ENDPOINTS_SHIFT				0

/* Endpoint FIFO Data Register, one byte per access; slot as EP_CONFIG */
#define	USB_EP_DATA(n)											MMIO32(USB_BASE + 0x1C0 + ((n) * 0x10))
#define	USB_EP_DATA_DATA										GENMASK(7, 0)							 // FIFO byte
#define	USB_EP_DATA_DATA_SHIFT									0

/* Endpoint FIFO Control Register; slot as EP_CONFIG */
#define	USB_EP_CONTROL(n)										MMIO32(USB_BASE + 0x1C4 + ((n) * 0x10))
#define	USB_EP_CONTROL_FLUSH									BIT(0)									 // Discard the FIFO contents (self-clearing)
#define	USB_EP_CONTROL_ARM										BIT(1)									 // Hand the buffer to the SIE (self-clearing)
#define	USB_EP_CONTROL_COMMIT									BIT(3)									 // IN: end the packet before it reaches the maximum packet size
#define	USB_EP_CONTROL_IN_ENABLE								BIT(6)									 // Enable the IN data path
#define	USB_EP_CONTROL_OUT_ENABLE								BIT(7)									 // Enable the OUT data path

/* Endpoint FIFO Byte Count Low Register; IN: free bytes, OUT: received bytes */
#define	USB_EP_COUNT_LOW(n)										MMIO32(USB_BASE + 0x1C8 + ((n) * 0x10))
#define	USB_EP_COUNT_LOW_VALUE									GENMASK(7, 0)							 // Byte count bits 7:0
#define	USB_EP_COUNT_LOW_VALUE_SHIFT							0

/* Endpoint FIFO Byte Count High Register */
#define	USB_EP_COUNT_HIGH(n)									MMIO32(USB_BASE + 0x1CC + ((n) * 0x10))
#define	USB_EP_COUNT_HIGH_VALUE									GENMASK(2, 0)							 // Byte count bits 10:8
#define	USB_EP_COUNT_HIGH_VALUE_SHIFT							0
#define	USB_EP_COUNT_HIGH_ARMED									BIT(3)									 // OUT FIFO armed
#define	USB_EP_COUNT_HIGH_LOW_LEVEL								BIT(4)									 // FIFO used <= 1/4
#define	USB_EP_COUNT_HIGH_HIGH_LEVEL							BIT(5)									 // FIFO used >= 3/4
#define	USB_EP_COUNT_HIGH_EMPTY									BIT(6)									 // FIFO holds no data
#define	USB_EP_COUNT_HIGH_FULL									BIT(7)									 // FIFO has no free space

/* USB PHY Control and Status Register */
#define	USB_PHY_CONTROL											MMIO32(USB_BASE + 0x2FC)
#define	USB_PHY_CONTROL_SUSPEND									BIT(0)									 // Bus idle for 3 ms (read-only)
#define	USB_PHY_CONTROL_WAKEUP_STARTED							BIT(1)									 // Set when remote wakeup K starts (sticky)
#define	USB_PHY_CONTROL_LINE_STATE								GENMASK(3, 2)							 // Received bus state (read-only)
#define	USB_PHY_CONTROL_LINE_STATE_SHIFT						2
#define	USB_PHY_CONTROL_LINE_STATE_SE0							0x0
#define	USB_PHY_CONTROL_LINE_STATE_J							0x4
#define	USB_PHY_CONTROL_LINE_STATE_K							0x8
#define	USB_PHY_CONTROL_RESUME									BIT(5)									 // Drive remote wakeup K after 5 ms of bus idle

/* Endpoint FIFO Start Register, endpoints 0-10 */
#define	USB_EP_FIFO_START(n)									MMIO32(USB_BASE + 0x300 + ((n) * 0x8))
#define	USB_EP_FIFO_START_START									GENMASK(7, 0)							 // FIFO start in buffer RAM
#define	USB_EP_FIFO_START_START_SHIFT							0

/* Endpoint FIFO Size Register, endpoints 0-10 */
#define	USB_EP_FIFO_SIZE(n)										MMIO32(USB_BASE + 0x304 + ((n) * 0x8))
#define	USB_EP_FIFO_SIZE_SIZE									GENMASK(6, 4)							 // FIFO size 16 << SIZE bytes; 0 = no FIFO
#define	USB_EP_FIFO_SIZE_SIZE_SHIFT								4

/* DMA request thresholds in FIFO bytes for EP1/EP2 and EP3/EP4 */
#define	USB_DMA_THRESHOLD(n)									MMIO32(USB_BASE + 0x3C4 + ((n) * 0x4))
#define	USB_DMA_THRESHOLD_IN									GENMASK(2, 0)							 // Min free
#define	USB_DMA_THRESHOLD_IN_SHIFT								0
#define	USB_DMA_THRESHOLD_IN_DISABLED							0x0
#define	USB_DMA_THRESHOLD_IN_BYTES_1							0x1
#define	USB_DMA_THRESHOLD_IN_BYTES_2							0x2
#define	USB_DMA_THRESHOLD_IN_BYTES_4							0x3
#define	USB_DMA_THRESHOLD_IN_BYTES_8							0x4
#define	USB_DMA_THRESHOLD_IN_BYTES_16							0x5
#define	USB_DMA_THRESHOLD_IN_BYTES_32							0x6
#define	USB_DMA_THRESHOLD_IN_BYTES_64							0x7
#define	USB_DMA_THRESHOLD_OUT									GENMASK(6, 4)							 // Min used
#define	USB_DMA_THRESHOLD_OUT_SHIFT								4
#define	USB_DMA_THRESHOLD_OUT_DISABLED							0x0
#define	USB_DMA_THRESHOLD_OUT_BYTES_1							0x10
#define	USB_DMA_THRESHOLD_OUT_BYTES_2							0x20
#define	USB_DMA_THRESHOLD_OUT_BYTES_4							0x30
#define	USB_DMA_THRESHOLD_OUT_BYTES_8							0x40
#define	USB_DMA_THRESHOLD_OUT_BYTES_16							0x50
#define	USB_DMA_THRESHOLD_OUT_BYTES_32							0x60
#define	USB_DMA_THRESHOLD_OUT_BYTES_64							0x70

/* USB Frame Number Register */
#define	USB_FRAME_NUMBER										MMIO32(USB_BASE + 0x400)
#define	USB_FRAME_NUMBER_LOW_BITS								GENMASK(6, 0)							 // Frame number bits 6:0
#define	USB_FRAME_NUMBER_LOW_BITS_SHIFT							0
#define	USB_FRAME_NUMBER_HIGH_BITS								GENMASK(11, 8)							 // Frame number bits 10:7
#define	USB_FRAME_NUMBER_HIGH_BITS_SHIFT						8

/* Packed GLOBAL and EVENT Interrupt Status Register (write one to clear) */
#define	USB_GLOBAL_EVENT_INT_STATUS								MMIO32(USB_BASE + 0x40C)
#define	USB_GLOBAL_EVENT_INT_STATUS_GLOBAL						GENMASK(7, 0)							 // GLOBAL_INT_STATUS
#define	USB_GLOBAL_EVENT_INT_STATUS_GLOBAL_SHIFT				0
#define	USB_GLOBAL_EVENT_INT_STATUS_EVENT						GENMASK(15, 8)							 // EVENT_INT_STATUS
#define	USB_GLOBAL_EVENT_INT_STATUS_EVENT_SHIFT					8

/* Packed DMA and Endpoint FIFO Ready Status Register */
#define	USB_DMA_EP_READY_INT_STATUS								MMIO32(USB_BASE + 0x410)
#define	USB_DMA_EP_READY_INT_STATUS_DMA0						GENMASK(7, 0)							 // DMA0_INT_STATUS
#define	USB_DMA_EP_READY_INT_STATUS_DMA0_SHIFT					0
#define	USB_DMA_EP_READY_INT_STATUS_DMA1						GENMASK(9, 8)							 // DMA1_INT_STATUS
#define	USB_DMA_EP_READY_INT_STATUS_DMA1_SHIFT					8
#define	USB_DMA_EP_READY_INT_STATUS_EP_READY_LOW				GENMASK(23, 16)							 // EP_READY_INT_STATUS_LOW
#define	USB_DMA_EP_READY_INT_STATUS_EP_READY_LOW_SHIFT			16

/* Packed GLOBAL, EVENT and Endpoint Transfer Done Enable Register */
#define	USB_GLOBAL_EVENT_EP_DONE_INT_ENABLE						MMIO32(USB_BASE + 0x414)
#define	USB_GLOBAL_EVENT_EP_DONE_INT_ENABLE_GLOBAL				GENMASK(7, 0)							 // GLOBAL_INT_ENABLE
#define	USB_GLOBAL_EVENT_EP_DONE_INT_ENABLE_GLOBAL_SHIFT		0
#define	USB_GLOBAL_EVENT_EP_DONE_INT_ENABLE_EVENT				GENMASK(15, 8)							 // EVENT_INT_ENABLE
#define	USB_GLOBAL_EVENT_EP_DONE_INT_ENABLE_EVENT_SHIFT			8
#define	USB_GLOBAL_EVENT_EP_DONE_INT_ENABLE_EP_DONE_LOW			GENMASK(23, 16)							 // EP_DONE_INT_ENABLE_LOW
#define	USB_GLOBAL_EVENT_EP_DONE_INT_ENABLE_EP_DONE_LOW_SHIFT	16
#define	USB_GLOBAL_EVENT_EP_DONE_INT_ENABLE_EP_DONE_HIGH		GENMASK(26, 24)							 // EP_DONE_INT_ENABLE_HIGH
#define	USB_GLOBAL_EVENT_EP_DONE_INT_ENABLE_EP_DONE_HIGH_SHIFT	24

/* Packed DMA and Endpoint FIFO Ready Enable Register */
#define	USB_DMA_EP_READY_INT_ENABLE								MMIO32(USB_BASE + 0x418)
#define	USB_DMA_EP_READY_INT_ENABLE_DMA0						GENMASK(7, 0)							 // DMA0_INT_ENABLE
#define	USB_DMA_EP_READY_INT_ENABLE_DMA0_SHIFT					0
#define	USB_DMA_EP_READY_INT_ENABLE_DMA1						GENMASK(9, 8)							 // DMA1_INT_ENABLE
#define	USB_DMA_EP_READY_INT_ENABLE_DMA1_SHIFT					8
#define	USB_DMA_EP_READY_INT_ENABLE_EP_READY_LOW				GENMASK(23, 16)							 // EP_READY_INT_ENABLE_LOW
#define	USB_DMA_EP_READY_INT_ENABLE_EP_READY_LOW_SHIFT			16
#define	USB_DMA_EP_READY_INT_ENABLE_EP_READY_HIGH				GENMASK(26, 24)							 // EP_READY_INT_ENABLE_HIGH
#define	USB_DMA_EP_READY_INT_ENABLE_EP_READY_HIGH_SHIFT			24

/* Packed EP0 FIFO Byte Count Register */
#define	USB_EP0_COUNT											MMIO32(USB_BASE + 0x41C)
#define	USB_EP0_COUNT_OUT										GENMASK(15, 0)							 // EP_COUNT_HIGH(0) and EP_COUNT_LOW(0)
#define	USB_EP0_COUNT_OUT_SHIFT									0
#define	USB_EP0_COUNT_IN										GENMASK(31, 16)							 // EP_COUNT_HIGH(1) and EP_COUNT_LOW(1)
#define	USB_EP0_COUNT_IN_SHIFT									16

/* Packed FIFO Byte Count Register, endpoints 1-10 */
#define	USB_EP_COUNT(n)											MMIO32(USB_BASE + 0x420 + ((n) * 0x4))
#define	USB_EP_COUNT_VALUE										GENMASK(15, 0)							 // EP_COUNT_HIGH and EP_COUNT_LOW of the endpoint
#define	USB_EP_COUNT_VALUE_SHIFT								0

/* Clock Control Register */
#define	USB_CLC													MMIO32(USB_BASE + 0x800)

/* Wrapper Configuration Register */
#define	USB_CFG													MMIO32(USB_BASE + 0x804)
#define	USB_CFG_PHY_ENABLE										BIT(0)									 // Enable the transceiver; SE0 while the core is enabled signals a bus reset
#define	USB_CFG_DRIVE_ENABLE									BIT(1)									 // Allow the device to drive K; reads 0 and has no effect on PMB8875, which always drives K

/* Module Identifier Register */
#define	USB_ID													MMIO32(USB_BASE + 0x808)


// VIC [MOD_NUM=0031, MOD_REV=11, MOD_32BIT=C0]
// Vectored Interrupt Controller
#define	VIC_BASE						0xF2800000
/* Module Identifier Register */
#define	VIC_ID							MMIO32(VIC_BASE + 0x00)

#define	VIC_FIQ_CON						MMIO32(VIC_BASE + 0x08)
#define	VIC_FIQ_CON_NUM					GENMASK(7, 0)							 // Pending fiq num
#define	VIC_FIQ_CON_NUM_SHIFT			0
#define	VIC_FIQ_CON_PRIORITY			GENMASK(19, 16)							 // Pending fiq priority
#define	VIC_FIQ_CON_PRIORITY_SHIFT		16
#define	VIC_FIQ_CON_MASK_PRIORITY		GENMASK(27, 24)							 // Mask fiq's' with priority <= MASK_PRIORITY
#define	VIC_FIQ_CON_MASK_PRIORITY_SHIFT	24

#define	VIC_IRQ_CON						MMIO32(VIC_BASE + 0x0C)
#define	VIC_IRQ_CON_NUM					GENMASK(7, 0)							 // Pending irq num
#define	VIC_IRQ_CON_NUM_SHIFT			0
#define	VIC_IRQ_CON_PRIORITY			GENMASK(19, 16)							 // Pending irq priority
#define	VIC_IRQ_CON_PRIORITY_SHIFT		16
#define	VIC_IRQ_CON_MASK_PRIORITY		GENMASK(27, 24)							 // Mask irq's' with priority <= MASK_PRIORITY
#define	VIC_IRQ_CON_MASK_PRIORITY_SHIFT	24

/* End of FIQ processing */
#define	VIC_FIQ_ACK						MMIO32(VIC_BASE + 0x10)

/* End of IRQ processing */
#define	VIC_IRQ_ACK						MMIO32(VIC_BASE + 0x14)

/* Start of FIQ processing */
#define	VIC_FIQ_CURRENT					MMIO32(VIC_BASE + 0x18)
#define	VIC_FIQ_CURRENT_NUM				GENMASK(7, 0)							 // fiq num
#define	VIC_FIQ_CURRENT_NUM_SHIFT		0

/* Start of IRQ processing */
#define	VIC_IRQ_CURRENT					MMIO32(VIC_BASE + 0x1C)
#define	VIC_IRQ_CURRENT_NUM				GENMASK(7, 0)							 // irq num
#define	VIC_IRQ_CURRENT_NUM_SHIFT		0

#define	VIC_CON(n)						MMIO32(VIC_BASE + 0x30 + ((n) * 0x4))
#define	VIC_CON_PRIORITY				GENMASK(3, 0)
#define	VIC_CON_PRIORITY_SHIFT			0
#define	VIC_CON_FIQ						BIT(8)


// DMAC [AMBA PL080]
// PrimeCell DMA Controller (PL080)
#define	DMAC_BASE								0xF3000000
/* Status of the DMA interrupts after masking */
#define	DMAC_INT_STATUS							MMIO32(DMAC_BASE + 0x00)
#define	DMAC_INT_STATUS_CH0						BIT(0)
#define	DMAC_INT_STATUS_CH1						BIT(1)
#define	DMAC_INT_STATUS_CH2						BIT(2)
#define	DMAC_INT_STATUS_CH3						BIT(3)
#define	DMAC_INT_STATUS_CH4						BIT(4)
#define	DMAC_INT_STATUS_CH5						BIT(5)
#define	DMAC_INT_STATUS_CH6						BIT(6)
#define	DMAC_INT_STATUS_CH7						BIT(7)

/* Interrupt terminal count request status */
#define	DMAC_TC_STATUS							MMIO32(DMAC_BASE + 0x04)
#define	DMAC_TC_STATUS_CH0						BIT(0)
#define	DMAC_TC_STATUS_CH1						BIT(1)
#define	DMAC_TC_STATUS_CH2						BIT(2)
#define	DMAC_TC_STATUS_CH3						BIT(3)
#define	DMAC_TC_STATUS_CH4						BIT(4)
#define	DMAC_TC_STATUS_CH5						BIT(5)
#define	DMAC_TC_STATUS_CH6						BIT(6)
#define	DMAC_TC_STATUS_CH7						BIT(7)

/* Terminal count request clear. */
#define	DMAC_TC_CLEAR							MMIO32(DMAC_BASE + 0x08)
#define	DMAC_TC_CLEAR_CH0						BIT(0)
#define	DMAC_TC_CLEAR_CH1						BIT(1)
#define	DMAC_TC_CLEAR_CH2						BIT(2)
#define	DMAC_TC_CLEAR_CH3						BIT(3)
#define	DMAC_TC_CLEAR_CH4						BIT(4)
#define	DMAC_TC_CLEAR_CH5						BIT(5)
#define	DMAC_TC_CLEAR_CH6						BIT(6)
#define	DMAC_TC_CLEAR_CH7						BIT(7)

/* Interrupt error status */
#define	DMAC_ERR_STATUS							MMIO32(DMAC_BASE + 0x0C)
#define	DMAC_ERR_STATUS_CH0						BIT(0)
#define	DMAC_ERR_STATUS_CH1						BIT(1)
#define	DMAC_ERR_STATUS_CH2						BIT(2)
#define	DMAC_ERR_STATUS_CH3						BIT(3)
#define	DMAC_ERR_STATUS_CH4						BIT(4)
#define	DMAC_ERR_STATUS_CH5						BIT(5)
#define	DMAC_ERR_STATUS_CH6						BIT(6)
#define	DMAC_ERR_STATUS_CH7						BIT(7)

/* Interrupt error clear. */
#define	DMAC_ERR_CLEAR							MMIO32(DMAC_BASE + 0x10)
#define	DMAC_ERR_CLEAR_CH0						BIT(0)
#define	DMAC_ERR_CLEAR_CH1						BIT(1)
#define	DMAC_ERR_CLEAR_CH2						BIT(2)
#define	DMAC_ERR_CLEAR_CH3						BIT(3)
#define	DMAC_ERR_CLEAR_CH4						BIT(4)
#define	DMAC_ERR_CLEAR_CH5						BIT(5)
#define	DMAC_ERR_CLEAR_CH6						BIT(6)
#define	DMAC_ERR_CLEAR_CH7						BIT(7)

/* Status of the terminal count interrupt prior to masking */
#define	DMAC_RAW_TC_STATUS						MMIO32(DMAC_BASE + 0x14)
#define	DMAC_RAW_TC_STATUS_CH0					BIT(0)
#define	DMAC_RAW_TC_STATUS_CH1					BIT(1)
#define	DMAC_RAW_TC_STATUS_CH2					BIT(2)
#define	DMAC_RAW_TC_STATUS_CH3					BIT(3)
#define	DMAC_RAW_TC_STATUS_CH4					BIT(4)
#define	DMAC_RAW_TC_STATUS_CH5					BIT(5)
#define	DMAC_RAW_TC_STATUS_CH6					BIT(6)
#define	DMAC_RAW_TC_STATUS_CH7					BIT(7)

/* Status of the error interrupt prior to masking */
#define	DMAC_RAW_ERR_STATUS						MMIO32(DMAC_BASE + 0x18)
#define	DMAC_RAW_ERR_STATUS_CH0					BIT(0)
#define	DMAC_RAW_ERR_STATUS_CH1					BIT(1)
#define	DMAC_RAW_ERR_STATUS_CH2					BIT(2)
#define	DMAC_RAW_ERR_STATUS_CH3					BIT(3)
#define	DMAC_RAW_ERR_STATUS_CH4					BIT(4)
#define	DMAC_RAW_ERR_STATUS_CH5					BIT(5)
#define	DMAC_RAW_ERR_STATUS_CH6					BIT(6)
#define	DMAC_RAW_ERR_STATUS_CH7					BIT(7)

/* Channel enable status */
#define	DMAC_EN_CHAN							MMIO32(DMAC_BASE + 0x1C)
#define	DMAC_EN_CHAN_CH0						BIT(0)
#define	DMAC_EN_CHAN_CH1						BIT(1)
#define	DMAC_EN_CHAN_CH2						BIT(2)
#define	DMAC_EN_CHAN_CH3						BIT(3)
#define	DMAC_EN_CHAN_CH4						BIT(4)
#define	DMAC_EN_CHAN_CH5						BIT(5)
#define	DMAC_EN_CHAN_CH6						BIT(6)
#define	DMAC_EN_CHAN_CH7						BIT(7)

/* Software burst request. */
#define	DMAC_SOFT_BREQ							MMIO32(DMAC_BASE + 0x20)
#define	DMAC_SOFT_BREQ_CH0_0					BIT(0)
#define	DMAC_SOFT_BREQ_CH0_1					BIT(1)
#define	DMAC_SOFT_BREQ_CH1_0					BIT(2)
#define	DMAC_SOFT_BREQ_CH1_1					BIT(3)
#define	DMAC_SOFT_BREQ_CH2_0					BIT(4)
#define	DMAC_SOFT_BREQ_CH2_1					BIT(5)
#define	DMAC_SOFT_BREQ_CH3_0					BIT(6)
#define	DMAC_SOFT_BREQ_CH3_1					BIT(7)
#define	DMAC_SOFT_BREQ_CH4_0					BIT(8)
#define	DMAC_SOFT_BREQ_CH4_1					BIT(9)
#define	DMAC_SOFT_BREQ_CH5_0					BIT(10)
#define	DMAC_SOFT_BREQ_CH5_1					BIT(11)
#define	DMAC_SOFT_BREQ_CH6_0					BIT(12)
#define	DMAC_SOFT_BREQ_CH6_1					BIT(13)
#define	DMAC_SOFT_BREQ_CH7_0					BIT(14)
#define	DMAC_SOFT_BREQ_CH7_1					BIT(15)

/* Software single request. */
#define	DMAC_SOFT_SREQ							MMIO32(DMAC_BASE + 0x24)
#define	DMAC_SOFT_SREQ_CH0_0					BIT(0)
#define	DMAC_SOFT_SREQ_CH0_1					BIT(1)
#define	DMAC_SOFT_SREQ_CH1_0					BIT(2)
#define	DMAC_SOFT_SREQ_CH1_1					BIT(3)
#define	DMAC_SOFT_SREQ_CH2_0					BIT(4)
#define	DMAC_SOFT_SREQ_CH2_1					BIT(5)
#define	DMAC_SOFT_SREQ_CH3_0					BIT(6)
#define	DMAC_SOFT_SREQ_CH3_1					BIT(7)
#define	DMAC_SOFT_SREQ_CH4_0					BIT(8)
#define	DMAC_SOFT_SREQ_CH4_1					BIT(9)
#define	DMAC_SOFT_SREQ_CH5_0					BIT(10)
#define	DMAC_SOFT_SREQ_CH5_1					BIT(11)
#define	DMAC_SOFT_SREQ_CH6_0					BIT(12)
#define	DMAC_SOFT_SREQ_CH6_1					BIT(13)
#define	DMAC_SOFT_SREQ_CH7_0					BIT(14)
#define	DMAC_SOFT_SREQ_CH7_1					BIT(15)

/* Software last burst request. */
#define	DMAC_SOFT_LBREQ							MMIO32(DMAC_BASE + 0x28)
#define	DMAC_SOFT_LBREQ_CH0_0					BIT(0)
#define	DMAC_SOFT_LBREQ_CH0_1					BIT(1)
#define	DMAC_SOFT_LBREQ_CH1_0					BIT(2)
#define	DMAC_SOFT_LBREQ_CH1_1					BIT(3)
#define	DMAC_SOFT_LBREQ_CH2_0					BIT(4)
#define	DMAC_SOFT_LBREQ_CH2_1					BIT(5)
#define	DMAC_SOFT_LBREQ_CH3_0					BIT(6)
#define	DMAC_SOFT_LBREQ_CH3_1					BIT(7)
#define	DMAC_SOFT_LBREQ_CH4_0					BIT(8)
#define	DMAC_SOFT_LBREQ_CH4_1					BIT(9)
#define	DMAC_SOFT_LBREQ_CH5_0					BIT(10)
#define	DMAC_SOFT_LBREQ_CH5_1					BIT(11)
#define	DMAC_SOFT_LBREQ_CH6_0					BIT(12)
#define	DMAC_SOFT_LBREQ_CH6_1					BIT(13)
#define	DMAC_SOFT_LBREQ_CH7_0					BIT(14)
#define	DMAC_SOFT_LBREQ_CH7_1					BIT(15)

/* Software last single request. */
#define	DMAC_SOFT_LSREQ							MMIO32(DMAC_BASE + 0x2C)
#define	DMAC_SOFT_LSREQ_CH0_0					BIT(0)
#define	DMAC_SOFT_LSREQ_CH0_1					BIT(1)
#define	DMAC_SOFT_LSREQ_CH1_0					BIT(2)
#define	DMAC_SOFT_LSREQ_CH1_1					BIT(3)
#define	DMAC_SOFT_LSREQ_CH2_0					BIT(4)
#define	DMAC_SOFT_LSREQ_CH2_1					BIT(5)
#define	DMAC_SOFT_LSREQ_CH3_0					BIT(6)
#define	DMAC_SOFT_LSREQ_CH3_1					BIT(7)
#define	DMAC_SOFT_LSREQ_CH4_0					BIT(8)
#define	DMAC_SOFT_LSREQ_CH4_1					BIT(9)
#define	DMAC_SOFT_LSREQ_CH5_0					BIT(10)
#define	DMAC_SOFT_LSREQ_CH5_1					BIT(11)
#define	DMAC_SOFT_LSREQ_CH6_0					BIT(12)
#define	DMAC_SOFT_LSREQ_CH6_1					BIT(13)
#define	DMAC_SOFT_LSREQ_CH7_0					BIT(14)
#define	DMAC_SOFT_LSREQ_CH7_1					BIT(15)

/* Configuration Register */
#define	DMAC_CONFIG								MMIO32(DMAC_BASE + 0x30)
#define	DMAC_CONFIG_ENABLE						BIT(0)										 // DMAC Enable
#define	DMAC_CONFIG_M1							BIT(1)										 // AHB Master 1 endianness configuration
#define	DMAC_CONFIG_M1_LE						0x0
#define	DMAC_CONFIG_M1_BE						0x2
#define	DMAC_CONFIG_M2							BIT(2)										 // AHB Master 2 endianness configuration
#define	DMAC_CONFIG_M2_LE						0x0
#define	DMAC_CONFIG_M2_BE						0x4

/* Synchronization Register */
#define	DMAC_SYNC								MMIO32(DMAC_BASE + 0x34)
#define	DMAC_SYNC_CH0_0							BIT(0)
#define	DMAC_SYNC_CH0_1							BIT(1)
#define	DMAC_SYNC_CH1_0							BIT(2)
#define	DMAC_SYNC_CH1_1							BIT(3)
#define	DMAC_SYNC_CH2_0							BIT(4)
#define	DMAC_SYNC_CH2_1							BIT(5)
#define	DMAC_SYNC_CH3_0							BIT(6)
#define	DMAC_SYNC_CH3_1							BIT(7)
#define	DMAC_SYNC_CH4_0							BIT(8)
#define	DMAC_SYNC_CH4_1							BIT(9)
#define	DMAC_SYNC_CH5_0							BIT(10)
#define	DMAC_SYNC_CH5_1							BIT(11)
#define	DMAC_SYNC_CH6_0							BIT(12)
#define	DMAC_SYNC_CH6_1							BIT(13)
#define	DMAC_SYNC_CH7_0							BIT(14)
#define	DMAC_SYNC_CH7_1							BIT(15)

#define	DMAC_CH_SRC_ADDR(n)						MMIO32(DMAC_BASE + 0x100 + ((n) * 0x20))

#define	DMAC_CH_DST_ADDR(n)						MMIO32(DMAC_BASE + 0x104 + ((n) * 0x20))

#define	DMAC_CH_LLI(n)							MMIO32(DMAC_BASE + 0x108 + ((n) * 0x20))
#define	DMAC_CH_LLI_LM							BIT(0)										 // AHB master select for loading the next LLI
#define	DMAC_CH_LLI_LM_AHB1						0x0
#define	DMAC_CH_LLI_LM_AHB2						0x1
#define	DMAC_CH_LLI_ITEM						GENMASK(31, 2)								 // Linked list item
#define	DMAC_CH_LLI_ITEM_SHIFT					2

#define	DMAC_CH_CONTROL(n)						MMIO32(DMAC_BASE + 0x10C + ((n) * 0x20))
#define	DMAC_CH_CONTROL_TRANSFER_SIZE			GENMASK(11, 0)								 // Transfer size.
#define	DMAC_CH_CONTROL_TRANSFER_SIZE_SHIFT		0
#define	DMAC_CH_CONTROL_SB_SIZE					GENMASK(14, 12)								 // Source burst size
#define	DMAC_CH_CONTROL_SB_SIZE_SHIFT			12
#define	DMAC_CH_CONTROL_SB_SIZE_SZ_1			0x0
#define	DMAC_CH_CONTROL_SB_SIZE_SZ_4			0x1000
#define	DMAC_CH_CONTROL_SB_SIZE_SZ_8			0x2000
#define	DMAC_CH_CONTROL_SB_SIZE_SZ_16			0x3000
#define	DMAC_CH_CONTROL_SB_SIZE_SZ_32			0x4000
#define	DMAC_CH_CONTROL_SB_SIZE_SZ_64			0x5000
#define	DMAC_CH_CONTROL_SB_SIZE_SZ_128			0x6000
#define	DMAC_CH_CONTROL_SB_SIZE_SZ_256			0x7000
#define	DMAC_CH_CONTROL_DB_SIZE					GENMASK(17, 15)								 // Destination burst size
#define	DMAC_CH_CONTROL_DB_SIZE_SHIFT			15
#define	DMAC_CH_CONTROL_DB_SIZE_SZ_1			0x0
#define	DMAC_CH_CONTROL_DB_SIZE_SZ_4			0x8000
#define	DMAC_CH_CONTROL_DB_SIZE_SZ_8			0x10000
#define	DMAC_CH_CONTROL_DB_SIZE_SZ_16			0x18000
#define	DMAC_CH_CONTROL_DB_SIZE_SZ_32			0x20000
#define	DMAC_CH_CONTROL_DB_SIZE_SZ_64			0x28000
#define	DMAC_CH_CONTROL_DB_SIZE_SZ_128			0x30000
#define	DMAC_CH_CONTROL_DB_SIZE_SZ_256			0x38000
#define	DMAC_CH_CONTROL_S_WIDTH					GENMASK(20, 18)								 // Source transfer width
#define	DMAC_CH_CONTROL_S_WIDTH_SHIFT			18
#define	DMAC_CH_CONTROL_S_WIDTH_BYTE			0x0
#define	DMAC_CH_CONTROL_S_WIDTH_WORD			0x40000
#define	DMAC_CH_CONTROL_S_WIDTH_DWORD			0x80000
#define	DMAC_CH_CONTROL_D_WIDTH					GENMASK(23, 21)								 // Destination transfer width
#define	DMAC_CH_CONTROL_D_WIDTH_SHIFT			21
#define	DMAC_CH_CONTROL_D_WIDTH_BYTE			0x0
#define	DMAC_CH_CONTROL_D_WIDTH_WORD			0x200000
#define	DMAC_CH_CONTROL_D_WIDTH_DWORD			0x400000
#define	DMAC_CH_CONTROL_S						BIT(24)										 // Source AHB master select
#define	DMAC_CH_CONTROL_S_AHB1					0x0
#define	DMAC_CH_CONTROL_S_AHB2					0x1000000
#define	DMAC_CH_CONTROL_D						BIT(25)										 // Destination AHB master select
#define	DMAC_CH_CONTROL_D_AHB1					0x0
#define	DMAC_CH_CONTROL_D_AHB2					0x2000000
#define	DMAC_CH_CONTROL_SI						BIT(26)										 // Source increment.
#define	DMAC_CH_CONTROL_DI						BIT(27)										 // Destination increment.
#define	DMAC_CH_CONTROL_PROTECTION				GENMASK(30, 28)								 // Protection.
#define	DMAC_CH_CONTROL_PROTECTION_SHIFT		28
#define	DMAC_CH_CONTROL_I						BIT(31)										 // Terminal count interrupt enable bit.

#define	DMAC_CH_CONFIG(n)						MMIO32(DMAC_BASE + 0x110 + ((n) * 0x20))
#define	DMAC_CH_CONFIG_ENABLE					BIT(0)										 // Channel enable.
#define	DMAC_CH_CONFIG_SRC_PERIPH				GENMASK(4, 1)								 // Source peripheral.
#define	DMAC_CH_CONFIG_SRC_PERIPH_SHIFT			1
#define	DMAC_CH_CONFIG_DST_PERIPH				GENMASK(9, 6)								 // Destination peripheral.
#define	DMAC_CH_CONFIG_DST_PERIPH_SHIFT			6
#define	DMAC_CH_CONFIG_FLOW_CTRL				GENMASK(13, 11)								 // Flow control and transfer type
#define	DMAC_CH_CONFIG_FLOW_CTRL_SHIFT			11
#define	DMAC_CH_CONFIG_FLOW_CTRL_MEM2MEM		0x0
#define	DMAC_CH_CONFIG_FLOW_CTRL_MEM2PER		0x800
#define	DMAC_CH_CONFIG_FLOW_CTRL_PER2MEM		0x1000
#define	DMAC_CH_CONFIG_FLOW_CTRL_PER2PER		0x1800
#define	DMAC_CH_CONFIG_FLOW_CTRL_PER2PER_DST	0x2000
#define	DMAC_CH_CONFIG_FLOW_CTRL_MEM2PER_PER	0x2800
#define	DMAC_CH_CONFIG_FLOW_CTRL_PER2MEM_PER	0x3000
#define	DMAC_CH_CONFIG_FLOW_CTRL_PER2PER_SRC	0x3800
#define	DMAC_CH_CONFIG_INT_MASK_ERR				BIT(14)										 // Interrupt error mask.
#define	DMAC_CH_CONFIG_INT_MASK_TC				BIT(15)										 // Terminal count interrupt mask.
#define	DMAC_CH_CONFIG_LOCK						BIT(16)										 // Lock.
#define	DMAC_CH_CONFIG_ACTIVE					BIT(17)										 // Active.
#define	DMAC_CH_CONFIG_HALT						BIT(18)										 // Halt.

/* Peripheral identification register 0 */
#define	DMAC_PERIPH_ID0							MMIO32(DMAC_BASE + 0xFE0)

/* Peripheral identification register 1 */
#define	DMAC_PERIPH_ID1							MMIO32(DMAC_BASE + 0xFE4)

/* Peripheral identification register 2 */
#define	DMAC_PERIPH_ID2							MMIO32(DMAC_BASE + 0xFE8)

/* Peripheral identification register 3 */
#define	DMAC_PERIPH_ID3							MMIO32(DMAC_BASE + 0xFEC)

/* PrimeCell identification register 0 */
#define	DMAC_PCELL_ID0							MMIO32(DMAC_BASE + 0xFF0)

/* PrimeCell identification register 1 */
#define	DMAC_PCELL_ID1							MMIO32(DMAC_BASE + 0xFF4)

/* PrimeCell identification register 2 */
#define	DMAC_PCELL_ID2							MMIO32(DMAC_BASE + 0xFF8)

/* PrimeCell identification register 3 */
#define	DMAC_PCELL_ID3							MMIO32(DMAC_BASE + 0xFFC)


// CAPCOM0 [MOD_NUM=0050, MOD_REV=11, MOD_32BIT=00]
// CAPture/COMpare (see drivers/clocksource/xgold_capcom_timer.c)
#define	CAPCOM0_BASE							0xF4000000
#define	CAPCOM0									0xF4000000

#define	CAPCOM1_BASE							0xF4100000
#define	CAPCOM1									0xF4100000

/* Clock Control Register */
#define	CAPCOM_CLC(base)						MMIO32((base) + 0x00)

#define	CAPCOM_PISEL(base)						MMIO32((base) + 0x04)
#define	CAPCOM_PISEL_C1C0IS						BIT(0)
#define	CAPCOM_PISEL_C3C2IS						BIT(1)
#define	CAPCOM_PISEL_C5C4IS						BIT(2)
#define	CAPCOM_PISEL_C7C6IS						BIT(3)
#define	CAPCOM_PISEL_T0INIS						BIT(4)
#define	CAPCOM_PISEL_T1INIS						BIT(5)

/* Module Identifier Register */
#define	CAPCOM_ID(base)							MMIO32((base) + 0x08)

#define	CAPCOM_T01CON(base)						MMIO32((base) + 0x10)
#define	CAPCOM_T01CON_T0I						GENMASK(2, 0)
#define	CAPCOM_T01CON_T0I_SHIFT					0
#define	CAPCOM_T01CON_T0I_OVERFLOW_UNDERFLOW	0x0
#define	CAPCOM_T01CON_T0I_RISING_EDGE			0x1
#define	CAPCOM_T01CON_T0I_FALLING_EDGE			0x2
#define	CAPCOM_T01CON_T0I_BOTH_EDGES			0x3
#define	CAPCOM_T01CON_T0M						BIT(3)
#define	CAPCOM_T01CON_T0M_TIMER					0x0
#define	CAPCOM_T01CON_T0M_COUNTER				0x8
#define	CAPCOM_T01CON_T0R						BIT(6)
#define	CAPCOM_T01CON_T0R_DISABLED				0x0
#define	CAPCOM_T01CON_T0R_ENABLED				0x40
#define	CAPCOM_T01CON_T1I						GENMASK(10, 8)
#define	CAPCOM_T01CON_T1I_SHIFT					8
#define	CAPCOM_T01CON_T1I_OVERFLOW_UNDERFLOW	0x0
#define	CAPCOM_T01CON_T1I_RISING_EDGE			0x100
#define	CAPCOM_T01CON_T1I_FALLING_EDGE			0x200
#define	CAPCOM_T01CON_T1I_BOTH_EDGES			0x300
#define	CAPCOM_T01CON_T1M						BIT(11)
#define	CAPCOM_T01CON_T1M_TIMER					0x0
#define	CAPCOM_T01CON_T1M_COUNTER				0x800
#define	CAPCOM_T01CON_T1R						BIT(14)
#define	CAPCOM_T01CON_T1R_DISABLED				0x0
#define	CAPCOM_T01CON_T1R_ENABLED				0x4000

#define	CAPCOM_CCM0(base)						MMIO32((base) + 0x14)
#define	CAPCOM_CCM0_MOD0						GENMASK(2, 0)
#define	CAPCOM_CCM0_MOD0_SHIFT					0
#define	CAPCOM_CCM0_MOD0_DISABLE				0x0
#define	CAPCOM_CCM0_MOD0_RISING_EDGE			0x1
#define	CAPCOM_CCM0_MOD0_FALLING_EDGE			0x2
#define	CAPCOM_CCM0_MOD0_BOTH_EDGES				0x3
#define	CAPCOM_CCM0_MOD0_MODE0					0x4
#define	CAPCOM_CCM0_MOD0_MODE1					0x5
#define	CAPCOM_CCM0_MOD0_MODE2					0x6
#define	CAPCOM_CCM0_MOD0_MODE3					0x7
#define	CAPCOM_CCM0_ACC0						BIT(3)
#define	CAPCOM_CCM0_ACC0_T0						0x0
#define	CAPCOM_CCM0_ACC0_T1						0x8
#define	CAPCOM_CCM0_MOD1						GENMASK(6, 4)
#define	CAPCOM_CCM0_MOD1_SHIFT					4
#define	CAPCOM_CCM0_MOD1_DISABLE				0x0
#define	CAPCOM_CCM0_MOD1_RISING_EDGE			0x10
#define	CAPCOM_CCM0_MOD1_FALLING_EDGE			0x20
#define	CAPCOM_CCM0_MOD1_BOTH_EDGES				0x30
#define	CAPCOM_CCM0_MOD1_MODE0					0x40
#define	CAPCOM_CCM0_MOD1_MODE1					0x50
#define	CAPCOM_CCM0_MOD1_MODE2					0x60
#define	CAPCOM_CCM0_MOD1_MODE3					0x70
#define	CAPCOM_CCM0_ACC1						BIT(7)
#define	CAPCOM_CCM0_ACC1_T0						0x0
#define	CAPCOM_CCM0_ACC1_T1						0x80
#define	CAPCOM_CCM0_MOD2						GENMASK(10, 8)
#define	CAPCOM_CCM0_MOD2_SHIFT					8
#define	CAPCOM_CCM0_MOD2_DISABLE				0x0
#define	CAPCOM_CCM0_MOD2_RISING_EDGE			0x100
#define	CAPCOM_CCM0_MOD2_FALLING_EDGE			0x200
#define	CAPCOM_CCM0_MOD2_BOTH_EDGES				0x300
#define	CAPCOM_CCM0_MOD2_MODE0					0x400
#define	CAPCOM_CCM0_MOD2_MODE1					0x500
#define	CAPCOM_CCM0_MOD2_MODE2					0x600
#define	CAPCOM_CCM0_MOD2_MODE3					0x700
#define	CAPCOM_CCM0_ACC2						BIT(11)
#define	CAPCOM_CCM0_ACC2_T0						0x0
#define	CAPCOM_CCM0_ACC2_T1						0x800
#define	CAPCOM_CCM0_MOD3						GENMASK(14, 12)
#define	CAPCOM_CCM0_MOD3_SHIFT					12
#define	CAPCOM_CCM0_MOD3_DISABLE				0x0
#define	CAPCOM_CCM0_MOD3_RISING_EDGE			0x1000
#define	CAPCOM_CCM0_MOD3_FALLING_EDGE			0x2000
#define	CAPCOM_CCM0_MOD3_BOTH_EDGES				0x3000
#define	CAPCOM_CCM0_MOD3_MODE0					0x4000
#define	CAPCOM_CCM0_MOD3_MODE1					0x5000
#define	CAPCOM_CCM0_MOD3_MODE2					0x6000
#define	CAPCOM_CCM0_MOD3_MODE3					0x7000
#define	CAPCOM_CCM0_ACC3						BIT(15)
#define	CAPCOM_CCM0_ACC3_T0						0x0
#define	CAPCOM_CCM0_ACC3_T1						0x8000

#define	CAPCOM_CCM1(base)						MMIO32((base) + 0x18)
#define	CAPCOM_CCM1_MOD4						GENMASK(2, 0)
#define	CAPCOM_CCM1_MOD4_SHIFT					0
#define	CAPCOM_CCM1_MOD4_DISABLE				0x0
#define	CAPCOM_CCM1_MOD4_RISING_EDGE			0x1
#define	CAPCOM_CCM1_MOD4_FALLING_EDGE			0x2
#define	CAPCOM_CCM1_MOD4_BOTH_EDGES				0x3
#define	CAPCOM_CCM1_MOD4_MODE0					0x4
#define	CAPCOM_CCM1_MOD4_MODE1					0x5
#define	CAPCOM_CCM1_MOD4_MODE2					0x6
#define	CAPCOM_CCM1_MOD4_MODE3					0x7
#define	CAPCOM_CCM1_ACC4						BIT(3)
#define	CAPCOM_CCM1_ACC4_T0						0x0
#define	CAPCOM_CCM1_ACC4_T1						0x8
#define	CAPCOM_CCM1_MOD5						GENMASK(6, 4)
#define	CAPCOM_CCM1_MOD5_SHIFT					4
#define	CAPCOM_CCM1_MOD5_DISABLE				0x0
#define	CAPCOM_CCM1_MOD5_RISING_EDGE			0x10
#define	CAPCOM_CCM1_MOD5_FALLING_EDGE			0x20
#define	CAPCOM_CCM1_MOD5_BOTH_EDGES				0x30
#define	CAPCOM_CCM1_MOD5_MODE0					0x40
#define	CAPCOM_CCM1_MOD5_MODE1					0x50
#define	CAPCOM_CCM1_MOD5_MODE2					0x60
#define	CAPCOM_CCM1_MOD5_MODE3					0x70
#define	CAPCOM_CCM1_ACC5						BIT(7)
#define	CAPCOM_CCM1_ACC5_T0						0x0
#define	CAPCOM_CCM1_ACC5_T1						0x80
#define	CAPCOM_CCM1_MOD6						GENMASK(10, 8)
#define	CAPCOM_CCM1_MOD6_SHIFT					8
#define	CAPCOM_CCM1_MOD6_DISABLE				0x0
#define	CAPCOM_CCM1_MOD6_RISING_EDGE			0x100
#define	CAPCOM_CCM1_MOD6_FALLING_EDGE			0x200
#define	CAPCOM_CCM1_MOD6_BOTH_EDGES				0x300
#define	CAPCOM_CCM1_MOD6_MODE0					0x400
#define	CAPCOM_CCM1_MOD6_MODE1					0x500
#define	CAPCOM_CCM1_MOD6_MODE2					0x600
#define	CAPCOM_CCM1_MOD6_MODE3					0x700
#define	CAPCOM_CCM1_ACC6						BIT(11)
#define	CAPCOM_CCM1_ACC6_T0						0x0
#define	CAPCOM_CCM1_ACC6_T1						0x800
#define	CAPCOM_CCM1_MOD7						GENMASK(14, 12)
#define	CAPCOM_CCM1_MOD7_SHIFT					12
#define	CAPCOM_CCM1_MOD7_DISABLE				0x0
#define	CAPCOM_CCM1_MOD7_RISING_EDGE			0x1000
#define	CAPCOM_CCM1_MOD7_FALLING_EDGE			0x2000
#define	CAPCOM_CCM1_MOD7_BOTH_EDGES				0x3000
#define	CAPCOM_CCM1_MOD7_MODE0					0x4000
#define	CAPCOM_CCM1_MOD7_MODE1					0x5000
#define	CAPCOM_CCM1_MOD7_MODE2					0x6000
#define	CAPCOM_CCM1_MOD7_MODE3					0x7000
#define	CAPCOM_CCM1_ACC7						BIT(15)
#define	CAPCOM_CCM1_ACC7_T0						0x0
#define	CAPCOM_CCM1_ACC7_T1						0x8000

#define	CAPCOM_OUT(base)						MMIO32((base) + 0x24)
#define	CAPCOM_OUT_O0							BIT(0)
#define	CAPCOM_OUT_O1							BIT(1)
#define	CAPCOM_OUT_O2							BIT(2)
#define	CAPCOM_OUT_O3							BIT(3)
#define	CAPCOM_OUT_O4							BIT(4)
#define	CAPCOM_OUT_O5							BIT(5)
#define	CAPCOM_OUT_O6							BIT(6)
#define	CAPCOM_OUT_O7							BIT(7)

#define	CAPCOM_IOC(base)						MMIO32((base) + 0x28)
#define	CAPCOM_IOC_PL							BIT(1)								 // Port Lock
#define	CAPCOM_IOC_STAG							BIT(2)								 // Stagger
#define	CAPCOM_IOC_PDS							BIT(3)								 // Port Direction Select
#define	CAPCOM_IOC_PDS_OUT						0x0
#define	CAPCOM_IOC_PDS_IN						0x8

#define	CAPCOM_SEM(base)						MMIO32((base) + 0x2C)
#define	CAPCOM_SEM_SEM0							BIT(0)
#define	CAPCOM_SEM_SEM1							BIT(1)
#define	CAPCOM_SEM_SEM2							BIT(2)
#define	CAPCOM_SEM_SEM3							BIT(3)
#define	CAPCOM_SEM_SEM4							BIT(4)
#define	CAPCOM_SEM_SEM5							BIT(5)
#define	CAPCOM_SEM_SEM6							BIT(6)
#define	CAPCOM_SEM_SEM7							BIT(7)

#define	CAPCOM_SEE(base)						MMIO32((base) + 0x30)
#define	CAPCOM_SEE_SEE0							BIT(0)
#define	CAPCOM_SEE_SEE1							BIT(1)
#define	CAPCOM_SEE_SEE2							BIT(2)
#define	CAPCOM_SEE_SEE3							BIT(3)
#define	CAPCOM_SEE_SEE4							BIT(4)
#define	CAPCOM_SEE_SEE5							BIT(5)
#define	CAPCOM_SEE_SEE6							BIT(6)
#define	CAPCOM_SEE_SEE7							BIT(7)

#define	CAPCOM_DRM(base)						MMIO32((base) + 0x34)
#define	CAPCOM_DRM_DR0M							GENMASK(1, 0)
#define	CAPCOM_DRM_DR0M_SHIFT					0
#define	CAPCOM_DRM_DR0M_CON						0x0
#define	CAPCOM_DRM_DR0M_DIS						0x1
#define	CAPCOM_DRM_DR0M_EN						0x2
#define	CAPCOM_DRM_DR0M_RES						0x3
#define	CAPCOM_DRM_DR1M							GENMASK(3, 2)
#define	CAPCOM_DRM_DR1M_SHIFT					2
#define	CAPCOM_DRM_DR1M_CON						0x0
#define	CAPCOM_DRM_DR1M_DIS						0x4
#define	CAPCOM_DRM_DR1M_EN						0x8
#define	CAPCOM_DRM_DR1M_RES						0xC
#define	CAPCOM_DRM_DR2M							GENMASK(5, 4)
#define	CAPCOM_DRM_DR2M_SHIFT					4
#define	CAPCOM_DRM_DR2M_CON						0x0
#define	CAPCOM_DRM_DR2M_DIS						0x10
#define	CAPCOM_DRM_DR2M_EN						0x20
#define	CAPCOM_DRM_DR2M_RES						0x30
#define	CAPCOM_DRM_DR3M							GENMASK(7, 6)
#define	CAPCOM_DRM_DR3M_SHIFT					6
#define	CAPCOM_DRM_DR3M_CON						0x0
#define	CAPCOM_DRM_DR3M_DIS						0x40
#define	CAPCOM_DRM_DR3M_EN						0x80
#define	CAPCOM_DRM_DR3M_RES						0xC0

#define	CAPCOM_WHBSSEE(base)					MMIO32((base) + 0x38)
#define	CAPCOM_WHBSSEE_SETSEE0					BIT(0)
#define	CAPCOM_WHBSSEE_SETSEE0_NOE				0x0
#define	CAPCOM_WHBSSEE_SETSEE0_SET				0x1
#define	CAPCOM_WHBSSEE_SETSEE1					BIT(1)
#define	CAPCOM_WHBSSEE_SETSEE1_NOE				0x0
#define	CAPCOM_WHBSSEE_SETSEE1_SET				0x2
#define	CAPCOM_WHBSSEE_SETSEE2					BIT(2)
#define	CAPCOM_WHBSSEE_SETSEE2_NOE				0x0
#define	CAPCOM_WHBSSEE_SETSEE2_SET				0x4
#define	CAPCOM_WHBSSEE_SETSEE3					BIT(3)
#define	CAPCOM_WHBSSEE_SETSEE3_NOE				0x0
#define	CAPCOM_WHBSSEE_SETSEE3_SET				0x8
#define	CAPCOM_WHBSSEE_SETSEE4					BIT(4)
#define	CAPCOM_WHBSSEE_SETSEE4_NOE				0x0
#define	CAPCOM_WHBSSEE_SETSEE4_SET				0x10
#define	CAPCOM_WHBSSEE_SETSEE5					BIT(5)
#define	CAPCOM_WHBSSEE_SETSEE5_NOE				0x0
#define	CAPCOM_WHBSSEE_SETSEE5_SET				0x20
#define	CAPCOM_WHBSSEE_SETSEE6					BIT(6)
#define	CAPCOM_WHBSSEE_SETSEE6_NOE				0x0
#define	CAPCOM_WHBSSEE_SETSEE6_SET				0x40
#define	CAPCOM_WHBSSEE_SETSEE7					BIT(7)
#define	CAPCOM_WHBSSEE_SETSEE7_NOE				0x0
#define	CAPCOM_WHBSSEE_SETSEE7_SET				0x80

#define	CAPCOM_WHBCSEE(base)					MMIO32((base) + 0x3C)
#define	CAPCOM_WHBCSEE_CLRSEE0					BIT(0)
#define	CAPCOM_WHBCSEE_CLRSEE0_NOE				0x0
#define	CAPCOM_WHBCSEE_CLRSEE0_CLR				0x1
#define	CAPCOM_WHBCSEE_CLRSEE1					BIT(1)
#define	CAPCOM_WHBCSEE_CLRSEE1_NOE				0x0
#define	CAPCOM_WHBCSEE_CLRSEE1_CLR				0x2
#define	CAPCOM_WHBCSEE_CLRSEE2					BIT(2)
#define	CAPCOM_WHBCSEE_CLRSEE2_NOE				0x0
#define	CAPCOM_WHBCSEE_CLRSEE2_CLR				0x4
#define	CAPCOM_WHBCSEE_CLRSEE3					BIT(3)
#define	CAPCOM_WHBCSEE_CLRSEE3_NOE				0x0
#define	CAPCOM_WHBCSEE_CLRSEE3_CLR				0x8
#define	CAPCOM_WHBCSEE_CLRSEE4					BIT(4)
#define	CAPCOM_WHBCSEE_CLRSEE4_NOE				0x0
#define	CAPCOM_WHBCSEE_CLRSEE4_CLR				0x10
#define	CAPCOM_WHBCSEE_CLRSEE5					BIT(5)
#define	CAPCOM_WHBCSEE_CLRSEE5_NOE				0x0
#define	CAPCOM_WHBCSEE_CLRSEE5_CLR				0x20
#define	CAPCOM_WHBCSEE_CLRSEE6					BIT(6)
#define	CAPCOM_WHBCSEE_CLRSEE6_NOE				0x0
#define	CAPCOM_WHBCSEE_CLRSEE6_CLR				0x40
#define	CAPCOM_WHBCSEE_CLRSEE7					BIT(7)
#define	CAPCOM_WHBCSEE_CLRSEE7_NOE				0x0
#define	CAPCOM_WHBCSEE_CLRSEE7_CLR				0x80

#define	CAPCOM_T0(base)							MMIO32((base) + 0x40)
#define	CAPCOM_T0_T0							GENMASK(15, 0)
#define	CAPCOM_T0_T0_SHIFT						0
#define	CAPCOM_T0_OVF0							BIT(31)
#define	CAPCOM_T0_OVF0_CLEARED					0x0
#define	CAPCOM_T0_OVF0_SET						0x80000000

#define	CAPCOM_T0REL(base)						MMIO32((base) + 0x44)
#define	CAPCOM_T0REL_T0REL						GENMASK(15, 0)
#define	CAPCOM_T0REL_T0REL_SHIFT				0

#define	CAPCOM_T1(base)							MMIO32((base) + 0x48)
#define	CAPCOM_T1_T1							GENMASK(15, 0)
#define	CAPCOM_T1_T1_SHIFT						0
#define	CAPCOM_T1_OVF1							BIT(31)
#define	CAPCOM_T1_OVF1_CLEARED					0x0
#define	CAPCOM_T1_OVF1_SET						0x80000000

#define	CAPCOM_T1REL(base)						MMIO32((base) + 0x4C)
#define	CAPCOM_T1REL_T1REL						GENMASK(15, 0)
#define	CAPCOM_T1REL_T1REL_SHIFT				0

#define	CAPCOM_CC(base, n)						MMIO32(base + 0x50 + ((n) * 0x4))

#define	CAPCOM_T01OCR(base)						MMIO32((base) + 0x94)
#define	CAPCOM_T01OCR_CT0						BIT(0)
#define	CAPCOM_T01OCR_CT0_NOC					0x0
#define	CAPCOM_T01OCR_CT0_CSR					0x1
#define	CAPCOM_T01OCR_CT1						BIT(1)
#define	CAPCOM_T01OCR_CT1_NOC					0x0
#define	CAPCOM_T01OCR_CT1_CSR					0x2

#define	CAPCOM_WHBSOUT(base)					MMIO32((base) + 0x98)
#define	CAPCOM_WHBSOUT_SET0O					BIT(0)
#define	CAPCOM_WHBSOUT_SET1O					BIT(1)
#define	CAPCOM_WHBSOUT_SET2O					BIT(2)
#define	CAPCOM_WHBSOUT_SET3O					BIT(3)
#define	CAPCOM_WHBSOUT_SET4O					BIT(4)
#define	CAPCOM_WHBSOUT_SET5O					BIT(5)
#define	CAPCOM_WHBSOUT_SET6O					BIT(6)
#define	CAPCOM_WHBSOUT_SET7O					BIT(7)

#define	CAPCOM_WHBCOUT(base)					MMIO32((base) + 0x9C)
#define	CAPCOM_WHBCOUT_CLR0O					BIT(0)
#define	CAPCOM_WHBCOUT_CLR1O					BIT(1)
#define	CAPCOM_WHBCOUT_CLR2O					BIT(2)
#define	CAPCOM_WHBCOUT_CLR3O					BIT(3)
#define	CAPCOM_WHBCOUT_CLR4O					BIT(4)
#define	CAPCOM_WHBCOUT_CLR5O					BIT(5)
#define	CAPCOM_WHBCOUT_CLR6O					BIT(6)
#define	CAPCOM_WHBCOUT_CLR7O					BIT(7)

/* Service Routing Control Register */
#define	CAPCOM_CC7_SRC(base)					MMIO32((base) + 0xD8)

/* Service Routing Control Register */
#define	CAPCOM_CC6_SRC(base)					MMIO32((base) + 0xDC)

/* Service Routing Control Register */
#define	CAPCOM_CC5_SRC(base)					MMIO32((base) + 0xE0)

/* Service Routing Control Register */
#define	CAPCOM_CC4_SRC(base)					MMIO32((base) + 0xE4)

/* Service Routing Control Register */
#define	CAPCOM_CC3_SRC(base)					MMIO32((base) + 0xE8)

/* Service Routing Control Register */
#define	CAPCOM_CC2_SRC(base)					MMIO32((base) + 0xEC)

/* Service Routing Control Register */
#define	CAPCOM_CC1_SRC(base)					MMIO32((base) + 0xF0)

/* Service Routing Control Register */
#define	CAPCOM_CC0_SRC(base)					MMIO32((base) + 0xF4)

/* Service Routing Control Register */
#define	CAPCOM_T1_SRC(base)						MMIO32((base) + 0xF8)

/* Service Routing Control Register */
#define	CAPCOM_T0_SRC(base)						MMIO32((base) + 0xFC)


// GPIO [MOD_NUM=F023, MOD_REV=32, MOD_32BIT=C0]
// Port Control Logic
#define	GPIO_BASE							0xF4300000
/* Clock Control Register */
#define	GPIO_CLC							MMIO32(GPIO_BASE + 0x00)

/* Module Identifier Register */
#define	GPIO_ID								MMIO32(GPIO_BASE + 0x08)

#define	GPIO_MON_CR1						MMIO32(GPIO_BASE + 0x10)
#define	GPIO_MON_CR1_SIGNAL_SELECT			GENMASK(6, 0)
#define	GPIO_MON_CR1_SIGNAL_SELECT_SHIFT	0
#define	GPIO_MON_CR1_BLOCK_SELECT			GENMASK(11, 8)
#define	GPIO_MON_CR1_BLOCK_SELECT_SHIFT		8
#define	GPIO_MON_CR1_PDPU					GENMASK(14, 13)
#define	GPIO_MON_CR1_PDPU_SHIFT				13
#define	GPIO_MON_CR1_PDPU_NONE				0x0
#define	GPIO_MON_CR1_PDPU_PULLUP			0x2000
#define	GPIO_MON_CR1_PDPU_PULLDOWN			0x4000
#define	GPIO_MON_CR1_ENAQ					BIT(15)
#define	GPIO_MON_CR1_ENAQ_OUTPUT_ENABLED	0x0
#define	GPIO_MON_CR1_ENAQ_TRISTATE			0x8000

#define	GPIO_MON_CR2						MMIO32(GPIO_BASE + 0x14)
#define	GPIO_MON_CR2_SIGNAL_SELECT			GENMASK(6, 0)
#define	GPIO_MON_CR2_SIGNAL_SELECT_SHIFT	0
#define	GPIO_MON_CR2_BLOCK_SELECT			GENMASK(11, 8)
#define	GPIO_MON_CR2_BLOCK_SELECT_SHIFT		8
#define	GPIO_MON_CR2_PDPU					GENMASK(14, 13)
#define	GPIO_MON_CR2_PDPU_SHIFT				13
#define	GPIO_MON_CR2_PDPU_NONE				0x0
#define	GPIO_MON_CR2_PDPU_PULLUP			0x2000
#define	GPIO_MON_CR2_PDPU_PULLDOWN			0x4000
#define	GPIO_MON_CR2_ENAQ					BIT(15)
#define	GPIO_MON_CR2_ENAQ_OUTPUT_ENABLED	0x0
#define	GPIO_MON_CR2_ENAQ_TRISTATE			0x8000

#define	GPIO_MON_CR3						MMIO32(GPIO_BASE + 0x18)
#define	GPIO_MON_CR3_SIGNAL_SELECT			GENMASK(6, 0)
#define	GPIO_MON_CR3_SIGNAL_SELECT_SHIFT	0
#define	GPIO_MON_CR3_BLOCK_SELECT			GENMASK(11, 8)
#define	GPIO_MON_CR3_BLOCK_SELECT_SHIFT		8
#define	GPIO_MON_CR3_PDPU					GENMASK(14, 13)
#define	GPIO_MON_CR3_PDPU_SHIFT				13
#define	GPIO_MON_CR3_PDPU_NONE				0x0
#define	GPIO_MON_CR3_PDPU_PULLUP			0x2000
#define	GPIO_MON_CR3_PDPU_PULLDOWN			0x4000
#define	GPIO_MON_CR3_ENAQ					BIT(15)
#define	GPIO_MON_CR3_ENAQ_OUTPUT_ENABLED	0x0
#define	GPIO_MON_CR3_ENAQ_TRISTATE			0x8000

#define	GPIO_MON_CR4						MMIO32(GPIO_BASE + 0x1C)
#define	GPIO_MON_CR4_SIGNAL_SELECT			GENMASK(6, 0)
#define	GPIO_MON_CR4_SIGNAL_SELECT_SHIFT	0
#define	GPIO_MON_CR4_BLOCK_SELECT			GENMASK(11, 8)
#define	GPIO_MON_CR4_BLOCK_SELECT_SHIFT		8
#define	GPIO_MON_CR4_PDPU					GENMASK(14, 13)
#define	GPIO_MON_CR4_PDPU_SHIFT				13
#define	GPIO_MON_CR4_PDPU_NONE				0x0
#define	GPIO_MON_CR4_PDPU_PULLUP			0x2000
#define	GPIO_MON_CR4_PDPU_PULLDOWN			0x4000
#define	GPIO_MON_CR4_ENAQ					BIT(15)
#define	GPIO_MON_CR4_ENAQ_OUTPUT_ENABLED	0x0
#define	GPIO_MON_CR4_ENAQ_TRISTATE			0x8000

#define	GPIO_PIN(n)							MMIO32(GPIO_BASE + 0x20 + ((n) * 0x4))
#define	GPIO_IS								GENMASK(2, 0)
#define	GPIO_IS_SHIFT						0
#define	GPIO_IS_NONE						0x0
#define	GPIO_IS_ALT0						0x1
#define	GPIO_IS_ALT1						0x2
#define	GPIO_IS_ALT2						0x3
#define	GPIO_IS_ALT3						0x4
#define	GPIO_IS_ALT4						0x5
#define	GPIO_IS_ALT5						0x6
#define	GPIO_IS_ALT6						0x7
#define	GPIO_OS								GENMASK(6, 4)
#define	GPIO_OS_SHIFT						4
#define	GPIO_OS_NONE						0x0
#define	GPIO_OS_ALT0						0x10
#define	GPIO_OS_ALT1						0x20
#define	GPIO_OS_ALT2						0x30
#define	GPIO_OS_ALT3						0x40
#define	GPIO_OS_ALT4						0x50
#define	GPIO_OS_ALT5						0x60
#define	GPIO_OS_ALT6						0x70
#define	GPIO_PS								BIT(8)
#define	GPIO_PS_ALT							0x0
#define	GPIO_PS_MANUAL						0x100
#define	GPIO_DATA							BIT(9)
#define	GPIO_DATA_LOW						0x0
#define	GPIO_DATA_HIGH						0x200
#define	GPIO_DIR							BIT(10)
#define	GPIO_DIR_IN							0x0
#define	GPIO_DIR_OUT						0x400
#define	GPIO_PPEN							BIT(12)
#define	GPIO_PPEN_PUSHPULL					0x0
#define	GPIO_PPEN_OPENDRAIN					0x1000
#define	GPIO_PDPU							GENMASK(14, 13)
#define	GPIO_PDPU_SHIFT						13
#define	GPIO_PDPU_NONE						0x0
#define	GPIO_PDPU_PULLUP					0x2000
#define	GPIO_PDPU_PULLDOWN					0x4000
#define	GPIO_ENAQ							BIT(15)
#define	GPIO_ENAQ_OFF						0x0
#define	GPIO_ENAQ_OUTPUT_ENABLED			0x0
#define	GPIO_ENAQ_ON						0x8000
#define	GPIO_ENAQ_TRISTATE					0x8000


// SCU [MOD_NUM=F040, MOD_REV=12, MOD_32BIT=C0]
// System Control Unit (see SCU in TC1766 datasheet)
#define	SCU_BASE						0xF4400000
/* Clock Control Register */
#define	SCU_CLC							MMIO32(SCU_BASE + 0x00)

/* Module Identifier Register */
#define	SCU_ID							MMIO32(SCU_BASE + 0x08)

/* Reset Status Register */
#define	SCU_RST_SR						MMIO32(SCU_BASE + 0x10)
#define	SCU_RST_SR_RSSTM				BIT(0)									 // System Timer Reset Status
#define	SCU_RST_SR_RSEXT				BIT(1)									 // HDRST Line State during Last Reset
#define	SCU_RST_SR_HWCFG				GENMASK(18, 16)							 // Boot Configuration Selection Status
#define	SCU_RST_SR_HWCFG_SHIFT			16
#define	SCU_RST_SR_HWBRKIN				BIT(21)									 // Latched State of BRKIN Input
#define	SCU_RST_SR_TMPLS				BIT(22)									 // Latched State of TESTMODE Input
#define	SCU_RST_SR_PWORST				BIT(27)									 // The last reset was a power-on reset
#define	SCU_RST_SR_HDRST				BIT(28)									 // The last reset was a hardware reset.
#define	SCU_RST_SR_SFTRST				BIT(29)									 // The last reset was a software reset.
#define	SCU_RST_SR_WDTRST				BIT(30)									 // The last reset was a watchdog reset.
#define	SCU_RST_SR_PWDRST				BIT(31)									 // The last reset was a wake-up from power-down

/* Reset Control Register */
#define	SCU_RST_CON						MMIO32(SCU_BASE + 0x14)
#define	SCU_RST_CON_SWCFG				GENMASK(18, 16)							 // Software Boot Configuration
#define	SCU_RST_CON_SWCFG_SHIFT			16
#define	SCU_RST_CON_SWBRKIN				BIT(21)									 // Software Break Signal Boot Value
#define	SCU_RST_CON_SWBOOT				BIT(24)									 // Software Boot Configuration Selection

/* Peripheral Reset Request Register */
#define	SCU_RST_REQ						MMIO32(SCU_BASE + 0x18)
#define	SCU_RST_REQ_DSP					BIT(0)									 // DSP software reset request
#define	SCU_RST_REQ_RTC					BIT(1)									 // RTC software reset request
#define	SCU_RST_REQ_USART0				BIT(2)									 // USART0 software reset request
#define	SCU_RST_REQ_SSC0				BIT(3)									 // SSC0 software reset request
#define	SCU_RST_REQ_SIM					BIT(4)									 // SIM software reset request
#define	SCU_RST_REQ_USART1				BIT(5)									 // USART1 software reset request
#define	SCU_RST_REQ_SSC1				BIT(6)									 // SSC1 software reset request
#define	SCU_RST_REQ_MMCI				BIT(7)									 // MMCI software reset request
#define	SCU_RST_REQ_DISP				BIT(8)									 // Display software reset request
#define	SCU_RST_REQ_USB					BIT(9)									 // USB software reset request
#define	SCU_RST_REQ_DMA1				BIT(11)									 // DMA1 software reset request
#define	SCU_RST_REQ_DMA2				BIT(12)									 // DMA2 software reset request
#define	SCU_RST_REQ_DMA3				BIT(13)									 // DMA3 software reset request
#define	SCU_RST_REQ_FIRDA				BIT(14)									 // FIRDA software reset request
#define	SCU_RST_REQ_I2C					BIT(15)									 // I2C software reset request

/* Sleep Request Register */
#define	SCU_SLEEP_REQ					MMIO32(SCU_BASE + 0x20)
#define	SCU_SLEEP_REQ_REQ				BIT(0)									 // Sleep request asserted before WFI

#define	SCU_WDTCON0						MMIO32(SCU_BASE + 0x24)
#define	SCU_WDTCON0_ENDINIT				BIT(0)									 // End-of-Initialization Control Bit.
#define	SCU_WDTCON0_WDTLCK				BIT(1)									 // Lock bit to Control Access to WDT_CON0.
#define	SCU_WDTCON0_WDTHPW0				GENMASK(3, 2)							 // Hardware Password 0.
#define	SCU_WDTCON0_WDTHPW0_SHIFT		2
#define	SCU_WDTCON0_WDTHPW1				GENMASK(7, 4)							 // Hardware Password 1.
#define	SCU_WDTCON0_WDTHPW1_SHIFT		4
#define	SCU_WDTCON0_WDTPW				GENMASK(15, 8)							 // User-Definable Password Field for Access to WDT_CON0.
#define	SCU_WDTCON0_WDTPW_SHIFT			8
#define	SCU_WDTCON0_WDTREL				GENMASK(31, 16)							 // Reload Value for the Watchdog Timer.
#define	SCU_WDTCON0_WDTREL_SHIFT		16

#define	SCU_WDTCON1						MMIO32(SCU_BASE + 0x28)
#define	SCU_WDTCON1_WDTIR				BIT(2)									 // Watchdog Timer Input Frequency Request Control Bit.
#define	SCU_WDTCON1_WDTDR				BIT(3)									 // Watchdog Timer Disable Request Control Bit.

#define	SCU_WDT_SR						MMIO32(SCU_BASE + 0x2C)
#define	SCU_WDT_SR_WDTAE				BIT(0)									 // Watchdog Access Error Status Flag
#define	SCU_WDT_SR_WDTOE				BIT(1)									 // Watchdog Overflow Error Status Flag
#define	SCU_WDT_SR_WDTIS				BIT(2)									 // Watchdog Input Clock Status Flag
#define	SCU_WDT_SR_WDTDS				BIT(3)									 // Watchdog Enable/Disable Status Flag
#define	SCU_WDT_SR_WDTTO				BIT(4)									 // Watchdog Time-out Mode Flag
#define	SCU_WDT_SR_WDTPR				BIT(5)									 // Watchdog Prewarning Mode Flag
#define	SCU_WDT_SR_WDTTIM				GENMASK(31, 16)							 // Watchdog Timer Value
#define	SCU_WDT_SR_WDTTIM_SHIFT			16

/* MCU-to-DSP Interrupt Request Register */
#define	SCU_DSP_INT						MMIO32(SCU_BASE + 0x30)
#define	SCU_DSP_INT_REQ					GENMASK(2, 0)							 // MCU interrupt request lines to the DSP
#define	SCU_DSP_INT_REQ_SHIFT			0

/* External Interrupt Filter Select Register */
#define	SCU_EXTI_FILTER					MMIO32(SCU_BASE + 0x38)
#define	SCU_EXTI_FILTER_EXT0			GENMASK(1, 0)
#define	SCU_EXTI_FILTER_EXT0_SHIFT		0
#define	SCU_EXTI_FILTER_EXT0_OFF		0x0
#define	SCU_EXTI_FILTER_EXT0_CLOCK_1	0x1
#define	SCU_EXTI_FILTER_EXT0_CLOCK_2	0x2
#define	SCU_EXTI_FILTER_EXT0_CLOCK_3	0x3
#define	SCU_EXTI_FILTER_EXT1			GENMASK(3, 2)
#define	SCU_EXTI_FILTER_EXT1_SHIFT		2
#define	SCU_EXTI_FILTER_EXT1_OFF		0x0
#define	SCU_EXTI_FILTER_EXT1_CLOCK_1	0x4
#define	SCU_EXTI_FILTER_EXT1_CLOCK_2	0x8
#define	SCU_EXTI_FILTER_EXT1_CLOCK_3	0xC
#define	SCU_EXTI_FILTER_EXT2			GENMASK(5, 4)
#define	SCU_EXTI_FILTER_EXT2_SHIFT		4
#define	SCU_EXTI_FILTER_EXT2_OFF		0x0
#define	SCU_EXTI_FILTER_EXT2_CLOCK_1	0x10
#define	SCU_EXTI_FILTER_EXT2_CLOCK_2	0x20
#define	SCU_EXTI_FILTER_EXT2_CLOCK_3	0x30
#define	SCU_EXTI_FILTER_EXT3			GENMASK(7, 6)
#define	SCU_EXTI_FILTER_EXT3_SHIFT		6
#define	SCU_EXTI_FILTER_EXT3_OFF		0x0
#define	SCU_EXTI_FILTER_EXT3_CLOCK_1	0x40
#define	SCU_EXTI_FILTER_EXT3_CLOCK_2	0x80
#define	SCU_EXTI_FILTER_EXT3_CLOCK_3	0xC0
#define	SCU_EXTI_FILTER_EXT4			GENMASK(9, 8)
#define	SCU_EXTI_FILTER_EXT4_SHIFT		8
#define	SCU_EXTI_FILTER_EXT4_OFF		0x0
#define	SCU_EXTI_FILTER_EXT4_CLOCK_1	0x100
#define	SCU_EXTI_FILTER_EXT4_CLOCK_2	0x200
#define	SCU_EXTI_FILTER_EXT4_CLOCK_3	0x300
#define	SCU_EXTI_FILTER_EXT5			GENMASK(11, 10)
#define	SCU_EXTI_FILTER_EXT5_SHIFT		10
#define	SCU_EXTI_FILTER_EXT5_OFF		0x0
#define	SCU_EXTI_FILTER_EXT5_CLOCK_1	0x400
#define	SCU_EXTI_FILTER_EXT5_CLOCK_2	0x800
#define	SCU_EXTI_FILTER_EXT5_CLOCK_3	0xC00
#define	SCU_EXTI_FILTER_EXT6			GENMASK(13, 12)
#define	SCU_EXTI_FILTER_EXT6_SHIFT		12
#define	SCU_EXTI_FILTER_EXT6_OFF		0x0
#define	SCU_EXTI_FILTER_EXT6_CLOCK_1	0x1000
#define	SCU_EXTI_FILTER_EXT6_CLOCK_2	0x2000
#define	SCU_EXTI_FILTER_EXT6_CLOCK_3	0x3000
#define	SCU_EXTI_FILTER_EXT7			GENMASK(15, 14)
#define	SCU_EXTI_FILTER_EXT7_SHIFT		14
#define	SCU_EXTI_FILTER_EXT7_OFF		0x0
#define	SCU_EXTI_FILTER_EXT7_CLOCK_1	0x4000
#define	SCU_EXTI_FILTER_EXT7_CLOCK_2	0x8000
#define	SCU_EXTI_FILTER_EXT7_CLOCK_3	0xC000
#define	SCU_EXTI_FILTER_PM_INT			GENMASK(17, 16)
#define	SCU_EXTI_FILTER_PM_INT_SHIFT	16
#define	SCU_EXTI_FILTER_PM_INT_OFF		0x0
#define	SCU_EXTI_FILTER_PM_INT_CLOCK_1	0x10000
#define	SCU_EXTI_FILTER_PM_INT_CLOCK_2	0x20000
#define	SCU_EXTI_FILTER_PM_INT_CLOCK_3	0x30000

/* External Interrupt Edge Select Register */
#define	SCU_EXTI_EDGE					MMIO32(SCU_BASE + 0x3C)
#define	SCU_EXTI_EDGE_EXT0				GENMASK(1, 0)
#define	SCU_EXTI_EDGE_EXT0_SHIFT		0
#define	SCU_EXTI_EDGE_EXT0_OFF			0x0
#define	SCU_EXTI_EDGE_EXT0_RISING		0x1
#define	SCU_EXTI_EDGE_EXT0_FALLING		0x2
#define	SCU_EXTI_EDGE_EXT0_ANY			0x3
#define	SCU_EXTI_EDGE_EXT1				GENMASK(3, 2)
#define	SCU_EXTI_EDGE_EXT1_SHIFT		2
#define	SCU_EXTI_EDGE_EXT1_OFF			0x0
#define	SCU_EXTI_EDGE_EXT1_RISING		0x4
#define	SCU_EXTI_EDGE_EXT1_FALLING		0x8
#define	SCU_EXTI_EDGE_EXT1_ANY			0xC
#define	SCU_EXTI_EDGE_EXT2				GENMASK(5, 4)
#define	SCU_EXTI_EDGE_EXT2_SHIFT		4
#define	SCU_EXTI_EDGE_EXT2_OFF			0x0
#define	SCU_EXTI_EDGE_EXT2_RISING		0x10
#define	SCU_EXTI_EDGE_EXT2_FALLING		0x20
#define	SCU_EXTI_EDGE_EXT2_ANY			0x30
#define	SCU_EXTI_EDGE_EXT3				GENMASK(7, 6)
#define	SCU_EXTI_EDGE_EXT3_SHIFT		6
#define	SCU_EXTI_EDGE_EXT3_OFF			0x0
#define	SCU_EXTI_EDGE_EXT3_RISING		0x40
#define	SCU_EXTI_EDGE_EXT3_FALLING		0x80
#define	SCU_EXTI_EDGE_EXT3_ANY			0xC0
#define	SCU_EXTI_EDGE_EXT4				GENMASK(9, 8)
#define	SCU_EXTI_EDGE_EXT4_SHIFT		8
#define	SCU_EXTI_EDGE_EXT4_OFF			0x0
#define	SCU_EXTI_EDGE_EXT4_RISING		0x100
#define	SCU_EXTI_EDGE_EXT4_FALLING		0x200
#define	SCU_EXTI_EDGE_EXT4_ANY			0x300
#define	SCU_EXTI_EDGE_EXT5				GENMASK(11, 10)
#define	SCU_EXTI_EDGE_EXT5_SHIFT		10
#define	SCU_EXTI_EDGE_EXT5_OFF			0x0
#define	SCU_EXTI_EDGE_EXT5_RISING		0x400
#define	SCU_EXTI_EDGE_EXT5_FALLING		0x800
#define	SCU_EXTI_EDGE_EXT5_ANY			0xC00
#define	SCU_EXTI_EDGE_EXT6				GENMASK(13, 12)
#define	SCU_EXTI_EDGE_EXT6_SHIFT		12
#define	SCU_EXTI_EDGE_EXT6_OFF			0x0
#define	SCU_EXTI_EDGE_EXT6_RISING		0x1000
#define	SCU_EXTI_EDGE_EXT6_FALLING		0x2000
#define	SCU_EXTI_EDGE_EXT6_ANY			0x3000
#define	SCU_EXTI_EDGE_EXT7				GENMASK(15, 14)
#define	SCU_EXTI_EDGE_EXT7_SHIFT		14
#define	SCU_EXTI_EDGE_EXT7_OFF			0x0
#define	SCU_EXTI_EDGE_EXT7_RISING		0x4000
#define	SCU_EXTI_EDGE_EXT7_FALLING		0x8000
#define	SCU_EXTI_EDGE_EXT7_ANY			0xC000
#define	SCU_EXTI_EDGE_PM_INT			GENMASK(17, 16)
#define	SCU_EXTI_EDGE_PM_INT_SHIFT		16
#define	SCU_EXTI_EDGE_PM_INT_OFF		0x0
#define	SCU_EXTI_EDGE_PM_INT_RISING		0x10000
#define	SCU_EXTI_EDGE_PM_INT_FALLING	0x20000
#define	SCU_EXTI_EDGE_PM_INT_ANY		0x30000

#define	SCU_EBUCLC1						MMIO32(SCU_BASE + 0x40)
#define	SCU_EBUCLC1_FLAG1				GENMASK(3, 0)
#define	SCU_EBUCLC1_FLAG1_SHIFT			0
#define	SCU_EBUCLC1_READY				GENMASK(7, 4)
#define	SCU_EBUCLC1_READY_SHIFT			4

#define	SCU_EBUCLC2						MMIO32(SCU_BASE + 0x44)
#define	SCU_EBUCLC2_FLAG1				GENMASK(3, 0)
#define	SCU_EBUCLC2_FLAG1_SHIFT			0
#define	SCU_EBUCLC2_READY				GENMASK(7, 4)
#define	SCU_EBUCLC2_READY_SHIFT			4

#define	SCU_EBUCLC						MMIO32(SCU_BASE + 0x48)
#define	SCU_EBUCLC_LOCK					BIT(0)
#define	SCU_EBUCLC_VCOBYP				BIT(8)

/* Emulator identification register */
#define	SCU_EMU_ID						MMIO32(SCU_BASE + 0x4C)
#define	SCU_EMU_ID_VALUE				GENMASK(31, 0)
#define	SCU_EMU_ID_VALUE_SHIFT			0
#define	SCU_EMU_ID_VALUE_QEMU			0x51454D55

#define	SCU_MANID						MMIO32(SCU_BASE + 0x5C)
#define	SCU_MANID_DEPT					GENMASK(3, 0)
#define	SCU_MANID_DEPT_SHIFT			0
#define	SCU_MANID_MANUF					GENMASK(14, 4)
#define	SCU_MANID_MANUF_SHIFT			4

#define	SCU_CHIPID						MMIO32(SCU_BASE + 0x60)
#define	SCU_CHIPID_CHREV				GENMASK(7, 0)
#define	SCU_CHIPID_CHREV_SHIFT			0
#define	SCU_CHIPID_CHIPD				GENMASK(15, 8)
#define	SCU_CHIPID_CHIPD_SHIFT			8
#define	SCU_CHIPID_CHIPD_PMB8875		0x1A00
#define	SCU_CHIPID_CHIPD_PMB8876		0x1B00
#define	SCU_CHIPID_CHIPD_PMB8877		0x1C00

/* Real Time Clock Interface Enable Register */
#define	SCU_RTCIF						MMIO32(SCU_BASE + 0x64)
#define	SCU_RTCIF_RTCIFEN				GENMASK(7, 0)							 // RTC interface enable field; 0xAA enables access
#define	SCU_RTCIF_RTCIFEN_SHIFT			0

#define	SCU_UID0						MMIO32(SCU_BASE + 0x6C)

#define	SCU_UID1						MMIO32(SCU_BASE + 0x70)
#define	SCU_UID1_SECBOOT				BIT(24)									 // Secure boot
#define	SCU_UID1_PLATFORM				GENMASK(26, 25)
#define	SCU_UID1_PLATFORM_SHIFT			25
#define	SCU_UID1_PLATFORM_800			0x0
#define	SCU_UID1_PLATFORM_801			0x2000000
#define	SCU_UID1_PLATFORM_802			0x4000000
#define	SCU_UID1_PLATFORM_803			0x6000000

#define	SCU_UID2						MMIO32(SCU_BASE + 0x74)
#define	SCU_UID2_BOOT_USART1			BIT(28)									 // Allow boot from USART1
#define	SCU_UID2_BOOT_BSL				BIT(29)									 // Force boot from BSL, bypass firmware
#define	SCU_UID2_BOOT_USB				BIT(30)									 // Allow boot from USB

#define	SCU_BOOT_FLAG					MMIO32(SCU_BASE + 0x78)
#define	SCU_BOOT_FLAG_BOOT_OK			BIT(0)

#define	SCU_ROMAMCR						MMIO32(SCU_BASE + 0x7C)
#define	SCU_ROMAMCR_MOUNT_BROM			BIT(0)

/* Redesign Tracing Identification Register */
#define	SCU_RTID						MMIO32(SCU_BASE + 0x80)
#define	SCU_RTID_RT						GENMASK(15, 0)							 // Redesign tracing value
#define	SCU_RTID_RT_SHIFT				0

/* DMA Request Select */
#define	SCU_DMARS						MMIO32(SCU_BASE + 0x84)
#define	SCU_DMARS_SEL0					BIT(0)
#define	SCU_DMARS_SEL1					BIT(1)
#define	SCU_DMARS_SEL2					BIT(2)
#define	SCU_DMARS_SEL3					BIT(3)
#define	SCU_DMARS_SEL4					BIT(4)
#define	SCU_DMARS_SEL5					BIT(5)
#define	SCU_DMARS_SEL6					BIT(6)
#define	SCU_DMARS_SEL7					BIT(7)
#define	SCU_DMARS_SEL8					BIT(8)
#define	SCU_DMARS_SEL9					BIT(9)
#define	SCU_DMARS_SEL10					BIT(10)
#define	SCU_DMARS_SEL11					BIT(11)
#define	SCU_DMARS_SEL12					BIT(12)
#define	SCU_DMARS_SEL13					BIT(13)
#define	SCU_DMARS_SEL14					BIT(14)
#define	SCU_DMARS_SEL15					BIT(15)

/* Service Routing Control Register */
#define	SCU_EXTI0_SRC					MMIO32(SCU_BASE + 0xB8)

/* Service Routing Control Register */
#define	SCU_EXTI1_SRC					MMIO32(SCU_BASE + 0xBC)

/* Service Routing Control Register */
#define	SCU_EXTI2_SRC					MMIO32(SCU_BASE + 0xC0)

/* Service Routing Control Register */
#define	SCU_EXTI3_SRC					MMIO32(SCU_BASE + 0xC4)

/* Service Routing Control Register */
#define	SCU_EXTI4_SRC					MMIO32(SCU_BASE + 0xC8)

/* Power ASIC/PMIC Interrupt Service Request Register */
#define	SCU_PM_INT_SRC					MMIO32(SCU_BASE + 0xCC)

/* DSP-to-MCU Interrupt Service Request Registers; INT_TOMCU[3:0], D:E610 (8875) or D:DE10 (8876) */
#define	SCU_DSP_SRC(n)					MMIO32(SCU_BASE + 0xD0 + ((n) * 0x4))

/* Service Routing Control Register */
#define	SCU_UNK3_SRC					MMIO32(SCU_BASE + 0xE0)

/* Service Routing Control Register */
#define	SCU_UNK4_SRC					MMIO32(SCU_BASE + 0xE4)

/* Service Routing Control Register */
#define	SCU_UNK0_SRC					MMIO32(SCU_BASE + 0xE8)

/* Service Routing Control Register */
#define	SCU_UNK1_SRC					MMIO32(SCU_BASE + 0xEC)

/* Service Routing Control Register */
#define	SCU_UNK2_SRC					MMIO32(SCU_BASE + 0xF0)

/* Service Routing Control Register */
#define	SCU_EXTI5_SRC					MMIO32(SCU_BASE + 0xF4)

/* Service Routing Control Register */
#define	SCU_EXTI6_SRC					MMIO32(SCU_BASE + 0xF8)

/* Service Routing Control Register */
#define	SCU_EXTI7_SRC					MMIO32(SCU_BASE + 0xFC)


// CGU
// Clock Generation Unit
#define	CGU_BASE							0xF4500000
/* Clock Generation Unit Control Register 1 (CGU_CTL1) */
#define	CGU_OSC								MMIO32(CGU_BASE + 0xA0)
#define	CGU_OSC_PLL_POWER_UP				BIT(0)					 // Power up PLL
#define	CGU_OSC_PHASE1_POWER_UP				BIT(1)					 // Power up phase-shifter output 1
#define	CGU_OSC_PHASE2_POWER_UP				BIT(2)					 // Power up phase-shifter output 2
#define	CGU_OSC_PHASE3_POWER_UP				BIT(3)					 // Power up phase-shifter output 3
#define	CGU_OSC_PHASE4_POWER_UP				BIT(4)					 // Power up phase-shifter output 4
#define	CGU_OSC_PLL_BYPASS_N				BIT(8)					 // Disable PLL bypass
#define	CGU_OSC_PHASE1_BYPASS_N				BIT(9)					 // Disable bypass for phase-shifter output 1
#define	CGU_OSC_PHASE2_BYPASS_N				BIT(10)					 // Disable bypass for phase-shifter output 2
#define	CGU_OSC_PHASE3_BYPASS_N				BIT(11)					 // Disable bypass for phase-shifter output 3
#define	CGU_OSC_PHASE4_BYPASS_N				BIT(12)					 // Disable bypass for phase-shifter output 4
#define	CGU_OSC_NDIV						GENMASK(21, 16)			 // PLL feedback divider (multiply by N+1)
#define	CGU_OSC_NDIV_SHIFT					16
#define	CGU_OSC_MDIV						GENMASK(27, 24)			 // PLL input divider (divide by M+1)
#define	CGU_OSC_MDIV_SHIFT					24

/* Clock Generation Unit Control Register 3 (CGU_CTL3) */
#define	CGU_CON0							MMIO32(CGU_BASE + 0xA4)
#define	CGU_CON0_PHASE1_CONFIG				GENMASK(7, 0)			 // Complete K1/K2 configuration byte for phase-shifter output 1
#define	CGU_CON0_PHASE1_CONFIG_SHIFT		0
#define	CGU_CON0_PHASE1_K2					GENMASK(2, 0)			 // Phase 1 divider denominator term, valid values 0..5
#define	CGU_CON0_PHASE1_K2_SHIFT			0
#define	CGU_CON0_PHASE1_K1					GENMASK(6, 3)			 // Phase 1 divider: fPLL * 12 / (K1 * 6 + K2)
#define	CGU_CON0_PHASE1_K1_SHIFT			3
#define	CGU_CON0_PHASE2_CONFIG				GENMASK(15, 8)			 // Complete K1/K2 configuration byte for phase-shifter output 2
#define	CGU_CON0_PHASE2_CONFIG_SHIFT		8
#define	CGU_CON0_PHASE2_K2					GENMASK(10, 8)			 // Phase 2 divider denominator term, valid values 0..5
#define	CGU_CON0_PHASE2_K2_SHIFT			8
#define	CGU_CON0_PHASE2_K1					GENMASK(14, 11)			 // Phase 2 divider: fPLL * 12 / (K1 * 6 + K2)
#define	CGU_CON0_PHASE2_K1_SHIFT			11
#define	CGU_CON0_PHASE3_CONFIG				GENMASK(23, 16)			 // Complete K1/K2 configuration byte for phase-shifter output 3
#define	CGU_CON0_PHASE3_CONFIG_SHIFT		16
#define	CGU_CON0_PHASE3_K2					GENMASK(18, 16)			 // Phase 3 divider denominator term, valid values 0..5
#define	CGU_CON0_PHASE3_K2_SHIFT			16
#define	CGU_CON0_PHASE3_K1					GENMASK(22, 19)			 // Phase 3 divider: fPLL * 12 / (K1 * 6 + K2)
#define	CGU_CON0_PHASE3_K1_SHIFT			19
#define	CGU_CON0_PHASE4_CONFIG				GENMASK(31, 24)			 // Complete K1/K2 configuration byte for phase-shifter output 4
#define	CGU_CON0_PHASE4_CONFIG_SHIFT		24
#define	CGU_CON0_PHASE4_K2					GENMASK(26, 24)			 // Phase 4 divider denominator term, valid values 0..5
#define	CGU_CON0_PHASE4_K2_SHIFT			24
#define	CGU_CON0_PHASE4_K1					GENMASK(30, 27)			 // Phase 4 divider: fPLL * 12 / (K1 * 6 + K2)
#define	CGU_CON0_PHASE4_K1_SHIFT			27

/* Clock Generation Unit Control Register 4 (CGU_CTL4) */
#define	CGU_CON1							MMIO32(CGU_BASE + 0xA8)
#define	CGU_CON1_FPI1_CLKSEL				GENMASK(1, 0)			 // Source clock for FPI1
#define	CGU_CON1_FPI1_CLKSEL_SHIFT			0
#define	CGU_CON1_FPI1_CLKSEL_OSC			0x0
#define	CGU_CON1_FPI1_CLKSEL_CLK32K			0x1
#define	CGU_CON1_FPI1_CLKSEL_PLL_DIV_2		0x2
#define	CGU_CON1_FPI1_CLKSEL_DISABLE		0x3
#define	CGU_CON1_FPI1_CLKDIV				GENMASK(5, 4)			 // FPI1 clock divider; bypassed for CLK32K
#define	CGU_CON1_FPI1_CLKDIV_SHIFT			4
#define	CGU_CON1_FPI1_CLKDIV_DIV1			0x0
#define	CGU_CON1_FPI1_CLKDIV_DIV2			0x10
#define	CGU_CON1_FPI1_CLKDIV_DIV4			0x20
#define	CGU_CON1_FPI1_CLKDIV_DIV8			0x30
#define	CGU_CON1_FSYS_CLKSEL				GENMASK(17, 16)			 // Source clock for fSYS (BYPASS: fSYS=fOSC, PLL: fSYS=fPLL / 2)
#define	CGU_CON1_FSYS_CLKSEL_SHIFT			16
#define	CGU_CON1_FSYS_CLKSEL_BYPASS			0x0
#define	CGU_CON1_FSYS_CLKSEL_PLL			0x20000
#define	CGU_CON1_FSYS_CLKSEL_DISABLE		0x30000
#define	CGU_CON1_AHB_CLKSEL					GENMASK(22, 20)			 // Source clock for fAHB
#define	CGU_CON1_AHB_CLKSEL_SHIFT			20
#define	CGU_CON1_AHB_CLKSEL_BYPASS			0x0
#define	CGU_CON1_AHB_CLKSEL_DISABLE			0x100000
#define	CGU_CON1_AHB_CLKSEL_PLL				0x200000
#define	CGU_CON1_AHB_CLKSEL_PHASE1			0x300000
#define	CGU_CON1_AHB_CLKSEL_PHASE2			0x400000
#define	CGU_CON1_AHB_CLKSEL_PHASE3			0x500000
#define	CGU_CON1_AHB_CLKSEL_PHASE4			0x600000
#define	CGU_CON1_FPI2_OSC_DISABLE			BIT(24)					 // Disable the oscillator source for FPI2
#define	CGU_CON1_FPI2_CLKSEL				BIT(25)					 // Source clock for FPI2; PLL takes priority over FPI2_OSC_DISABLE
#define	CGU_CON1_FPI2_CLKSEL_OSC			0x0
#define	CGU_CON1_FPI2_CLKSEL_PLL			0x2000000
#define	CGU_CON1_FPI2_CLKDIV				GENMASK(29, 28)			 // FPI2 divider after the fixed PLL divide-by-two stage
#define	CGU_CON1_FPI2_CLKDIV_SHIFT			28
#define	CGU_CON1_FPI2_CLKDIV_DIV1			0x0
#define	CGU_CON1_FPI2_CLKDIV_DIV2			0x10000000
#define	CGU_CON1_FPI2_CLKDIV_DIV4			0x20000000
#define	CGU_CON1_FPI2_CLKDIV_DIV8			0x30000000

/* Clock Generation Unit Control Register 5 (CGU_CTL5) */
#define	CGU_CON2							MMIO32(CGU_BASE + 0xAC)
#define	CGU_CON2_DSP_CLKSEL					GENMASK(2, 0)			 // Source clock for DSP
#define	CGU_CON2_DSP_CLKSEL_SHIFT			0
#define	CGU_CON2_DSP_CLKSEL_OSC				0x0
#define	CGU_CON2_DSP_CLKSEL_PLL				0x2
#define	CGU_CON2_DSP_CLKSEL_PHASE1			0x3
#define	CGU_CON2_DSP_CLKSEL_DISABLE			0x7
#define	CGU_CON2_EBU_CLKSEL					GENMASK(6, 4)			 // Source clock for EBU
#define	CGU_CON2_EBU_CLKSEL_SHIFT			4
#define	CGU_CON2_EBU_CLKSEL_OSC				0x0
#define	CGU_CON2_EBU_CLKSEL_DISABLE			0x10
#define	CGU_CON2_EBU_CLKSEL_PLL				0x20
#define	CGU_CON2_EBU_CLKSEL_PHASE1			0x30
#define	CGU_CON2_EBU_CLKSEL_PHASE2			0x40
#define	CGU_CON2_EBU_CLKSEL_PHASE3			0x50
#define	CGU_CON2_EBU_CLKSEL_PHASE4			0x60
#define	CGU_CON2_EBU_CLKSEL_AHB				0x70
#define	CGU_CON2_CPU_DIV					GENMASK(9, 8)			 // ARM clock divider: divide fAHB by N+1
#define	CGU_CON2_CPU_DIV_SHIFT				8
#define	CGU_CON2_CPU_DIV_EN					BIT(12)					 // Enable ARM clock divider
#define	CGU_CON2_AFC32K_EN					BIT(13)					 // Enable the 32 kHz standby clock for AFC
#define	CGU_CON2_CLK48M_CLKSEL				GENMASK(15, 14)			 // Source clock for CLK48M
#define	CGU_CON2_CLK48M_CLKSEL_SHIFT		14
#define	CGU_CON2_CLK48M_CLKSEL_OSC			0x0
#define	CGU_CON2_CLK48M_CLKSEL_PHASE4		0x8000
#define	CGU_CON2_CLK48M_CLKSEL_DISABLE		0xC000
#define	CGU_CON2_CLKOUT0_EN					BIT(16)					 // Enable CLKOUT0
#define	CGU_CON2_CLKOUT0_CLKDIV				GENMASK(18, 17)			 // CLKOUT0 divider from the oscillator
#define	CGU_CON2_CLKOUT0_CLKDIV_SHIFT		17
#define	CGU_CON2_CLKOUT0_CLKDIV_DIV1		0x0
#define	CGU_CON2_CLKOUT0_CLKDIV_DIV2		0x20000
#define	CGU_CON2_CLKOUT0_CLKDIV_DIV4		0x40000
#define	CGU_CON2_CLKOUT0_CLKDIV_DIV8		0x60000
#define	CGU_CON2_CLKOUT1_EN					BIT(20)					 // Enable CLKOUT1
#define	CGU_CON2_CLKOUT1_CLKDIV				GENMASK(22, 21)			 // CLKOUT1 divider from the oscillator
#define	CGU_CON2_CLKOUT1_CLKDIV_SHIFT		21
#define	CGU_CON2_CLKOUT1_CLKDIV_DIV1		0x0
#define	CGU_CON2_CLKOUT1_CLKDIV_DIV2		0x200000
#define	CGU_CON2_CLKOUT1_CLKDIV_DIV4		0x400000
#define	CGU_CON2_CLKOUT1_CLKDIV_DIV8		0x600000
#define	CGU_CON2_CLK32K_EN					BIT(24)					 // Enable external 32 kHz clock output
#define	CGU_CON2_MS_CLKSEL					GENMASK(29, 28)			 // Source clock for the mixed-signal domain (CLK_MS_O)
#define	CGU_CON2_MS_CLKSEL_SHIFT			28
#define	CGU_CON2_MS_CLKSEL_CLK_IN			0x0
#define	CGU_CON2_MS_CLKSEL_DISABLE_01		0x10000000
#define	CGU_CON2_MS_CLKSEL_PLL				0x20000000
#define	CGU_CON2_MS_CLKSEL_DISABLE_11		0x30000000

/* PLL Status Register */
#define	CGU_STAT							MMIO32(CGU_BASE + 0xB0)
#define	CGU_STAT_DSP_CLK					BIT(9)					 // DSP core is active (not idle)
#define	CGU_STAT_LOCK						BIT(13)					 // PLL lock status

/* Clock Generation Unit Control Register 6 (CGU_CTL6); absent on PMB8870 and PMB8875 */
#define	CGU_CON3							MMIO32(CGU_BASE + 0xB4)
#define	CGU_CON3_AHB_PER_CLKSEL				GENMASK(1, 0)			 // Source clock for AHB_PER
#define	CGU_CON3_AHB_PER_CLKSEL_SHIFT		0
#define	CGU_CON3_AHB_PER_CLKSEL_OSC			0x0
#define	CGU_CON3_AHB_PER_CLKSEL_CLK32K		0x1
#define	CGU_CON3_AHB_PER_CLKSEL_PLL_DIV_2	0x2
#define	CGU_CON3_AHB_PER_CLKSEL_DISABLE		0x3
#define	CGU_CON3_AHB_PER_CLKDIV				GENMASK(5, 4)			 // AHB_PER clock divider; bypassed for CLK32K
#define	CGU_CON3_AHB_PER_CLKDIV_SHIFT		4
#define	CGU_CON3_AHB_PER_CLKDIV_DIV1		0x0
#define	CGU_CON3_AHB_PER_CLKDIV_DIV2		0x10
#define	CGU_CON3_AHB_PER_CLKDIV_DIV4		0x20
#define	CGU_CON3_AHB_PER_CLKDIV_DIV8		0x30
#define	CGU_CON3_MMCI_CLKSEL				GENMASK(9, 8)			 // Source clock for MMCI
#define	CGU_CON3_MMCI_CLKSEL_SHIFT			8
#define	CGU_CON3_MMCI_CLKSEL_OSC			0x0
#define	CGU_CON3_MMCI_CLKSEL_CLK32K			0x100
#define	CGU_CON3_MMCI_CLKSEL_PHASE4			0x200
#define	CGU_CON3_MMCI_CLKSEL_DISABLE		0x300
#define	CGU_CON3_MMCI_CLKDIV				GENMASK(13, 12)			 // MMCI clock divider
#define	CGU_CON3_MMCI_CLKDIV_SHIFT			12
#define	CGU_CON3_MMCI_CLKDIV_DIV1			0x0
#define	CGU_CON3_MMCI_CLKDIV_DIV2			0x1000
#define	CGU_CON3_MMCI_CLKDIV_DIV4			0x2000
#define	CGU_CON3_MMCI_CLKDIV_DIV8			0x3000
#define	CGU_CON3_CLKOUT2_EN					BIT(16)					 // Enable CLKOUT2
#define	CGU_CON3_CLKOUT2_CLKDIV				GENMASK(21, 20)			 // CLKOUT2 divider from phase 4
#define	CGU_CON3_CLKOUT2_CLKDIV_SHIFT		20
#define	CGU_CON3_CLKOUT2_CLKDIV_DIV1		0x0
#define	CGU_CON3_CLKOUT2_CLKDIV_DIV2		0x100000
#define	CGU_CON3_CLKOUT2_CLKDIV_DIV4		0x200000
#define	CGU_CON3_CLKOUT2_CLKDIV_DIV8		0x300000
#define	CGU_CON3_CLK48M_CLKDIV				GENMASK(25, 24)			 // CLK48M divider
#define	CGU_CON3_CLK48M_CLKDIV_SHIFT		24
#define	CGU_CON3_CLK48M_CLKDIV_DIV1			0x0
#define	CGU_CON3_CLK48M_CLKDIV_DIV2			0x1000000
#define	CGU_CON3_CLK48M_CLKDIV_DIV4			0x2000000
#define	CGU_CON3_CLK48M_CLKDIV_DIV8			0x3000000
#define	CGU_CON3_DMA_CLK_DISABLE			BIT(28)					 // Disable the 104 MHz DMA clock when set

/* Service Request Control Register */
#define	CGU_SRC								MMIO32(CGU_BASE + 0xCC)


// SCCU
// Standby Clock Control Unit
#define	SCCU_BASE					0xF4600000
/* Standby Power Control Register */
#define	SCCU_SPCR					MMIO32(SCCU_BASE + 0x10)
#define	SCCU_SPCR_DPDN				BIT(0)						 // VDD DSP Supply Domain Reset in Standby Mode
#define	SCCU_SPCR_APDN				BIT(1)						 // Analog Supply Domain Reset in Standby Mode
#define	SCCU_SPCR_DROFF				BIT(5)						 // Force DSP ROM Off Immediately
#define	SCCU_SPCR_DREN				BIT(6)						 // Enable DSP ROM Power-Off When VCXO and Shaper Power Are Off

/* Sleep Duration Value Register */
#define	SCCU_TDMINI					MMIO32(SCCU_BASE + 0x14)
#define	SCCU_TDMINI_TDMAIN			GENMASK(12, 0)				 // Duration (-1) of the Sleep Time in TDMA Frames
#define	SCCU_TDMINI_TDMAIN_SHIFT	0

/* Sleep Duration Status Register */
#define	SCCU_TDMOUT					MMIO32(SCCU_BASE + 0x18)
#define	SCCU_TDMOUT_TDMAOUT			GENMASK(12, 0)				 // Number of Frames Minus 1 During Which the GSM Timer Remained Frozen
#define	SCCU_TDMOUT_TDMAOUT_SHIFT	0

/* Sleep Control Register */
#define	SCCU_SLPCTRL				MMIO32(SCCU_BASE + 0x1C)
#define	SCCU_SLPCTRL_REFEN			BIT(0)						 // Reference Enable
#define	SCCU_SLPCTRL_SLPEN			BIT(1)						 // Sleep Enable
#define	SCCU_SLPCTRL_SLPRST			BIT(2)						 // Reset Sleep Counter
#define	SCCU_SLPCTRL_SLPSTP			BIT(3)						 // Sleep Stop
#define	SCCU_SLPCTRL_REFERR			BIT(4)						 // Reference Error Flag
#define	SCCU_SLPCTRL_HWACTDI		BIT(5)						 // Sleep Start Activation Disable

/* Standby Clock Reference Input Register */
#define	SCCU_REFIN					MMIO32(SCCU_BASE + 0x20)
#define	SCCU_REFIN_REFIN			GENMASK(12, 0)				 // MCU-Controlled Reference Value (1 LSB = 1.043 ppm)
#define	SCCU_REFIN_REFIN_SHIFT		0

/* Reference Calibration Output Values Register */
#define	SCCU_REF					MMIO32(SCCU_BASE + 0x24)
#define	SCCU_REF_REFOUT				GENMASK(12, 0)				 // Fine Reference Frequency Measurement (1 LSB = 1.043 ppm)
#define	SCCU_REF_REFOUT_SHIFT		0
#define	SCCU_REF_REFPOS				GENMASK(28, 16)				 // Coarse Slow Crystal Frequency Measurement (1 LSB = 1/8 TDMA Frame)
#define	SCCU_REF_REFPOS_SHIFT		16

/* Xtal Oscillator Number Register */
#define	SCCU_NQTZ					MMIO32(SCCU_BASE + 0x28)
#define	SCCU_NQTZ_NQTZ				GENMASK(7, 0)				 // Number of Slow Xtal Oscillator Periods in One TDMA Frame
#define	SCCU_NQTZ_NQTZ_SHIFT		0

/* Switch Control Register */
#define	SCCU_SCCTRL					MMIO32(SCCU_BASE + 0x2C)
#define	SCCU_SCCTRL_UCSLP			BIT(0)						 // Sleep Command
#define	SCCU_SCCTRL_UCWUP			BIT(1)						 // Wakeup Command
#define	SCCU_SCCTRL_SSCRST			BIT(2)						 // Reset Command

/* Wakeup Timing Register */
#define	SCCU_WAIT					MMIO32(SCCU_BASE + 0x30)
#define	SCCU_WAIT_WAIT				GENMASK(5, 0)				 // VCXO Wait Loop Duration
#define	SCCU_WAIT_WAIT_SHIFT		0
#define	SCCU_WAIT_PREWUP			GENMASK(17, 16)				 // Pre-Wakeup Time in TDMA Frames Minus 1
#define	SCCU_WAIT_PREWUP_SHIFT		16

/* Hardware Wakeup Control Register */
#define	SCCU_HWWAKEUP				MMIO32(SCCU_BASE + 0x34)
#define	SCCU_HWWAKEUP_RTC_EN		BIT(8)						 // Enable Sleep Mode Termination by RTC Block
#define	SCCU_HWWAKEUP_KPD_EN		BIT(9)						 // Enable Sleep Mode Termination by Keypad
#define	SCCU_HWWAKEUP_SIM_EN		BIT(10)						 // Enable Sleep Mode Termination by SIM Card Insertion/Removal
#define	SCCU_HWWAKEUP_EXT_EN		BIT(12)						 // Enable Wakeup by CAPCOM or External Interrupt Pins
#define	SCCU_HWWAKEUP_ICU_EN		BIT(16)						 // Enable Wakeup by an Interrupt Request to the CPU

/* Clock Status Register */
#define	SCCU_SCCUCLKSTA				MMIO32(SCCU_BASE + 0x40)
#define	SCCU_SCCUCLKSTA_CPUCLK		BIT(0)						 // Status of the MCU Clock
#define	SCCU_SCCUCLKSTA_GSMCLK		BIT(1)						 // Status of the System Interface Clock

/* State Machine Status Register */
#define	SCCU_SCCUMSTA				MMIO32(SCCU_BASE + 0x44)
#define	SCCU_SCCUMSTA_UC_ON			BIT(0)						 // SCCU State Machine Is in μC On State (S1)
#define	SCCU_SCCUMSTA_UC_OFF		BIT(1)						 // SCCU State Machine Is in μC Off State (S2)
#define	SCCU_SCCUMSTA_TCXO_OFF		BIT(2)						 // SCCU State Machine Is in TCXO Off State (S3)
#define	SCCU_SCCUMSTA_TCXO_ON		BIT(3)						 // SCCU State Machine Is in TCXO On State (S4)
#define	SCCU_SCCUMSTA_SHAP_ON		BIT(4)						 // SCCU State Machine Is in Shaper On State (S5)

/* GSM Sleep Timer Wakeup Service Request Register */
#define	SCCU_WAKE_SRC				MMIO32(SCCU_BASE + 0xA0)

/* Hardware Wakeup Service Request Register, set when a HWWAKEUP source ends the sleep */
#define	SCCU_HWWUP_SRC				MMIO32(SCCU_BASE + 0xA8)


// RTC [MOD_NUM=F049, MOD_REV=11, MOD_32BIT=C0]
// Realtime Clock (see RTC in XC27x5X datasheet)
#define	RTC_BASE				0xF4700000
/* Clock Control Register */
#define	RTC_CLC					MMIO32(RTC_BASE + 0x00)

/* Module Identifier Register */
#define	RTC_ID					MMIO32(RTC_BASE + 0x08)

/* RTC Shell Control Register */
#define	RTC_CTRL				MMIO32(RTC_BASE + 0x10)
#define	RTC_CTRL_RTCOUTEN		BIT(0)					 // RTC External Interrupt Output Enable
#define	RTC_CTRL_RTCINT			BIT(1)					 // RTC Interrupt Status
#define	RTC_CTRL_CLK32KEN		BIT(2)					 // 32k Clock Enable
#define	RTC_CTRL_PU32K			BIT(3)					 // 32 kHz Oscillator Power Up
#define	RTC_CTRL_CLK_SEL		BIT(4)					 // RTC Logic Clock Select
#define	RTC_CTRL_CLR_RTCINT		BIT(8)					 // Clears RTCINT
#define	RTC_CTRL_RTCBAD			BIT(9)					 // RTC Content Inconsistent Due to Power Supply Drop Down
#define	RTC_CTRL_CLR_RTCBAD		BIT(10)					 // Clears RTCBAD

/* RTC Control Register */
#define	RTC_CON					MMIO32(RTC_BASE + 0x14)
#define	RTC_CON_RUN				BIT(0)					 // RTC Enable
#define	RTC_CON_PRE				BIT(1)					 // RTC Input Source Pre-Scaler Enable
#define	RTC_CON_T14DEC			BIT(2)					 // Decrement T14 Timer Value
#define	RTC_CON_T14INC			BIT(3)					 // Increment T14 Timer Value
#define	RTC_CON_ACCPOS			BIT(15)					 // RTC Register Access Possible

/* Timer T14 Count/Reload Register */
#define	RTC_T14					MMIO32(RTC_BASE + 0x18)
#define	RTC_T14_REL				GENMASK(15, 0)			 // Timer T14 Reload Value
#define	RTC_T14_REL_SHIFT		0
#define	RTC_T14_CNT				GENMASK(31, 16)			 // Timer T14 Count Value
#define	RTC_T14_CNT_SHIFT		16

/* RTC Count Register */
#define	RTC_CNT					MMIO32(RTC_BASE + 0x1C)
#define	RTC_CNT_CNT				GENMASK(31, 0)			 // RTC Timer Count Value
#define	RTC_CNT_CNT_SHIFT		0

/* RTC Reload Register */
#define	RTC_REL					MMIO32(RTC_BASE + 0x20)
#define	RTC_REL_REL				GENMASK(31, 0)			 // RTC Timer Reload Value
#define	RTC_REL_REL_SHIFT		0

/* Interrupt Sub-Node Control Register */
#define	RTC_ISNC				MMIO32(RTC_BASE + 0x24)
#define	RTC_ISNC_T14IE			BIT(0)					 // T14 Overflow Interrupt Enable Control Bit
#define	RTC_ISNC_T14IR			BIT(1)					 // T14 Overflow Interrupt Request Flag
#define	RTC_ISNC_RTC0IE			BIT(2)					 // Section CNTx Interrupt Enable Control Bit
#define	RTC_ISNC_RTC0IR			BIT(3)					 // Section CNTx Interrupt Request Flag
#define	RTC_ISNC_RTC1IE			BIT(4)					 // Section CNTx Interrupt Enable Control Bit
#define	RTC_ISNC_RTC1IR			BIT(5)					 // Section CNTx Interrupt Request Flag
#define	RTC_ISNC_RTC2IE			BIT(6)					 // Section CNTx Interrupt Enable Control Bit
#define	RTC_ISNC_RTC2IR			BIT(7)					 // Section CNTx Interrupt Request Flag
#define	RTC_ISNC_RTC3IE			BIT(8)					 // Section CNTx Interrupt Enable Control Bit
#define	RTC_ISNC_RTC3IR			BIT(9)					 // Section CNTx Interrupt Request Flag
#define	RTC_ISNC_ALARMIE		BIT(10)					 // Alarm Interrupt Enable Control Bit
#define	RTC_ISNC_ALARMIR		BIT(11)					 // Alarm Interrupt Request Flag

/* Interrupt Sub-Node Request Clear Register */
#define	RTC_ISNRC				MMIO32(RTC_BASE + 0x28)
#define	RTC_ISNRC_T14			BIT(0)					 // Clear T14 Interrupt Request Flag
#define	RTC_ISNRC_T14_SET		BIT(1)					 // Set T14 Interrupt Request Flag
#define	RTC_ISNRC_RTC0			BIT(2)					 // Clear RTC0 Interrupt Request Flag
#define	RTC_ISNRC_RTC0_SET		BIT(3)					 // Set RTC0 Interrupt Request Flag
#define	RTC_ISNRC_RTC1			BIT(4)					 // Clear RTC1 Interrupt Request Flag
#define	RTC_ISNRC_RTC1_SET		BIT(5)					 // Set RTC1 Interrupt Request Flag
#define	RTC_ISNRC_RTC2			BIT(6)					 // Clear RTC2 Interrupt Request Flag
#define	RTC_ISNRC_RTC2_SET		BIT(7)					 // Set RTC2 Interrupt Request Flag
#define	RTC_ISNRC_RTC3			BIT(8)					 // Clear RTC3 Interrupt Request Flag
#define	RTC_ISNRC_RTC3_SET		BIT(9)					 // Set RTC3 Interrupt Request Flag
#define	RTC_ISNRC_ALARM			BIT(10)					 // Clear Alarm Interrupt Request Flag
#define	RTC_ISNRC_ALARM_SET		BIT(11)					 // Set Alarm Interrupt Request Flag

/* RTC Alarm Register */
#define	RTC_ALARM				MMIO32(RTC_BASE + 0x2C)
#define	RTC_ALARM_VALUE			GENMASK(31, 0)
#define	RTC_ALARM_VALUE_SHIFT	0

/* Service Routing Control Register */
#define	RTC_SRC					MMIO32(RTC_BASE + 0xF0)


// GPTU0 [MOD_NUM=0001, MOD_REV=11, MOD_32BIT=C0]
// General Purpose Timer Unit (see GPTUx in TC1765 datasheet)
#define	GPTU0_BASE							0xF4900000
#define	GPTU0								0xF4900000

#define	GPTU1_BASE							0xF4A00000
#define	GPTU1								0xF4A00000

/* Clock Control Register */
#define	GPTU_CLC(base)						MMIO32((base) + 0x00)

/* Module Identifier Register */
#define	GPTU_ID(base)						MMIO32((base) + 0x08)

#define	GPTU_T01IRS(base)					MMIO32((base) + 0x10)
#define	GPTU_T01IRS_T0AINS					GENMASK(1, 0)						 // T0A Input Selection
#define	GPTU_T01IRS_T0AINS_SHIFT			0
#define	GPTU_T01IRS_T0AINS_BYPASS			0x0
#define	GPTU_T01IRS_T0AINS_CNT0				0x1
#define	GPTU_T01IRS_T0AINS_CNT1				0x2
#define	GPTU_T01IRS_T0AINS_CONCAT			0x3
#define	GPTU_T01IRS_T0BINS					GENMASK(3, 2)						 // T0B Input Selection
#define	GPTU_T01IRS_T0BINS_SHIFT			2
#define	GPTU_T01IRS_T0BINS_BYPASS			0x0
#define	GPTU_T01IRS_T0BINS_CNT0				0x4
#define	GPTU_T01IRS_T0BINS_CNT1				0x8
#define	GPTU_T01IRS_T0BINS_CONCAT			0xC
#define	GPTU_T01IRS_T0CINS					GENMASK(5, 4)						 // T0C Input Selection
#define	GPTU_T01IRS_T0CINS_SHIFT			4
#define	GPTU_T01IRS_T0CINS_BYPASS			0x0
#define	GPTU_T01IRS_T0CINS_CNT0				0x10
#define	GPTU_T01IRS_T0CINS_CNT1				0x20
#define	GPTU_T01IRS_T0CINS_CONCAT			0x30
#define	GPTU_T01IRS_T0DINS					GENMASK(7, 6)						 // T0D Input Selection
#define	GPTU_T01IRS_T0DINS_SHIFT			6
#define	GPTU_T01IRS_T0DINS_BYPASS			0x0
#define	GPTU_T01IRS_T0DINS_CNT0				0x40
#define	GPTU_T01IRS_T0DINS_CNT1				0x80
#define	GPTU_T01IRS_T0DINS_CONCAT			0xC0
#define	GPTU_T01IRS_T1AINS					GENMASK(9, 8)						 // T1A Input Selection
#define	GPTU_T01IRS_T1AINS_SHIFT			8
#define	GPTU_T01IRS_T1AINS_BYPASS			0x0
#define	GPTU_T01IRS_T1AINS_CNT0				0x100
#define	GPTU_T01IRS_T1AINS_CNT1				0x200
#define	GPTU_T01IRS_T1AINS_CONCAT			0x300
#define	GPTU_T01IRS_T1BINS					GENMASK(11, 10)						 // T1B Input Selection
#define	GPTU_T01IRS_T1BINS_SHIFT			10
#define	GPTU_T01IRS_T1BINS_BYPASS			0x0
#define	GPTU_T01IRS_T1BINS_CNT0				0x400
#define	GPTU_T01IRS_T1BINS_CNT1				0x800
#define	GPTU_T01IRS_T1BINS_CONCAT			0xC00
#define	GPTU_T01IRS_T1CINS					GENMASK(13, 12)						 // T1C Input Selection
#define	GPTU_T01IRS_T1CINS_SHIFT			12
#define	GPTU_T01IRS_T1CINS_BYPASS			0x0
#define	GPTU_T01IRS_T1CINS_CNT0				0x1000
#define	GPTU_T01IRS_T1CINS_CNT1				0x2000
#define	GPTU_T01IRS_T1CINS_CONCAT			0x3000
#define	GPTU_T01IRS_T1DINS					GENMASK(15, 14)						 // T1D Input Selection
#define	GPTU_T01IRS_T1DINS_SHIFT			14
#define	GPTU_T01IRS_T1DINS_BYPASS			0x0
#define	GPTU_T01IRS_T1DINS_CNT0				0x4000
#define	GPTU_T01IRS_T1DINS_CNT1				0x8000
#define	GPTU_T01IRS_T1DINS_CONCAT			0xC000
#define	GPTU_T01IRS_T0AREL					BIT(16)								 // T0A Reload Source Selection
#define	GPTU_T01IRS_T0BREL					BIT(17)								 // T0B Reload Source Selection
#define	GPTU_T01IRS_T0CREL					BIT(18)								 // T0C Reload Source Selection
#define	GPTU_T01IRS_T0DREL					BIT(19)								 // T0D Reload Source Selection
#define	GPTU_T01IRS_T1AREL					BIT(20)								 // T1A Reload Source Selection
#define	GPTU_T01IRS_T1BREL					BIT(21)								 // T1B Reload Source Selection
#define	GPTU_T01IRS_T1CREL					BIT(22)								 // T1C Reload Source Selection
#define	GPTU_T01IRS_T1DREL					BIT(23)								 // T1D Reload Source Selection
#define	GPTU_T01IRS_T0INC					BIT(24)								 // T0 Carry Input Selection
#define	GPTU_T01IRS_T1INC					BIT(25)								 // T1 Carry Input Selection
#define	GPTU_T01IRS_T01IN0					GENMASK(29, 28)						 // T0 and T1 Global Input CNT0 Selection
#define	GPTU_T01IRS_T01IN0_SHIFT			28
#define	GPTU_T01IRS_T01IN0_OUV_T2A			0x0
#define	GPTU_T01IRS_T01IN0_POS_IN0			0x10000000
#define	GPTU_T01IRS_T01IN0_NEG_IN0			0x20000000
#define	GPTU_T01IRS_T01IN0_BOTH_IN0			0x30000000
#define	GPTU_T01IRS_T01IN1					GENMASK(31, 30)						 // T0 and T1 Global Input CNT1 Selection
#define	GPTU_T01IRS_T01IN1_SHIFT			30
#define	GPTU_T01IRS_T01IN1_OUV_T2B			0x0
#define	GPTU_T01IRS_T01IN1_POS_IN1			0x40000000
#define	GPTU_T01IRS_T01IN1_NEG_IN1			0x80000000
#define	GPTU_T01IRS_T01IN1_BOTH_IN1			0xC0000000

#define	GPTU_T01OTS(base)					MMIO32((base) + 0x14)
#define	GPTU_T01OTS_SOUT00					GENMASK(1, 0)						 // T0 Output 0 Source Selection
#define	GPTU_T01OTS_SOUT00_SHIFT			0
#define	GPTU_T01OTS_SOUT00_A				0x0
#define	GPTU_T01OTS_SOUT00_B				0x1
#define	GPTU_T01OTS_SOUT00_C				0x2
#define	GPTU_T01OTS_SOUT00_D				0x3
#define	GPTU_T01OTS_SOUT01					GENMASK(3, 2)						 // T0 Output 1 Source Selection
#define	GPTU_T01OTS_SOUT01_SHIFT			2
#define	GPTU_T01OTS_SOUT01_A				0x0
#define	GPTU_T01OTS_SOUT01_B				0x4
#define	GPTU_T01OTS_SOUT01_C				0x8
#define	GPTU_T01OTS_SOUT01_D				0xC
#define	GPTU_T01OTS_STRG00					GENMASK(5, 4)						 // T0 Trigger Output 0 Source Selection
#define	GPTU_T01OTS_STRG00_SHIFT			4
#define	GPTU_T01OTS_STRG00_A				0x0
#define	GPTU_T01OTS_STRG00_B				0x10
#define	GPTU_T01OTS_STRG00_C				0x20
#define	GPTU_T01OTS_STRG00_D				0x30
#define	GPTU_T01OTS_STRG01					GENMASK(7, 6)						 // T0 Trigger Output 1 Source Selection
#define	GPTU_T01OTS_STRG01_SHIFT			6
#define	GPTU_T01OTS_STRG01_A				0x0
#define	GPTU_T01OTS_STRG01_B				0x40
#define	GPTU_T01OTS_STRG01_C				0x80
#define	GPTU_T01OTS_STRG01_D				0xC0
#define	GPTU_T01OTS_SSR00					GENMASK(9, 8)						 // T0 Service Request 0 Source Selection
#define	GPTU_T01OTS_SSR00_SHIFT				8
#define	GPTU_T01OTS_SSR00_A					0x0
#define	GPTU_T01OTS_SSR00_B					0x100
#define	GPTU_T01OTS_SSR00_C					0x200
#define	GPTU_T01OTS_SSR00_D					0x300
#define	GPTU_T01OTS_SSR01					GENMASK(11, 10)						 // T0 Service Request 1 Source Selection
#define	GPTU_T01OTS_SSR01_SHIFT				10
#define	GPTU_T01OTS_SSR01_A					0x0
#define	GPTU_T01OTS_SSR01_B					0x400
#define	GPTU_T01OTS_SSR01_C					0x800
#define	GPTU_T01OTS_SSR01_D					0xC00
#define	GPTU_T01OTS_SOUT10					GENMASK(17, 16)						 // T1 Output 0 Source Selection
#define	GPTU_T01OTS_SOUT10_SHIFT			16
#define	GPTU_T01OTS_SOUT10_A				0x0
#define	GPTU_T01OTS_SOUT10_B				0x10000
#define	GPTU_T01OTS_SOUT10_C				0x20000
#define	GPTU_T01OTS_SOUT10_D				0x30000
#define	GPTU_T01OTS_SOUT11					GENMASK(19, 18)						 // T1 Output 1 Source Selection
#define	GPTU_T01OTS_SOUT11_SHIFT			18
#define	GPTU_T01OTS_SOUT11_A				0x0
#define	GPTU_T01OTS_SOUT11_B				0x40000
#define	GPTU_T01OTS_SOUT11_C				0x80000
#define	GPTU_T01OTS_SOUT11_D				0xC0000
#define	GPTU_T01OTS_STRG10					GENMASK(21, 20)						 // T1 Trigger Output 0 Source Selection
#define	GPTU_T01OTS_STRG10_SHIFT			20
#define	GPTU_T01OTS_STRG10_A				0x0
#define	GPTU_T01OTS_STRG10_B				0x100000
#define	GPTU_T01OTS_STRG10_C				0x200000
#define	GPTU_T01OTS_STRG10_D				0x300000
#define	GPTU_T01OTS_STRG11					GENMASK(23, 22)						 // T1 Trigger Output 1 Source Selection
#define	GPTU_T01OTS_STRG11_SHIFT			22
#define	GPTU_T01OTS_STRG11_A				0x0
#define	GPTU_T01OTS_STRG11_B				0x400000
#define	GPTU_T01OTS_STRG11_C				0x800000
#define	GPTU_T01OTS_STRG11_D				0xC00000
#define	GPTU_T01OTS_SSR10					GENMASK(25, 24)						 // T1 Service Request 0 Source Selection
#define	GPTU_T01OTS_SSR10_SHIFT				24
#define	GPTU_T01OTS_SSR10_A					0x0
#define	GPTU_T01OTS_SSR10_B					0x1000000
#define	GPTU_T01OTS_SSR10_C					0x2000000
#define	GPTU_T01OTS_SSR10_D					0x3000000
#define	GPTU_T01OTS_SSR11					GENMASK(27, 26)						 // T1 Service Request 1 Source Selection.
#define	GPTU_T01OTS_SSR11_SHIFT				26
#define	GPTU_T01OTS_SSR11_A					0x0
#define	GPTU_T01OTS_SSR11_B					0x4000000
#define	GPTU_T01OTS_SSR11_C					0x8000000
#define	GPTU_T01OTS_SSR11_D					0xC000000

#define	GPTU_T2CON(base)					MMIO32((base) + 0x18)
#define	GPTU_T2CON_T2ACSRC					GENMASK(1, 0)						 // Timer T2A Count Input Source Control
#define	GPTU_T2CON_T2ACSRC_SHIFT			0
#define	GPTU_T2CON_T2ACSRC_BYPASS			0x0
#define	GPTU_T2CON_T2ACSRC_EXT_COUNT		0x1
#define	GPTU_T2CON_T2ACSRC_QUADRATURE		0x2
#define	GPTU_T2CON_T2ACDIR					GENMASK(3, 2)						 // Timer T2A Direction Control
#define	GPTU_T2CON_T2ACDIR_SHIFT			2
#define	GPTU_T2CON_T2ACDIR_COUNT_UP			0x0
#define	GPTU_T2CON_T2ACDIR_COUNT_DOWN		0x4
#define	GPTU_T2CON_T2ACDIR_EXT_CONT_UP		0x8
#define	GPTU_T2CON_T2ACDIR_EXT_COUNT_DOWN	0xC
#define	GPTU_T2CON_T2ACCLR					GENMASK(5, 4)						 // Timer T2A Clear Control
#define	GPTU_T2CON_T2ACCLR_SHIFT			4
#define	GPTU_T2CON_T2ACCLR_EXT				0x0
#define	GPTU_T2CON_T2ACCLR_CP0_T2			0x10
#define	GPTU_T2CON_T2ACCLR_CP1_T2			0x20
#define	GPTU_T2CON_T2ACOV					GENMASK(7, 6)						 // Timer T2A Overflow/Underflow Generation Control
#define	GPTU_T2CON_T2ACOV_SHIFT				6
#define	GPTU_T2CON_T2ACOV_MODE0				0x0
#define	GPTU_T2CON_T2ACOV_MODE1				0x40
#define	GPTU_T2CON_T2ACOV_MODE2				0x80
#define	GPTU_T2CON_T2ACOV_MODE3				0xC0
#define	GPTU_T2CON_T2ACOS					BIT(8)								 // Timer T2A One-Shot Control.
#define	GPTU_T2CON_T2ADIR					BIT(12)								 // Timer T2A Direction Status Bit.
#define	GPTU_T2CON_T2ADIR_COUNT_UP			0x0
#define	GPTU_T2CON_T2ADIR_COUNT_DOWN		0x1000
#define	GPTU_T2CON_T2SPLIT					BIT(15)								 // Timer T2 Split Control.
#define	GPTU_T2CON_T2BCSRC					GENMASK(17, 16)						 // Timer T2B Count Input Source Control.
#define	GPTU_T2CON_T2BCSRC_SHIFT			16
#define	GPTU_T2CON_T2BCSRC_BYPASS			0x0
#define	GPTU_T2CON_T2BCSRC_EXT_COUNT		0x10000
#define	GPTU_T2CON_T2BCSRC_QUADRATURE		0x20000
#define	GPTU_T2CON_T2BCDIR					GENMASK(19, 18)						 // Timer T2B Direction Control.
#define	GPTU_T2CON_T2BCDIR_SHIFT			18
#define	GPTU_T2CON_T2BCDIR_COUNT_UP			0x0
#define	GPTU_T2CON_T2BCDIR_COUNT_DOWN		0x40000
#define	GPTU_T2CON_T2BCDIR_EXT_CONT_UP		0x80000
#define	GPTU_T2CON_T2BCDIR_EXT_COUNT_DOWN	0xC0000
#define	GPTU_T2CON_T2BCCLR					GENMASK(21, 20)						 // Timer T2B Clear Control.
#define	GPTU_T2CON_T2BCCLR_SHIFT			20
#define	GPTU_T2CON_T2BCCLR_EXT				0x0
#define	GPTU_T2CON_T2BCCLR_CP0_T2			0x100000
#define	GPTU_T2CON_T2BCCLR_CP1_T2			0x200000
#define	GPTU_T2CON_T2BCOV					GENMASK(23, 22)						 // Timer T2B Overflow/Underflow Generation Control.
#define	GPTU_T2CON_T2BCOV_SHIFT				22
#define	GPTU_T2CON_T2BCOV_MODE0				0x0
#define	GPTU_T2CON_T2BCOV_MODE1				0x400000
#define	GPTU_T2CON_T2BCOV_MODE2				0x800000
#define	GPTU_T2CON_T2BCOV_MODE3				0xC00000
#define	GPTU_T2CON_T2BCOS					BIT(24)								 // Timer T2B One-Shot Control.
#define	GPTU_T2CON_T2BDIR					BIT(28)								 // Timer T2B Direction Status Bit.
#define	GPTU_T2CON_T2BDIR_COUNT_UP			0x0
#define	GPTU_T2CON_T2BDIR_COUNT_DOWN		0x10000000

#define	GPTU_T2RCCON(base)					MMIO32((base) + 0x1C)
#define	GPTU_T2RCCON_T2AMRC0				GENMASK(2, 0)						 // Timer T2A Reload/Capture 0 Mode Control
#define	GPTU_T2RCCON_T2AMRC0_SHIFT			0
#define	GPTU_T2RCCON_T2AMRC1				GENMASK(6, 4)						 // Timer T2A Reload/Capture 1 Mode Control
#define	GPTU_T2RCCON_T2AMRC1_SHIFT			4
#define	GPTU_T2RCCON_T2BMRC0				GENMASK(18, 16)						 // Timer T2B Reload/Capture 0 Mode Control
#define	GPTU_T2RCCON_T2BMRC0_SHIFT			16
#define	GPTU_T2RCCON_T2BMRC1				GENMASK(22, 20)						 // Timer T2B Reload/Capture 1 Mode Control
#define	GPTU_T2RCCON_T2BMRC1_SHIFT			20

#define	GPTU_T2AIS(base)					MMIO32((base) + 0x20)
#define	GPTU_T2AIS_T2AICNT					GENMASK(2, 0)						 // Timer T2A External Count Input Selection
#define	GPTU_T2AIS_T2AICNT_SHIFT			0
#define	GPTU_T2AIS_T2AISTR					GENMASK(6, 4)						 // Timer T2A External Start Input Selection
#define	GPTU_T2AIS_T2AISTR_SHIFT			4
#define	GPTU_T2AIS_T2AISTP					GENMASK(10, 8)						 // Timer T2A External Stop Input Selection
#define	GPTU_T2AIS_T2AISTP_SHIFT			8
#define	GPTU_T2AIS_T2AIUD					GENMASK(14, 12)						 // Timer T2A External Up/Down Input Selection
#define	GPTU_T2AIS_T2AIUD_SHIFT				12
#define	GPTU_T2AIS_T2AICLR					GENMASK(18, 16)						 // Timer T2A External Clear Input Selection
#define	GPTU_T2AIS_T2AICLR_SHIFT			16
#define	GPTU_T2AIS_T2AIRC0					GENMASK(22, 20)						 // Timer T2A External Reload/Capture 0 Input Selection
#define	GPTU_T2AIS_T2AIRC0_SHIFT			20
#define	GPTU_T2AIS_T2AIRC1					GENMASK(26, 24)						 // Timer T2A External Reload/Capture 1 Input Selection
#define	GPTU_T2AIS_T2AIRC1_SHIFT			24

#define	GPTU_T2BIS(base)					MMIO32((base) + 0x24)
#define	GPTU_T2BIS_T2BICNT					GENMASK(2, 0)						 // Timer T2B External Count Input Selection
#define	GPTU_T2BIS_T2BICNT_SHIFT			0
#define	GPTU_T2BIS_T2BISTR					GENMASK(6, 4)						 // Timer T2B External Start Input Selection
#define	GPTU_T2BIS_T2BISTR_SHIFT			4
#define	GPTU_T2BIS_T2BISTP					GENMASK(10, 8)						 // Timer T2B External Stop Input Selection
#define	GPTU_T2BIS_T2BISTP_SHIFT			8
#define	GPTU_T2BIS_T2BIUD					GENMASK(14, 12)						 // Timer T2B External Up/Down Input Selection
#define	GPTU_T2BIS_T2BIUD_SHIFT				12
#define	GPTU_T2BIS_T2BICLR					GENMASK(18, 16)						 // Timer T2B External Clear Input Selection
#define	GPTU_T2BIS_T2BICLR_SHIFT			16
#define	GPTU_T2BIS_T2BIRC0					GENMASK(22, 20)						 // Timer T2B External Reload/Capture 0 Input Selection
#define	GPTU_T2BIS_T2BIRC0_SHIFT			20
#define	GPTU_T2BIS_T2BIRC1					GENMASK(26, 24)						 // Timer T2B External Reload/Capture 1 Input Selection
#define	GPTU_T2BIS_T2BIRC1_SHIFT			24

#define	GPTU_T2ES(base)						MMIO32((base) + 0x28)
#define	GPTU_T2ES_T2AECNT					GENMASK(1, 0)						 // Timer T2A External Count Input Active Edge Selection
#define	GPTU_T2ES_T2AECNT_SHIFT				0
#define	GPTU_T2ES_T2AESTR					GENMASK(3, 2)						 // Timer T2A External Start Input Active Edge Selection
#define	GPTU_T2ES_T2AESTR_SHIFT				2
#define	GPTU_T2ES_T2AESTP					GENMASK(5, 4)						 // Timer T2A External Stop Input Active Edge Selection
#define	GPTU_T2ES_T2AESTP_SHIFT				4
#define	GPTU_T2ES_T2AEUD					GENMASK(7, 6)						 // Timer T2A External Up/Down Input Active Edge Selection
#define	GPTU_T2ES_T2AEUD_SHIFT				6
#define	GPTU_T2ES_T2AECLR					GENMASK(9, 8)						 // Timer T2A External Clear Input Active Edge Selection
#define	GPTU_T2ES_T2AECLR_SHIFT				8
#define	GPTU_T2ES_T2AERC0					GENMASK(11, 10)						 // Timer T2A External Reload/Capture 0 Input Active Edge Selection
#define	GPTU_T2ES_T2AERC0_SHIFT				10
#define	GPTU_T2ES_T2AERC1					GENMASK(13, 12)						 // Timer T2A External Reload/Capture 1 Input Active Edge Selection
#define	GPTU_T2ES_T2AERC1_SHIFT				12
#define	GPTU_T2ES_T2BECNT					GENMASK(17, 16)						 // Timer T2B External Count Input Active Edge Selection
#define	GPTU_T2ES_T2BECNT_SHIFT				16
#define	GPTU_T2ES_T2BESTR					GENMASK(19, 18)						 // Timer T2B External Start Input Active Edge Selection
#define	GPTU_T2ES_T2BESTR_SHIFT				18
#define	GPTU_T2ES_T2BESTP					GENMASK(21, 20)						 // Timer T2B External Stop Input Active Edge Selection
#define	GPTU_T2ES_T2BESTP_SHIFT				20
#define	GPTU_T2ES_T2BEUD					GENMASK(23, 22)						 // Timer T2B External Up/Down Input Active Edge Selection
#define	GPTU_T2ES_T2BEUD_SHIFT				22
#define	GPTU_T2ES_T2BECLR					GENMASK(25, 24)						 // Timer T2B External Clear Input Active Edge Selection
#define	GPTU_T2ES_T2BECLR_SHIFT				24
#define	GPTU_T2ES_T2BERC0					GENMASK(27, 26)						 // Timer T2B External Reload/Capture 0 Input Active Edge Selection
#define	GPTU_T2ES_T2BERC0_SHIFT				26
#define	GPTU_T2ES_T2BERC1					GENMASK(29, 28)						 // Timer T2B External Reload/Capture 1 Input Active Edge Selection
#define	GPTU_T2ES_T2BERC1_SHIFT				28

#define	GPTU_OSEL(base)						MMIO32((base) + 0x2C)
#define	GPTU_OSEL_SO0						GENMASK(2, 0)						 // GPTU Output 0 Source Selection
#define	GPTU_OSEL_SO0_SHIFT					0
#define	GPTU_OSEL_SO0_OUT00					0x0
#define	GPTU_OSEL_SO0_OUT01					0x1
#define	GPTU_OSEL_SO0_OUT10					0x2
#define	GPTU_OSEL_SO0_OUT11					0x3
#define	GPTU_OSEL_SO0_OUV_T2A				0x4
#define	GPTU_OSEL_SO0_OUV_T2B				0x5
#define	GPTU_OSEL_SO0_UNK0					0x6
#define	GPTU_OSEL_SO0_UNK1					0x7
#define	GPTU_OSEL_SO1						GENMASK(6, 4)						 // GPTU Output 1 Source Selection
#define	GPTU_OSEL_SO1_SHIFT					4
#define	GPTU_OSEL_SO1_OUT00					0x0
#define	GPTU_OSEL_SO1_OUT01					0x10
#define	GPTU_OSEL_SO1_OUT10					0x20
#define	GPTU_OSEL_SO1_OUT11					0x30
#define	GPTU_OSEL_SO1_OUV_T2A				0x40
#define	GPTU_OSEL_SO1_OUV_T2B				0x50
#define	GPTU_OSEL_SO1_UNK0					0x60
#define	GPTU_OSEL_SO1_UNK1					0x70
#define	GPTU_OSEL_SO2						GENMASK(10, 8)						 // GPTU Output 2 Source Selection
#define	GPTU_OSEL_SO2_SHIFT					8
#define	GPTU_OSEL_SO2_OUT00					0x0
#define	GPTU_OSEL_SO2_OUT01					0x100
#define	GPTU_OSEL_SO2_OUT10					0x200
#define	GPTU_OSEL_SO2_OUT11					0x300
#define	GPTU_OSEL_SO2_OUV_T2A				0x400
#define	GPTU_OSEL_SO2_OUV_T2B				0x500
#define	GPTU_OSEL_SO2_UNK0					0x600
#define	GPTU_OSEL_SO2_UNK1					0x700
#define	GPTU_OSEL_SO3						GENMASK(14, 12)						 // GPTU Output 3 Source Selection
#define	GPTU_OSEL_SO3_SHIFT					12
#define	GPTU_OSEL_SO3_OUT00					0x0
#define	GPTU_OSEL_SO3_OUT01					0x1000
#define	GPTU_OSEL_SO3_OUT10					0x2000
#define	GPTU_OSEL_SO3_OUT11					0x3000
#define	GPTU_OSEL_SO3_OUV_T2A				0x4000
#define	GPTU_OSEL_SO3_OUV_T2B				0x5000
#define	GPTU_OSEL_SO3_UNK0					0x6000
#define	GPTU_OSEL_SO3_UNK1					0x7000
#define	GPTU_OSEL_SO4						GENMASK(18, 16)						 // GPTU Output 4 Source Selection
#define	GPTU_OSEL_SO4_SHIFT					16
#define	GPTU_OSEL_SO4_OUT00					0x0
#define	GPTU_OSEL_SO4_OUT01					0x10000
#define	GPTU_OSEL_SO4_OUT10					0x20000
#define	GPTU_OSEL_SO4_OUT11					0x30000
#define	GPTU_OSEL_SO4_OUV_T2A				0x40000
#define	GPTU_OSEL_SO4_OUV_T2B				0x50000
#define	GPTU_OSEL_SO4_UNK0					0x60000
#define	GPTU_OSEL_SO4_UNK1					0x70000
#define	GPTU_OSEL_SO5						GENMASK(22, 20)						 // GPTU Output 5 Source Selection
#define	GPTU_OSEL_SO5_SHIFT					20
#define	GPTU_OSEL_SO5_OUT00					0x0
#define	GPTU_OSEL_SO5_OUT01					0x100000
#define	GPTU_OSEL_SO5_OUT10					0x200000
#define	GPTU_OSEL_SO5_OUT11					0x300000
#define	GPTU_OSEL_SO5_OUV_T2A				0x400000
#define	GPTU_OSEL_SO5_OUV_T2B				0x500000
#define	GPTU_OSEL_SO5_UNK0					0x600000
#define	GPTU_OSEL_SO5_UNK1					0x700000
#define	GPTU_OSEL_SO6						GENMASK(26, 24)						 // GPTU Output 6 Source Selection
#define	GPTU_OSEL_SO6_SHIFT					24
#define	GPTU_OSEL_SO6_OUT00					0x0
#define	GPTU_OSEL_SO6_OUT01					0x1000000
#define	GPTU_OSEL_SO6_OUT10					0x2000000
#define	GPTU_OSEL_SO6_OUT11					0x3000000
#define	GPTU_OSEL_SO6_OUV_T2A				0x4000000
#define	GPTU_OSEL_SO6_OUV_T2B				0x5000000
#define	GPTU_OSEL_SO6_UNK0					0x6000000
#define	GPTU_OSEL_SO6_UNK1					0x7000000
#define	GPTU_OSEL_SO7						GENMASK(30, 28)						 // GPTU Output 7 Source Selection
#define	GPTU_OSEL_SO7_SHIFT					28
#define	GPTU_OSEL_SO7_OUT00					0x0
#define	GPTU_OSEL_SO7_OUT01					0x10000000
#define	GPTU_OSEL_SO7_OUT10					0x20000000
#define	GPTU_OSEL_SO7_OUT11					0x30000000
#define	GPTU_OSEL_SO7_OUV_T2A				0x40000000
#define	GPTU_OSEL_SO7_OUV_T2B				0x50000000
#define	GPTU_OSEL_SO7_UNK0					0x60000000
#define	GPTU_OSEL_SO7_UNK1					0x70000000

#define	GPTU_OUT(base)						MMIO32((base) + 0x30)
#define	GPTU_OUT_OUT0						BIT(0)								 // GPTU Output State Bit 0
#define	GPTU_OUT_OUT1						BIT(1)								 // GPTU Output State Bit 1
#define	GPTU_OUT_OUT2						BIT(2)								 // GPTU Output State Bit 2
#define	GPTU_OUT_OUT3						BIT(3)								 // GPTU Output State Bit 3
#define	GPTU_OUT_OUT4						BIT(4)								 // GPTU Output State Bit 4
#define	GPTU_OUT_OUT5						BIT(5)								 // GPTU Output State Bit 5
#define	GPTU_OUT_OUT6						BIT(6)								 // GPTU Output State Bit 6
#define	GPTU_OUT_OUT7						BIT(7)								 // GPTU Output State Bit 7
#define	GPTU_OUT_CLRO0						BIT(8)								 // GPTU Output 0 Clear Bit
#define	GPTU_OUT_CLRO1						BIT(9)								 // GPTU Output 1 Clear Bit
#define	GPTU_OUT_CLRO2						BIT(10)								 // GPTU Output 2 Clear Bit
#define	GPTU_OUT_CLRO3						BIT(11)								 // GPTU Output 3 Clear Bit
#define	GPTU_OUT_CLRO4						BIT(12)								 // GPTU Output 4 Clear Bit
#define	GPTU_OUT_CLRO5						BIT(13)								 // GPTU Output 5 Clear Bit
#define	GPTU_OUT_CLRO6						BIT(14)								 // GPTU Output 6 Clear Bit
#define	GPTU_OUT_CLRO7						BIT(15)								 // GPTU Output 7 Clear Bit
#define	GPTU_OUT_SETO0						BIT(16)								 // GPTU Output 0 Set Bit
#define	GPTU_OUT_SETO1						BIT(17)								 // GPTU Output 1 Set Bit
#define	GPTU_OUT_SETO2						BIT(18)								 // GPTU Output 2 Set Bit
#define	GPTU_OUT_SETO3						BIT(19)								 // GPTU Output 3 Set Bit
#define	GPTU_OUT_SETO4						BIT(20)								 // GPTU Output 4 Set Bit
#define	GPTU_OUT_SETO5						BIT(21)								 // GPTU Output 5 Set Bit
#define	GPTU_OUT_SETO6						BIT(22)								 // GPTU Output 6 Set Bit
#define	GPTU_OUT_SETO7						BIT(23)								 // GPTU Output 7 Set Bit

/* T0 Count register (32 bit) */
#define	GPTU_T0DCBA(base)					MMIO32((base) + 0x34)
#define	GPTU_T0DCBA_T0A						GENMASK(7, 0)
#define	GPTU_T0DCBA_T0A_SHIFT				0
#define	GPTU_T0DCBA_T0B						GENMASK(15, 8)
#define	GPTU_T0DCBA_T0B_SHIFT				8
#define	GPTU_T0DCBA_T0C						GENMASK(23, 16)
#define	GPTU_T0DCBA_T0C_SHIFT				16
#define	GPTU_T0DCBA_T0D						GENMASK(31, 24)
#define	GPTU_T0DCBA_T0D_SHIFT				24

/* T0 Count register (24 bit) */
#define	GPTU_T0CBA(base)					MMIO32((base) + 0x38)
#define	GPTU_T0CBA_T0A						GENMASK(7, 0)
#define	GPTU_T0CBA_T0A_SHIFT				0
#define	GPTU_T0CBA_T0B						GENMASK(15, 8)
#define	GPTU_T0CBA_T0B_SHIFT				8
#define	GPTU_T0CBA_T0C						GENMASK(23, 16)
#define	GPTU_T0CBA_T0C_SHIFT				16

/* T0 Reload register (32 bit) */
#define	GPTU_T0RDCBA(base)					MMIO32((base) + 0x3C)
#define	GPTU_T0RDCBA_T0RA					GENMASK(7, 0)
#define	GPTU_T0RDCBA_T0RA_SHIFT				0
#define	GPTU_T0RDCBA_T0RB					GENMASK(15, 8)
#define	GPTU_T0RDCBA_T0RB_SHIFT				8
#define	GPTU_T0RDCBA_T0RC					GENMASK(23, 16)
#define	GPTU_T0RDCBA_T0RC_SHIFT				16
#define	GPTU_T0RDCBA_T0RD					GENMASK(31, 24)
#define	GPTU_T0RDCBA_T0RD_SHIFT				24

/* T0 Reload register (24 bit) */
#define	GPTU_T0RCBA(base)					MMIO32((base) + 0x40)
#define	GPTU_T0RCBA_T0RA					GENMASK(7, 0)
#define	GPTU_T0RCBA_T0RA_SHIFT				0
#define	GPTU_T0RCBA_T0RB					GENMASK(15, 8)
#define	GPTU_T0RCBA_T0RB_SHIFT				8
#define	GPTU_T0RCBA_T0RC					GENMASK(23, 16)
#define	GPTU_T0RCBA_T0RC_SHIFT				16

/* T1 Count register (32 bit) */
#define	GPTU_T1DCBA(base)					MMIO32((base) + 0x44)
#define	GPTU_T1DCBA_T1A						GENMASK(7, 0)
#define	GPTU_T1DCBA_T1A_SHIFT				0
#define	GPTU_T1DCBA_T1B						GENMASK(15, 8)
#define	GPTU_T1DCBA_T1B_SHIFT				8
#define	GPTU_T1DCBA_T1C						GENMASK(23, 16)
#define	GPTU_T1DCBA_T1C_SHIFT				16
#define	GPTU_T1DCBA_T1D						GENMASK(31, 24)
#define	GPTU_T1DCBA_T1D_SHIFT				24

/* T1 Count register (24 bit) */
#define	GPTU_T1CBA(base)					MMIO32((base) + 0x48)
#define	GPTU_T1CBA_T1A						GENMASK(7, 0)
#define	GPTU_T1CBA_T1A_SHIFT				0
#define	GPTU_T1CBA_T1B						GENMASK(15, 8)
#define	GPTU_T1CBA_T1B_SHIFT				8
#define	GPTU_T1CBA_T1C						GENMASK(23, 16)
#define	GPTU_T1CBA_T1C_SHIFT				16

/* T1 Reload register (32 bit) */
#define	GPTU_T1RDCBA(base)					MMIO32((base) + 0x4C)
#define	GPTU_T1RDCBA_T1RA					GENMASK(7, 0)
#define	GPTU_T1RDCBA_T1RA_SHIFT				0
#define	GPTU_T1RDCBA_T1RB					GENMASK(15, 8)
#define	GPTU_T1RDCBA_T1RB_SHIFT				8
#define	GPTU_T1RDCBA_T1RC					GENMASK(23, 16)
#define	GPTU_T1RDCBA_T1RC_SHIFT				16
#define	GPTU_T1RDCBA_T1RD					GENMASK(31, 24)
#define	GPTU_T1RDCBA_T1RD_SHIFT				24

/* T1 Reload register (24 bit) */
#define	GPTU_T1RCBA(base)					MMIO32((base) + 0x50)
#define	GPTU_T1RCBA_T1RA					GENMASK(7, 0)
#define	GPTU_T1RCBA_T1RA_SHIFT				0
#define	GPTU_T1RCBA_T1RB					GENMASK(15, 8)
#define	GPTU_T1RCBA_T1RB_SHIFT				8
#define	GPTU_T1RCBA_T1RC					GENMASK(23, 16)
#define	GPTU_T1RCBA_T1RC_SHIFT				16

#define	GPTU_T2(base)						MMIO32((base) + 0x54)
#define	GPTU_T2_T2A							GENMASK(15, 0)						 // T2A Contents
#define	GPTU_T2_T2A_SHIFT					0
#define	GPTU_T2_T2B							GENMASK(31, 16)						 // T2B Contents
#define	GPTU_T2_T2B_SHIFT					16

#define	GPTU_T2RC0(base)					MMIO32((base) + 0x58)
#define	GPTU_T2RC0_T2ARC0					GENMASK(15, 0)						 // T2A Reload/Capture Value
#define	GPTU_T2RC0_T2ARC0_SHIFT				0
#define	GPTU_T2RC0_T2BRC0					GENMASK(31, 16)						 // T2B Reload/Capture Value
#define	GPTU_T2RC0_T2BRC0_SHIFT				16

#define	GPTU_T2RC1(base)					MMIO32((base) + 0x5C)
#define	GPTU_T2RC1_T2ARC1					GENMASK(15, 0)						 // T2A Reload/Capture Value
#define	GPTU_T2RC1_T2ARC1_SHIFT				0
#define	GPTU_T2RC1_T2BRC1					GENMASK(31, 16)						 // T2B Reload/Capture Value
#define	GPTU_T2RC1_T2BRC1_SHIFT				16

#define	GPTU_T012RUN(base)					MMIO32((base) + 0x60)
#define	GPTU_T012RUN_T0ARUN					BIT(0)								 // Timer T0A Run Control.
#define	GPTU_T012RUN_T0BRUN					BIT(1)								 // Timer T0B Run Control.
#define	GPTU_T012RUN_T0CRUN					BIT(2)								 // Timer T0C Run Control.
#define	GPTU_T012RUN_T0DRUN					BIT(3)								 // Timer T0D Run Control.
#define	GPTU_T012RUN_T1ARUN					BIT(4)								 // Timer T1A Run Control.
#define	GPTU_T012RUN_T1BRUN					BIT(5)								 // Timer T1B Run Control.
#define	GPTU_T012RUN_T1CRUN					BIT(6)								 // Timer T1C Run Control.
#define	GPTU_T012RUN_T1DRUN					BIT(7)								 // Timer T1D Run Control.
#define	GPTU_T012RUN_T2ARUN					BIT(8)								 // Timer T2A Run Status Bit.
#define	GPTU_T012RUN_T2ASETR				BIT(9)								 // Timer T2A Run Set Bit.
#define	GPTU_T012RUN_T2ACLRR				BIT(10)								 // Timer T2A Run Clear Bit.
#define	GPTU_T012RUN_T2BRUN					BIT(12)								 // Timer T2B Run Status Bit.
#define	GPTU_T012RUN_T2BSETR				BIT(13)								 // Timer T2B Run Set Bit.
#define	GPTU_T012RUN_T2BCLRR				BIT(14)								 // Timer T2B Run Clear Bit.

/* Service Request Source Selection Register */
#define	GPTU_SRSEL(base)					MMIO32((base) + 0xDC)
#define	GPTU_SRSEL_SSR7						GENMASK(3, 0)						 // GPTU IRQ 7 Source Selection
#define	GPTU_SRSEL_SSR7_SHIFT				0
#define	GPTU_SRSEL_SSR7_START_A				0x0
#define	GPTU_SRSEL_SSR7_STOP_A				0x1
#define	GPTU_SRSEL_SSR7_UPDOWN_A			0x2
#define	GPTU_SRSEL_SSR7_CLEAR_A				0x3
#define	GPTU_SRSEL_SSR7_RLCP0_A				0x4
#define	GPTU_SRSEL_SSR7_RLCP1_A				0x5
#define	GPTU_SRSEL_SSR7_OUV_T2A				0x6
#define	GPTU_SRSEL_SSR7_OUV_T2B				0x7
#define	GPTU_SRSEL_SSR7_START_B				0x8
#define	GPTU_SRSEL_SSR7_STOP_B				0x9
#define	GPTU_SRSEL_SSR7_RLCP0_B				0xA
#define	GPTU_SRSEL_SSR7_RLCP1_B				0xB
#define	GPTU_SRSEL_SSR7_SR00				0xC
#define	GPTU_SRSEL_SSR7_SR01				0xD
#define	GPTU_SRSEL_SSR7_SR10				0xE
#define	GPTU_SRSEL_SSR7_SR11				0xF
#define	GPTU_SRSEL_SSR6						GENMASK(7, 4)						 // GPTU IRQ 6 Source Selection
#define	GPTU_SRSEL_SSR6_SHIFT				4
#define	GPTU_SRSEL_SSR6_START_A				0x0
#define	GPTU_SRSEL_SSR6_STOP_A				0x10
#define	GPTU_SRSEL_SSR6_UPDOWN_A			0x20
#define	GPTU_SRSEL_SSR6_CLEAR_A				0x30
#define	GPTU_SRSEL_SSR6_RLCP0_A				0x40
#define	GPTU_SRSEL_SSR6_RLCP1_A				0x50
#define	GPTU_SRSEL_SSR6_OUV_T2A				0x60
#define	GPTU_SRSEL_SSR6_OUV_T2B				0x70
#define	GPTU_SRSEL_SSR6_START_B				0x80
#define	GPTU_SRSEL_SSR6_STOP_B				0x90
#define	GPTU_SRSEL_SSR6_RLCP0_B				0xA0
#define	GPTU_SRSEL_SSR6_RLCP1_B				0xB0
#define	GPTU_SRSEL_SSR6_SR00				0xC0
#define	GPTU_SRSEL_SSR6_SR01				0xD0
#define	GPTU_SRSEL_SSR6_SR10				0xE0
#define	GPTU_SRSEL_SSR6_SR11				0xF0
#define	GPTU_SRSEL_SSR5						GENMASK(11, 8)						 // GPTU IRQ 5 Source Selection
#define	GPTU_SRSEL_SSR5_SHIFT				8
#define	GPTU_SRSEL_SSR5_START_A				0x0
#define	GPTU_SRSEL_SSR5_STOP_A				0x100
#define	GPTU_SRSEL_SSR5_UPDOWN_A			0x200
#define	GPTU_SRSEL_SSR5_CLEAR_A				0x300
#define	GPTU_SRSEL_SSR5_RLCP0_A				0x400
#define	GPTU_SRSEL_SSR5_RLCP1_A				0x500
#define	GPTU_SRSEL_SSR5_OUV_T2A				0x600
#define	GPTU_SRSEL_SSR5_OUV_T2B				0x700
#define	GPTU_SRSEL_SSR5_START_B				0x800
#define	GPTU_SRSEL_SSR5_STOP_B				0x900
#define	GPTU_SRSEL_SSR5_RLCP0_B				0xA00
#define	GPTU_SRSEL_SSR5_RLCP1_B				0xB00
#define	GPTU_SRSEL_SSR5_SR00				0xC00
#define	GPTU_SRSEL_SSR5_SR01				0xD00
#define	GPTU_SRSEL_SSR5_SR10				0xE00
#define	GPTU_SRSEL_SSR5_SR11				0xF00
#define	GPTU_SRSEL_SSR4						GENMASK(15, 12)						 // GPTU IRQ 4 Source Selection
#define	GPTU_SRSEL_SSR4_SHIFT				12
#define	GPTU_SRSEL_SSR4_START_A				0x0
#define	GPTU_SRSEL_SSR4_STOP_A				0x1000
#define	GPTU_SRSEL_SSR4_UPDOWN_A			0x2000
#define	GPTU_SRSEL_SSR4_CLEAR_A				0x3000
#define	GPTU_SRSEL_SSR4_RLCP0_A				0x4000
#define	GPTU_SRSEL_SSR4_RLCP1_A				0x5000
#define	GPTU_SRSEL_SSR4_OUV_T2A				0x6000
#define	GPTU_SRSEL_SSR4_OUV_T2B				0x7000
#define	GPTU_SRSEL_SSR4_START_B				0x8000
#define	GPTU_SRSEL_SSR4_STOP_B				0x9000
#define	GPTU_SRSEL_SSR4_RLCP0_B				0xA000
#define	GPTU_SRSEL_SSR4_RLCP1_B				0xB000
#define	GPTU_SRSEL_SSR4_SR00				0xC000
#define	GPTU_SRSEL_SSR4_SR01				0xD000
#define	GPTU_SRSEL_SSR4_SR10				0xE000
#define	GPTU_SRSEL_SSR4_SR11				0xF000
#define	GPTU_SRSEL_SSR3						GENMASK(19, 16)						 // GPTU IRQ 3 Source Selection
#define	GPTU_SRSEL_SSR3_SHIFT				16
#define	GPTU_SRSEL_SSR3_START_A				0x0
#define	GPTU_SRSEL_SSR3_STOP_A				0x10000
#define	GPTU_SRSEL_SSR3_UPDOWN_A			0x20000
#define	GPTU_SRSEL_SSR3_CLEAR_A				0x30000
#define	GPTU_SRSEL_SSR3_RLCP0_A				0x40000
#define	GPTU_SRSEL_SSR3_RLCP1_A				0x50000
#define	GPTU_SRSEL_SSR3_OUV_T2A				0x60000
#define	GPTU_SRSEL_SSR3_OUV_T2B				0x70000
#define	GPTU_SRSEL_SSR3_START_B				0x80000
#define	GPTU_SRSEL_SSR3_STOP_B				0x90000
#define	GPTU_SRSEL_SSR3_RLCP0_B				0xA0000
#define	GPTU_SRSEL_SSR3_RLCP1_B				0xB0000
#define	GPTU_SRSEL_SSR3_SR00				0xC0000
#define	GPTU_SRSEL_SSR3_SR01				0xD0000
#define	GPTU_SRSEL_SSR3_SR10				0xE0000
#define	GPTU_SRSEL_SSR3_SR11				0xF0000
#define	GPTU_SRSEL_SSR2						GENMASK(23, 20)						 // GPTU IRQ 2 Source Selection
#define	GPTU_SRSEL_SSR2_SHIFT				20
#define	GPTU_SRSEL_SSR2_START_A				0x0
#define	GPTU_SRSEL_SSR2_STOP_A				0x100000
#define	GPTU_SRSEL_SSR2_UPDOWN_A			0x200000
#define	GPTU_SRSEL_SSR2_CLEAR_A				0x300000
#define	GPTU_SRSEL_SSR2_RLCP0_A				0x400000
#define	GPTU_SRSEL_SSR2_RLCP1_A				0x500000
#define	GPTU_SRSEL_SSR2_OUV_T2A				0x600000
#define	GPTU_SRSEL_SSR2_OUV_T2B				0x700000
#define	GPTU_SRSEL_SSR2_START_B				0x800000
#define	GPTU_SRSEL_SSR2_STOP_B				0x900000
#define	GPTU_SRSEL_SSR2_RLCP0_B				0xA00000
#define	GPTU_SRSEL_SSR2_RLCP1_B				0xB00000
#define	GPTU_SRSEL_SSR2_SR00				0xC00000
#define	GPTU_SRSEL_SSR2_SR01				0xD00000
#define	GPTU_SRSEL_SSR2_SR10				0xE00000
#define	GPTU_SRSEL_SSR2_SR11				0xF00000
#define	GPTU_SRSEL_SSR1						GENMASK(27, 24)						 // GPTU IRQ 1 Source Selection
#define	GPTU_SRSEL_SSR1_SHIFT				24
#define	GPTU_SRSEL_SSR1_START_A				0x0
#define	GPTU_SRSEL_SSR1_STOP_A				0x1000000
#define	GPTU_SRSEL_SSR1_UPDOWN_A			0x2000000
#define	GPTU_SRSEL_SSR1_CLEAR_A				0x3000000
#define	GPTU_SRSEL_SSR1_RLCP0_A				0x4000000
#define	GPTU_SRSEL_SSR1_RLCP1_A				0x5000000
#define	GPTU_SRSEL_SSR1_OUV_T2A				0x6000000
#define	GPTU_SRSEL_SSR1_OUV_T2B				0x7000000
#define	GPTU_SRSEL_SSR1_START_B				0x8000000
#define	GPTU_SRSEL_SSR1_STOP_B				0x9000000
#define	GPTU_SRSEL_SSR1_RLCP0_B				0xA000000
#define	GPTU_SRSEL_SSR1_RLCP1_B				0xB000000
#define	GPTU_SRSEL_SSR1_SR00				0xC000000
#define	GPTU_SRSEL_SSR1_SR01				0xD000000
#define	GPTU_SRSEL_SSR1_SR10				0xE000000
#define	GPTU_SRSEL_SSR1_SR11				0xF000000
#define	GPTU_SRSEL_SSR0						GENMASK(31, 28)						 // GPTU IRQ 0 Source Selection
#define	GPTU_SRSEL_SSR0_SHIFT				28
#define	GPTU_SRSEL_SSR0_START_A				0x0
#define	GPTU_SRSEL_SSR0_STOP_A				0x10000000
#define	GPTU_SRSEL_SSR0_UPDOWN_A			0x20000000
#define	GPTU_SRSEL_SSR0_CLEAR_A				0x30000000
#define	GPTU_SRSEL_SSR0_RLCP0_A				0x40000000
#define	GPTU_SRSEL_SSR0_RLCP1_A				0x50000000
#define	GPTU_SRSEL_SSR0_OUV_T2A				0x60000000
#define	GPTU_SRSEL_SSR0_OUV_T2B				0x70000000
#define	GPTU_SRSEL_SSR0_START_B				0x80000000
#define	GPTU_SRSEL_SSR0_STOP_B				0x90000000
#define	GPTU_SRSEL_SSR0_RLCP0_B				0xA0000000
#define	GPTU_SRSEL_SSR0_RLCP1_B				0xB0000000
#define	GPTU_SRSEL_SSR0_SR00				0xC0000000
#define	GPTU_SRSEL_SSR0_SR01				0xD0000000
#define	GPTU_SRSEL_SSR0_SR10				0xE0000000
#define	GPTU_SRSEL_SSR0_SR11				0xF0000000

/* Service Routing Control Register */
#define	GPTU_SRC(base, n)					MMIO32(base + 0xE0 + ((n) * 0x4))


// STM [MOD_NUM=0000, MOD_REV=11, MOD_32BIT=C0]
// System Timer with a 56-bit counter (see STM in TC1766 datasheet)
#define	STM_BASE			0xF4B00000
/* Clock Control Register */
#define	STM_CLC				MMIO32(STM_BASE + 0x00)
#define	STM_CLC_RMC2		GENMASK(23, 16)			 // Additional PLL-source divider; total divisor is RMC + RMC2
#define	STM_CLC_RMC2_SHIFT	16

/* Module Identifier Register */
#define	STM_ID				MMIO32(STM_BASE + 0x08)

#define	STM_TIM0			MMIO32(STM_BASE + 0x10)

#define	STM_TIM1			MMIO32(STM_BASE + 0x14)

#define	STM_TIM2			MMIO32(STM_BASE + 0x18)

#define	STM_TIM3			MMIO32(STM_BASE + 0x1C)

#define	STM_TIM4			MMIO32(STM_BASE + 0x20)

#define	STM_TIM5			MMIO32(STM_BASE + 0x24)

#define	STM_TIM6			MMIO32(STM_BASE + 0x28)

#define	STM_CAP				MMIO32(STM_BASE + 0x2C)


// ADC [MOD_NUM=F024, MOD_REV=21, MOD_32BIT=C0]
// Measurement Interface and Analog Control
#define	ADC_BASE						0xF4C00000
/* Clock Control Register */
#define	ADC_CLC							MMIO32(ADC_BASE + 0x00)

/* Module Identifier Register */
#define	ADC_ID							MMIO32(ADC_BASE + 0x08)

/* Analog Control Register */
#define	ADC_ANA_CTRL					MMIO32(ADC_BASE + 0x14)
#define	ADC_ANA_CTRL_RXREF_PU			BIT(0)									 // RX Local Reference Buffer Switch
#define	ADC_ANA_CTRL_BG_PWUP			BIT(1)									 // Band-Gap Power Control
#define	ADC_ANA_CTRL_PA_OFF1			BIT(2)									 // PAOUT1 Analog Offset Correction
#define	ADC_ANA_CTRL_PA_OFF1_NONE		0x0
#define	ADC_ANA_CTRL_PA_OFF1_MINUS_50MV	0x4
#define	ADC_ANA_CTRL_TX_DIS				BIT(4)									 // Disable Analog Part of Modulator Unit
#define	ADC_ANA_CTRL_TXREF_PU			BIT(8)									 // TX Local Reference Buffer Switch
#define	ADC_ANA_CTRL_PAOPM1				BIT(14)									 // PAOUT1 Output Buffer Operation Mode
#define	ADC_ANA_CTRL_PAOPM1_STANDARD	0x0
#define	ADC_ANA_CTRL_PAOPM1_ENHANCED	0x4000
#define	ADC_ANA_CTRL_PA_CAL1			GENMASK(21, 16)							 // PAOUT1 Digital Offset Correction
#define	ADC_ANA_CTRL_PA_CAL1_SHIFT		16
#define	ADC_ANA_CTRL_TREF				GENMASK(31, 28)							 // Common Mode Voltage for Baseband TX Path
#define	ADC_ANA_CTRL_TREF_SHIFT			28
#define	ADC_ANA_CTRL_TREF_0_955V		0x0
#define	ADC_ANA_CTRL_TREF_1_010V		0x10000000
#define	ADC_ANA_CTRL_TREF_1_065V		0x20000000
#define	ADC_ANA_CTRL_TREF_1_120V		0x30000000
#define	ADC_ANA_CTRL_TREF_1_175V		0x40000000
#define	ADC_ANA_CTRL_TREF_1_230V		0x50000000
#define	ADC_ANA_CTRL_TREF_1_285V		0x60000000
#define	ADC_ANA_CTRL_TREF_1_340V		0x70000000
#define	ADC_ANA_CTRL_TREF_0_900V		0xF0000000

/* Measurement Control Register */
#define	ADC_CTRL						MMIO32(ADC_BASE + 0x18)
#define	ADC_CTRL_MX						GENMASK(5, 0)							 // Measurement mode
#define	ADC_CTRL_MX_SHIFT				0
#define	ADC_CTRL_MX_OFF					0x0
#define	ADC_CTRL_MX_M0					0x1
#define	ADC_CTRL_MX_M1					0x2
#define	ADC_CTRL_MX_M2					0x3
#define	ADC_CTRL_MX_M7					0x8
#define	ADC_CTRL_MX_M8					0x9
#define	ADC_CTRL_MX_M9					0xA
#define	ADC_CTRL_MX_M10					0xB
#define	ADC_CTRL_MX_M0_M9_A				0xC
#define	ADC_CTRL_MX_M1_M9_A				0xD
#define	ADC_CTRL_MX_M2_M9_A				0xE
#define	ADC_CTRL_MX_M8_M7_A				0x13
#define	ADC_CTRL_MX_M1_M8_A				0x14
#define	ADC_CTRL_MX_M2_M7_A				0x15
#define	ADC_CTRL_MX_M0_M9_B				0x18
#define	ADC_CTRL_MX_M1_M9_B				0x19
#define	ADC_CTRL_MX_M2_M9_B				0x1A
#define	ADC_CTRL_MX_M1_M8_B				0x1D
#define	ADC_CTRL_MX_M8_M7_B				0x20
#define	ADC_CTRL_MX_M2_M7_B				0x21
#define	ADC_CTRL_INV					BIT(6)									 // Inversion of Pre-Amplifier Input
#define	ADC_CTRL_CSEL					BIT(11)									 // Fast Settling of Pre-Amplifier
#define	ADC_CTRL_TC						GENMASK(14, 12)							 // Current Source for Current Measurement Mode
#define	ADC_CTRL_TC_SHIFT				12
#define	ADC_CTRL_TC_OFF					0x0
#define	ADC_CTRL_TC_I_30				0x1000
#define	ADC_CTRL_TC_I_60				0x2000
#define	ADC_CTRL_TC_I_90				0x3000
#define	ADC_CTRL_TC_I_120				0x4000
#define	ADC_CTRL_TC_I_150				0x5000
#define	ADC_CTRL_TC_I_180				0x6000
#define	ADC_CTRL_TC_I_210				0x7000
#define	ADC_CTRL_FREQ					GENMASK(18, 16)							 // ADC Sampling Rate Control
#define	ADC_CTRL_FREQ_SHIFT				16
#define	ADC_CTRL_FREQ_SINGLE_SHOT		0x0
#define	ADC_CTRL_FREQ_DIV_640			0x10000
#define	ADC_CTRL_FREQ_DIV_320			0x20000
#define	ADC_CTRL_FREQ_DIV_160			0x30000
#define	ADC_CTRL_FREQ_DIV_80			0x40000
#define	ADC_CTRL_FREQ_DIV_40			0x50000
#define	ADC_CTRL_FREQ_DIV_20			0x60000
#define	ADC_CTRL_FREQ_DIV_15			0x70000
#define	ADC_CTRL_BUFSIZE				GENMASK(21, 19)							 // Size of Output Buffer
#define	ADC_CTRL_BUFSIZE_SHIFT			19
#define	ADC_CTRL_BUFSIZE_1				0x0
#define	ADC_CTRL_BUFSIZE_2				0x80000
#define	ADC_CTRL_BUFSIZE_3				0x100000
#define	ADC_CTRL_BUFSIZE_4				0x180000
#define	ADC_CTRL_BUFSIZE_5				0x200000
#define	ADC_CTRL_BUFSIZE_6				0x280000
#define	ADC_CTRL_BUFSIZE_7				0x300000
#define	ADC_CTRL_BUFSIZE_8				0x380000
#define	ADC_CTRL_MXREF					GENMASK(25, 22)							 // Reference Measurement Mode
#define	ADC_CTRL_MXREF_SHIFT			22
#define	ADC_CTRL_MXREF_OFF				0x0
#define	ADC_CTRL_MXREF_M0				0x400000
#define	ADC_CTRL_MXREF_M1				0x800000
#define	ADC_CTRL_MXREF_M2				0xC00000
#define	ADC_CTRL_MXREF_M7				0x2000000
#define	ADC_CTRL_MXREF_M8				0x2400000
#define	ADC_CTRL_MXREF_M9				0x2800000
#define	ADC_CTRL_MXREF_M10				0x2C00000
#define	ADC_CTRL_MXREF_M0_M9_A			0x3000000
#define	ADC_CTRL_MXREF_M1_M9_A			0x3400000
#define	ADC_CTRL_MXREF_M2_M9_A			0x3800000
#define	ADC_CTRL_ENSTOP					BIT(27)									 // Circular Output Buffer Disable
#define	ADC_CTRL_ENTRIG					BIT(28)									 // Triggered Mode Enable
#define	ADC_CTRL_ADCON					BIT(29)									 // ADC Power Save Control
#define	ADC_CTRL_START					BIT(31)									 // Start Conversion

/* Measurement Status Register */
#define	ADC_STAT						MMIO32(ADC_BASE + 0x1C)
#define	ADC_STAT_WPTR					GENMASK(2, 0)							 // Write Pointer – Index of latest valid MEAS_DATAx written
#define	ADC_STAT_WPTR_SHIFT				0
#define	ADC_STAT_BUSY					BIT(30)									 // ADC Busy Flag
#define	ADC_STAT_READY					BIT(31)									 // Data Ready Flag

/* Measurement Data Register */
#define	ADC_DATA(n)						MMIO32(ADC_BASE + 0x20 + ((n) * 0x4))

/* Measurement Peripheral Clock Control Register */
#define	ADC_CLK							MMIO32(ADC_BASE + 0x40)
#define	ADC_CLK_K						GENMASK(7, 0)							 // Numerator of Fractional Divider
#define	ADC_CLK_K_SHIFT					0
#define	ADC_CLK_L						GENMASK(15, 8)							 // Denominator of Fractional Divider
#define	ADC_CLK_L_SHIFT					8

/* Service Routing Control Register */
#define	ADC_SRC(n)						MMIO32(ADC_BASE + 0xF0 + ((n) * 0x4))


// KEYPAD [MOD_NUM=F046, MOD_REV=21, MOD_32BIT=C0]
// Keypad scanner module
#define	KEYPAD_BASE							0xF4D00000
/* Module Identifier Register */
#define	KEYPAD_ID							MMIO32(KEYPAD_BASE + 0x08)

/* Keypad Control Register */
#define	KEYPAD_CON							MMIO32(KEYPAD_BASE + 0x10)
#define	KEYPAD_CON_NEXT_REPEAT_DELAY		GENMASK(3, 0)								 // Delay between repeated key events in 10 ms units, encoded as N - 1
#define	KEYPAD_CON_NEXT_REPEAT_DELAY_SHIFT	0
#define	KEYPAD_CON_FIRST_REPEAT_DELAY		GENMASK(15, 8)								 // Delay before the first repeated key event in 10 ms units
#define	KEYPAD_CON_FIRST_REPEAT_DELAY_SHIFT	8

/* Captured Key Matrix State Register */
#define	KEYPAD_PORT(n)						MMIO32(KEYPAD_BASE + 0x18 + ((n) * 0x4))
#define	KEYPAD_PORT_STATE					GENMASK(31, 0)								 // Four output rows of eight active-low input states
#define	KEYPAD_PORT_STATE_SHIFT				0

/* Keypad Internal Status Register */
#define	KEYPAD_ISR							MMIO32(KEYPAD_BASE + 0x24)
#define	KEYPAD_ISR_FSM_STATE0				BIT(0)										 // Keypad state machine state bit 0
#define	KEYPAD_ISR_FSM_STATE1				BIT(1)										 // Keypad state machine state bit 1
#define	KEYPAD_ISR_INT0						BIT(2)										 // Internal interrupt condition 0
#define	KEYPAD_ISR_INT1						BIT(3)										 // Internal interrupt condition 1
#define	KEYPAD_ISR_INT2						BIT(4)										 // Internal interrupt condition 2
#define	KEYPAD_ISR_INT3						BIT(5)										 // Internal interrupt condition 3
#define	KEYPAD_ISR_KEY_PRESSED				BIT(6)										 // At least one key is pressed

/* Key press interrupt service request */
#define	KEYPAD_INT0_SRC						MMIO32(KEYPAD_BASE + 0xF0)

/* Key repeat interrupt service request */
#define	KEYPAD_INT1_SRC						MMIO32(KEYPAD_BASE + 0xF4)

/* Internal interrupt 2 service request */
#define	KEYPAD_INT2_SRC						MMIO32(KEYPAD_BASE + 0xF8)

/* Key release interrupt service request */
#define	KEYPAD_INT3_SRC						MMIO32(KEYPAD_BASE + 0xFC)


// DSP [MOD_NUM=F022, MOD_REV=31, MOD_32BIT=C0]
// Digital Signal Processor
#define	DSP_BASE					0xF6000000
#define	DSP_RAM_BASE				(DSP_BASE + 0x1000)
#define	DSP_RAM_SIZE				0x1800
#define	DSP_RAM(n)					MMIO32(DSP_RAM_BASE + ((n) * 0x4))

/* Clock Control Register */
#define	DSP_CLC						MMIO32(DSP_BASE + 0x00)

/* Module Identifier Register */
#define	DSP_ID						MMIO32(DSP_BASE + 0x08)

/* MCU Semaphore Set Register (write one to request, reads as zero) */
#define	DSP_SEM_SET					MMIO32(DSP_BASE + 0x10)
#define	DSP_SEM_SET_FLAGS			GENMASK(15, 0)						 // Semaphores requested by the MCU
#define	DSP_SEM_SET_FLAGS_SHIFT		0

/* MCU Semaphore Reset Register (write one to release, reads as zero) */
#define	DSP_SEM_CLEAR				MMIO32(DSP_BASE + 0x14)
#define	DSP_SEM_CLEAR_FLAGS			GENMASK(15, 0)						 // Semaphores released by the MCU
#define	DSP_SEM_CLEAR_FLAGS_SHIFT	0

/* MCU Semaphore Status Register (read-only) */
#define	DSP_SEM_STATUS				MMIO32(DSP_BASE + 0x18)
#define	DSP_SEM_STATUS_FLAGS		GENMASK(15, 0)						 // Zero for semaphores owned by the MCU, one for semaphores owned by the DSP or free
#define	DSP_SEM_STATUS_FLAGS_SHIFT	0

/* MCU Communication Flag Set Register (write one to set, reads as zero) */
#define	DSP_COM_SET					MMIO32(DSP_BASE + 0x1C)
#define	DSP_COM_SET_FLAGS			GENMASK(15, 0)						 // Communication flags to set; flag 0 handshakes boot commands on DSP interrupt 0
#define	DSP_COM_SET_FLAGS_SHIFT		0

/* MCU Communication Flag Reset Register (write one to clear, reads as zero) */
#define	DSP_COM_CLEAR				MMIO32(DSP_BASE + 0x20)
#define	DSP_COM_CLEAR_FLAGS			GENMASK(15, 0)						 // Communication flags to reset; DSP clears flag 0 after accepting a boot command
#define	DSP_COM_CLEAR_FLAGS_SHIFT	0

/* MCU Communication Flag Status Register (read-only) */
#define	DSP_COM_STATUS				MMIO32(DSP_BASE + 0x24)
#define	DSP_COM_STATUS_FLAGS		GENMASK(15, 0)						 // Shared MCU/DSP communication flag status
#define	DSP_COM_STATUS_FLAGS_SHIFT	0


// GPRSCU [MOD_NUM=F003, MOD_REV=22, MOD_32BIT=C0]
// GPRS Cipher Unit
#define	GPRSCU_BASE						0xF6200000
/* Clock Control Register */
#define	GPRSCU_CLC						MMIO32(GPRSCU_BASE + 0x00)

/* Module Identifier Register */
#define	GPRSCU_ID						MMIO32(GPRSCU_BASE + 0x08)

/* GPRS Control Register */
#define	GPRSCU_CON						MMIO32(GPRSCU_BASE + 0x10)
#define	GPRSCU_CON_INIT					BIT(0)										 // Start initialization
#define	GPRSCU_CON_DIRECTION			BIT(1)										 // Data direction
#define	GPRSCU_CON_DIRECTION_UPLINK		0x0
#define	GPRSCU_CON_DIRECTION_DOWNLINK	0x2
#define	GPRSCU_CON_CRC_CTRL				BIT(2)										 // CRC processing enable
#define	GPRSCU_CON_CRC_CTRL_OFF			0x0
#define	GPRSCU_CON_CRC_CTRL_ON			0x4
#define	GPRSCU_CON_CIPH_CTRL			BIT(3)										 // Cipher processing enable
#define	GPRSCU_CON_CIPH_CTRL_OFF		0x0
#define	GPRSCU_CON_CIPH_CTRL_ON			0x8
#define	GPRSCU_CON_GEA2					BIT(4)										 // Select GEA2 instead of GEA1
#define	GPRSCU_CON_SEGMENT_MODE			BIT(5)										 // Segment-list processing mode
#define	GPRSCU_CON_SEGMENT_START		BIT(6)										 // Start segment-list processing
#define	GPRSCU_CON_SEGMENT_RESET		BIT(9)										 // Reset segment-list processing state
#define	GPRSCU_CON_BUSY					BIT(16)										 // Initialization in progress
#define	GPRSCU_CON_GEA3					BIT(20)										 // Select GEA3 instead of GEA1/2

/* Input and Output FIFO Data Register */
#define	GPRSCU_DATA						MMIO32(GPRSCU_BASE + 0x14)
#define	GPRSCU_DATA_VALUE				GENMASK(31, 0)
#define	GPRSCU_DATA_VALUE_SHIFT			0

/* FIFO Status Register */
#define	GPRSCU_STAT						MMIO32(GPRSCU_BASE + 0x18)
#define	GPRSCU_STAT_OUTPUT_COUNT		GENMASK(5, 0)								 // Bytes available in the output FIFO
#define	GPRSCU_STAT_OUTPUT_COUNT_SHIFT	0
#define	GPRSCU_STAT_INPUT_FREE			GENMASK(13, 8)								 // Bytes free in the input FIFO
#define	GPRSCU_STAT_INPUT_FREE_SHIFT	8
#define	GPRSCU_STAT_OUTPUT_UNDERRUN		BIT(23)										 // Output FIFO was read while empty

/* Segment Descriptor Register */
#define	GPRSCU_SEGMENT					MMIO32(GPRSCU_BASE + 0x20)
#define	GPRSCU_SEGMENT_LENGTH			GENMASK(10, 0)								 // Segment length in bytes
#define	GPRSCU_SEGMENT_LENGTH_SHIFT		0
#define	GPRSCU_SEGMENT_CRC_CTRL			BIT(18)										 // Enable CRC processing for the segment
#define	GPRSCU_SEGMENT_CIPH_CTRL		BIT(19)										 // Enable cipher processing for the segment

/* Cipher Input Register */
#define	GPRSCU_INPUT(n)					MMIO32(GPRSCU_BASE + 0x24 + ((n) * 0x4))
#define	GPRSCU_INPUT_VALUE				GENMASK(31, 0)
#define	GPRSCU_INPUT_VALUE_SHIFT		0

/* Cipher Key Register */
#define	GPRSCU_KEY(n)					MMIO32(GPRSCU_BASE + 0x2C + ((n) * 0x4))
#define	GPRSCU_KEY_VALUE				GENMASK(31, 0)
#define	GPRSCU_KEY_VALUE_SHIFT			0

/* Frame Check Sequence Register */
#define	GPRSCU_FCS						MMIO32(GPRSCU_BASE + 0x3C)
#define	GPRSCU_FCS_VALUE				GENMASK(31, 0)
#define	GPRSCU_FCS_VALUE_SHIFT			0

/* CRC Polynomial Register */
#define	GPRSCU_POLYNOM					MMIO32(GPRSCU_BASE + 0x44)
#define	GPRSCU_POLYNOM_VALUE			GENMASK(31, 0)
#define	GPRSCU_POLYNOM_VALUE_SHIFT		0

/* Service Routing Control Register */
#define	GPRSCU_SRC(n)					MMIO32(GPRSCU_BASE + 0xF8 + ((n) * 0x4))


// AFC [MOD_NUM=F004, MOD_REV=11, MOD_32BIT=C0]
// Automatic Frequency Correction
#define	AFC_BASE				0xF6300000
/* Clock Control Register */
#define	AFC_CLC					MMIO32(AFC_BASE + 0x00)

/* Module Identifier Register */
#define	AFC_ID					MMIO32(AFC_BASE + 0x08)

/* AFC Reference Value Register */
#define	AFC_AFCVAL				MMIO32(AFC_BASE + 0x10)
#define	AFC_AFCVAL_AFC			GENMASK(14, 0)			 // Pulse Number Modulation Reference Value
#define	AFC_AFCVAL_AFC_SHIFT	0
#define	AFC_AFCVAL_ENAFC		BIT(15)					 // AFC Output Enable


// TPU [MOD_NUM=F021, MOD_REV=12, MOD_32BIT=C0]
// Time Processing Unit
#define	TPU_BASE									0xF6400000
#define	TPU_RAM_BASE								(TPU_BASE + 0x1000)
#define	TPU_RAM_SIZE								0x1000
#define	TPU_RAM(n)									MMIO32(TPU_RAM_BASE + ((n) * 0x4))

/* Clock Control Register */
#define	TPU_CLC										MMIO32(TPU_BASE + 0x00)

/* Module Identifier Register */
#define	TPU_ID										MMIO32(TPU_BASE + 0x08)

/* RF Control Register 1 */
#define	TPU_RFCON1									MMIO32(TPU_BASE + 0x10)
#define	TPU_RFCON1_STBSEL							GENMASK(3, 0)							 // Strobe Select. For each bit STBSEL[i]
#define	TPU_RFCON1_STBSEL_SHIFT						0
#define	TPU_RFCON1_STBSEL_ACTIVE_LOW				0x0
#define	TPU_RFCON1_STBSEL_ACTIVE_HIGH				0x1
#define	TPU_RFCON1_RFISSCP							BIT(8)									 // SSC Clock Polarity of RF Interface
#define	TPU_RFCON1_RFISSCP_IDLE_LOW_LEADING_RISE	0x0
#define	TPU_RFCON1_RFISSCP_IDLE_HIGH_LEADING_FALL	0x100
#define	TPU_RFCON1_RAMTYPE							BIT(9)									 // RF Control Unit RAM Partitioning Type
#define	TPU_RFCON1_RAMTYPE_1						0x0
#define	TPU_RFCON1_RAMTYPE_2						0x200

/* RF Control Register 2 */
#define	TPU_RFCON2									MMIO32(TPU_BASE + 0x14)
#define	TPU_RFCON2_SSCBM							GENMASK(3, 0)							 // RF SSC Unit Telegram Length Control (telegram length = SSCBM + 1 bits)
#define	TPU_RFCON2_SSCBM_SHIFT						0
#define	TPU_RFCON2_SSCBM_2							0x1
#define	TPU_RFCON2_SSCBM_3							0x2
#define	TPU_RFCON2_SSCBM_4							0x3
#define	TPU_RFCON2_SSCBM_5							0x4
#define	TPU_RFCON2_SSCBM_6							0x5
#define	TPU_RFCON2_SSCBM_7							0x6
#define	TPU_RFCON2_SSCBM_8							0x7
#define	TPU_RFCON2_SSCBM_9							0x8
#define	TPU_RFCON2_SSCBM_10							0x9
#define	TPU_RFCON2_SSCBM_11							0xA
#define	TPU_RFCON2_SSCBM_12							0xB
#define	TPU_RFCON2_SSCBM_13							0xC
#define	TPU_RFCON2_SSCBM_14							0xD
#define	TPU_RFCON2_SSCBM_15							0xE
#define	TPU_RFCON2_SSCBM_16							0xF
#define	TPU_RFCON2_SSCHB							BIT(4)									 // RF SSC Unit Heading Control
#define	TPU_RFCON2_SSCHB_LSB						0x0
#define	TPU_RFCON2_SSCHB_MSB						0x10
#define	TPU_RFCON2_SSCPB							BIT(5)									 // RF SSC Unit Clock Phase Control
#define	TPU_RFCON2_SSCPB_LEADING_EDGE				0x0
#define	TPU_RFCON2_SSCPB_TRAILING_EDGE				0x20
#define	TPU_RFCON2_SSCSB							GENMASK(10, 8)							 // RF SSC Unit Strobe Select (select active RFSTR[i] during transmission)
#define	TPU_RFCON2_SSCSB_SHIFT						8
#define	TPU_RFCON2_SSCSB_RFSTR0						0x0
#define	TPU_RFCON2_SSCSB_RFSTR1						0x100
#define	TPU_RFCON2_SSCSB_RFSTR2						0x200
#define	TPU_RFCON2_SSCSB_RFSTR3						0x300
#define	TPU_RFCON2_SSCFB							BIT(13)									 // RF SSC Unit Clock Frequency
#define	TPU_RFCON2_SSCFB_6_50MHZ					0x0
#define	TPU_RFCON2_SSCFB_3_25MHZ					0x2000
#define	TPU_RFCON2_SSCEN							BIT(15)									 // RF SSC Unit Enable

/* RF SSC Trasmit Buffer */
#define	TPU_RFSSCTB									MMIO32(TPU_BASE + 0x18)
#define	TPU_RFSSCTB_VALUE							GENMASK(15, 0)
#define	TPU_RFSSCTB_VALUE_SHIFT						0

/* RTDMA Counter Correction Register */
#define	TPU_CORRECTION								MMIO32(TPU_BASE + 0x1C)
#define	TPU_CORRECTION_VALUE						GENMASK(14, 0)
#define	TPU_CORRECTION_VALUE_SHIFT					0
#define	TPU_CORRECTION_CTRL							BIT(15)

/* RTDMA Counter Overflow Register */
#define	TPU_OVERFLOW								MMIO32(TPU_BASE + 0x20)
#define	TPU_OVERFLOW_VALUE							GENMASK(14, 0)
#define	TPU_OVERFLOW_VALUE_SHIFT					0

/* RTDMA Timer Interrupt Register */
#define	TPU_INT(n)									MMIO32(TPU_BASE + 0x24 + ((n) * 0x4))
#define	TPU_INT_VALUE								GENMASK(14, 0)
#define	TPU_INT_VALUE_SHIFT							0

/* RTDMA Counter Offset Register */
#define	TPU_OFFSET									MMIO32(TPU_BASE + 0x2C)
#define	TPU_OFFSET_VALUE							GENMASK(14, 0)
#define	TPU_OFFSET_VALUE_SHIFT						0
#define	TPU_OFFSET_CTRL								BIT(15)

/* RTDMA Frame Skip Register */
#define	TPU_SKIP									MMIO32(TPU_BASE + 0x30)
#define	TPU_SKIP_SKIPN								BIT(0)									 // Skip next CTDMA counter reset
#define	TPU_SKIP_SKIPC								BIT(1)									 // Skip current CTDMA counter reset

/* Counter Latch Register */
#define	TPU_COUNTER									MMIO32(TPU_BASE + 0x34)
#define	TPU_COUNTER_VALUE							GENMASK(14, 0)
#define	TPU_COUNTER_VALUE_SHIFT						0

/* Current Timer Event Address Pointer */
#define	TPU_CEAP									MMIO32(TPU_BASE + 0x38)
#define	TPU_CEAP_VALUE								GENMASK(8, 0)
#define	TPU_CEAP_VALUE_SHIFT						0

/* Timer Event Top Address Pointer */
#define	TPU_EAPT									MMIO32(TPU_BASE + 0x3C)
#define	TPU_EAPT_VALUE								GENMASK(8, 0)
#define	TPU_EAPT_VALUE_SHIFT						0

/* Timer Event Bottom Address Pointer */
#define	TPU_EAPB									MMIO32(TPU_BASE + 0x40)
#define	TPU_EAPB_VALUE								GENMASK(8, 0)
#define	TPU_EAPB_VALUE_SHIFT						0

/* Time Group Enable Register */
#define	TPU_TGER									MMIO32(TPU_BASE + 0x44)

/* Timer Parameter Register */
#define	TPU_PARAM									MMIO32(TPU_BASE + 0x5C)
#define	TPU_PARAM_TINI								BIT(0)									 // Timer Init
#define	TPU_PARAM_FDIS								BIT(1)									 // Fade Out Unit Disable

/* Timer Fade Out Regiser */
#define	TPU_FADE									MMIO32(TPU_BASE + 0x60)

/* GSM System Interface Clock Control Register 1 */
#define	TPU_GSMCLK1									MMIO32(TPU_BASE + 0x68)
#define	TPU_GSMCLK1_K								GENMASK(29, 0)							 // Numerator of the fractional divider
#define	TPU_GSMCLK1_K_SHIFT							0

/* GSM System Interface Clock Control Register 1 */
#define	TPU_GSMCLK2									MMIO32(TPU_BASE + 0x6C)
#define	TPU_GSMCLK2_L								GENMASK(29, 0)							 // Denominator of the fractional divider
#define	TPU_GSMCLK2_L_SHIFT							0

/* GSM System Interface Clock Control Register 1 */
#define	TPU_GSMCLK3									MMIO32(TPU_BASE + 0x70)
#define	TPU_GSMCLK3_LOAD							BIT(0)									 // Load K and L value
#define	TPU_GSMCLK3_INIT							BIT(1)									 // Init K and L value

#define	TPU_UNK										MMIO32(TPU_BASE + 0xD8)

/* Service Routing Control Register */
#define	TPU_RFSSC_SRC								MMIO32(TPU_BASE + 0xE0)

/* Service Routing Control Register */
#define	TPU_GP_SRC(n)								MMIO32(TPU_BASE + 0xE4 + ((n) * 0x4))

/* Service Routing Control Register */
#define	TPU_SRC(n)									MMIO32(TPU_BASE + 0xF8 + ((n) * 0x4))


// CIF [MOD_NUM=F052, MOD_REV=12, MOD_32BIT=C0]
// Camera Interface
#define	CIF_BASE						0xF7000000
/* Clock Control Register */
#define	CIF_CLC							MMIO32(CIF_BASE + 0x00)

/* Module Identifier Register */
#define	CIF_ID							MMIO32(CIF_BASE + 0x08)

#define	CIF_UNK10						MMIO32(CIF_BASE + 0x10)
#define	CIF_UNK10_INPUT_OFF				BIT(19)					 // Stop the camera input; INPUT_PINS reads 0

/* Camera Input Pin Snapshot Register */
#define	CIF_INPUT_PINS					MMIO32(CIF_BASE + 0x1C)
#define	CIF_INPUT_PINS_D				GENMASK(7, 0)			 // Data pins D7:D0
#define	CIF_INPUT_PINS_D_SHIFT			0
#define	CIF_INPUT_PINS_PCLK				BIT(16)					 // Pixel clock pin level

/* Control Register */
#define	CIF_CTRL						MMIO32(CIF_BASE + 0x20)
#define	CIF_CTRL_MODE					GENMASK(2, 1)			 // Capture mode
#define	CIF_CTRL_MODE_SHIFT				1
#define	CIF_CTRL_MODE_STOP				0x0
#define	CIF_CTRL_MODE_SINGLE			0x2
#define	CIF_CTRL_MODE_PREPARE			0x4
#define	CIF_CTRL_MODE_CONTINUOUS		0x6
#define	CIF_CTRL_Y_ONLY					BIT(3)					 // Write luma only
#define	CIF_CTRL_SCALE_EN				BIT(4)					 // Enable the scaler
#define	CIF_CTRL_FORMAT					GENMASK(7, 5)			 // Output format
#define	CIF_CTRL_FORMAT_SHIFT			5
#define	CIF_CTRL_FORMAT_YCBYCR422		0x0
#define	CIF_CTRL_FORMAT_YCBYCR420		0x20
#define	CIF_CTRL_FORMAT_MBL420			0x40
#define	CIF_CTRL_FORMAT_UNK3			0x60
#define	CIF_CTRL_FORMAT_PLANAR420		0x80
#define	CIF_CTRL_FORMAT_UNK5			0xA0
#define	CIF_CTRL_FORMAT_YCBCR444		0xC0
#define	CIF_CTRL_FORMAT_NONE			0xE0
#define	CIF_CTRL_WIN_EN					BIT(8)					 // Crop the input to WIN_X/Y/W/H
#define	CIF_CTRL_UNK9					BIT(9)
#define	CIF_CTRL_PLANES					GENMASK(11, 10)			 // Output planes
#define	CIF_CTRL_PLANES_SHIFT			10
#define	CIF_CTRL_PLANES_ONE				0x400
#define	CIF_CTRL_PLANES_THREE			0x800

/* Input Configuration Register */
#define	CIF_INPUT_CONFIG				MMIO32(CIF_BASE + 0x24)
#define	CIF_INPUT_CONFIG_EN				BIT(0)					 // Enable the camera input
#define	CIF_INPUT_CONFIG_HREF_POL		BIT(1)					 // HREF polarity
#define	CIF_INPUT_CONFIG_HREF_POL_HIGH	0x0
#define	CIF_INPUT_CONFIG_HREF_POL_LOW	0x2
#define	CIF_INPUT_CONFIG_VSYNC_POL		BIT(2)					 // VSYNC polarity
#define	CIF_INPUT_CONFIG_VSYNC_POL_LOW	0x0
#define	CIF_INPUT_CONFIG_VSYNC_POL_HIGH	0x4
#define	CIF_INPUT_CONFIG_CHROMA_FLT		BIT(3)					 // Filter chroma horizontally
#define	CIF_INPUT_CONFIG_UNK4			BIT(4)
#define	CIF_INPUT_CONFIG_ORDER			GENMASK(6, 5)			 // YCbCr byte order
#define	CIF_INPUT_CONFIG_ORDER_SHIFT	5
#define	CIF_INPUT_CONFIG_ORDER_YCBYCR	0x0
#define	CIF_INPUT_CONFIG_ORDER_YCRYCB	0x20
#define	CIF_INPUT_CONFIG_ORDER_CBYCRY	0x40
#define	CIF_INPUT_CONFIG_MODE			GENMASK(8, 7)			 // Input mode
#define	CIF_INPUT_CONFIG_MODE_SHIFT		7
#define	CIF_INPUT_CONFIG_MODE_YUV		0x100
#define	CIF_INPUT_CONFIG_CBCR_FIRST		BIT(9)					 // Take the first byte of a pair as chroma
#define	CIF_INPUT_CONFIG_SYNC_PCLK		BIT(10)					 // Sample HREF/VSYNC with PCLK (0: with the module clock)

/* Status Register */
#define	CIF_STAT						MMIO32(CIF_BASE + 0x28)
#define	CIF_STAT_LINE					GENMASK(15, 0)			 // Input lines since VSYNC
#define	CIF_STAT_LINE_SHIFT				0
#define	CIF_STAT_BUSY					BIT(16)					 // Capture in progress

/* Luma Buffer Address Register */
#define	CIF_BUF_Y						MMIO32(CIF_BASE + 0x2C)

/* Cb Buffer Address Register */
#define	CIF_BUF_CB						MMIO32(CIF_BASE + 0x30)

/* Cr Buffer Address Register */
#define	CIF_BUF_CR						MMIO32(CIF_BASE + 0x34)

/* Buffer Size Register */
#define	CIF_BUF_SIZE					MMIO32(CIF_BASE + 0x38)

/* Output Width Register 0 */
#define	CIF_OUT_WIDTH0					MMIO32(CIF_BASE + 0x48)

/* Frame End Address Register */
#define	CIF_END_ADDR					MMIO32(CIF_BASE + 0x60)

/* Horizontal Scale Register */
#define	CIF_HSCALE						MMIO32(CIF_BASE + 0x70)

/* Vertical Scale Register */
#define	CIF_VSCALE						MMIO32(CIF_BASE + 0x74)

/* Pad Byte Register */
#define	CIF_PAD							MMIO32(CIF_BASE + 0x78)
#define	CIF_PAD_VALUE					GENMASK(31, 24)			 // Fourth byte of a YCBCR444 pixel
#define	CIF_PAD_VALUE_SHIFT				24

/* Output Width Register 1 */
#define	CIF_OUT_WIDTH1					MMIO32(CIF_BASE + 0x7C)

/* Window X Offset Register */
#define	CIF_WIN_X						MMIO32(CIF_BASE + 0x80)

/* Window Y Offset Register */
#define	CIF_WIN_Y						MMIO32(CIF_BASE + 0x84)

/* Window Width Register */
#define	CIF_WIN_W						MMIO32(CIF_BASE + 0x88)

/* Window Height Register */
#define	CIF_WIN_H						MMIO32(CIF_BASE + 0x8C)

/* Error Interrupt Request Source Mask Register */
#define	CIF_ERRIRQSM					MMIO32(CIF_BASE + 0x90)
#define	CIF_ERRIRQSM_INPUT_END			BIT(0)					 // Last input line of a captured frame
#define	CIF_ERRIRQSM_OVERRUN			BIT(1)					 // Output data rate too high
#define	CIF_ERRIRQSM_UNK2				BIT(2)

/* Error Interrupt Request Source Status Register */
#define	CIF_ERRIRQSS					MMIO32(CIF_BASE + 0x94)
#define	CIF_ERRIRQSS_INPUT_END			BIT(0)					 // Last input line of a captured frame
#define	CIF_ERRIRQSS_OVERRUN			BIT(1)					 // Output data rate too high
#define	CIF_ERRIRQSS_UNK2				BIT(2)

/* Error Interrupt Request Source Clear Register */
#define	CIF_ERRIRQSC					MMIO32(CIF_BASE + 0x98)
#define	CIF_ERRIRQSC_INPUT_END			BIT(0)					 // Last input line of a captured frame
#define	CIF_ERRIRQSC_OVERRUN			BIT(1)					 // Output data rate too high
#define	CIF_ERRIRQSC_UNK2				BIT(2)

/* Raw Interrupt Status Register */
#define	CIF_RIS							MMIO32(CIF_BASE + 0xA0)
#define	CIF_RIS_MBL						BIT(0)					 // Macroblock line (16 output lines) written
#define	CIF_RIS_FRAME					BIT(1)					 // Frame complete
#define	CIF_RIS_ERR						BIT(2)					 // Unmasked error source in ERRIRQSS

/* Interrupt Mask Register */
#define	CIF_IMSC						MMIO32(CIF_BASE + 0xA4)
#define	CIF_IMSC_MBL					BIT(0)					 // Macroblock line (16 output lines) written
#define	CIF_IMSC_FRAME					BIT(1)					 // Frame complete
#define	CIF_IMSC_ERR					BIT(2)					 // Unmasked error source in ERRIRQSS

/* Masked Interrupt Status Register */
#define	CIF_MIS							MMIO32(CIF_BASE + 0xA8)
#define	CIF_MIS_MBL						BIT(0)					 // Macroblock line (16 output lines) written
#define	CIF_MIS_FRAME					BIT(1)					 // Frame complete
#define	CIF_MIS_ERR						BIT(2)					 // Unmasked error source in ERRIRQSS

/* Interrupt Clear Register */
#define	CIF_ICR							MMIO32(CIF_BASE + 0xAC)
#define	CIF_ICR_MBL						BIT(0)					 // Macroblock line (16 output lines) written
#define	CIF_ICR_FRAME					BIT(1)					 // Frame complete
#define	CIF_ICR_ERR						BIT(2)					 // Unmasked error source in ERRIRQSS

/* Interrupt Set Register */
#define	CIF_ISR							MMIO32(CIF_BASE + 0xB0)
#define	CIF_ISR_MBL						BIT(0)					 // Macroblock line (16 output lines) written
#define	CIF_ISR_FRAME					BIT(1)					 // Frame complete
#define	CIF_ISR_ERR						BIT(2)					 // Unmasked error source in ERRIRQSS


// DIF [MOD_NUM=F043, MOD_REV=12, MOD_32BIT=C0]
// Display Interface (see linux-sofia-3gr/drivers/video/xgold/dcc/dcc-hwregs.h)
#define	DIF_BASE						0xF7100000
/* Clock Control Register */
#define	DIF_CLC							MMIO32(DIF_BASE + 0x00)

/* Identification Register */
#define	DIF_ID							MMIO32(DIF_BASE + 0x08)

/* Run Control Register */
#define	DIF_RUNCTRL						MMIO32(DIF_BASE + 0x10)
#define	DIF_RUNCTRL_RUN					BIT(0)						 // Enable DIF Interface

/* Control Register */
#define	DIF_CON							MMIO32(DIF_BASE + 0x20)
#define	DIF_CON_TRI						GENMASK(1, 0)
#define	DIF_CON_TRI_SHIFT				0
#define	DIF_CON_HB						BIT(4)						 // Heading Bit Control
#define	DIF_CON_HB_LSB					0x0
#define	DIF_CON_HB_MSB					0x10
#define	DIF_CON_PH						BIT(5)						 // Clock Phase Control (CPHA)
#define	DIF_CON_PH_0					0x0
#define	DIF_CON_PH_1					0x20
#define	DIF_CON_PO						BIT(6)						 // Clock Polarity Control (CPOL)
#define	DIF_CON_PO_0					0x0
#define	DIF_CON_PO_1					0x40
#define	DIF_CON_LB						BIT(7)						 // Loop-Back Control
#define	DIF_CON_BM						GENMASK(20, 16)				 // Data Width Selection
#define	DIF_CON_BM_SHIFT				16
#define	DIF_CON_BM_1					0x0
#define	DIF_CON_BM_2					0x10000
#define	DIF_CON_BM_3					0x20000
#define	DIF_CON_BM_4					0x30000
#define	DIF_CON_BM_5					0x40000
#define	DIF_CON_BM_6					0x50000
#define	DIF_CON_BM_7					0x60000
#define	DIF_CON_BM_8					0x70000
#define	DIF_CON_BM_9					0x80000
#define	DIF_CON_BM_10					0x90000
#define	DIF_CON_BM_11					0xA0000
#define	DIF_CON_BM_12					0xB0000
#define	DIF_CON_BM_13					0xC0000
#define	DIF_CON_BM_14					0xD0000
#define	DIF_CON_BM_15					0xE0000
#define	DIF_CON_BM_16					0xF0000

/* Peripheral Function Register */
#define	DIF_PERREG						MMIO32(DIF_BASE + 0x24)
#define	DIF_PERREG_DIFPERMODE			BIT(0)
#define	DIF_PERREG_DIFPERMODE_SERIAL	0x0
#define	DIF_PERREG_DIFPERMODE_PARALLEL	0x1
#define	DIF_PERREG_INBAND				BIT(1)						 // Take CS, CD, BSCONF, and GRACMD from TXD byte 3 instead of CSREG
#define	DIF_PERREG_CS1POL				BIT(2)
#define	DIF_PERREG_CS2POL				BIT(3)
#define	DIF_PERREG_RDPOL				BIT(4)
#define	DIF_PERREG_WRPOL				BIT(5)
#define	DIF_PERREG_CDPOL				BIT(6)
#define	DIF_PERREG_CS3POL				BIT(7)

/* Chip Select and Data Configuration Register */
#define	DIF_CSREG						MMIO32(DIF_BASE + 0x28)
#define	DIF_CSREG_CD					BIT(0)
#define	DIF_CSREG_CS1					BIT(1)
#define	DIF_CSREG_CS2					BIT(2)
#define	DIF_CSREG_CS3					BIT(3)
#define	DIF_CSREG_BSCONF				GENMASK(6, 4)
#define	DIF_CSREG_BSCONF_SHIFT			4
#define	DIF_CSREG_BSCONF_OFF			0x0
#define	DIF_CSREG_BSCONF_1x8BIT			0x10
#define	DIF_CSREG_BSCONF_1x9BIT			0x20
#define	DIF_CSREG_BSCONF_2x8BIT			0x30
#define	DIF_CSREG_BSCONF_2x9BIT			0x40
#define	DIF_CSREG_BSCONF_3x8BIT			0x50
#define	DIF_CSREG_BSCONF_3x9BIT			0x60
#define	DIF_CSREG_BSCONF_4x8BIT			0x70
#define	DIF_CSREG_GRACMD				BIT(7)

/* LCD Timing Register 1 */
#define	DIF_LCDTIM1						MMIO32(DIF_BASE + 0x2C)
#define	DIF_LCDTIM1_ADDRDELAY			GENMASK(6, 0)
#define	DIF_LCDTIM1_ADDRDELAY_SHIFT		0
#define	DIF_LCDTIM1_ACCESSCYCLE			GENMASK(14, 8)
#define	DIF_LCDTIM1_ACCESSCYCLE_SHIFT	8
#define	DIF_LCDTIM1_DATADELAY			GENMASK(22, 16)
#define	DIF_LCDTIM1_DATADELAY_SHIFT		16

/* LCD Timing Register 2 */
#define	DIF_LCDTIM2						MMIO32(DIF_BASE + 0x30)
#define	DIF_LCDTIM2_CSACT				GENMASK(6, 0)
#define	DIF_LCDTIM2_CSACT_SHIFT			0
#define	DIF_LCDTIM2_CSDEACT				GENMASK(14, 8)
#define	DIF_LCDTIM2_CSDEACT_SHIFT		8
#define	DIF_LCDTIM2_WRRDACT				GENMASK(22, 16)
#define	DIF_LCDTIM2_WRRDACT_SHIFT		16
#define	DIF_LCDTIM2_WRRDDEACT			GENMASK(30, 24)
#define	DIF_LCDTIM2_WRRDDEACT_SHIFT		24

/* Start LCD Read Register */
#define	DIF_STARTLCDRD					MMIO32(DIF_BASE + 0x34)
#define	DIF_STARTLCDRD_STARTREAD		BIT(0)
#define	DIF_STARTLCDRD_READBYTES		GENMASK(15, 1)
#define	DIF_STARTLCDRD_READBYTES_SHIFT	1

/* DIF Status Register */
#define	DIF_STAT						MMIO32(DIF_BASE + 0x38)
#define	DIF_STAT_BSY					BIT(0)
#define	DIF_STAT_GRABSY					BIT(1)
#define	DIF_STAT_DSIFULL				BIT(2)
#define	DIF_STAT_DSIDIR					BIT(3)
#define	DIF_STAT_DSILOCK				BIT(4)

#define	DIF_COEFF_REG1					MMIO32(DIF_BASE + 0x3C)
#define	DIF_COEFF_REG1_COEFF0			GENMASK(9, 0)
#define	DIF_COEFF_REG1_COEFF0_SHIFT		0
#define	DIF_COEFF_REG1_COEFF1			GENMASK(19, 10)
#define	DIF_COEFF_REG1_COEFF1_SHIFT		10
#define	DIF_COEFF_REG1_COEFF2			GENMASK(29, 20)
#define	DIF_COEFF_REG1_COEFF2_SHIFT		20

#define	DIF_COEFF_REG2					MMIO32(DIF_BASE + 0x40)
#define	DIF_COEFF_REG2_COEFF3			GENMASK(9, 0)
#define	DIF_COEFF_REG2_COEFF3_SHIFT		0
#define	DIF_COEFF_REG2_COEFF4			GENMASK(19, 10)
#define	DIF_COEFF_REG2_COEFF4_SHIFT		10
#define	DIF_COEFF_REG2_COEFF5			GENMASK(29, 20)
#define	DIF_COEFF_REG2_COEFF5_SHIFT		20

#define	DIF_COEFF_REG3					MMIO32(DIF_BASE + 0x44)
#define	DIF_COEFF_REG3_COEFF6			GENMASK(9, 0)
#define	DIF_COEFF_REG3_COEFF6_SHIFT		0
#define	DIF_COEFF_REG3_COEFF7			GENMASK(19, 10)
#define	DIF_COEFF_REG3_COEFF7_SHIFT		10
#define	DIF_COEFF_REG3_COEFF8			GENMASK(29, 20)
#define	DIF_COEFF_REG3_COEFF8_SHIFT		20

#define	DIF_OFFSET						MMIO32(DIF_BASE + 0x48)
#define	DIF_OFFSET_OFF0					GENMASK(9, 0)
#define	DIF_OFFSET_OFF0_SHIFT			0
#define	DIF_OFFSET_OFF1					GENMASK(19, 10)
#define	DIF_OFFSET_OFF1_SHIFT			10
#define	DIF_OFFSET_OFF2					GENMASK(29, 20)
#define	DIF_OFFSET_OFF2_SHIFT			20

/* Pixel-Bit Conversion Register */
#define	DIF_PBCCON						MMIO32(DIF_BASE + 0x4C)
#define	DIF_PBCCON_PBBCONV_MODE			BIT(0)						 // Pair consecutive 16-bit word slots into one BMREG input; RUNCTRL=0 clears an incomplete pair

/* Bit Multiplex Configuration Register 0 */
#define	DIF_BMREG0						MMIO32(DIF_BASE + 0x50)
#define	DIF_BMREG0_MUX0					GENMASK(4, 0)
#define	DIF_BMREG0_MUX0_SHIFT			0
#define	DIF_BMREG0_MUX1					GENMASK(9, 5)
#define	DIF_BMREG0_MUX1_SHIFT			5
#define	DIF_BMREG0_MUX2					GENMASK(14, 10)
#define	DIF_BMREG0_MUX2_SHIFT			10
#define	DIF_BMREG0_MUX3					GENMASK(20, 16)
#define	DIF_BMREG0_MUX3_SHIFT			16
#define	DIF_BMREG0_MUX4					GENMASK(25, 21)
#define	DIF_BMREG0_MUX4_SHIFT			21
#define	DIF_BMREG0_MUX5					GENMASK(30, 26)
#define	DIF_BMREG0_MUX5_SHIFT			26

/* Bit Multiplex Configuration Register 1 */
#define	DIF_BMREG1						MMIO32(DIF_BASE + 0x54)
#define	DIF_BMREG1_MUX6					GENMASK(4, 0)
#define	DIF_BMREG1_MUX6_SHIFT			0
#define	DIF_BMREG1_MUX7					GENMASK(9, 5)
#define	DIF_BMREG1_MUX7_SHIFT			5
#define	DIF_BMREG1_MUX8					GENMASK(14, 10)
#define	DIF_BMREG1_MUX8_SHIFT			10
#define	DIF_BMREG1_MUX9					GENMASK(20, 16)
#define	DIF_BMREG1_MUX9_SHIFT			16
#define	DIF_BMREG1_MUX10				GENMASK(25, 21)
#define	DIF_BMREG1_MUX10_SHIFT			21
#define	DIF_BMREG1_MUX11				GENMASK(30, 26)
#define	DIF_BMREG1_MUX11_SHIFT			26

/* Bit Multiplex Configuration Register 2 */
#define	DIF_BMREG2						MMIO32(DIF_BASE + 0x58)
#define	DIF_BMREG2_MUX12				GENMASK(4, 0)
#define	DIF_BMREG2_MUX12_SHIFT			0
#define	DIF_BMREG2_MUX13				GENMASK(9, 5)
#define	DIF_BMREG2_MUX13_SHIFT			5
#define	DIF_BMREG2_MUX14				GENMASK(14, 10)
#define	DIF_BMREG2_MUX14_SHIFT			10
#define	DIF_BMREG2_MUX15				GENMASK(20, 16)
#define	DIF_BMREG2_MUX15_SHIFT			16
#define	DIF_BMREG2_MUX16				GENMASK(25, 21)
#define	DIF_BMREG2_MUX16_SHIFT			21
#define	DIF_BMREG2_MUX17				GENMASK(30, 26)
#define	DIF_BMREG2_MUX17_SHIFT			26

/* Bit Multiplex Configuration Register 3 */
#define	DIF_BMREG3						MMIO32(DIF_BASE + 0x5C)
#define	DIF_BMREG3_MUX18				GENMASK(4, 0)
#define	DIF_BMREG3_MUX18_SHIFT			0
#define	DIF_BMREG3_MUX19				GENMASK(9, 5)
#define	DIF_BMREG3_MUX19_SHIFT			5
#define	DIF_BMREG3_MUX20				GENMASK(14, 10)
#define	DIF_BMREG3_MUX20_SHIFT			10
#define	DIF_BMREG3_MUX21				GENMASK(20, 16)
#define	DIF_BMREG3_MUX21_SHIFT			16
#define	DIF_BMREG3_MUX22				GENMASK(25, 21)
#define	DIF_BMREG3_MUX22_SHIFT			21
#define	DIF_BMREG3_MUX23				GENMASK(30, 26)
#define	DIF_BMREG3_MUX23_SHIFT			26

/* Bit Multiplex Configuration Register 4 */
#define	DIF_BMREG4						MMIO32(DIF_BASE + 0x60)
#define	DIF_BMREG4_MUX24				GENMASK(4, 0)
#define	DIF_BMREG4_MUX24_SHIFT			0
#define	DIF_BMREG4_MUX25				GENMASK(9, 5)
#define	DIF_BMREG4_MUX25_SHIFT			5
#define	DIF_BMREG4_MUX26				GENMASK(14, 10)
#define	DIF_BMREG4_MUX26_SHIFT			10
#define	DIF_BMREG4_MUX27				GENMASK(20, 16)
#define	DIF_BMREG4_MUX27_SHIFT			16
#define	DIF_BMREG4_MUX28				GENMASK(25, 21)
#define	DIF_BMREG4_MUX28_SHIFT			21
#define	DIF_BMREG4_MUX29				GENMASK(30, 26)
#define	DIF_BMREG4_MUX29_SHIFT			26

/* Bit Multiplex Configuration Register 5 */
#define	DIF_BMREG5						MMIO32(DIF_BASE + 0x64)
#define	DIF_BMREG5_MUX30				GENMASK(4, 0)
#define	DIF_BMREG5_MUX30_SHIFT			0
#define	DIF_BMREG5_MUX31				GENMASK(9, 5)
#define	DIF_BMREG5_MUX31_SHIFT			5

/* Bit Control Register 0 */
#define	DIF_BCSEL0						MMIO32(DIF_BASE + 0x68)
#define	DIF_BCSEL0_B0					GENMASK(1, 0)
#define	DIF_BCSEL0_B0_SHIFT				0
#define	DIF_BCSEL0_B1					GENMASK(3, 2)
#define	DIF_BCSEL0_B1_SHIFT				2
#define	DIF_BCSEL0_B2					GENMASK(5, 4)
#define	DIF_BCSEL0_B2_SHIFT				4
#define	DIF_BCSEL0_B3					GENMASK(7, 6)
#define	DIF_BCSEL0_B3_SHIFT				6
#define	DIF_BCSEL0_B4					GENMASK(9, 8)
#define	DIF_BCSEL0_B4_SHIFT				8
#define	DIF_BCSEL0_B5					GENMASK(11, 10)
#define	DIF_BCSEL0_B5_SHIFT				10
#define	DIF_BCSEL0_B6					GENMASK(13, 12)
#define	DIF_BCSEL0_B6_SHIFT				12
#define	DIF_BCSEL0_B7					GENMASK(15, 14)
#define	DIF_BCSEL0_B7_SHIFT				14
#define	DIF_BCSEL0_B8					GENMASK(17, 16)
#define	DIF_BCSEL0_B8_SHIFT				16
#define	DIF_BCSEL0_B9					GENMASK(19, 18)
#define	DIF_BCSEL0_B9_SHIFT				18
#define	DIF_BCSEL0_B10					GENMASK(21, 20)
#define	DIF_BCSEL0_B10_SHIFT			20
#define	DIF_BCSEL0_B11					GENMASK(23, 22)
#define	DIF_BCSEL0_B11_SHIFT			22
#define	DIF_BCSEL0_B12					GENMASK(25, 24)
#define	DIF_BCSEL0_B12_SHIFT			24
#define	DIF_BCSEL0_B13					GENMASK(27, 26)
#define	DIF_BCSEL0_B13_SHIFT			26
#define	DIF_BCSEL0_B14					GENMASK(29, 28)
#define	DIF_BCSEL0_B14_SHIFT			28
#define	DIF_BCSEL0_B15					GENMASK(31, 30)
#define	DIF_BCSEL0_B15_SHIFT			30

/* Bit Control Register 1 */
#define	DIF_BCSEL1						MMIO32(DIF_BASE + 0x6C)
#define	DIF_BCSEL1_B16					GENMASK(1, 0)
#define	DIF_BCSEL1_B16_SHIFT			0
#define	DIF_BCSEL1_B17					GENMASK(3, 2)
#define	DIF_BCSEL1_B17_SHIFT			2
#define	DIF_BCSEL1_B18					GENMASK(5, 4)
#define	DIF_BCSEL1_B18_SHIFT			4
#define	DIF_BCSEL1_B19					GENMASK(7, 6)
#define	DIF_BCSEL1_B19_SHIFT			6
#define	DIF_BCSEL1_B20					GENMASK(9, 8)
#define	DIF_BCSEL1_B20_SHIFT			8
#define	DIF_BCSEL1_B21					GENMASK(11, 10)
#define	DIF_BCSEL1_B21_SHIFT			10
#define	DIF_BCSEL1_B22					GENMASK(13, 12)
#define	DIF_BCSEL1_B22_SHIFT			12
#define	DIF_BCSEL1_B23					GENMASK(15, 14)
#define	DIF_BCSEL1_B23_SHIFT			14
#define	DIF_BCSEL1_B24					GENMASK(17, 16)
#define	DIF_BCSEL1_B24_SHIFT			16
#define	DIF_BCSEL1_B25					GENMASK(19, 18)
#define	DIF_BCSEL1_B25_SHIFT			18
#define	DIF_BCSEL1_B26					GENMASK(21, 20)
#define	DIF_BCSEL1_B26_SHIFT			20
#define	DIF_BCSEL1_B27					GENMASK(23, 22)
#define	DIF_BCSEL1_B27_SHIFT			22
#define	DIF_BCSEL1_B28					GENMASK(25, 24)
#define	DIF_BCSEL1_B28_SHIFT			24
#define	DIF_BCSEL1_B29					GENMASK(27, 26)
#define	DIF_BCSEL1_B29_SHIFT			26
#define	DIF_BCSEL1_B30					GENMASK(29, 28)
#define	DIF_BCSEL1_B30_SHIFT			28
#define	DIF_BCSEL1_B31					GENMASK(31, 30)
#define	DIF_BCSEL1_B31_SHIFT			30

/* Bit Clamp Value Register */
#define	DIF_BCREG						MMIO32(DIF_BASE + 0x70)
#define	DIF_BCREG_B0					BIT(0)
#define	DIF_BCREG_B1					BIT(1)
#define	DIF_BCREG_B2					BIT(2)
#define	DIF_BCREG_B3					BIT(3)
#define	DIF_BCREG_B4					BIT(4)
#define	DIF_BCREG_B5					BIT(5)
#define	DIF_BCREG_B6					BIT(6)
#define	DIF_BCREG_B7					BIT(7)
#define	DIF_BCREG_B8					BIT(8)
#define	DIF_BCREG_B9					BIT(9)
#define	DIF_BCREG_B10					BIT(10)
#define	DIF_BCREG_B11					BIT(11)
#define	DIF_BCREG_B12					BIT(12)
#define	DIF_BCREG_B13					BIT(13)
#define	DIF_BCREG_B14					BIT(14)
#define	DIF_BCREG_B15					BIT(15)
#define	DIF_BCREG_B16					BIT(16)
#define	DIF_BCREG_B17					BIT(17)
#define	DIF_BCREG_B18					BIT(18)
#define	DIF_BCREG_B19					BIT(19)
#define	DIF_BCREG_B20					BIT(20)
#define	DIF_BCREG_B21					BIT(21)
#define	DIF_BCREG_B22					BIT(22)
#define	DIF_BCREG_B23					BIT(23)
#define	DIF_BCREG_B24					BIT(24)
#define	DIF_BCREG_B25					BIT(25)
#define	DIF_BCREG_B26					BIT(26)
#define	DIF_BCREG_B27					BIT(27)
#define	DIF_BCREG_B28					BIT(28)
#define	DIF_BCREG_B29					BIT(29)
#define	DIF_BCREG_B30					BIT(30)
#define	DIF_BCREG_B31					BIT(31)

/* Bit Inversion Register */
#define	DIF_INVERT_BIT					MMIO32(DIF_BASE + 0x74)
#define	DIF_INVERT_BIT_B0				BIT(0)
#define	DIF_INVERT_BIT_B1				BIT(1)
#define	DIF_INVERT_BIT_B2				BIT(2)
#define	DIF_INVERT_BIT_B3				BIT(3)
#define	DIF_INVERT_BIT_B4				BIT(4)
#define	DIF_INVERT_BIT_B5				BIT(5)
#define	DIF_INVERT_BIT_B6				BIT(6)
#define	DIF_INVERT_BIT_B7				BIT(7)
#define	DIF_INVERT_BIT_B8				BIT(8)
#define	DIF_INVERT_BIT_B9				BIT(9)
#define	DIF_INVERT_BIT_B10				BIT(10)
#define	DIF_INVERT_BIT_B11				BIT(11)
#define	DIF_INVERT_BIT_B12				BIT(12)
#define	DIF_INVERT_BIT_B13				BIT(13)
#define	DIF_INVERT_BIT_B14				BIT(14)
#define	DIF_INVERT_BIT_B15				BIT(15)
#define	DIF_INVERT_BIT_B16				BIT(16)
#define	DIF_INVERT_BIT_B17				BIT(17)
#define	DIF_INVERT_BIT_B18				BIT(18)
#define	DIF_INVERT_BIT_B19				BIT(19)
#define	DIF_INVERT_BIT_B20				BIT(20)
#define	DIF_INVERT_BIT_B21				BIT(21)
#define	DIF_INVERT_BIT_B22				BIT(22)
#define	DIF_INVERT_BIT_B23				BIT(23)
#define	DIF_INVERT_BIT_B24				BIT(24)
#define	DIF_INVERT_BIT_B25				BIT(25)
#define	DIF_INVERT_BIT_B26				BIT(26)
#define	DIF_INVERT_BIT_B27				BIT(27)
#define	DIF_INVERT_BIT_B28				BIT(28)
#define	DIF_INVERT_BIT_B29				BIT(29)
#define	DIF_INVERT_BIT_B30				BIT(30)
#define	DIF_INVERT_BIT_B31				BIT(31)

/* Transfer Synchronization Configuration Register */
#define	DIF_SYNC_CONFIG					MMIO32(DIF_BASE + 0x78)
#define	DIF_SYNC_CONFIG_SYNCEN			BIT(0)
#define	DIF_SYNC_CONFIG_HDPOL			BIT(1)
#define	DIF_SYNC_CONFIG_VDPOL			BIT(2)
#define	DIF_SYNC_CONFIG_SYNCCD			BIT(3)
#define	DIF_SYNC_CONFIG_SYNCCS1			BIT(4)
#define	DIF_SYNC_CONFIG_SYNCCS2			BIT(5)
#define	DIF_SYNC_CONFIG_SYNCCS3			BIT(6)
#define	DIF_SYNC_CONFIG_EXTSTART		GENMASK(9, 8)
#define	DIF_SYNC_CONFIG_EXTSTART_SHIFT	8
#define	DIF_SYNC_CONFIG_EXTBYTES		GENMASK(11, 10)
#define	DIF_SYNC_CONFIG_EXTBYTES_SHIFT	10
#define	DIF_SYNC_CONFIG_EXTROWS			GENMASK(13, 12)
#define	DIF_SYNC_CONFIG_EXTROWS_SHIFT	12
#define	DIF_SYNC_CONFIG_COMP			GENMASK(23, 16)
#define	DIF_SYNC_CONFIG_COMP_SHIFT		16

/* Transfer Synchronization Count Register */
#define	DIF_SYNC_COUNT					MMIO32(DIF_BASE + 0x7C)
#define	DIF_SYNC_COUNT_HDSTART			GENMASK(9, 0)
#define	DIF_SYNC_COUNT_HDSTART_SHIFT	0
#define	DIF_SYNC_COUNT_NUMBYTES			GENMASK(21, 10)
#define	DIF_SYNC_COUNT_NUMBYTES_SHIFT	10
#define	DIF_SYNC_COUNT_NUMROWS			GENMASK(31, 22)
#define	DIF_SYNC_COUNT_NUMROWS_SHIFT	22

/* Baud Rate Timer Reload Register */
#define	DIF_BR							MMIO32(DIF_BASE + 0x80)
#define	DIF_BR_VALUE					GENMASK(15, 0)
#define	DIF_BR_VALUE_SHIFT				0

/* Baud Rate Timer Fractional Register (0x84) */
#define	DIF_FDIV						MMIO32(DIF_BASE + 0x84)
#define	DIF_FDIV_VALUE					GENMASK(8, 0)
#define	DIF_FDIV_VALUE_SHIFT			0

/* Debug */
#define	DIF_DEBUG						MMIO32(DIF_BASE + 0x8C)

/* RX FIFO Configuration Register */
#define	DIF_RXFIFO_CFG					MMIO32(DIF_BASE + 0x90)
#define	DIF_RXFIFO_CFG_RXBS				GENMASK(2, 0)				 // RX Burst Size
#define	DIF_RXFIFO_CFG_RXBS_SHIFT		0
#define	DIF_RXFIFO_CFG_RXBS_1_WORD		0x0
#define	DIF_RXFIFO_CFG_RXBS_2_WORD		0x1
#define	DIF_RXFIFO_CFG_RXBS_4_WORD		0x2
#define	DIF_RXFIFO_CFG_RXBS_8_WORD		0x3
#define	DIF_RXFIFO_CFG_RXBS_16_WORD		0x4
#define	DIF_RXFIFO_CFG_RXBS_32_WORD		0x5
#define	DIF_RXFIFO_CFG_RXBS_64_WORD		0x6
#define	DIF_RXFIFO_CFG_RXBS_128_WORD	0x7
#define	DIF_RXFIFO_CFG_RXFA				GENMASK(9, 8)				 // RX FIFO Alignment
#define	DIF_RXFIFO_CFG_RXFA_SHIFT		8
#define	DIF_RXFIFO_CFG_RXFA_1			0x0
#define	DIF_RXFIFO_CFG_RXFA_2			0x100
#define	DIF_RXFIFO_CFG_RXFA_4			0x200
#define	DIF_RXFIFO_CFG_RXFC				BIT(16)						 // RX FIFO Flow Control

/* Maximum Received Packet Size Control Register */
#define	DIF_MRPS_CTRL					MMIO32(DIF_BASE + 0x94)
#define	DIF_MRPS_CTRL_MRPS				GENMASK(13, 0)				 // Maximum Received Packet Size
#define	DIF_MRPS_CTRL_MRPS_SHIFT		0

/* Received Packet Size Status Register */
#define	DIF_RPS_STAT					MMIO32(DIF_BASE + 0x98)
#define	DIF_RPS_STAT_RPS				GENMASK(13, 0)				 // Received Packet Size
#define	DIF_RPS_STAT_RPS_SHIFT			0

/* Filled RX FIFO Stages Status Register */
#define	DIF_RXFFS_STAT					MMIO32(DIF_BASE + 0x9C)

/* TX FIFO Configuration Register */
#define	DIF_TXFIFO_CFG					MMIO32(DIF_BASE + 0xA0)
#define	DIF_TXFIFO_CFG_TXBS				GENMASK(2, 0)				 // TX Burst Size
#define	DIF_TXFIFO_CFG_TXBS_SHIFT		0
#define	DIF_TXFIFO_CFG_TXBS_1_WORD		0x0
#define	DIF_TXFIFO_CFG_TXBS_2_WORD		0x1
#define	DIF_TXFIFO_CFG_TXBS_4_WORD		0x2
#define	DIF_TXFIFO_CFG_TXBS_8_WORD		0x3
#define	DIF_TXFIFO_CFG_TXBS_16_WORD		0x4
#define	DIF_TXFIFO_CFG_TXBS_32_WORD		0x5
#define	DIF_TXFIFO_CFG_TXBS_64_WORD		0x6
#define	DIF_TXFIFO_CFG_TXBS_128_WORD	0x7
#define	DIF_TXFIFO_CFG_TXFA				GENMASK(9, 8)				 // TX FIFO Alignment
#define	DIF_TXFIFO_CFG_TXFA_SHIFT		8
#define	DIF_TXFIFO_CFG_TXFA_1			0x0
#define	DIF_TXFIFO_CFG_TXFA_2			0x100
#define	DIF_TXFIFO_CFG_TXFA_4			0x200
#define	DIF_TXFIFO_CFG_TXFC				BIT(16)						 // TX FIFO Flow Control

/* Transmit Packet Size Register */
#define	DIF_TPS_CTRL					MMIO32(DIF_BASE + 0xA4)
#define	DIF_TPS_CTRL_TPS				GENMASK(13, 0)				 // Transmit Packet Size
#define	DIF_TPS_CTRL_TPS_SHIFT			0

/* Filled TX FIFO Stages Status Register */
#define	DIF_TXFFS_STAT					MMIO32(DIF_BASE + 0xA8)

/* Error Interrupt Request Source Mask Register */
#define	DIF_ERRIRQSM					MMIO32(DIF_BASE + 0xB0)
#define	DIF_ERRIRQSM_RXFUFL				BIT(0)
#define	DIF_ERRIRQSM_RXFOFL				BIT(1)
#define	DIF_ERRIRQSM_TXFOFL				BIT(2)
#define	DIF_ERRIRQSM_PHASE				BIT(3)
#define	DIF_ERRIRQSM_CMD				BIT(4)
#define	DIF_ERRIRQSM_MASTER				BIT(5)
#define	DIF_ERRIRQSM_TXUFL				BIT(11)
#define	DIF_ERRIRQSM_MASTER2			BIT(12)
#define	DIF_ERRIRQSM_IDLE				BIT(13)

/* Error Interrupt Request Source Status Register */
#define	DIF_ERRIRQSS					MMIO32(DIF_BASE + 0xB4)
#define	DIF_ERRIRQSS_RXFUFL				BIT(0)
#define	DIF_ERRIRQSS_RXFOFL				BIT(1)
#define	DIF_ERRIRQSS_TXFOFL				BIT(2)
#define	DIF_ERRIRQSS_PHASE				BIT(3)
#define	DIF_ERRIRQSS_CMD				BIT(4)
#define	DIF_ERRIRQSS_MASTER				BIT(5)
#define	DIF_ERRIRQSS_TXUFL				BIT(11)
#define	DIF_ERRIRQSS_MASTER2			BIT(12)
#define	DIF_ERRIRQSS_IDLE				BIT(13)

/* Error Interrupt Request Source Clear Register */
#define	DIF_ERRIRQSC					MMIO32(DIF_BASE + 0xB8)
#define	DIF_ERRIRQSC_RXFUFL				BIT(0)
#define	DIF_ERRIRQSC_RXFOFL				BIT(1)
#define	DIF_ERRIRQSC_TXFOFL				BIT(2)
#define	DIF_ERRIRQSC_PHASE				BIT(3)
#define	DIF_ERRIRQSC_CMD				BIT(4)
#define	DIF_ERRIRQSC_MASTER				BIT(5)
#define	DIF_ERRIRQSC_TXUFL				BIT(11)
#define	DIF_ERRIRQSC_MASTER2			BIT(12)
#define	DIF_ERRIRQSC_IDLE				BIT(13)

/* Raw Interrupt Status Register */
#define	DIF_RIS							MMIO32(DIF_BASE + 0xC0)
#define	DIF_RIS_RXLSREQ					BIT(0)
#define	DIF_RIS_RXSREQ					BIT(1)
#define	DIF_RIS_RXLBREQ					BIT(2)
#define	DIF_RIS_RXBREQ					BIT(3)
#define	DIF_RIS_TXLSREQ					BIT(4)
#define	DIF_RIS_TXSREQ					BIT(5)
#define	DIF_RIS_TXLBREQ					BIT(6)
#define	DIF_RIS_TXBREQ					BIT(7)
#define	DIF_RIS_ERR						BIT(8)
#define	DIF_RIS_CMD						BIT(9)
#define	DIF_RIS_FRAME					BIT(10)

/* Interrupt Mask Control Register */
#define	DIF_IMSC						MMIO32(DIF_BASE + 0xC4)
#define	DIF_IMSC_RXLSREQ				BIT(0)
#define	DIF_IMSC_RXSREQ					BIT(1)
#define	DIF_IMSC_RXLBREQ				BIT(2)
#define	DIF_IMSC_RXBREQ					BIT(3)
#define	DIF_IMSC_TXLSREQ				BIT(4)
#define	DIF_IMSC_TXSREQ					BIT(5)
#define	DIF_IMSC_TXLBREQ				BIT(6)
#define	DIF_IMSC_TXBREQ					BIT(7)
#define	DIF_IMSC_ERR					BIT(8)
#define	DIF_IMSC_CMD					BIT(9)
#define	DIF_IMSC_FRAME					BIT(10)

/* Masked Interrupt Status */
#define	DIF_MIS							MMIO32(DIF_BASE + 0xC8)
#define	DIF_MIS_RXLSREQ					BIT(0)
#define	DIF_MIS_RXSREQ					BIT(1)
#define	DIF_MIS_RXLBREQ					BIT(2)
#define	DIF_MIS_RXBREQ					BIT(3)
#define	DIF_MIS_TXLSREQ					BIT(4)
#define	DIF_MIS_TXSREQ					BIT(5)
#define	DIF_MIS_TXLBREQ					BIT(6)
#define	DIF_MIS_TXBREQ					BIT(7)
#define	DIF_MIS_ERR						BIT(8)

/* Interrupt Clear Register */
#define	DIF_ICR							MMIO32(DIF_BASE + 0xCC)
#define	DIF_ICR_RXLSREQ					BIT(0)
#define	DIF_ICR_RXSREQ					BIT(1)
#define	DIF_ICR_RXLBREQ					BIT(2)
#define	DIF_ICR_RXBREQ					BIT(3)
#define	DIF_ICR_TXLSREQ					BIT(4)
#define	DIF_ICR_TXSREQ					BIT(5)
#define	DIF_ICR_TXLBREQ					BIT(6)
#define	DIF_ICR_TXBREQ					BIT(7)
#define	DIF_ICR_ERR						BIT(8)

/* Interrupt Set Register */
#define	DIF_ISR							MMIO32(DIF_BASE + 0xD0)
#define	DIF_ISR_RXLSREQ					BIT(0)
#define	DIF_ISR_RXSREQ					BIT(1)
#define	DIF_ISR_RXLBREQ					BIT(2)
#define	DIF_ISR_RXBREQ					BIT(3)
#define	DIF_ISR_TXLSREQ					BIT(4)
#define	DIF_ISR_TXSREQ					BIT(5)
#define	DIF_ISR_TXLBREQ					BIT(6)
#define	DIF_ISR_TXBREQ					BIT(7)
#define	DIF_ISR_ERR						BIT(8)

/* DMA Enable */
#define	DIF_DMAE						MMIO32(DIF_BASE + 0xD4)
#define	DIF_DMAE_RXLSREQ				BIT(0)
#define	DIF_DMAE_RXSREQ					BIT(1)
#define	DIF_DMAE_RXLBREQ				BIT(2)
#define	DIF_DMAE_RXBREQ					BIT(3)
#define	DIF_DMAE_TXLSREQ				BIT(4)
#define	DIF_DMAE_TXSREQ					BIT(5)
#define	DIF_DMAE_TXLBREQ				BIT(6)
#define	DIF_DMAE_TXBREQ					BIT(7)

/* Transmission Data Register */
#define	DIF_TXD							MMIO32(DIF_BASE + 0x8000)
#define	DIF_TXD_BYTE0					GENMASK(7, 0)
#define	DIF_TXD_BYTE0_SHIFT				0
#define	DIF_TXD_BYTE1					GENMASK(15, 8)
#define	DIF_TXD_BYTE1_SHIFT				8
#define	DIF_TXD_BYTE2					GENMASK(23, 16)
#define	DIF_TXD_BYTE2_SHIFT				16
#define	DIF_TXD_BYTE3					GENMASK(31, 24)
#define	DIF_TXD_BYTE3_SHIFT				24
#define	DIF_TXD_INBAND_GRACMD			BIT(24)						 // PERREG.INBAND: apply the color matrix to this word
#define	DIF_TXD_INBAND_FORMAT			GENMASK(27, 25)				 // PERREG.INBAND: bus words taken from this TXD word
#define	DIF_TXD_INBAND_FORMAT_SHIFT		25
#define	DIF_TXD_INBAND_FORMAT_OFF		0x0
#define	DIF_TXD_INBAND_FORMAT_1x9BIT	0x2000000
#define	DIF_TXD_INBAND_FORMAT_2x9BIT	0x4000000
#define	DIF_TXD_INBAND_FORMAT_3x9BIT	0x6000000
#define	DIF_TXD_INBAND_FORMAT_1x8BIT	0x8000000
#define	DIF_TXD_INBAND_FORMAT_2x8BIT	0xA000000
#define	DIF_TXD_INBAND_FORMAT_3x8BIT	0xC000000
#define	DIF_TXD_INBAND_FORMAT_4x8BIT	0xE000000
#define	DIF_TXD_INBAND_CS3				BIT(28)						 // PERREG.INBAND: assert CS3 for this word
#define	DIF_TXD_INBAND_CD				BIT(29)						 // PERREG.INBAND: send this word as a command
#define	DIF_TXD_INBAND_CS2				BIT(30)						 // PERREG.INBAND: assert CS2 for this word
#define	DIF_TXD_INBAND_CS1				BIT(31)						 // PERREG.INBAND: assert CS1 for this word

/* Receive Data Register */
#define	DIF_RXD							MMIO32(DIF_BASE + 0xC000)
#define	DIF_RXD_BYTE0					GENMASK(7, 0)
#define	DIF_RXD_BYTE0_SHIFT				0
#define	DIF_RXD_BYTE1					GENMASK(15, 8)
#define	DIF_RXD_BYTE1_SHIFT				8
#define	DIF_RXD_BYTE2					GENMASK(23, 16)
#define	DIF_RXD_BYTE2_SHIFT				16
#define	DIF_RXD_BYTE3					GENMASK(31, 24)
#define	DIF_RXD_BYTE3_SHIFT				24


// MMCI [MOD_NUM=F041, MOD_REV=22, MOD_32BIT=C0]
// Module wrapper for AMBA PL180 (MMC/SD controller)
#define	MMCI_BASE			0xF7300000
#define	MMCI_KERNEL_BASE	(MMCI_BASE + 0x1000)
#define	MMCI_KERNEL_SIZE	0x7000

/* Clock Control Register */
#define	MMCI_CLC			MMIO32(MMCI_BASE + 0x00)

/* Module Identifier Register */
#define	MMCI_ID				MMIO32(MMCI_BASE + 0x08)


// MCI [AMBA PL180]
// ARM PrimeCell Multimedia Card Interface (PL180)
#define	MCI_BASE						0xF7301000
/* Power control register */
#define	MCI_POWER						MMIO32(MCI_BASE + 0x00)
#define	MCI_POWER_CTRL					GENMASK(1, 0)							 // Power supply control
#define	MCI_POWER_CTRL_SHIFT			0
#define	MCI_POWER_CTRL_POWER_OFF		0x0
#define	MCI_POWER_CTRL_RESERVED			0x1
#define	MCI_POWER_CTRL_POWER_UP			0x2
#define	MCI_POWER_CTRL_POWER_ON			0x3
#define	MCI_POWER_VOLTAGE				GENMASK(5, 2)							 // Application-specific output voltage
#define	MCI_POWER_VOLTAGE_SHIFT			2
#define	MCI_POWER_OPENDRAIN				BIT(6)									 // MCICMD output control
#define	MCI_POWER_ROD					BIT(7)									 // Rod control

/* Clock control register */
#define	MCI_CLOCK						MMIO32(MCI_BASE + 0x04)
#define	MCI_CLOCK_CLKDIV				GENMASK(7, 0)							 // Card bus clock divisor: MCICLK frequency = MCLK / [2 * (CLKDIV + 1)]
#define	MCI_CLOCK_CLKDIV_SHIFT			0
#define	MCI_CLOCK_ENABLE				BIT(8)									 // Card bus clock enable
#define	MCI_CLOCK_PWRSAVE				BIT(9)									 // Disable the card bus clock while the bus is idle
#define	MCI_CLOCK_BYPASS				BIT(10)									 // Bypass the clock divider and drive MCICLK from MCLK
#define	MCI_CLOCK_WIDEBUS				BIT(11)									 // Use MCIDAT[3:0] instead of MCIDAT0 only

/* Command argument register */
#define	MCI_ARGUMENT					MMIO32(MCI_BASE + 0x08)
#define	MCI_ARGUMENT_CMDARG				GENMASK(31, 0)							 // Command argument sent to the card
#define	MCI_ARGUMENT_CMDARG_SHIFT		0

/* Command control register */
#define	MCI_COMMAND						MMIO32(MCI_BASE + 0x0C)
#define	MCI_COMMAND_CMDINDEX			GENMASK(5, 0)							 // Command index sent to the card
#define	MCI_COMMAND_CMDINDEX_SHIFT		0
#define	MCI_COMMAND_RESPONSE			BIT(6)									 // Wait for a response
#define	MCI_COMMAND_LONGRSP				BIT(7)									 // Receive a 136-bit response
#define	MCI_COMMAND_INTERRUPT			BIT(8)									 // Disable the command timer and wait for an interrupt request
#define	MCI_COMMAND_PENDING				BIT(9)									 // Wait for CmdPend before sending the command
#define	MCI_COMMAND_ENABLE				BIT(10)									 // Command path state machine enable

/* Response command register */
#define	MCI_RESPCMD						MMIO32(MCI_BASE + 0x10)
#define	MCI_RESPCMD_RESPCMD				GENMASK(5, 0)							 // Command index from the last received response
#define	MCI_RESPCMD_RESPCMD_SHIFT		0

/* Card status bits [31:0] for a short response or [127:96] for a long response */
#define	MCI_RESPONSE0					MMIO32(MCI_BASE + 0x14)
#define	MCI_RESPONSE0_STATUS			GENMASK(31, 0)							 // Card status
#define	MCI_RESPONSE0_STATUS_SHIFT		0

/* Card status bits [95:64] for a long response */
#define	MCI_RESPONSE1					MMIO32(MCI_BASE + 0x18)
#define	MCI_RESPONSE1_STATUS			GENMASK(31, 0)							 // Card status
#define	MCI_RESPONSE1_STATUS_SHIFT		0

/* Card status bits [63:32] for a long response */
#define	MCI_RESPONSE2					MMIO32(MCI_BASE + 0x1C)
#define	MCI_RESPONSE2_STATUS			GENMASK(31, 0)							 // Card status
#define	MCI_RESPONSE2_STATUS_SHIFT		0

/* Card status bits [31:1] for a long response; bit 0 is always zero */
#define	MCI_RESPONSE3					MMIO32(MCI_BASE + 0x20)
#define	MCI_RESPONSE3_STATUS			GENMASK(31, 0)							 // Card status
#define	MCI_RESPONSE3_STATUS_SHIFT		0

/* Data timeout register */
#define	MCI_DATATIMER					MMIO32(MCI_BASE + 0x24)
#define	MCI_DATATIMER_DATATIME			GENMASK(31, 0)							 // Data timeout in card bus clock periods
#define	MCI_DATATIMER_DATATIME_SHIFT	0

/* Data length register */
#define	MCI_DATALENGTH					MMIO32(MCI_BASE + 0x28)
#define	MCI_DATALENGTH_DATALENGTH		GENMASK(15, 0)							 // Number of data bytes to transfer
#define	MCI_DATALENGTH_DATALENGTH_SHIFT	0

/* Data path state machine control register */
#define	MCI_DATACTRL					MMIO32(MCI_BASE + 0x2C)
#define	MCI_DATACTRL_ENABLE				BIT(0)									 // Data transfer enable
#define	MCI_DATACTRL_DIRECTION			BIT(1)									 // Data transfer direction
#define	MCI_DATACTRL_DIRECTION_WRITE	0x0
#define	MCI_DATACTRL_DIRECTION_READ		0x2
#define	MCI_DATACTRL_MODE				BIT(2)									 // Data transfer mode
#define	MCI_DATACTRL_MODE_BLOCK			0x0
#define	MCI_DATACTRL_MODE_STREAM		0x4
#define	MCI_DATACTRL_DMAENABLE			BIT(3)									 // DMA enable
#define	MCI_DATACTRL_BLOCKSIZE			GENMASK(7, 4)							 // Block length as a power of two in bytes; values 12-15 are reserved
#define	MCI_DATACTRL_BLOCKSIZE_SHIFT	4

/* Remaining data counter register */
#define	MCI_DATACNT						MMIO32(MCI_BASE + 0x30)
#define	MCI_DATACNT_DATACOUNT			GENMASK(15, 0)							 // Number of data bytes remaining
#define	MCI_DATACNT_DATACOUNT_SHIFT		0

/* Status register */
#define	MCI_STATUS						MMIO32(MCI_BASE + 0x34)
#define	MCI_STATUS_CMDCRCFAIL			BIT(0)									 // Command response received with a CRC failure
#define	MCI_STATUS_DATACRCFAIL			BIT(1)									 // Data block sent or received with a CRC failure
#define	MCI_STATUS_CMDTIMEOUT			BIT(2)									 // Command response timeout
#define	MCI_STATUS_DATATIMEOUT			BIT(3)									 // Data timeout
#define	MCI_STATUS_TXUNDERRUN			BIT(4)									 // Transmit FIFO underrun error
#define	MCI_STATUS_RXOVERRUN			BIT(5)									 // Receive FIFO overrun error
#define	MCI_STATUS_CMDRESPEND			BIT(6)									 // Command response received with a valid CRC
#define	MCI_STATUS_CMDSENT				BIT(7)									 // Command sent when no response was required
#define	MCI_STATUS_DATAEND				BIT(8)									 // Data counter reached zero
#define	MCI_STATUS_STARTBITERR			BIT(9)									 // Start bit was not detected on all data signals in wide bus mode
#define	MCI_STATUS_DATABLOCKEND			BIT(10)									 // Data block sent or received with a valid CRC
#define	MCI_STATUS_CMDACTIVE			BIT(11)									 // Command transfer is in progress
#define	MCI_STATUS_TXACTIVE				BIT(12)									 // Data transmission is in progress
#define	MCI_STATUS_RXACTIVE				BIT(13)									 // Data reception is in progress
#define	MCI_STATUS_TXFIFOHALFEMPTY		BIT(14)									 // Transmit FIFO is half empty
#define	MCI_STATUS_RXFIFOHALFFULL		BIT(15)									 // Receive FIFO is half full
#define	MCI_STATUS_TXFIFOFULL			BIT(16)									 // Transmit FIFO is full
#define	MCI_STATUS_RXFIFOFULL			BIT(17)									 // Receive FIFO is full
#define	MCI_STATUS_TXFIFOEMPTY			BIT(18)									 // Transmit FIFO is empty
#define	MCI_STATUS_RXFIFOEMPTY			BIT(19)									 // Receive FIFO is empty
#define	MCI_STATUS_TXDATAAVLBL			BIT(20)									 // Data is available in the transmit FIFO
#define	MCI_STATUS_RXDATAAVLBL			BIT(21)									 // Data is available in the receive FIFO

/* Static status flag clear register */
#define	MCI_CLEAR						MMIO32(MCI_BASE + 0x38)
#define	MCI_CLEAR_CMDCRCFAILCLR			BIT(0)									 // Clear CMDCRCFAIL
#define	MCI_CLEAR_DATACRCFAILCLR		BIT(1)									 // Clear DATACRCFAIL
#define	MCI_CLEAR_CMDTIMEOUTCLR			BIT(2)									 // Clear CMDTIMEOUT
#define	MCI_CLEAR_DATATIMEOUTCLR		BIT(3)									 // Clear DATATIMEOUT
#define	MCI_CLEAR_TXUNDERRUNCLR			BIT(4)									 // Clear TXUNDERRUN
#define	MCI_CLEAR_RXOVERRUNCLR			BIT(5)									 // Clear RXOVERRUN
#define	MCI_CLEAR_CMDRESPENDCLR			BIT(6)									 // Clear CMDRESPEND
#define	MCI_CLEAR_CMDSENTCLR			BIT(7)									 // Clear CMDSENT
#define	MCI_CLEAR_DATAENDCLR			BIT(8)									 // Clear DATAEND
#define	MCI_CLEAR_STARTBITERRCLR		BIT(9)									 // Clear STARTBITERR
#define	MCI_CLEAR_DATABLOCKENDCLR		BIT(10)									 // Clear DATABLOCKEND

/* Interrupt 0 mask register */
#define	MCI_MASK0						MMIO32(MCI_BASE + 0x3C)
#define	MCI_MASK0_CMDCRCFAIL			BIT(0)									 // Enable CMDCRCFAIL interrupt
#define	MCI_MASK0_DATACRCFAIL			BIT(1)									 // Enable DATACRCFAIL interrupt
#define	MCI_MASK0_CMDTIMEOUT			BIT(2)									 // Enable CMDTIMEOUT interrupt
#define	MCI_MASK0_DATATIMEOUT			BIT(3)									 // Enable DATATIMEOUT interrupt
#define	MCI_MASK0_TXUNDERRUN			BIT(4)									 // Enable TXUNDERRUN interrupt
#define	MCI_MASK0_RXOVERRUN				BIT(5)									 // Enable RXOVERRUN interrupt
#define	MCI_MASK0_CMDRESPEND			BIT(6)									 // Enable CMDRESPEND interrupt
#define	MCI_MASK0_CMDSENT				BIT(7)									 // Enable CMDSENT interrupt
#define	MCI_MASK0_DATAEND				BIT(8)									 // Enable DATAEND interrupt
#define	MCI_MASK0_STARTBITERR			BIT(9)									 // Enable STARTBITERR interrupt
#define	MCI_MASK0_DATABLOCKEND			BIT(10)									 // Enable DATABLOCKEND interrupt
#define	MCI_MASK0_CMDACTIVE				BIT(11)									 // Enable CMDACTIVE interrupt
#define	MCI_MASK0_TXACTIVE				BIT(12)									 // Enable TXACTIVE interrupt
#define	MCI_MASK0_RXACTIVE				BIT(13)									 // Enable RXACTIVE interrupt
#define	MCI_MASK0_TXFIFOHALFEMPTY		BIT(14)									 // Enable TXFIFOHALFEMPTY interrupt
#define	MCI_MASK0_RXFIFOHALFFULL		BIT(15)									 // Enable RXFIFOHALFFULL interrupt
#define	MCI_MASK0_TXFIFOFULL			BIT(16)									 // Enable TXFIFOFULL interrupt
#define	MCI_MASK0_RXFIFOFULL			BIT(17)									 // Enable RXFIFOFULL interrupt
#define	MCI_MASK0_TXFIFOEMPTY			BIT(18)									 // Enable TXFIFOEMPTY interrupt
#define	MCI_MASK0_RXFIFOEMPTY			BIT(19)									 // Enable RXFIFOEMPTY interrupt
#define	MCI_MASK0_TXDATAAVLBL			BIT(20)									 // Enable TXDATAAVLBL interrupt
#define	MCI_MASK0_RXDATAAVLBL			BIT(21)									 // Enable RXDATAAVLBL interrupt

/* Interrupt 1 mask register */
#define	MCI_MASK1						MMIO32(MCI_BASE + 0x40)
#define	MCI_MASK1_CMDCRCFAIL			BIT(0)									 // Enable CMDCRCFAIL interrupt
#define	MCI_MASK1_DATACRCFAIL			BIT(1)									 // Enable DATACRCFAIL interrupt
#define	MCI_MASK1_CMDTIMEOUT			BIT(2)									 // Enable CMDTIMEOUT interrupt
#define	MCI_MASK1_DATATIMEOUT			BIT(3)									 // Enable DATATIMEOUT interrupt
#define	MCI_MASK1_TXUNDERRUN			BIT(4)									 // Enable TXUNDERRUN interrupt
#define	MCI_MASK1_RXOVERRUN				BIT(5)									 // Enable RXOVERRUN interrupt
#define	MCI_MASK1_CMDRESPEND			BIT(6)									 // Enable CMDRESPEND interrupt
#define	MCI_MASK1_CMDSENT				BIT(7)									 // Enable CMDSENT interrupt
#define	MCI_MASK1_DATAEND				BIT(8)									 // Enable DATAEND interrupt
#define	MCI_MASK1_STARTBITERR			BIT(9)									 // Enable STARTBITERR interrupt
#define	MCI_MASK1_DATABLOCKEND			BIT(10)									 // Enable DATABLOCKEND interrupt
#define	MCI_MASK1_CMDACTIVE				BIT(11)									 // Enable CMDACTIVE interrupt
#define	MCI_MASK1_TXACTIVE				BIT(12)									 // Enable TXACTIVE interrupt
#define	MCI_MASK1_RXACTIVE				BIT(13)									 // Enable RXACTIVE interrupt
#define	MCI_MASK1_TXFIFOHALFEMPTY		BIT(14)									 // Enable TXFIFOHALFEMPTY interrupt
#define	MCI_MASK1_RXFIFOHALFFULL		BIT(15)									 // Enable RXFIFOHALFFULL interrupt
#define	MCI_MASK1_TXFIFOFULL			BIT(16)									 // Enable TXFIFOFULL interrupt
#define	MCI_MASK1_RXFIFOFULL			BIT(17)									 // Enable RXFIFOFULL interrupt
#define	MCI_MASK1_TXFIFOEMPTY			BIT(18)									 // Enable TXFIFOEMPTY interrupt
#define	MCI_MASK1_RXFIFOEMPTY			BIT(19)									 // Enable RXFIFOEMPTY interrupt
#define	MCI_MASK1_TXDATAAVLBL			BIT(20)									 // Enable TXDATAAVLBL interrupt
#define	MCI_MASK1_RXDATAAVLBL			BIT(21)									 // Enable RXDATAAVLBL interrupt

/* Secure Digital memory card select register */
#define	MCI_SELECT						MMIO32(MCI_BASE + 0x44)
#define	MCI_SELECT_SDCARD				GENMASK(3, 0)							 // Secure Digital memory card address
#define	MCI_SELECT_SDCARD_SHIFT			0

/* FIFO counter register */
#define	MCI_FIFOCNT						MMIO32(MCI_BASE + 0x48)
#define	MCI_FIFOCNT_DATACOUNT			GENMASK(14, 0)							 // Number of FIFO words remaining
#define	MCI_FIFOCNT_DATACOUNT_SHIFT		0

/* Data FIFO register */
#define	MCI_FIFO(n)						MMIO32(MCI_BASE + 0x80 + ((n) * 0x4))
#define	MCI_FIFO_DATA					GENMASK(31, 0)							 // FIFO data
#define	MCI_FIFO_DATA_SHIFT				0

/* Test control register */
#define	MCI_TCR							MMIO32(MCI_BASE + 0x100)
#define	MCI_TCR_ITEN					BIT(0)									 // Integration test enable
#define	MCI_TCR_FIFOTEST				GENMASK(2, 1)							 // FIFO test mode
#define	MCI_TCR_FIFOTEST_SHIFT			1
#define	MCI_TCR_FIFOTEST_NORMAL			0x0
#define	MCI_TCR_FIFOTEST_DIRECT			0x2
#define	MCI_TCR_FIFOTEST_RESERVED		0x4
#define	MCI_TCR_FIFOTEST_LOOPBACK		0x6
#define	MCI_TCR_REGTEST					BIT(3)									 // Bypass register hardware protection

/* Integration test input register */
#define	MCI_ITIP						MMIO32(MCI_BASE + 0x104)
#define	MCI_ITIP_DMACLR					BIT(0)									 // DMA clear input test value
#define	MCI_ITIP_DATIN					GENMASK(4, 1)							 // Card data input values
#define	MCI_ITIP_DATIN_SHIFT			1
#define	MCI_ITIP_CMDIN					BIT(5)									 // Card command input value

/* Integration test output register */
#define	MCI_ITOP						MMIO32(MCI_BASE + 0x108)
#define	MCI_ITOP_INTR0					BIT(0)									 // Interrupt 0 output test value
#define	MCI_ITOP_INTR1					BIT(1)									 // Interrupt 1 output test value
#define	MCI_ITOP_DMASREQ				BIT(2)									 // DMA single request output test value
#define	MCI_ITOP_DMABREQ				BIT(3)									 // DMA burst request output test value
#define	MCI_ITOP_DMALSREQ				BIT(4)									 // DMA last single request output test value
#define	MCI_ITOP_DMALBREQ				BIT(5)									 // DMA last burst request output test value
#define	MCI_ITOP_DATOUT					GENMASK(9, 6)							 // Card data output test values
#define	MCI_ITOP_DATOUT_SHIFT			6
#define	MCI_ITOP_CMDOUT					BIT(10)									 // Card command output test value
#define	MCI_ITOP_POWER					BIT(11)									 // Card power output test value

/* Peripheral identification register 0 */
#define	MCI_PERIPH_ID0					MMIO32(MCI_BASE + 0xFE0)

/* Peripheral identification register 1 */
#define	MCI_PERIPH_ID1					MMIO32(MCI_BASE + 0xFE4)

/* Peripheral identification register 2 */
#define	MCI_PERIPH_ID2					MMIO32(MCI_BASE + 0xFE8)

/* Peripheral identification register 3 */
#define	MCI_PERIPH_ID3					MMIO32(MCI_BASE + 0xFEC)

/* PrimeCell identification register 0 */
#define	MCI_PCELL_ID0					MMIO32(MCI_BASE + 0xFF0)

/* PrimeCell identification register 1 */
#define	MCI_PCELL_ID1					MMIO32(MCI_BASE + 0xFF4)

/* PrimeCell identification register 2 */
#define	MCI_PCELL_ID2					MMIO32(MCI_BASE + 0xFF8)

/* PrimeCell identification register 3 */
#define	MCI_PCELL_ID3					MMIO32(MCI_BASE + 0xFFC)


// USIF [MOD_NUM=F051, MOD_REV=12, MOD_32BIT=C0]
// Universal Serial Interface
#define	USIF_BASE						0xF7500000
/* Clock Control Register */
#define	USIF_CLC						MMIO32(USIF_BASE + 0x00)

/* Identification Register */
#define	USIF_ID							MMIO32(USIF_BASE + 0x08)

/* Run Control Register */
#define	USIF_RUNCTRL					MMIO32(USIF_BASE + 0x10)
#define	USIF_RUNCTRL_RUN				BIT(0)						 // Run the interface; clearing flushes both FIFOs

/* Modem Status Set Register */
#define	USIF_MSS_SET					MMIO32(USIF_BASE + 0x14)
#define	USIF_MSS_SET_FCO				BIT(0)						 // Assert the flow-control (RTS) output
#define	USIF_MSS_SET_DSR				BIT(3)						 // Assert the DSR output
#define	USIF_MSS_SET_DCD				BIT(4)						 // Assert the DCD output
#define	USIF_MSS_SET_RI					BIT(5)						 // Assert the RI output

/* Modem Status Clear Register */
#define	USIF_MSS_CLR					MMIO32(USIF_BASE + 0x18)
#define	USIF_MSS_CLR_FCO				BIT(0)						 // Deassert the flow-control (RTS) output
#define	USIF_MSS_CLR_DSR				BIT(3)						 // Deassert the DSR output
#define	USIF_MSS_CLR_DCD				BIT(4)						 // Deassert the DCD output
#define	USIF_MSS_CLR_RI					BIT(5)						 // Deassert the RI output

/* Mode Configuration Register (writable only while stopped) */
#define	USIF_MODE_CFG					MMIO32(USIF_BASE + 0x1C)
#define	USIF_MODE_CFG_SYNC				BIT(0)						 // Synchronous (SPI) mode
#define	USIF_MODE_CFG_MA				BIT(1)						 // Master mode
#define	USIF_MODE_CFG_RXEN				BIT(2)						 // Enable the receiver
#define	USIF_MODE_CFG_LB				BIT(4)						 // Loop the transmitter back to the receiver
#define	USIF_MODE_CFG_ECH				BIT(5)						 // Echo received data to the transmitter
#define	USIF_MODE_CFG_TXINV				BIT(6)						 // Invert the TX line
#define	USIF_MODE_CFG_RXINV				BIT(7)						 // Invert the RX line
#define	USIF_MODE_CFG_SCFRC				BIT(8)						 // Force the shift clock
#define	USIF_MODE_CFG_SCPOL				BIT(9)						 // Shift clock polarity
#define	USIF_MODE_CFG_SCPH				BIT(10)						 // Shift clock phase
#define	USIF_MODE_CFG_TXIDLE			BIT(11)						 // TX line level while idle
#define	USIF_MODE_CFG_ABEN				BIT(12)						 // Enable autobaud detection
#define	USIF_MODE_CFG_EQU				BIT(14)						 // Equalize received bits

/* Protocol Configuration Register (writable only while stopped) */
#define	USIF_PRTC_CFG					MMIO32(USIF_BASE + 0x20)
#define	USIF_PRTC_CFG_CLEN				GENMASK(4, 0)				 // Character length in bits
#define	USIF_PRTC_CFG_CLEN_SHIFT		0
#define	USIF_PRTC_CFG_HD				BIT(7)						 // Half-duplex mode
#define	USIF_PRTC_CFG_PAR				BIT(8)						 // Enable parity
#define	USIF_PRTC_CFG_ODD				BIT(9)						 // Odd parity
#define	USIF_PRTC_CFG_ERRFE				BIT(10)						 // Report framing errors
#define	USIF_PRTC_CFG_STP2				BIT(12)						 // Two stop bits
#define	USIF_PRTC_CFG_RESWKUP			BIT(13)						 // Restart reception on wake-up
#define	USIF_PRTC_CFG_FCIEN				BIT(16)						 // Hold transmission while the CTS input is inactive
#define	USIF_PRTC_CFG_FCOEN				BIT(17)						 // Drive RTS from the RX FIFO level
#define	USIF_PRTC_CFG_FCIINV			BIT(18)						 // Invert the CTS input
#define	USIF_PRTC_CFG_FCOTL				GENMASK(25, 20)				 // RX FIFO level that deasserts RTS
#define	USIF_PRTC_CFG_FCOTL_SHIFT		20
#define	USIF_PRTC_CFG_SLIPEN			BIT(28)						 // Enable SLIP framing

/* Baud Rate Counter Register (writable only while stopped) */
#define	USIF_BC_CFG						MMIO32(USIF_BASE + 0x28)
#define	USIF_BC_CFG_BCRV				GENMASK(12, 0)				 // Bit time = 16 * (BCRV + 1) fractional-divider clocks
#define	USIF_BC_CFG_BCRV_SHIFT			0

/* Fractional Divider Register (writable only while stopped) */
#define	USIF_FDIV_CFG					MMIO32(USIF_BASE + 0x2C)
#define	USIF_FDIV_CFG_INC				GENMASK(8, 0)				 // Increment of the fractional divider
#define	USIF_FDIV_CFG_INC_SHIFT			0
#define	USIF_FDIV_CFG_DEC				GENMASK(31, 16)				 // Decrement of the fractional divider
#define	USIF_FDIV_CFG_DEC_SHIFT			16

/* RX Inter-Character Timeout Register (writable only while stopped) */
#define	USIF_ICTMO_CFG					MMIO32(USIF_BASE + 0x30)
#define	USIF_ICTMO_CFG_TMO				GENMASK(15, 0)				 // Idle time that ends a received packet
#define	USIF_ICTMO_CFG_TMO_SHIFT		0

/* Modem Status Register */
#define	USIF_MSS_STAT					MMIO32(USIF_BASE + 0x34)
#define	USIF_MSS_STAT_FCO				BIT(0)						 // Flow-control (RTS) output state
#define	USIF_MSS_STAT_FCI				BIT(1)						 // Flow-control (CTS) input state after FCIINV

/* TX FIFO Configuration Register (writable only while stopped) */
#define	USIF_TXFIFO_CFG					MMIO32(USIF_BASE + 0x38)
#define	USIF_TXFIFO_CFG_TXBS			GENMASK(1, 0)				 // TX burst size
#define	USIF_TXFIFO_CFG_TXBS_SHIFT		0
#define	USIF_TXFIFO_CFG_TXBS_1_WORD		0x0
#define	USIF_TXFIFO_CFG_TXBS_2_WORD		0x1
#define	USIF_TXFIFO_CFG_TXBS_4_WORD		0x2
#define	USIF_TXFIFO_CFG_TXFA			GENMASK(9, 8)				 // Characters per TX FIFO word
#define	USIF_TXFIFO_CFG_TXFA_SHIFT		8
#define	USIF_TXFIFO_CFG_TXFA_1			0x0
#define	USIF_TXFIFO_CFG_TXFA_2			0x100
#define	USIF_TXFIFO_CFG_TXFA_4			0x200
#define	USIF_TXFIFO_CFG_TXFC			BIT(16)						 // TX FIFO controls the transfer flow

/* Transmit Packet Size Register */
#define	USIF_TPS_CTRL					MMIO32(USIF_BASE + 0x3C)
#define	USIF_TPS_CTRL_TPS				GENMASK(13, 0)				 // Characters in the next TX packet
#define	USIF_TPS_CTRL_TPS_SHIFT			0

/* TX FIFO Status Register */
#define	USIF_TXFIFO_STAT				MMIO32(USIF_BASE + 0x40)
#define	USIF_TXFIFO_STAT_TXFFS			GENMASK(4, 0)				 // Filled TX FIFO stages
#define	USIF_TXFIFO_STAT_TXFFS_SHIFT	0
#define	USIF_TXFIFO_STAT_TXBUSY			BIT(8)						 // Transmitter is shifting a character

/* RX FIFO Configuration Register (writable only while stopped) */
#define	USIF_RXFIFO_CFG					MMIO32(USIF_BASE + 0x44)
#define	USIF_RXFIFO_CFG_RXBS			GENMASK(1, 0)				 // RX burst size
#define	USIF_RXFIFO_CFG_RXBS_SHIFT		0
#define	USIF_RXFIFO_CFG_RXBS_1_WORD		0x0
#define	USIF_RXFIFO_CFG_RXBS_2_WORD		0x1
#define	USIF_RXFIFO_CFG_RXBS_4_WORD		0x2
#define	USIF_RXFIFO_CFG_RXFA			GENMASK(9, 8)				 // Characters per RX FIFO word
#define	USIF_RXFIFO_CFG_RXFA_SHIFT		8
#define	USIF_RXFIFO_CFG_RXFA_1			0x0
#define	USIF_RXFIFO_CFG_RXFA_2			0x100
#define	USIF_RXFIFO_CFG_RXFA_4			0x200
#define	USIF_RXFIFO_CFG_RXFC			BIT(16)						 // RX FIFO controls the transfer flow

/* Maximum Receive Packet Size Register */
#define	USIF_MRPS_CTRL					MMIO32(USIF_BASE + 0x48)
#define	USIF_MRPS_CTRL_MRPS				GENMASK(13, 0)				 // Characters that end the RX packet
#define	USIF_MRPS_CTRL_MRPS_SHIFT		0

/* Received Packet Size Register */
#define	USIF_RPS_STAT					MMIO32(USIF_BASE + 0x4C)
#define	USIF_RPS_STAT_RPS				GENMASK(13, 0)				 // Characters in the last RX packet
#define	USIF_RPS_STAT_RPS_SHIFT			0

/* RX FIFO Status Register */
#define	USIF_RXFIFO_STAT				MMIO32(USIF_BASE + 0x50)
#define	USIF_RXFIFO_STAT_RXFFS			GENMASK(4, 0)				 // Filled RX FIFO stages
#define	USIF_RXFIFO_STAT_RXFFS_SHIFT	0

/* Error Interrupt Mask Register */
#define	USIF_ERRIRQSM					MMIO32(USIF_BASE + 0x60)
#define	USIF_ERRIRQSM_RXFUFL			BIT(0)						 // RX FIFO underflow
#define	USIF_ERRIRQSM_RXFOFL			BIT(1)						 // RX FIFO overflow

/* Error Interrupt Raw Status Register */
#define	USIF_ERRIRQSS					MMIO32(USIF_BASE + 0x64)
#define	USIF_ERRIRQSS_RXFUFL			BIT(0)						 // RX FIFO underflow
#define	USIF_ERRIRQSS_RXFOFL			BIT(1)						 // RX FIFO overflow

/* Error Interrupt Clear Register */
#define	USIF_ERRIRQSC					MMIO32(USIF_BASE + 0x68)
#define	USIF_ERRIRQSC_RXFUFL			BIT(0)						 // RX FIFO underflow
#define	USIF_ERRIRQSC_RXFOFL			BIT(1)						 // RX FIFO overflow

/* Protocol Interrupt Mask Register */
#define	USIF_PIRQSM						MMIO32(USIF_BASE + 0x70)
#define	USIF_PIRQSM_FCI					BIT(1)						 // Flow-control (CTS) input changed
#define	USIF_PIRQSM_TXEND				BIT(6)						 // Transmit packet completed
#define	USIF_PIRQSM_RXEND				BIT(7)						 // Receive packet completed

/* Protocol Interrupt Raw Status Register */
#define	USIF_PIRQSS						MMIO32(USIF_BASE + 0x74)
#define	USIF_PIRQSS_FCI					BIT(1)						 // Flow-control (CTS) input changed
#define	USIF_PIRQSS_TXEND				BIT(6)						 // Transmit packet completed
#define	USIF_PIRQSS_RXEND				BIT(7)						 // Receive packet completed

/* Protocol Interrupt Clear Register */
#define	USIF_PIRQSC						MMIO32(USIF_BASE + 0x78)
#define	USIF_PIRQSC_FCI					BIT(1)						 // Flow-control (CTS) input changed
#define	USIF_PIRQSC_TXEND				BIT(6)						 // Transmit packet completed
#define	USIF_PIRQSC_RXEND				BIT(7)						 // Receive packet completed

/* Raw Interrupt Status Register */
#define	USIF_RIS						MMIO32(USIF_BASE + 0x80)
#define	USIF_RIS_RXLSREQ				BIT(0)						 // RX last single request
#define	USIF_RIS_RXSREQ					BIT(1)						 // RX single request
#define	USIF_RIS_RXLBREQ				BIT(2)						 // RX last burst request
#define	USIF_RIS_RXBREQ					BIT(3)						 // RX burst request
#define	USIF_RIS_TXLSREQ				BIT(4)						 // TX last single request
#define	USIF_RIS_TXSREQ					BIT(5)						 // TX single request
#define	USIF_RIS_TXLBREQ				BIT(6)						 // TX last burst request
#define	USIF_RIS_TXBREQ					BIT(7)						 // TX burst request
#define	USIF_RIS_AB						BIT(8)						 // Autobaud detection
#define	USIF_RIS_ERR					BIT(9)						 // Error group (ERRIRQSS & ERRIRQSM)
#define	USIF_RIS_PIRQ					BIT(10)						 // Protocol group (PIRQSS & PIRQSM)

/* Interrupt Mask Control Register */
#define	USIF_IMSC						MMIO32(USIF_BASE + 0x84)
#define	USIF_IMSC_RXLSREQ				BIT(0)						 // RX last single request
#define	USIF_IMSC_RXSREQ				BIT(1)						 // RX single request
#define	USIF_IMSC_RXLBREQ				BIT(2)						 // RX last burst request
#define	USIF_IMSC_RXBREQ				BIT(3)						 // RX burst request
#define	USIF_IMSC_TXLSREQ				BIT(4)						 // TX last single request
#define	USIF_IMSC_TXSREQ				BIT(5)						 // TX single request
#define	USIF_IMSC_TXLBREQ				BIT(6)						 // TX last burst request
#define	USIF_IMSC_TXBREQ				BIT(7)						 // TX burst request
#define	USIF_IMSC_AB					BIT(8)						 // Autobaud detection
#define	USIF_IMSC_ERR					BIT(9)						 // Error group (ERRIRQSS & ERRIRQSM)
#define	USIF_IMSC_PIRQ					BIT(10)						 // Protocol group (PIRQSS & PIRQSM)

/* Masked Interrupt Status Register */
#define	USIF_MIS						MMIO32(USIF_BASE + 0x88)
#define	USIF_MIS_RXLSREQ				BIT(0)						 // RX last single request
#define	USIF_MIS_RXSREQ					BIT(1)						 // RX single request
#define	USIF_MIS_RXLBREQ				BIT(2)						 // RX last burst request
#define	USIF_MIS_RXBREQ					BIT(3)						 // RX burst request
#define	USIF_MIS_TXLSREQ				BIT(4)						 // TX last single request
#define	USIF_MIS_TXSREQ					BIT(5)						 // TX single request
#define	USIF_MIS_TXLBREQ				BIT(6)						 // TX last burst request
#define	USIF_MIS_TXBREQ					BIT(7)						 // TX burst request
#define	USIF_MIS_AB						BIT(8)						 // Autobaud detection
#define	USIF_MIS_ERR					BIT(9)						 // Error group (ERRIRQSS & ERRIRQSM)
#define	USIF_MIS_PIRQ					BIT(10)						 // Protocol group (PIRQSS & PIRQSM)

/* Interrupt Clear Register (ERR and PIRQ clear through their groups) */
#define	USIF_ICR						MMIO32(USIF_BASE + 0x8C)
#define	USIF_ICR_RXLSREQ				BIT(0)						 // RX last single request
#define	USIF_ICR_RXSREQ					BIT(1)						 // RX single request
#define	USIF_ICR_RXLBREQ				BIT(2)						 // RX last burst request
#define	USIF_ICR_RXBREQ					BIT(3)						 // RX burst request
#define	USIF_ICR_TXLSREQ				BIT(4)						 // TX last single request
#define	USIF_ICR_TXSREQ					BIT(5)						 // TX single request
#define	USIF_ICR_TXLBREQ				BIT(6)						 // TX last burst request
#define	USIF_ICR_TXBREQ					BIT(7)						 // TX burst request
#define	USIF_ICR_AB						BIT(8)						 // Autobaud detection
#define	USIF_ICR_ERR					BIT(9)						 // Error group (ERRIRQSS & ERRIRQSM)
#define	USIF_ICR_PIRQ					BIT(10)						 // Protocol group (PIRQSS & PIRQSM)

/* Interrupt Set Register */
#define	USIF_ISR						MMIO32(USIF_BASE + 0x90)
#define	USIF_ISR_RXLSREQ				BIT(0)						 // RX last single request
#define	USIF_ISR_RXSREQ					BIT(1)						 // RX single request
#define	USIF_ISR_RXLBREQ				BIT(2)						 // RX last burst request
#define	USIF_ISR_RXBREQ					BIT(3)						 // RX burst request
#define	USIF_ISR_TXLSREQ				BIT(4)						 // TX last single request
#define	USIF_ISR_TXSREQ					BIT(5)						 // TX single request
#define	USIF_ISR_TXLBREQ				BIT(6)						 // TX last burst request
#define	USIF_ISR_TXBREQ					BIT(7)						 // TX burst request
#define	USIF_ISR_AB						BIT(8)						 // Autobaud detection
#define	USIF_ISR_ERR					BIT(9)						 // Error group (ERRIRQSS & ERRIRQSM)
#define	USIF_ISR_PIRQ					BIT(10)						 // Protocol group (PIRQSS & PIRQSM)

/* DMA Request Enable Register */
#define	USIF_DMAE						MMIO32(USIF_BASE + 0x94)
#define	USIF_DMAE_RXLSREQ				BIT(0)						 // RX last single request
#define	USIF_DMAE_RXSREQ				BIT(1)						 // RX single request
#define	USIF_DMAE_RXLBREQ				BIT(2)						 // RX last burst request
#define	USIF_DMAE_RXBREQ				BIT(3)						 // RX burst request
#define	USIF_DMAE_TXLSREQ				BIT(4)						 // TX last single request
#define	USIF_DMAE_TXSREQ				BIT(5)						 // TX single request
#define	USIF_DMAE_TXLBREQ				BIT(6)						 // TX last burst request
#define	USIF_DMAE_TXBREQ				BIT(7)						 // TX burst request

/* Transmission Data Register */
#define	USIF_TXD						MMIO32(USIF_BASE + 0x4000)

/* Reception Data Register */
#define	USIF_RXD						MMIO32(USIF_BASE + 0x8000)


// I2C [MOD_NUM=F057, MOD_REV=12, MOD_32BIT=C0]
// New I2C interface (see I2C in TC27x datasheet)
#define	I2C_BASE							0xF7600000
/* Clock Control Register */
#define	I2C_CLC								MMIO32(I2C_BASE + 0x00)

/* Module Identifier Register */
#define	I2C_ID								MMIO32(I2C_BASE + 0x08)

/* RUN Control Register */
#define	I2C_RUNCTRL							MMIO32(I2C_BASE + 0x10)
#define	I2C_RUNCTRL_RUN						BIT(0)						 // Enable I2C-bus Interface

/* End Data Control Register */
#define	I2C_ENDDCTRL						MMIO32(I2C_BASE + 0x14)
#define	I2C_ENDDCTRL_SETRSC					BIT(0)						 // Set Restart Condition
#define	I2C_ENDDCTRL_SETEND					BIT(1)						 // Set End of Transmission

/* Fractional Divider Configuration Register */
#define	I2C_FDIVCFG							MMIO32(I2C_BASE + 0x18)
#define	I2C_FDIVCFG_DEC						GENMASK(10, 0)				 // Decrement Value of Fractional Divider
#define	I2C_FDIVCFG_DEC_SHIFT				0
#define	I2C_FDIVCFG_INC						GENMASK(23, 16)				 // Increment Value of Fractional Divider
#define	I2C_FDIVCFG_INC_SHIFT				16

/* Fractional Divider High-speed Mode Configuration Register */
#define	I2C_FDIVHIGHCFG						MMIO32(I2C_BASE + 0x1C)
#define	I2C_FDIVHIGHCFG_DEC					GENMASK(10, 0)				 // Decrement Value of Fractional Divider
#define	I2C_FDIVHIGHCFG_DEC_SHIFT			0
#define	I2C_FDIVHIGHCFG_INC					GENMASK(23, 16)				 // Increment Value of Fractional Divider
#define	I2C_FDIVHIGHCFG_INC_SHIFT			16

/* Address Configuration Register */
#define	I2C_ADDRCFG							MMIO32(I2C_BASE + 0x20)
#define	I2C_ADDRCFG_ADR						GENMASK(9, 0)				 // I2C-bus Device Address (slave)
#define	I2C_ADDRCFG_ADR_SHIFT				0
#define	I2C_ADDRCFG_TBAM					BIT(16)						 // Ten Bit Address Mode
#define	I2C_ADDRCFG_GCE						BIT(17)						 // General Call Enable
#define	I2C_ADDRCFG_MCE						BIT(18)						 // Master Code Enable
#define	I2C_ADDRCFG_MnS						BIT(19)						 // Master / not Slave
#define	I2C_ADDRCFG_SONA					BIT(20)						 // Stop on Not-acknowledge
#define	I2C_ADDRCFG_SOPE					BIT(21)						 // Stop on Packet End

/* Bus Status Register */
#define	I2C_BUSSTAT							MMIO32(I2C_BASE + 0x24)
#define	I2C_BUSSTAT_BS						GENMASK(1, 0)				 // Bus Status
#define	I2C_BUSSTAT_BS_SHIFT				0
#define	I2C_BUSSTAT_BS_FREE					0x0
#define	I2C_BUSSTAT_BS_BUSY_OTHER_MASTER	0x1
#define	I2C_BUSSTAT_BS_BUSY_MASTER			0x2
#define	I2C_BUSSTAT_BS_BUSY_SLAVE			0x3
#define	I2C_BUSSTAT_RnW						BIT(2)						 // Read/not Write

/* FIFO Configuration Register */
#define	I2C_FIFOCFG							MMIO32(I2C_BASE + 0x28)
#define	I2C_FIFOCFG_RXBS					GENMASK(1, 0)				 // RX Burst Size
#define	I2C_FIFOCFG_RXBS_SHIFT				0
#define	I2C_FIFOCFG_RXBS_1_WORD				0x0
#define	I2C_FIFOCFG_RXBS_2_WORD				0x1
#define	I2C_FIFOCFG_RXBS_4_WORD				0x2
#define	I2C_FIFOCFG_TXBS					GENMASK(5, 4)				 // TX Burst Size
#define	I2C_FIFOCFG_TXBS_SHIFT				4
#define	I2C_FIFOCFG_TXBS_1_WORD				0x0
#define	I2C_FIFOCFG_TXBS_2_WORD				0x10
#define	I2C_FIFOCFG_TXBS_4_WORD				0x20
#define	I2C_FIFOCFG_RXFA					GENMASK(9, 8)				 // RX FIFO Alignment
#define	I2C_FIFOCFG_RXFA_SHIFT				8
#define	I2C_FIFOCFG_RXFA_1					0x0
#define	I2C_FIFOCFG_RXFA_2					0x100
#define	I2C_FIFOCFG_RXFA_4					0x200
#define	I2C_FIFOCFG_TXFA					GENMASK(13, 12)				 // TX FIFO Alignment
#define	I2C_FIFOCFG_TXFA_SHIFT				12
#define	I2C_FIFOCFG_TXFA_1					0x0
#define	I2C_FIFOCFG_TXFA_2					0x1000
#define	I2C_FIFOCFG_TXFA_4					0x2000
#define	I2C_FIFOCFG_RXFC					BIT(16)						 // RX FIFO Flow Control
#define	I2C_FIFOCFG_TXFC					BIT(17)						 // TX FIFO Flow Control

/* Maximum Received Packet Size Control Register */
#define	I2C_MRPSCTRL						MMIO32(I2C_BASE + 0x2C)
#define	I2C_MRPSCTRL_MRPS					GENMASK(13, 0)				 // Maximum Received Packet Size
#define	I2C_MRPSCTRL_MRPS_SHIFT				0

/* Received Packet Size Status Register */
#define	I2C_RPSSTAT							MMIO32(I2C_BASE + 0x30)
#define	I2C_RPSSTAT_RPS						GENMASK(13, 0)				 // Received Packet Size
#define	I2C_RPSSTAT_RPS_SHIFT				0

/* Transmit Packet Size Control Register */
#define	I2C_TPSCTRL							MMIO32(I2C_BASE + 0x34)
#define	I2C_TPSCTRL_TPS						GENMASK(13, 0)				 // Transmit Packet Size
#define	I2C_TPSCTRL_TPS_SHIFT				0

/* Filled FIFO Stages Status Register */
#define	I2C_FFSSTAT							MMIO32(I2C_BASE + 0x38)
#define	I2C_FFSSTAT_FFS						GENMASK(5, 0)				 // Filled FIFO Stages
#define	I2C_FFSSTAT_FFS_SHIFT				0

/* Timing Configuration Register */
#define	I2C_TIMCFG							MMIO32(I2C_BASE + 0x40)
#define	I2C_TIMCFG_SDA_DEL_HD_DAT			GENMASK(5, 0)				 // SDA Delay Stages for Data Hold Time
#define	I2C_TIMCFG_SDA_DEL_HD_DAT_SHIFT		0
#define	I2C_TIMCFG_HS_SDA_DEL_HD_DAT		GENMASK(8, 6)				 // SDA Delay Stages for Data Hold Time in Highspeed Mode
#define	I2C_TIMCFG_HS_SDA_DEL_HD_DAT_SHIFT	6
#define	I2C_TIMCFG_SCL_DEL_HD_STA			GENMASK(11, 9)				 // SCL Delay Stages for Hold Time Start (Restart) Bit
#define	I2C_TIMCFG_SCL_DEL_HD_STA_SHIFT		9
#define	I2C_TIMCFG_EN_SCL_LOW_LEN			BIT(14)						 // Enable Direct Configuration of SCL Low Period Length in Fast Mode
#define	I2C_TIMCFG_FS_SCL_LOW				BIT(15)						 // Set Fast Mode SCL Low Period Timing
#define	I2C_TIMCFG_HS_SDA_DEL				GENMASK(18, 16)				 // SDA Delay Stages for Start/Stop bit in Highspeed Mode
#define	I2C_TIMCFG_HS_SDA_DEL_SHIFT			16
#define	I2C_TIMCFG_SCL_LOW_LEN				GENMASK(31, 24)				 // SCL Low Length in Fast Mode
#define	I2C_TIMCFG_SCL_LOW_LEN_SHIFT		24

/* Error Interrupt Request Source Mask Register */
#define	I2C_ERRIRQSM						MMIO32(I2C_BASE + 0x60)
#define	I2C_ERRIRQSM_RXF_UFL				BIT(0)						 // RX FIFO Underflow
#define	I2C_ERRIRQSM_RXF_OFL				BIT(1)						 // RX FIFO Overflow
#define	I2C_ERRIRQSM_TXF_UFL				BIT(2)						 // TX FIFO Underflow
#define	I2C_ERRIRQSM_TXF_OFL				BIT(3)						 // TX FIFO Overflow

/* Error Interrupt Request Source Status Register */
#define	I2C_ERRIRQSS						MMIO32(I2C_BASE + 0x64)
#define	I2C_ERRIRQSS_RXF_UFL				BIT(0)						 // RX FIFO Underflow
#define	I2C_ERRIRQSS_RXF_OFL				BIT(1)						 // RX FIFO Overflow
#define	I2C_ERRIRQSS_TXF_UFL				BIT(2)						 // TX FIFO Underflow
#define	I2C_ERRIRQSS_TXF_OFL				BIT(3)						 // TX FIFO Overflow

/* Error Interrupt Request Source Clear Register */
#define	I2C_ERRIRQSC						MMIO32(I2C_BASE + 0x68)
#define	I2C_ERRIRQSC_RXF_UFL				BIT(0)						 // RX FIFO Underflow
#define	I2C_ERRIRQSC_RXF_OFL				BIT(1)						 // RX FIFO Overflow
#define	I2C_ERRIRQSC_TXF_UFL				BIT(2)						 // TX FIFO Underflow
#define	I2C_ERRIRQSC_TXF_OFL				BIT(3)						 // TX FIFO Overflow

/* Protocol Interrupt Request Source Mask Register */
#define	I2C_PIRQSM							MMIO32(I2C_BASE + 0x70)
#define	I2C_PIRQSM_AM						BIT(0)						 // Address Match
#define	I2C_PIRQSM_GC						BIT(1)						 // General Call
#define	I2C_PIRQSM_MC						BIT(2)						 // Master Code
#define	I2C_PIRQSM_AL						BIT(3)						 // Arbitration Lost
#define	I2C_PIRQSM_NACK						BIT(4)						 // Not-acknowledge Received
#define	I2C_PIRQSM_TX_END					BIT(5)						 // Transmission End
#define	I2C_PIRQSM_RX						BIT(6)						 // Receive Mode

/* Protocol Interrupt Request Source Status Register */
#define	I2C_PIRQSS							MMIO32(I2C_BASE + 0x74)
#define	I2C_PIRQSS_AM						BIT(0)						 // Address Match
#define	I2C_PIRQSS_GC						BIT(1)						 // General Call
#define	I2C_PIRQSS_MC						BIT(2)						 // Master Code
#define	I2C_PIRQSS_AL						BIT(3)						 // Arbitration Lost
#define	I2C_PIRQSS_NACK						BIT(4)						 // Not-acknowledge Received
#define	I2C_PIRQSS_TX_END					BIT(5)						 // Transmission End
#define	I2C_PIRQSS_RX						BIT(6)						 // Receive Mode

/* Protocol Interrupt Request Source Clear Register */
#define	I2C_PIRQSC							MMIO32(I2C_BASE + 0x78)
#define	I2C_PIRQSC_AM						BIT(0)						 // Address Match
#define	I2C_PIRQSC_GC						BIT(1)						 // General Call
#define	I2C_PIRQSC_MC						BIT(2)						 // Master Code
#define	I2C_PIRQSC_AL						BIT(3)						 // Arbitration Lost
#define	I2C_PIRQSC_NACK						BIT(4)						 // Not-acknowledge Received
#define	I2C_PIRQSC_TX_END					BIT(5)						 // Transmission End
#define	I2C_PIRQSC_RX						BIT(6)						 // Receive Mode

/* Raw Interrupt Status Register */
#define	I2C_RIS								MMIO32(I2C_BASE + 0x80)
#define	I2C_RIS_LSREQ_INT					BIT(0)						 // Last Single Request Interrupt
#define	I2C_RIS_SREQ_INT					BIT(1)						 // Single Request Interrupt
#define	I2C_RIS_LBREQ_INT					BIT(2)						 // Last Burst Request Interrupt
#define	I2C_RIS_BREQ_INT					BIT(3)						 // Burst Request Interrupt
#define	I2C_RIS_I2C_ERR_INT					BIT(4)						 // I2C Error Interrupt
#define	I2C_RIS_I2C_P_INT					BIT(5)						 // I2C Protocol Interrupt

/* Interrupt Mask Control Register */
#define	I2C_IMSC							MMIO32(I2C_BASE + 0x84)
#define	I2C_IMSC_LSREQ_INT					BIT(0)						 // Last Single Request Interrupt
#define	I2C_IMSC_SREQ_INT					BIT(1)						 // Single Request Interrupt
#define	I2C_IMSC_LBREQ_INT					BIT(2)						 // Last Burst Request Interrupt
#define	I2C_IMSC_BREQ_INT					BIT(3)						 // Burst Request Interrupt
#define	I2C_IMSC_I2C_ERR_INT				BIT(4)						 // I2C Error Interrupt
#define	I2C_IMSC_I2C_P_INT					BIT(5)						 // I2C Protocol Interrupt

/* Masked Interrupt Status */
#define	I2C_MIS								MMIO32(I2C_BASE + 0x88)
#define	I2C_MIS_LSREQ_INT					BIT(0)						 // Last Single Request Interrupt
#define	I2C_MIS_SREQ_INT					BIT(1)						 // Single Request Interrupt
#define	I2C_MIS_LBREQ_INT					BIT(2)						 // Last Burst Request Interrupt
#define	I2C_MIS_BREQ_INT					BIT(3)						 // Burst Request Interrupt
#define	I2C_MIS_I2C_ERR_INT					BIT(4)						 // I2C Error Interrupt
#define	I2C_MIS_I2C_P_INT					BIT(5)						 // I2C Protocol Interrupt

/* Interrupt Clear Register */
#define	I2C_ICR								MMIO32(I2C_BASE + 0x8C)
#define	I2C_ICR_LSREQ_INT					BIT(0)						 // Last Single Request Interrupt
#define	I2C_ICR_SREQ_INT					BIT(1)						 // Single Request Interrupt
#define	I2C_ICR_LBREQ_INT					BIT(2)						 // Last Burst Request Interrupt
#define	I2C_ICR_BREQ_INT					BIT(3)						 // Burst Request Interrupt
#define	I2C_ICR_I2C_ERR_INT					BIT(4)						 // I2C Error Interrupt
#define	I2C_ICR_I2C_P_INT					BIT(5)						 // I2C Protocol Interrupt

/* Interrupt Set Register */
#define	I2C_ISR								MMIO32(I2C_BASE + 0x90)
#define	I2C_ISR_LSREQ_INT					BIT(0)						 // Last Single Request Interrupt
#define	I2C_ISR_SREQ_INT					BIT(1)						 // Single Request Interrupt
#define	I2C_ISR_LBREQ_INT					BIT(2)						 // Last Burst Request Interrupt
#define	I2C_ISR_BREQ_INT					BIT(3)						 // Burst Request Interrupt
#define	I2C_ISR_I2C_ERR_INT					BIT(4)						 // I2C Error Interrupt
#define	I2C_ISR_I2C_P_INT					BIT(5)						 // I2C Protocol Interrupt

/* DMA Control */
#define	I2C_DMAE							MMIO32(I2C_BASE + 0x94)
#define	I2C_DMAE_LSREQ_INT					BIT(0)						 // Last Single Request Interrupt
#define	I2C_DMAE_SREQ_INT					BIT(1)						 // Single Request Interrupt
#define	I2C_DMAE_LBREQ_INT					BIT(2)						 // Last Burst Request Interrupt
#define	I2C_DMAE_BREQ_INT					BIT(3)						 // Burst Request Interrupt

/* Transmission Data Register */
#define	I2C_TXD								MMIO32(I2C_BASE + 0x8000)
#define	I2C_TXD_BYTE0						GENMASK(7, 0)
#define	I2C_TXD_BYTE0_SHIFT					0
#define	I2C_TXD_BYTE1						GENMASK(15, 8)
#define	I2C_TXD_BYTE1_SHIFT					8
#define	I2C_TXD_BYTE2						GENMASK(23, 16)
#define	I2C_TXD_BYTE2_SHIFT					16
#define	I2C_TXD_BYTE3						GENMASK(31, 24)
#define	I2C_TXD_BYTE3_SHIFT					24

/* Reception Data Register */
#define	I2C_RXD								MMIO32(I2C_BASE + 0xC000)
#define	I2C_RXD_BYTE0						GENMASK(7, 0)
#define	I2C_RXD_BYTE0_SHIFT					0
#define	I2C_RXD_BYTE1						GENMASK(15, 8)
#define	I2C_RXD_BYTE1_SHIFT					8
#define	I2C_RXD_BYTE2						GENMASK(23, 16)
#define	I2C_RXD_BYTE2_SHIFT					16
#define	I2C_RXD_BYTE3						GENMASK(31, 24)
#define	I2C_RXD_BYTE3_SHIFT					24


// MMICIF [MOD_NUM=F053, MOD_REV=12, MOD_32BIT=C0]
// Multi Media Controller Interface
#define	MMICIF_BASE							0xF8000000
#define	MMICIF_MMAP_BASE					(MMICIF_BASE + 0x2000000)
#define	MMICIF_MMAP_SIZE					0x1000000

/* Clock Control Register */
#define	MMICIF_CLC							MMIO32(MMICIF_BASE + 0x00)

/* Identification Register */
#define	MMICIF_ID							MMIO32(MMICIF_BASE + 0x04)

/* Interface Configuration Register */
#define	MMICIF_CONFIG						MMIO32(MMICIF_BASE + 0x08)
#define	MMICIF_CONFIG_BURST_CLK				BIT(0)										 // Period of the burst clock (CIF_PD pad, output ALT2) in module clocks
#define	MMICIF_CONFIG_BURST_CLK_2			0x0
#define	MMICIF_CONFIG_BURST_CLK_4			0x1
#define	MMICIF_CONFIG_RX_EN					BIT(1)										 // Enable reception through the FIFO
#define	MMICIF_CONFIG_PADS					GENMASK(3, 2)								 // A non-zero value takes the pads away from the parallel bus
#define	MMICIF_CONFIG_PADS_SHIFT			2
#define	MMICIF_CONFIG_BURST_ADDR			BIT(4)										 // Drive the address phase of TIMB on the data lines for burst accesses too

/* DMA Request Pacing Register */
#define	MMICIF_DMAPACE						MMIO32(MMICIF_BASE + 0x10)
#define	MMICIF_DMAPACE_INTERVAL				GENMASK(3, 0)								 // Spacing of the DMA requests in units of 32 module clocks; 0 does not delay them, 9 to 15 raise none
#define	MMICIF_DMAPACE_INTERVAL_SHIFT		0

/* Access Timeout Register; a longer window access or FIFO transfer is cut off and raises RIS.TIMEOUT, the window access also aborts */
#define	MMICIF_TIMEOUT						MMIO32(MMICIF_BASE + 0x14)
#define	MMICIF_TIMEOUT_CYCLES				GENMASK(9, 0)								 // Longest access in module clocks, 0 disables the timeout
#define	MMICIF_TIMEOUT_CYCLES_SHIFT			0

/* FIFO Configuration Register */
#define	MMICIF_FIFOCFG						MMIO32(MMICIF_BASE + 0x18)
#define	MMICIF_FIFOCFG_RXBS					GENMASK(1, 0)								 // RX burst size
#define	MMICIF_FIFOCFG_RXBS_SHIFT			0
#define	MMICIF_FIFOCFG_RXBS_1_WORD			0x0
#define	MMICIF_FIFOCFG_RXBS_2_WORD			0x1
#define	MMICIF_FIFOCFG_RXBS_4_WORD			0x2
#define	MMICIF_FIFOCFG_TXBS					GENMASK(5, 4)								 // TX burst size
#define	MMICIF_FIFOCFG_TXBS_SHIFT			4
#define	MMICIF_FIFOCFG_TXBS_1_WORD			0x0
#define	MMICIF_FIFOCFG_TXBS_2_WORD			0x10
#define	MMICIF_FIFOCFG_TXBS_4_WORD			0x20
#define	MMICIF_FIFOCFG_RXFA					GENMASK(9, 8)								 // RX FIFO alignment: bytes per character
#define	MMICIF_FIFOCFG_RXFA_SHIFT			8
#define	MMICIF_FIFOCFG_RXFA_1				0x0
#define	MMICIF_FIFOCFG_RXFA_2				0x100
#define	MMICIF_FIFOCFG_RXFA_4				0x200
#define	MMICIF_FIFOCFG_TXFA					GENMASK(13, 12)								 // TX FIFO alignment: bytes per character
#define	MMICIF_FIFOCFG_TXFA_SHIFT			12
#define	MMICIF_FIFOCFG_TXFA_1				0x0
#define	MMICIF_FIFOCFG_TXFA_2				0x1000
#define	MMICIF_FIFOCFG_TXFA_4				0x2000
#define	MMICIF_FIFOCFG_RXFC					BIT(16)										 // MRPSCTRL controls the reception
#define	MMICIF_FIFOCFG_TXFC					BIT(17)										 // TPSCTRL controls the requests; when clear, BREQ is raised while the FIFO has room

/* Maximum Received Packet Size Control Register; with CONFIG.RX_EN a written size starts reading the bus at FIFOADDR into the FIFO, the next one waits until the current reception ends */
#define	MMICIF_MRPSCTRL						MMIO32(MMICIF_BASE + 0x1C)
#define	MMICIF_MRPSCTRL_MRPS				GENMASK(13, 0)								 // Characters to receive
#define	MMICIF_MRPSCTRL_MRPS_SHIFT			0

/* Received Packet Size Status Register */
#define	MMICIF_RPSSTAT						MMIO32(MMICIF_BASE + 0x20)
#define	MMICIF_RPSSTAT_RPS					GENMASK(13, 0)								 // Characters received
#define	MMICIF_RPSSTAT_RPS_SHIFT			0

/* Transmit Packet Size Control Register; a written size becomes the length of the next transmission (at once when idle) and then reads as zero */
#define	MMICIF_TPSCTRL						MMIO32(MMICIF_BASE + 0x24)
#define	MMICIF_TPSCTRL_TPS					GENMASK(13, 0)								 // Characters to transmit
#define	MMICIF_TPSCTRL_TPS_SHIFT			0

/* Filled FIFO Stages Status Register */
#define	MMICIF_FFSSTAT						MMIO32(MMICIF_BASE + 0x28)
#define	MMICIF_FFSSTAT_FFS					GENMASK(5, 0)								 // Filled FIFO stages, for transmission and reception
#define	MMICIF_FFSSTAT_FFS_SHIFT			0

/* FIFO Address Register; bus address of FIFO transmissions and receptions in the MMICIF address space (MMAP window at 0x02000000) */
#define	MMICIF_FIFOADDR						MMIO32(MMICIF_BASE + 0x2C)
#define	MMICIF_FIFOADDR_ADDR				GENMASK(25, 2)
#define	MMICIF_FIFOADDR_ADDR_SHIFT			2

/* Bus Configuration Register; set 0, 1 and 2 serve the 16 MiB windows at 0x01000000 (DIF_CS1 pad), 0x02000000 (DIF_CS2 pad) and 0x03000000 */
#define	MMICIF_BUSCON(n)					MMIO32(MMICIF_BASE + 0x30 + ((n) * 0x14))
#define	MMICIF_BUSCON_PORTW					BIT(0)										 // Port width
#define	MMICIF_BUSCON_PORTW_16BIT			0x0
#define	MMICIF_BUSCON_PORTW_8BIT			0x1
#define	MMICIF_BUSCON_BURST_EN				BIT(2)										 // Enable burst accesses
#define	MMICIF_BUSCON_WAIT_EN				BIT(3)										 // Let the WAIT input (CIF_PCLK pad) hold the access
#define	MMICIF_BUSCON_WAIT_SINGLE			BIT(4)										 // With WAIT_EN, let WAIT hold single accesses too: chip select stays active until WAIT is released
#define	MMICIF_BUSCON_BURST_SLOW			BIT(5)										 // Longer interval between the beats of a read burst
#define	MMICIF_BUSCON_BURST_SHORT			GENMASK(7, 6)								 // Bus access for AHB transfers that are no fixed-length burst
#define	MMICIF_BUSCON_BURST_SHORT_SHIFT		6
#define	MMICIF_BUSCON_BURST_SHORT_BEATS2	0x0
#define	MMICIF_BUSCON_BURST_SHORT_SINGLE	0x40
#define	MMICIF_BUSCON_BURST_SHORT_BEATS4	0x80
#define	MMICIF_BUSCON_BURST_LEN				GENMASK(9, 8)								 // Longest read burst
#define	MMICIF_BUSCON_BURST_LEN_SHIFT		8
#define	MMICIF_BUSCON_BURST_LEN_BEATS2		0x0
#define	MMICIF_BUSCON_BURST_LEN_BEATS4		0x100
#define	MMICIF_BUSCON_BURST_LEN_BEATS8		0x200
#define	MMICIF_BUSCON_AUX_OUT				GENMASK(11, 10)								 // Signal of the auxiliary output (CIF_HSYNC ALT1, CLKOUT2 ALT2 or CIF_PD ALT1 pad); DATA is active from RDACT to RDDEACT on reads and writes
#define	MMICIF_BUSCON_AUX_OUT_SHIFT			10
#define	MMICIF_BUSCON_AUX_OUT_OFF			0x0
#define	MMICIF_BUSCON_AUX_OUT_CS			0x400
#define	MMICIF_BUSCON_AUX_OUT_WR			0x800
#define	MMICIF_BUSCON_AUX_OUT_DATA			0xC00
#define	MMICIF_BUSCON_WAITINV				BIT(12)										 // WAIT input is active high

/* Timing Set Register A; every position counts module clocks from the start of the bus cycle */
#define	MMICIF_TIMA(n)						MMIO32(MMICIF_BASE + 0x34 + ((n) * 0x14))
#define	MMICIF_TIMA_CYCLE					GENMASK(4, 0)								 // Bus cycle length in module clocks
#define	MMICIF_TIMA_CYCLE_SHIFT				0
#define	MMICIF_TIMA_RD_SAMPLE				GENMASK(12, 8)								 // Read data sampled, at most CYCLE
#define	MMICIF_TIMA_RD_SAMPLE_SHIFT			8
#define	MMICIF_TIMA_WR_DATA_START			GENMASK(20, 16)								 // Write data driven
#define	MMICIF_TIMA_WR_DATA_START_SHIFT		16
#define	MMICIF_TIMA_WR_DATA_END				GENMASK(28, 24)								 // Write data released
#define	MMICIF_TIMA_WR_DATA_END_SHIFT		24

/* Timing Set Register B */
#define	MMICIF_TIMB(n)						MMIO32(MMICIF_BASE + 0x38 + ((n) * 0x14))
#define	MMICIF_TIMB_AD_ADDR_START			GENMASK(4, 0)								 // Address bits 16:1 driven on the data lines (multiplexed address phase)
#define	MMICIF_TIMB_AD_ADDR_START_SHIFT		0
#define	MMICIF_TIMB_AD_ADDR_END				GENMASK(12, 8)								 // Address released from the data lines; no address phase when not above AD_ADDR_START
#define	MMICIF_TIMB_AD_ADDR_END_SHIFT		8
#define	MMICIF_TIMB_ADDR_START				GENMASK(20, 16)								 // Address bit 17 driven on the DIF_CD pad (output ALT2)
#define	MMICIF_TIMB_ADDR_START_SHIFT		16

/* Timing Set Register C */
#define	MMICIF_TIMC(n)						MMIO32(MMICIF_BASE + 0x3C + ((n) * 0x14))
#define	MMICIF_TIMC_CSACT					GENMASK(4, 0)								 // Chip select asserted
#define	MMICIF_TIMC_CSACT_SHIFT				0
#define	MMICIF_TIMC_CSDEACT					GENMASK(12, 8)								 // Chip select released; WAIT is sampled up to this position
#define	MMICIF_TIMC_CSDEACT_SHIFT			8
#define	MMICIF_TIMC_CSINV					BIT(15)										 // Chip select active high
#define	MMICIF_TIMC_ADVACT					GENMASK(20, 16)								 // Address strobe asserted (DIF_CD pad, output ALT1), once per access or burst; 31 in ADVACT and ADVDEACT keeps it idle
#define	MMICIF_TIMC_ADVACT_SHIFT			16
#define	MMICIF_TIMC_ADVDEACT				GENMASK(28, 24)								 // Address strobe released
#define	MMICIF_TIMC_ADVDEACT_SHIFT			24
#define	MMICIF_TIMC_ADVINV					BIT(31)										 // Address strobe active high

/* Timing Set Register D */
#define	MMICIF_TIMD(n)						MMIO32(MMICIF_BASE + 0x40 + ((n) * 0x14))
#define	MMICIF_TIMD_WRACT					GENMASK(4, 0)								 // Write strobe asserted
#define	MMICIF_TIMD_WRACT_SHIFT				0
#define	MMICIF_TIMD_WRDEACT					GENMASK(12, 8)								 // Write strobe released
#define	MMICIF_TIMD_WRDEACT_SHIFT			8
#define	MMICIF_TIMD_WRINV					BIT(15)										 // Write strobe active high
#define	MMICIF_TIMD_RDACT					GENMASK(20, 16)								 // Read strobe asserted
#define	MMICIF_TIMD_RDACT_SHIFT				16
#define	MMICIF_TIMD_RDDEACT					GENMASK(28, 24)								 // Read strobe released
#define	MMICIF_TIMD_RDDEACT_SHIFT			24
#define	MMICIF_TIMD_RDINV					BIT(31)										 // Read strobe active high

/* Raw Interrupt Status Register */
#define	MMICIF_RIS							MMIO32(MMICIF_BASE + 0x6C)
#define	MMICIF_RIS_LSREQ					BIT(0)										 // Last single request
#define	MMICIF_RIS_SREQ						BIT(1)										 // Single request
#define	MMICIF_RIS_LBREQ					BIT(2)										 // Last burst request
#define	MMICIF_RIS_BREQ						BIT(3)										 // Burst request
#define	MMICIF_RIS_TIMEOUT					BIT(4)										 // Window access or FIFO transfer longer than TIMEOUT.CYCLES
#define	MMICIF_RIS_TXF_OFL					BIT(5)										 // Write to a full transmit FIFO
#define	MMICIF_RIS_RXF_UFL					BIT(6)										 // Read of an empty receive FIFO
#define	MMICIF_RIS_UNK7						BIT(7)

/* Interrupt Mask Control Register */
#define	MMICIF_IMSC							MMIO32(MMICIF_BASE + 0x70)
#define	MMICIF_IMSC_LSREQ					BIT(0)										 // Last single request
#define	MMICIF_IMSC_SREQ					BIT(1)										 // Single request
#define	MMICIF_IMSC_LBREQ					BIT(2)										 // Last burst request
#define	MMICIF_IMSC_BREQ					BIT(3)										 // Burst request
#define	MMICIF_IMSC_TIMEOUT					BIT(4)										 // Window access or FIFO transfer longer than TIMEOUT.CYCLES
#define	MMICIF_IMSC_TXF_OFL					BIT(5)										 // Write to a full transmit FIFO
#define	MMICIF_IMSC_RXF_UFL					BIT(6)										 // Read of an empty receive FIFO
#define	MMICIF_IMSC_UNK7					BIT(7)

/* Masked Interrupt Status Register */
#define	MMICIF_MIS							MMIO32(MMICIF_BASE + 0x74)
#define	MMICIF_MIS_LSREQ					BIT(0)										 // Last single request
#define	MMICIF_MIS_SREQ						BIT(1)										 // Single request
#define	MMICIF_MIS_LBREQ					BIT(2)										 // Last burst request
#define	MMICIF_MIS_BREQ						BIT(3)										 // Burst request
#define	MMICIF_MIS_TIMEOUT					BIT(4)										 // Window access or FIFO transfer longer than TIMEOUT.CYCLES
#define	MMICIF_MIS_TXF_OFL					BIT(5)										 // Write to a full transmit FIFO
#define	MMICIF_MIS_RXF_UFL					BIT(6)										 // Read of an empty receive FIFO
#define	MMICIF_MIS_UNK7						BIT(7)

/* Interrupt Clear Register */
#define	MMICIF_ICR							MMIO32(MMICIF_BASE + 0x78)
#define	MMICIF_ICR_LSREQ					BIT(0)										 // Last single request
#define	MMICIF_ICR_SREQ						BIT(1)										 // Single request
#define	MMICIF_ICR_LBREQ					BIT(2)										 // Last burst request
#define	MMICIF_ICR_BREQ						BIT(3)										 // Burst request
#define	MMICIF_ICR_TIMEOUT					BIT(4)										 // Window access or FIFO transfer longer than TIMEOUT.CYCLES
#define	MMICIF_ICR_TXF_OFL					BIT(5)										 // Write to a full transmit FIFO
#define	MMICIF_ICR_RXF_UFL					BIT(6)										 // Read of an empty receive FIFO
#define	MMICIF_ICR_UNK7						BIT(7)

/* Interrupt Set Register */
#define	MMICIF_ISR							MMIO32(MMICIF_BASE + 0x7C)
#define	MMICIF_ISR_LSREQ					BIT(0)										 // Last single request
#define	MMICIF_ISR_SREQ						BIT(1)										 // Single request
#define	MMICIF_ISR_LBREQ					BIT(2)										 // Last burst request
#define	MMICIF_ISR_BREQ						BIT(3)										 // Burst request
#define	MMICIF_ISR_TIMEOUT					BIT(4)										 // Window access or FIFO transfer longer than TIMEOUT.CYCLES
#define	MMICIF_ISR_TXF_OFL					BIT(5)										 // Write to a full transmit FIFO
#define	MMICIF_ISR_RXF_UFL					BIT(6)										 // Read of an empty receive FIFO
#define	MMICIF_ISR_UNK7						BIT(7)

/* DMA Request Enable Register */
#define	MMICIF_DMAE							MMIO32(MMICIF_BASE + 0x80)
#define	MMICIF_DMAE_LSREQ					BIT(0)										 // Last single request
#define	MMICIF_DMAE_SREQ					BIT(1)										 // Single request
#define	MMICIF_DMAE_LBREQ					BIT(2)										 // Last burst request
#define	MMICIF_DMAE_BREQ					BIT(3)										 // Burst request

/* Transmit FIFO Data Register */
#define	MMICIF_TXD(n)						MMIO32(MMICIF_BASE + 0x4000 + ((n) * 0x4))

/* Receive FIFO Data Register */
#define	MMICIF_RXD							MMIO32(MMICIF_BASE + 0x8000)
