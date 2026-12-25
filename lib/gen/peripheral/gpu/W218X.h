#pragma once

#include <bitops.h> // IWYU pragma: export

// W218X
// ATI Imageon W218x MM registers, offsets from the MM base set by REG_BASE
/* Vendor and device ID */
#define	W218X_CHIP_ID												0x0000
#define	W218X_CHIP_ID_VENDOR_ID										GENMASK(15, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_CHIP_ID_VENDOR_ID_SHIFT								0
#define	W218X_CHIP_ID_DEVICE_ID										GENMASK(31, 16)			 // Marvin map; partly writable on the W2182
#define	W218X_CHIP_ID_DEVICE_ID_SHIFT								16

/* Chip revision */
#define	W218X_REVISION_ID											0x0004
#define	W218X_REVISION_ID_MINOR_REV_ID								GENMASK(3, 0)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_REVISION_ID_MINOR_REV_ID_SHIFT						0
#define	W218X_REVISION_ID_MAJOR_REV_ID								GENMASK(7, 4)			 // Marvin map; partly writable on the W2182
#define	W218X_REVISION_ID_MAJOR_REV_ID_SHIFT						4
#define	W218X_REVISION_ID_UNK8										GENMASK(31, 8)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_REVISION_ID_UNK8_SHIFT								8

/* Channel A frame buffer wrap window */
#define	W218X_WRAP_BUF_A											0x0008
#define	W218X_WRAP_BUF_A_OFFSET_ADDR_A								GENMASK(23, 0)			 // Window start address
#define	W218X_WRAP_BUF_A_OFFSET_ADDR_A_SHIFT						0
#define	W218X_WRAP_BUF_A_BLOCK_SIZE_A								GENMASK(26, 24)			 // Window size, 4 KiB << BLOCK_SIZE_A
#define	W218X_WRAP_BUF_A_BLOCK_SIZE_A_SHIFT							24
#define	W218X_WRAP_BUF_A_UNK27										GENMASK(31, 27)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_WRAP_BUF_A_UNK27_SHIFT								27

/* Channel B frame buffer wrap window */
#define	W218X_WRAP_BUF_B											0x000C
#define	W218X_WRAP_BUF_B_OFFSET_ADDR_B								GENMASK(23, 0)			 // Window start address
#define	W218X_WRAP_BUF_B_OFFSET_ADDR_B_SHIFT						0
#define	W218X_WRAP_BUF_B_BLOCK_SIZE_B								GENMASK(26, 24)			 // Window size, 4 KiB << BLOCK_SIZE_B
#define	W218X_WRAP_BUF_B_BLOCK_SIZE_B_SHIFT							24
#define	W218X_WRAP_BUF_B_UNK27										GENMASK(31, 27)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_WRAP_BUF_B_UNK27_SHIFT								27

/* End of the wrap window, exclusive */
#define	W218X_WRAP_TOP_DIR											0x0010
#define	W218X_WRAP_TOP_DIR_TOP_ADDR									GENMASK(22, 0)			 // Address bits 23:1; compared per dword
#define	W218X_WRAP_TOP_DIR_TOP_ADDR_SHIFT							0
#define	W218X_WRAP_TOP_DIR_UNK23									GENMASK(31, 23)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_WRAP_TOP_DIR_UNK23_SHIFT								23

/* Start of the wrap window; host channel x accesses it at OFFSET_ADDR_x + address modulo BLOCK_SIZE_x */
#define	W218X_WRAP_START_DIR										0x0014
#define	W218X_WRAP_START_DIR_START_ADDR								GENMASK(22, 0)			 // Address bits 23:1
#define	W218X_WRAP_START_DIR_START_ADDR_SHIFT						0
#define	W218X_WRAP_START_DIR_UNK23									GENMASK(31, 23)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_WRAP_START_DIR_UNK23_SHIFT							23

/* CPU interface control */
#define	W218X_CIF_CNTL												0x0018
#define	W218X_CIF_CNTL_SWAP_REG										GENMASK(1, 0)			 // Byte swap of host accesses to MM registers
#define	W218X_CIF_CNTL_SWAP_REG_SHIFT								0
#define	W218X_CIF_CNTL_SWAP_FBUF_1									GENMASK(3, 2)			 // Byte swap of host accesses to the SRAM
#define	W218X_CIF_CNTL_SWAP_FBUF_1_SHIFT							2
#define	W218X_CIF_CNTL_SWAP_FBUF_2									GENMASK(5, 4)			 // Byte swap control 2; leaves SRAM accesses unchanged
#define	W218X_CIF_CNTL_SWAP_FBUF_2_SHIFT							4
#define	W218X_CIF_CNTL_SWAP_FBUF_3									GENMASK(7, 6)			 // Byte swap control 3; leaves SRAM accesses unchanged
#define	W218X_CIF_CNTL_SWAP_FBUF_3_SHIFT							6
#define	W218X_CIF_CNTL_PMI_INT_DISABLE								BIT(8)					 // Marvin map; writable on the W2182
#define	W218X_CIF_CNTL_PMI_SCHMEN_DISABLE							BIT(9)					 // Marvin map; writable on the W2182
#define	W218X_CIF_CNTL_INTB_OE										BIT(10)					 // Drive the MM_INT0 interrupt pin
#define	W218X_CIF_CNTL_EN_WAIT_TO_COMPENSATE_DQ_PROP_DLY			BIT(11)					 // Marvin map; writable on the W2182
#define	W218X_CIF_CNTL_COMPENSATE_WAIT_RD_SIZE						GENMASK(13, 12)			 // Marvin map; writable on the W2182
#define	W218X_CIF_CNTL_COMPENSATE_WAIT_RD_SIZE_SHIFT				12
#define	W218X_CIF_CNTL_WAIT_ASSERTED_TIMEOUT_VAL					GENMASK(15, 14)			 // Marvin map; writable on the W2182
#define	W218X_CIF_CNTL_WAIT_ASSERTED_TIMEOUT_VAL_SHIFT				14
#define	W218X_CIF_CNTL_WAIT_MASKED_VAL								GENMASK(17, 16)			 // Marvin map; writable on the W2182
#define	W218X_CIF_CNTL_WAIT_MASKED_VAL_SHIFT						16
#define	W218X_CIF_CNTL_EN_WAIT_TIMEOUT								BIT(18)					 // Marvin map; writable on the W2182
#define	W218X_CIF_CNTL_EN_ONE_CLK_SETUP_BEFORE_WAIT					BIT(19)					 // Marvin map; writable on the W2182
#define	W218X_CIF_CNTL_INTERRUPT_ACTIVE_HIGH						BIT(20)					 // A pending interrupt drives the pin high instead of low; the idle pin is released (ati-irq)
#define	W218X_CIF_CNTL_EN_OVERWRITE_STRAPS							BIT(21)					 // Marvin map; writable on the W2182
#define	W218X_CIF_CNTL_STRAP_WAIT_ACTIVE_HI							BIT(22)					 // Marvin map; writable on the W2182
#define	W218X_CIF_CNTL_LAT_BUSY_COUNT								GENMASK(24, 23)			 // Marvin map; writable on the W2182
#define	W218X_CIF_CNTL_LAT_BUSY_COUNT_SHIFT							23
#define	W218X_CIF_CNTL_LAT_RD_PM4_SCLK_BUSY							BIT(25)					 // Marvin map; writable on the W2182
#define	W218X_CIF_CNTL_DIS_SYSTEM_BITS								BIT(26)					 // Marvin map; writable on the W2182
#define	W218X_CIF_CNTL_DIS_MR										BIT(27)					 // Marvin map; writable on the W2182
#define	W218X_CIF_CNTL_ENDIANESS_BOUNDARY_IN_16BIT					GENMASK(29, 28)			 // Marvin map; writable on the W2182
#define	W218X_CIF_CNTL_ENDIANESS_BOUNDARY_IN_16BIT_SHIFT			28
#define	W218X_CIF_CNTL_EN_BYPASS_FBUF_READ_REQ						BIT(30)					 // Marvin map; writable on the W2182
#define	W218X_CIF_CNTL_EN_MASK_WRITE_OP_DURING_SUSPEND				BIT(31)					 // Marvin map; writable on the W2182

/* Base of the configuration registers in the MM space */
#define	W218X_CFGREG_BASE											0x001C
#define	W218X_CFGREG_BASE_CFGREG_BASE								GENMASK(23, 0)			 // Marvin map; writable on the W2182
#define	W218X_CFGREG_BASE_CFGREG_BASE_SHIFT							0
#define	W218X_CFGREG_BASE_UNK24										GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CFGREG_BASE_UNK24_SHIFT								24

/* CPU interface pad control */
#define	W218X_CIF_IO												0x0020
#define	W218X_CIF_IO_DQ_SRP											BIT(0)					 // Marvin map; writable on the W2182
#define	W218X_CIF_IO_DQ_SRN											BIT(1)					 // Marvin map; writable on the W2182
#define	W218X_CIF_IO_DQ_SP											GENMASK(5, 2)			 // Marvin map; writable on the W2182
#define	W218X_CIF_IO_DQ_SP_SHIFT									2
#define	W218X_CIF_IO_DQ_SN											GENMASK(9, 6)			 // Marvin map; writable on the W2182
#define	W218X_CIF_IO_DQ_SN_SHIFT									6
#define	W218X_CIF_IO_WAITB_SRP										BIT(10)					 // Marvin map; writable on the W2182
#define	W218X_CIF_IO_WAITB_SRN										BIT(11)					 // Marvin map; writable on the W2182
#define	W218X_CIF_IO_WAITB_SP										GENMASK(15, 12)			 // Marvin map; writable on the W2182
#define	W218X_CIF_IO_WAITB_SP_SHIFT									12
#define	W218X_CIF_IO_WAITB_SN										GENMASK(19, 16)			 // Marvin map; writable on the W2182
#define	W218X_CIF_IO_WAITB_SN_SHIFT									16
#define	W218X_CIF_IO_INTB_SRP										BIT(20)					 // INTB pad slew-rate control, positive edge (Marvin map)
#define	W218X_CIF_IO_INTB_SRN										BIT(21)					 // Marvin map; writable on the W2182
#define	W218X_CIF_IO_INTB_SP										GENMASK(25, 22)			 // Marvin map; writable on the W2182
#define	W218X_CIF_IO_INTB_SP_SHIFT									22
#define	W218X_CIF_IO_INTB_SN										GENMASK(29, 26)			 // Marvin map; writable on the W2182
#define	W218X_CIF_IO_INTB_SN_SHIFT									26
#define	W218X_CIF_IO_EN_INTB_PD										BIT(30)					 // Pull the released interrupt pin down (ati-irq)
#define	W218X_CIF_IO_DIS_IO_PD_CNTL									BIT(31)					 // Marvin map; writable on the W2182

/* CPU interface read path debug and tuning */
#define	W218X_CIF_READ_DBG											0x0024
#define	W218X_CIF_READ_DBG_CIF_READ_DBG_REZERVED_1_0				GENMASK(1, 0)			 // Marvin map; writable on the W2182
#define	W218X_CIF_READ_DBG_CIF_READ_DBG_REZERVED_1_0_SHIFT			0
#define	W218X_CIF_READ_DBG_CIF_READ_DBG_REZERVED_2					BIT(2)					 // Marvin map; writable on the W2182
#define	W218X_CIF_READ_DBG_RST_RD_BURST_ID							BIT(3)					 // Marvin map; writable on the W2182
#define	W218X_CIF_READ_DBG_DIS_RD_BURST_ID							BIT(4)					 // Marvin map; writable on the W2182
#define	W218X_CIF_READ_DBG_EN_BLOCK_RD_WHEN_PACKER_IS_NOT_EMP		BIT(5)					 // Marvin map; writable on the W2182
#define	W218X_CIF_READ_DBG_CIF_READ_DBG_REZERVED_6					BIT(6)					 // Marvin map; writable on the W2182
#define	W218X_CIF_READ_DBG_RBBM_CHRNCY_DIS							BIT(7)					 // Marvin map; writable on the W2182
#define	W218X_CIF_READ_DBG_RBBM_RD_AFTER_WR_LAT						GENMASK(9, 8)			 // Marvin map; writable on the W2182
#define	W218X_CIF_READ_DBG_RBBM_RD_AFTER_WR_LAT_SHIFT				8
#define	W218X_CIF_READ_DBG_DIS_BE_DURING_RD							BIT(10)					 // Marvin map; writable on the W2182
#define	W218X_CIF_READ_DBG_ONE_CLK_INVALIDATE_PULSE					BIT(11)					 // Marvin map; writable on the W2182
#define	W218X_CIF_READ_DBG_EN_CHNL_PRIORITY							BIT(12)					 // Marvin map; writable on the W2182
#define	W218X_CIF_READ_DBG_RST_READ_PATH_A_PLS						BIT(13)					 // Marvin map; writable on the W2182
#define	W218X_CIF_READ_DBG_RST_READ_PATH_B_PLS						BIT(14)					 // Marvin map; writable on the W2182
#define	W218X_CIF_READ_DBG_DIS_REG_RD_FETCH_TRIG					BIT(15)					 // Marvin map; writable on the W2182
#define	W218X_CIF_READ_DBG_CIF_READ_DBG_REZERVED_16					BIT(16)					 // Marvin map; writable on the W2182
#define	W218X_CIF_READ_DBG_CIF_READ_DBG_REZERVED_17					BIT(17)					 // Marvin map; writable on the W2182
#define	W218X_CIF_READ_DBG_DIS_DIR_WRAP								BIT(18)					 // Marvin map; writable on the W2182
#define	W218X_CIF_READ_DBG_DIS_RING_BUF_TO_FORCE_DEC				BIT(19)					 // Marvin map; writable on the W2182
#define	W218X_CIF_READ_DBG_DIS_ADDR_COMP_IN_DIRMODE					BIT(20)					 // Marvin map; writable on the W2182
#define	W218X_CIF_READ_DBG_CLR_W									BIT(21)					 // Marvin map; writable on the W2182
#define	W218X_CIF_READ_DBG_ERR_RD_TAG_IS_3							BIT(22)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_CIF_READ_DBG_ERR_LOAD_WHEN_FUL_A						BIT(23)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_CIF_READ_DBG_ERR_LOAD_WHEN_FUL_B						BIT(24)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_CIF_READ_DBG_DIS_UNTRIG_RD_CYLE						BIT(25)					 // Marvin map; writable on the W2182
#define	W218X_CIF_READ_DBG_DIS_UNTRIG_RD_CYCLE_INVAL_CNTL			BIT(26)					 // Marvin map; writable on the W2182
#define	W218X_CIF_READ_DBG_EN_INVALIDATE_BY_WR_TO_IND_ADDR			BIT(27)					 // Marvin map; writable on the W2182
#define	W218X_CIF_READ_DBG_EN_INVALIDATE_BY_UPPER_BYTE				BIT(28)					 // Marvin map; writable on the W2182
#define	W218X_CIF_READ_DBG_EN_INVALIDATE_BY_WR_TO_IND_DATA			BIT(29)					 // Marvin map; writable on the W2182
#define	W218X_CIF_READ_DBG_EN_INVALIDATE_BY_DW_ADDR_CHANGED			BIT(30)					 // Marvin map; writable on the W2182
#define	W218X_CIF_READ_DBG_DIS_WAIT_INVALIDATE_COND					BIT(31)					 // Marvin map; writable on the W2182

/* CPU interface write path debug and tuning; all ones at once cut the host off, single bits do not (ati-reg-probe-bits) */
#define	W218X_CIF_WRITE_DBG											0x0028
#define	W218X_CIF_WRITE_DBG_PACKER_TIMEOUT_COUNT					GENMASK(1, 0)			 // Marvin map; writable on the W2182
#define	W218X_CIF_WRITE_DBG_PACKER_TIMEOUT_COUNT_SHIFT				0
#define	W218X_CIF_WRITE_DBG_EN_UPPER_LOAD_COND						BIT(2)					 // Marvin map; writable on the W2182
#define	W218X_CIF_WRITE_DBG_EN_CHNL_CHANGE_COND						BIT(3)					 // Marvin map; writable on the W2182
#define	W218X_CIF_WRITE_DBG_DIS_ADDR_COMP_COND						BIT(4)					 // Marvin map; writable on the W2182
#define	W218X_CIF_WRITE_DBG_DIS_LOAD_SAME_BYTE_ADDR_COND			BIT(5)					 // Marvin map; writable on the W2182
#define	W218X_CIF_WRITE_DBG_DIS_TIMEOUT_COND						BIT(6)					 // Marvin map; writable on the W2182
#define	W218X_CIF_WRITE_DBG_DIS_TIMEOUT_DURING_RBBM					BIT(7)					 // Marvin map; writable on the W2182
#define	W218X_CIF_WRITE_DBG_DIS_PACKER_FUL_DURING_RBBM_TIMEOUT		BIT(8)					 // Marvin map; writable on the W2182
#define	W218X_CIF_WRITE_DBG_EN_DWORD_SPLIT_TO_RBBM					BIT(9)					 // Marvin map; writable on the W2182
#define	W218X_CIF_WRITE_DBG_EN_DUMMY_VAL							BIT(10)					 // Marvin map; writable on the W2182
#define	W218X_CIF_WRITE_DBG_DUMMY_VAL_SEL							BIT(11)					 // Marvin map; writable on the W2182
#define	W218X_CIF_WRITE_DBG_MASK_PM4_WRPTR_DEC						BIT(12)					 // Marvin map; writable on the W2182
#define	W218X_CIF_WRITE_DBG_DIS_MC_CLEAN_COND						BIT(13)					 // Marvin map; writable on the W2182
#define	W218X_CIF_WRITE_DBG_ERR_TWO_REQI_DURING_FUL					BIT(14)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_CIF_WRITE_DBG_ERR_LOAD_DURING_WR_BUF_FULL				BIT(15)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_CIF_WRITE_DBG_ERR_GLOBAL								BIT(16)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_CIF_WRITE_DBG_EN_WR_BUF_DBG_LOAD						BIT(17)					 // Marvin map; writable on the W2182
#define	W218X_CIF_WRITE_DBG_EN_WR_BUF_DBG_PATH						BIT(18)					 // Marvin map; writable on the W2182
#define	W218X_CIF_WRITE_DBG_SEL_WR_BUF_BYTE							GENMASK(21, 19)			 // Marvin map; writable on the W2182
#define	W218X_CIF_WRITE_DBG_SEL_WR_BUF_BYTE_SHIFT					19
#define	W218X_CIF_WRITE_DBG_DIS_RD_FLUSH_WR							BIT(22)					 // Marvin map; writable on the W2182
#define	W218X_CIF_WRITE_DBG_DIS_PACKER_FUL_COND						BIT(23)					 // Marvin map; writable on the W2182
#define	W218X_CIF_WRITE_DBG_DIS_INVALIDATE_BY_OPS_CHNL				BIT(24)					 // Marvin map; writable on the W2182
#define	W218X_CIF_WRITE_DBG_CIF_SPARE_2								BIT(25)					 // Marvin map; writable on the W2182
#define	W218X_CIF_WRITE_DBG_DIS_PC_FLPEN							BIT(26)					 // Marvin map; writable on the W2182
#define	W218X_CIF_WRITE_DBG_CIF_WRITE_DBG_REZERVED_27				BIT(27)					 // Marvin map; writable on the W2182
#define	W218X_CIF_WRITE_DBG_CIF_SPARE_3								GENMASK(30, 28)			 // Marvin map; writable on the W2182
#define	W218X_CIF_WRITE_DBG_CIF_SPARE_3_SHIFT						28
#define	W218X_CIF_WRITE_DBG_MUX_DBG_BUS								BIT(31)					 // Marvin map; writable on the W2182

/* Quad SPI control 1; the power init clears WAKEUP_SELECT; writing 1 to bit 17 cuts the host off the chip (ati-reg-probe-bits) */
#define	W218X_QSPI_CONTROL_1										0x002C
#define	W218X_QSPI_CONTROL_1_MSBFE									BIT(0)					 // Marvin map; writable on the W2182
#define	W218X_QSPI_CONTROL_1_UNK1									BIT(1)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_QSPI_CONTROL_1_CPHA									BIT(2)					 // Marvin map; writable on the W2182
#define	W218X_QSPI_CONTROL_1_CPOL									BIT(3)					 // Marvin map; writable on the W2182
#define	W218X_QSPI_CONTROL_1_SPOL									BIT(4)					 // Marvin map; writable on the W2182
#define	W218X_QSPI_CONTROL_1_UNK5									BIT(5)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_QSPI_CONTROL_1_SPE									BIT(6)					 // Marvin map; writable on the W2182
#define	W218X_QSPI_CONTROL_1_UNK7									BIT(7)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_QSPI_CONTROL_1_ABORT_DELAY							GENMASK(15, 8)			 // Marvin map; writable on the W2182
#define	W218X_QSPI_CONTROL_1_ABORT_DELAY_SHIFT						8
#define	W218X_QSPI_CONTROL_1_WAKEUP_SELECT							BIT(16)					 // Marvin map; writable on the W2182
#define	W218X_QSPI_CONTROL_1_QSPI_SPARE_1							GENMASK(20, 17)			 // Marvin map; writing 1 to bit 17 cuts the host off on the W2182
#define	W218X_QSPI_CONTROL_1_QSPI_SPARE_1_SHIFT						17
#define	W218X_QSPI_CONTROL_1_UNK21									GENMASK(23, 21)			 // Writable, reset 0x0
#define	W218X_QSPI_CONTROL_1_UNK21_SHIFT							21
#define	W218X_QSPI_CONTROL_1_UNK24									GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_QSPI_CONTROL_1_UNK24_SHIFT							24

/* Quad SPI control 2 */
#define	W218X_QSPI_CONTROL_2										0x0030
#define	W218X_QSPI_CONTROL_2_SPCO									BIT(0)					 // Marvin map; writable on the W2182
#define	W218X_QSPI_CONTROL_2_UNK1									BIT(1)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_QSPI_CONTROL_2_BIDIROE								BIT(2)					 // Marvin map; writable on the W2182
#define	W218X_QSPI_CONTROL_2_MODFEN									BIT(3)					 // Marvin map; writable on the W2182
#define	W218X_QSPI_CONTROL_2_WRITE_LATENCY							GENMASK(6, 4)			 // Marvin map; writable on the W2182
#define	W218X_QSPI_CONTROL_2_WRITE_LATENCY_SHIFT					4
#define	W218X_QSPI_CONTROL_2_UNK7									BIT(7)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_QSPI_CONTROL_2_READ_LATENCY							GENMASK(10, 8)			 // Marvin map; writable on the W2182
#define	W218X_QSPI_CONTROL_2_READ_LATENCY_SHIFT						8
#define	W218X_QSPI_CONTROL_2_QSPI_SPARE_2							GENMASK(15, 11)			 // Marvin map; writable on the W2182
#define	W218X_QSPI_CONTROL_2_QSPI_SPARE_2_SHIFT						11
#define	W218X_QSPI_CONTROL_2_UNK16									GENMASK(31, 16)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_QSPI_CONTROL_2_UNK16_SHIFT							16

/* Quad SPI status */
#define	W218X_QSPI_STATUS											0x0034
#define	W218X_QSPI_STATUS_BUSY										BIT(0)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_QSPI_STATUS_UNK1										GENMASK(2, 1)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_QSPI_STATUS_UNK1_SHIFT								1
#define	W218X_QSPI_STATUS_FORMAT_ERROR								BIT(3)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_QSPI_STATUS_FORMAT_ERROR_EN							BIT(4)					 // Marvin map; writable on the W2182
#define	W218X_QSPI_STATUS_UNK5										GENMASK(7, 5)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_QSPI_STATUS_UNK5_SHIFT								5
#define	W218X_QSPI_STATUS_READ_FAILURE								BIT(8)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_QSPI_STATUS_READ_FAILURE_EN							BIT(9)					 // Marvin map; writable on the W2182
#define	W218X_QSPI_STATUS_WRITE_FAILURE								BIT(10)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_QSPI_STATUS_WRITE_FAILURE_EN							BIT(11)					 // Marvin map; writable on the W2182
#define	W218X_QSPI_STATUS_UNK12										GENMASK(31, 12)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_QSPI_STATUS_UNK12_SHIFT								12

/* Quad SPI debug */
#define	W218X_QSPI_DEBUG											0x0038
#define	W218X_QSPI_DEBUG_QSPI_DEBUG									GENMASK(31, 0)			 // Marvin map; writable on the W2182
#define	W218X_QSPI_DEBUG_QSPI_DEBUG_SHIFT							0

/* CPU interface debug control */
#define	W218X_CIF_CNTL_DBG											0x003C
#define	W218X_CIF_CNTL_DBG_UNK0										BIT(0)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CIF_CNTL_DBG_DIS_SUSTAIN_DWORD_ADDR					BIT(1)					 // Marvin map; writable on the W2182
#define	W218X_CIF_CNTL_DBG_EN_SW_CLR_SUSTAIN_BIT					BIT(2)					 // Marvin map; writable on the W2182
#define	W218X_CIF_CNTL_DBG_DIS_RECTANGLE_ACCEESS					BIT(3)					 // Marvin map; writable on the W2182
#define	W218X_CIF_CNTL_DBG_EN_SW_CLR_RECTANGLE_ACCESS				BIT(4)					 // Marvin map; writable on the W2182
#define	W218X_CIF_CNTL_DBG_EN_INT_TO_RST_PENDING_ACCESS				BIT(5)					 // Marvin map; writable on the W2182
#define	W218X_CIF_CNTL_DBG_DIS_DW_ACCESS_TO_IND_ADDR				BIT(6)					 // Marvin map; writable on the W2182
#define	W218X_CIF_CNTL_DBG_DIS_PM4_HW_UPDATE						BIT(7)					 // Stop hardware updates of the PM4 pointers
#define	W218X_CIF_CNTL_DBG_DIS_ADDR_COMP_PM4_SW_UPDATE				BIT(8)					 // Marvin map; writable on the W2182
#define	W218X_CIF_CNTL_DBG_DIS_SEL_BE_FOR_CHNL_B					BIT(9)					 // Marvin map; writable on the W2182
#define	W218X_CIF_CNTL_DBG_DIS_RBBM_POLL_TO_WAIT_FOR_RRTS			BIT(10)					 // Marvin map; writable on the W2182
#define	W218X_CIF_CNTL_DBG_EN_INT_TO_RST_INDIRECT_MODES				BIT(11)					 // Marvin map; writable on the W2182
#define	W218X_CIF_CNTL_DBG_DIS_BYTE_WRITE_MODE_TO_CANCEL_SWAPPING	BIT(12)					 // Marvin map; writable on the W2182
#define	W218X_CIF_CNTL_DBG_DIS_BIG_ENDIAN_INVALID_BYTE				BIT(13)					 // Marvin map; writable on the W2182
#define	W218X_CIF_CNTL_DBG_DIS_WAIT_PAD								BIT(14)					 // Marvin map; writable on the W2182
#define	W218X_CIF_CNTL_DBG_DIS_BE_IO								BIT(15)					 // Marvin map; writable on the W2182
#define	W218X_CIF_CNTL_DBG_MASK_DIS_WAITB_BIT						BIT(16)					 // Marvin map; writable on the W2182
#define	W218X_CIF_CNTL_DBG_DIS_PF_DURING_RECTANGLE_RD				BIT(17)					 // Marvin map; writable on the W2182
#define	W218X_CIF_CNTL_DBG_EN_BYTE_ACCESS_DURING_RECTANGLE			BIT(18)					 // Marvin map; writable on the W2182
#define	W218X_CIF_CNTL_DBG_EN_LT_ENDIAN_DW_ACCESS_TO_IND_ADDR		BIT(19)					 // Marvin map; writable on the W2182
#define	W218X_CIF_CNTL_DBG_UNK20									BIT(20)					 // Writable, reset 0
#define	W218X_CIF_CNTL_DBG_INT1_OE									BIT(21)					 // Drive the MM_INT1 pin (ati_initialize_interrupt_manager, srmintmgr.cpp)
#define	W218X_CIF_CNTL_DBG_UNK22									BIT(22)					 // Writable, reset 0
#define	W218X_CIF_CNTL_DBG_INT1_ACTIVE_HIGH							BIT(23)					 // MM_INT1 active high; the OEM polarity of CIF_CNTL.INTERRUPT_ACTIVE_HIGH
#define	W218X_CIF_CNTL_DBG_UNK24									BIT(24)					 // Writable, reset 0
#define	W218X_CIF_CNTL_DBG_DIS_WAITB_IN_4BIT						BIT(25)					 // Marvin map; writable on the W2182
#define	W218X_CIF_CNTL_DBG_EN_RETRY_INTERRUPT						BIT(26)					 // Marvin map; writable on the W2182
#define	W218X_CIF_CNTL_DBG_DIS_QSPI_READ_CFGREGS					BIT(27)					 // Marvin map; writable on the W2182
#define	W218X_CIF_CNTL_DBG_DIS_SDBUF0_DEC_FOR_QSPI					BIT(28)					 // Marvin map; writable on the W2182
#define	W218X_CIF_CNTL_DBG_EN_READ_CACHE							BIT(29)					 // Marvin map; writable on the W2182
#define	W218X_CIF_CNTL_DBG_EN_SWAP_PARAM_DURING_PACK				BIT(30)					 // Marvin map; writable on the W2182
#define	W218X_CIF_CNTL_DBG_CIF_SPARE_5								BIT(31)					 // Marvin map; writable on the W2182

/* CPU interface prefetch control and rectangle access parameters */
#define	W218X_CIF_PF_CNTL											0x0040
#define	W218X_CIF_PF_CNTL_RECTANGLE_PITCH							GENMASK(7, 0)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_CIF_PF_CNTL_RECTANGLE_PITCH_SHIFT						0
#define	W218X_CIF_PF_CNTL_RECTANGLE_LENGTH							GENMASK(15, 8)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_CIF_PF_CNTL_RECTANGLE_LENGTH_SHIFT					8
#define	W218X_CIF_PF_CNTL_DIS_UPPER_BYTE_TO_RST_READ_PATH			BIT(16)					 // Marvin map; writable on the W2182
#define	W218X_CIF_PF_CNTL_DIS_PRE_FETCH_MODE_INVAL					BIT(17)					 // Marvin map; writable on the W2182
#define	W218X_CIF_PF_CNTL_PF_SEL_FIFO_RDYI							BIT(18)					 // Marvin map; writable on the W2182
#define	W218X_CIF_PF_CNTL_PF_ASSERT_RD_DATA_RDY						GENMASK(20, 19)			 // Marvin map; writable on the W2182
#define	W218X_CIF_PF_CNTL_PF_ASSERT_RD_DATA_RDY_SHIFT				19
#define	W218X_CIF_PF_CNTL_EN_POLL_DURING_PF							BIT(21)					 // Marvin map; writable on the W2182
#define	W218X_CIF_PF_CNTL_DIS_4DW_PF_BUF							BIT(22)					 // Marvin map; writable on the W2182
#define	W218X_CIF_PF_CNTL_EN_POLL_DURING_PF_FROM_SD					BIT(23)					 // Marvin map; writable on the W2182
#define	W218X_CIF_PF_CNTL_ABORT_READ_WHOLE_SECTOR_DURING_PF			BIT(24)					 // Marvin map; writable on the W2182
#define	W218X_CIF_PF_CNTL_DIS_SD_PF									BIT(25)					 // Marvin map; writable on the W2182
#define	W218X_CIF_PF_CNTL_DATA_LOST_ERR								BIT(26)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_CIF_PF_CNTL_PF_ADDR_ERR								BIT(27)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_CIF_PF_CNTL_PF_LOAD_MISMATCH_ERR						BIT(28)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_CIF_PF_CNTL_PF_LOAD_EMP_FIFO_ERR						BIT(29)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_CIF_PF_CNTL_CIF_SPARE_6_R								GENMASK(31, 30)			 // Marvin map; partly writable on the W2182
#define	W218X_CIF_PF_CNTL_CIF_SPARE_6_R_SHIFT						30

/* Not referenced by host firmware; ati-host checks its reset value; reset 0x6680 */
#define	W218X_MMREG_048												0x0048
#define	W218X_MMREG_048_UNK0										GENMASK(14, 0)			 // Writable
#define	W218X_MMREG_048_UNK0_SHIFT									0
#define	W218X_MMREG_048_UNK15										BIT(15)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MMREG_048_UNK16										GENMASK(23, 16)			 // Writable
#define	W218X_MMREG_048_UNK16_SHIFT									16
#define	W218X_MMREG_048_UNK24										GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MMREG_048_UNK24_SHIFT									24

/* Not referenced by host firmware; ati-host checks its reset value; reset 0xFFFFFC, like a 24-bit dword address */
#define	W218X_MMREG_04C												0x004C
#define	W218X_MMREG_04C_UNK0										GENMASK(1, 0)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MMREG_04C_UNK0_SHIFT									0
#define	W218X_MMREG_04C_UNK2										GENMASK(23, 2)			 // Writable
#define	W218X_MMREG_04C_UNK2_SHIFT									2
#define	W218X_MMREG_04C_UNK24										GENMASK(27, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MMREG_04C_UNK24_SHIFT									24
#define	W218X_MMREG_04C_UNK28										BIT(28)					 // Writable
#define	W218X_MMREG_04C_UNK29										GENMASK(31, 29)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MMREG_04C_UNK29_SHIFT									29

/* Not referenced by host firmware; ati-host checks its reset value; reset 0xFFFFF0, like a 24-bit dword address */
#define	W218X_MMREG_050												0x0050
#define	W218X_MMREG_050_UNK0										GENMASK(1, 0)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MMREG_050_UNK0_SHIFT									0
#define	W218X_MMREG_050_UNK2										GENMASK(23, 2)			 // Writable
#define	W218X_MMREG_050_UNK2_SHIFT									2
#define	W218X_MMREG_050_UNK24										GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MMREG_050_UNK24_SHIFT									24

/* Host interface options; bit 9 lets DIF_BYPASS disconnect the host interface */
#define	W218X_HOST_IF_CNTL											0x0058
#define	W218X_HOST_IF_CNTL_UNK0										GENMASK(8, 0)			 // Writable, reset 0x0
#define	W218X_HOST_IF_CNTL_UNK0_SHIFT								0
#define	W218X_HOST_IF_CNTL_DIF_BYPASS_DISCONNECT					BIT(9)					 // Let DIF_BYPASS disconnect the host interface
#define	W218X_HOST_IF_CNTL_UNK10									GENMASK(12, 10)			 // Writable, reset 0x0
#define	W218X_HOST_IF_CNTL_UNK10_SHIFT								10
#define	W218X_HOST_IF_CNTL_UNK13									GENMASK(31, 13)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_HOST_IF_CNTL_UNK13_SHIFT								13

/* PLL2 reference and feedback dividers */
#define	W218X_PLL_REF_FB_DIV										0x0084
#define	W218X_PLL_REF_FB_DIV_PLL_REF_DIV							GENMASK(1, 0)			 // Reference divider minus 1
#define	W218X_PLL_REF_FB_DIV_PLL_REF_DIV_SHIFT						0
#define	W218X_PLL_REF_FB_DIV_UNK2									GENMASK(7, 2)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_PLL_REF_FB_DIV_UNK2_SHIFT								2
#define	W218X_PLL_REF_FB_DIV_PLL_FB_DIV_INT							GENMASK(12, 8)			 // Feedback divider integer part minus 1
#define	W218X_PLL_REF_FB_DIV_PLL_FB_DIV_INT_SHIFT					8
#define	W218X_PLL_REF_FB_DIV_UNK13									GENMASK(15, 13)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_PLL_REF_FB_DIV_UNK13_SHIFT							13
#define	W218X_PLL_REF_FB_DIV_PLL_FB_DIV_FRAC						GENMASK(18, 16)			 // Marvin map; writable on the W2182
#define	W218X_PLL_REF_FB_DIV_PLL_FB_DIV_FRAC_SHIFT					16
#define	W218X_PLL_REF_FB_DIV_UNK19									BIT(19)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_PLL_REF_FB_DIV_PLL_RESET_TIME							GENMASK(23, 20)			 // Marvin map; writable on the W2182
#define	W218X_PLL_REF_FB_DIV_PLL_RESET_TIME_SHIFT					20
#define	W218X_PLL_REF_FB_DIV_PLL_LOCK_TIME							GENMASK(31, 24)			 // Reference periods minus 1; also the length of the clock test while PLL2 runs (ati-clock)
#define	W218X_PLL_REF_FB_DIV_PLL_LOCK_TIME_SHIFT					24

/* PLL2 control */
#define	W218X_PLL_CNTL												0x0088
#define	W218X_PLL_CNTL_PLL_PWDN										BIT(0)					 // Power down
#define	W218X_PLL_CNTL_PLL_RESET									BIT(1)					 // Reset
#define	W218X_PLL_CNTL_PLL_PM_EN									BIT(2)					 // Marvin map; writable on the W2182
#define	W218X_PLL_CNTL_PLL_MODE										BIT(3)					 // Marvin map; writable on the W2182
#define	W218X_PLL_CNTL_PLL_REFCLK_SEL								BIT(4)					 // Marvin map; writable on the W2182
#define	W218X_PLL_CNTL_PLL_FBCLK_SEL								BIT(5)					 // Marvin map; writable on the W2182
#define	W218X_PLL_CNTL_PLL_TCPOFF									BIT(6)					 // Marvin map; writable on the W2182
#define	W218X_PLL_CNTL_PLL_RING_OFF									BIT(7)					 // Marvin map; writable on the W2182
#define	W218X_PLL_CNTL_PLL_PCP										GENMASK(10, 8)			 // Marvin map; writable on the W2182
#define	W218X_PLL_CNTL_PLL_PCP_SHIFT								8
#define	W218X_PLL_CNTL_PLL_PVG										GENMASK(13, 11)			 // VCO gain: raises the frequency range (ati-clock)
#define	W218X_PLL_CNTL_PLL_PVG_SHIFT								11
#define	W218X_PLL_CNTL_PLL_IOFFSET									GENMASK(15, 14)			 // VCO current offset: raises the frequency range in smaller steps
#define	W218X_PLL_CNTL_PLL_IOFFSET_SHIFT							14
#define	W218X_PLL_CNTL_UNK16										BIT(16)					 // Writable, reset 0
#define	W218X_PLL_CNTL_UNK17										GENMASK(19, 17)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_PLL_CNTL_UNK17_SHIFT									17
#define	W218X_PLL_CNTL_PLL_DACTAL									GENMASK(23, 20)			 // VCO calibration code: 0 closes the loop, others set a fixed place in the frequency range
#define	W218X_PLL_CNTL_PLL_DACTAL_SHIFT								20
#define	W218X_PLL_CNTL_PLL_CP_CLIP									GENMASK(25, 24)			 // Marvin map; writable on the W2182
#define	W218X_PLL_CNTL_PLL_CP_CLIP_SHIFT							24
#define	W218X_PLL_CNTL_PLL_CONF										GENMASK(28, 26)			 // Marvin map; writable on the W2182
#define	W218X_PLL_CNTL_PLL_CONF_SHIFT								26
#define	W218X_PLL_CNTL_PLL_MBCTRL									GENMASK(30, 29)			 // VCO range
#define	W218X_PLL_CNTL_PLL_MBCTRL_SHIFT								29
#define	W218X_PLL_CNTL_PLL_VCOFR									BIT(31)					 // Lowers the VCO frequency range to about 70 %

/* S domain clock source control */
#define	W218X_SCLK_CNTL												0x008C
#define	W218X_SCLK_CNTL_SCLK_SRC_SEL								GENMASK(1, 0)			 // Marvin map; writable on the W2182
#define	W218X_SCLK_CNTL_SCLK_SRC_SEL_SHIFT							0
#define	W218X_SCLK_CNTL_SCLK_SRC_SEL_PLL2							0x1
#define	W218X_SCLK_CNTL_UNK2										GENMASK(5, 2)			 // Writable, reset 0x0
#define	W218X_SCLK_CNTL_UNK2_SHIFT									2
#define	W218X_SCLK_CNTL_SCLK_POST_DIV_FAST							GENMASK(9, 6)			 // Divider minus 1 with SCLK from PLL2 (2D fill time on a W2182)
#define	W218X_SCLK_CNTL_SCLK_POST_DIV_FAST_SHIFT					6
#define	W218X_SCLK_CNTL_UNK10										BIT(10)					 // Writable, reset 0
#define	W218X_SCLK_CNTL_SCLK_POST_DIV_SLOW							GENMASK(14, 11)			 // Divider minus 1 with SCLK from the reference clock (2D fill time on a W2182)
#define	W218X_SCLK_CNTL_SCLK_POST_DIV_SLOW_SHIFT					11
#define	W218X_SCLK_CNTL_DISP_CG_OK2SWITCH_EN						BIT(15)					 // Marvin map; writable on the W2182
#define	W218X_SCLK_CNTL_SCLK_FORCE_MUX								GENMASK(21, 16)			 // Selects free-running or gated display clocks (ati-display)
#define	W218X_SCLK_CNTL_SCLK_FORCE_MUX_SHIFT						16
#define	W218X_SCLK_CNTL_SCLK_FORCE_MUX_GATED						0x10000
#define	W218X_SCLK_CNTL_BUSY_EXTEND_MUX								GENMASK(26, 22)			 // Marvin map; writable on the W2182
#define	W218X_SCLK_CNTL_BUSY_EXTEND_MUX_SHIFT						22
#define	W218X_SCLK_CNTL_UNK27										GENMASK(28, 27)			 // Writable, reset 0x0
#define	W218X_SCLK_CNTL_UNK27_SHIFT									27
#define	W218X_SCLK_CNTL_UNK29										GENMASK(31, 29)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_SCLK_CNTL_UNK29_SHIFT									29

/* P domain clock source control */
#define	W218X_PCLK_SCLK_CNTL										0x0090
#define	W218X_PCLK_SCLK_CNTL_PCLK_SRC_SEL							GENMASK(1, 0)			 // Marvin map; writable on the W2182
#define	W218X_PCLK_SCLK_CNTL_PCLK_SRC_SEL_SHIFT						0
#define	W218X_PCLK_SCLK_CNTL_CG_DEBUG_PCLK							GENMASK(3, 2)			 // Marvin map; writable on the W2182
#define	W218X_PCLK_SCLK_CNTL_CG_DEBUG_PCLK_SHIFT					2
#define	W218X_PCLK_SCLK_CNTL_PCLK_POST_DIV							GENMASK(7, 4)			 // Pixel clock divider minus 1 (ati-tft-cli)
#define	W218X_PCLK_SCLK_CNTL_PCLK_POST_DIV_SHIFT					4
#define	W218X_PCLK_SCLK_CNTL_UNK8									BIT(8)					 // Writable, reset 0
#define	W218X_PCLK_SCLK_CNTL_PE_PWR									BIT(9)					 // Pixel engine power (ASIC_ACTION_PWRMGT_PE_PWR_SET); reset 1
#define	W218X_PCLK_SCLK_CNTL_UNK10									GENMASK(11, 10)			 // Written 2 with the 6-bit RGB interface; reset 0
#define	W218X_PCLK_SCLK_CNTL_UNK10_SHIFT							10
#define	W218X_PCLK_SCLK_CNTL_UNK12									GENMASK(31, 12)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_PCLK_SCLK_CNTL_UNK12_SHIFT							12

/* Clock frequency test counter */
#define	W218X_CLK_TEST_CNTL											0x0094
#define	W218X_CLK_TEST_CNTL_TESTCLK_SEL								GENMASK(4, 0)			 // Clock to count
#define	W218X_CLK_TEST_CNTL_TESTCLK_SEL_SHIFT						0
#define	W218X_CLK_TEST_CNTL_TESTCLK_SEL_PLL2						0x1
#define	W218X_CLK_TEST_CNTL_TESTCLK_SEL_XTAL						0x2
#define	W218X_CLK_TEST_CNTL_TESTCLK_SEL_VCLK						0x11
#define	W218X_CLK_TEST_CNTL_TESTCLK_SEL_VCLK_SOURCE					0x16
#define	W218X_CLK_TEST_CNTL_CG_DEBUG_TESTSEL						GENMASK(7, 5)			 // Marvin map; writable on the W2182
#define	W218X_CLK_TEST_CNTL_CG_DEBUG_TESTSEL_SHIFT					5
#define	W218X_CLK_TEST_CNTL_START_CHECK_FREQ						BIT(8)					 // Start counting
#define	W218X_CLK_TEST_CNTL_TSTCOUNT_RST							BIT(9)					 // Reset the counter
#define	W218X_CLK_TEST_CNTL_TESTCLK_THROUGH_VCLKO					BIT(10)					 // Marvin map; writable on the W2182
#define	W218X_CLK_TEST_CNTL_UNK11									BIT(11)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CLK_TEST_CNTL_PLL_LOCKED								BIT(12)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_CLK_TEST_CNTL_UNK13									BIT(13)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CLK_TEST_CNTL_PLL_32_LOCKED							BIT(14)					 // Marvin map; reads 1 after writes on the W2182
#define	W218X_CLK_TEST_CNTL_UNK15									BIT(15)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CLK_TEST_CNTL_TEST_COUNT								GENMASK(23, 16)			 // Counted clock edges
#define	W218X_CLK_TEST_CNTL_TEST_COUNT_SHIFT						16
#define	W218X_CLK_TEST_CNTL_UNK24									GENMASK(27, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CLK_TEST_CNTL_UNK24_SHIFT								24
#define	W218X_CLK_TEST_CNTL_UNK28									BIT(28)					 // Writable, reset 0
#define	W218X_CLK_TEST_CNTL_UNK29									GENMASK(31, 29)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CLK_TEST_CNTL_UNK29_SHIFT								29

/* Power management control */
#define	W218X_PWRMGT_CNTL											0x0098
#define	W218X_PWRMGT_CNTL_PWM_ENABLE								BIT(0)					 // Marvin map; writable on the W2182
#define	W218X_PWRMGT_CNTL_CG_DEBUG_PWM								BIT(1)					 // Marvin map; writable on the W2182
#define	W218X_PWRMGT_CNTL_PWM_MODE_REQ								GENMASK(3, 2)			 // Requested power-management mode, reported in STATUS.SYSTEM_PWM_MODE
#define	W218X_PWRMGT_CNTL_PWM_MODE_REQ_SHIFT						2
#define	W218X_PWRMGT_CNTL_PWM_WAKEUP_COND							GENMASK(5, 4)			 // Marvin map; writable on the W2182
#define	W218X_PWRMGT_CNTL_PWM_WAKEUP_COND_SHIFT						4
#define	W218X_PWRMGT_CNTL_PWM_FAST_NOML_HW_EN						BIT(6)					 // The chip leaves Fast mode by itself after PWM_IDLE_TIMER
#define	W218X_PWRMGT_CNTL_PWM_NOML_FAST_HW_EN						BIT(7)					 // The chip enters Fast mode by itself on PWM_NOML_FAST_COND
#define	W218X_PWRMGT_CNTL_PWM_FAST_NOML_COND						GENMASK(11, 8)			 // Marvin map; writable on the W2182
#define	W218X_PWRMGT_CNTL_PWM_FAST_NOML_COND_SHIFT					8
#define	W218X_PWRMGT_CNTL_PWM_NOML_FAST_COND						GENMASK(15, 12)			 // Normal to Fast condition; 0, 1, 2, 12 and 15 never switch, 8 works like 4 (measured on the W2182)
#define	W218X_PWRMGT_CNTL_PWM_NOML_FAST_COND_SHIFT					12
#define	W218X_PWRMGT_CNTL_PWM_NOML_FAST_COND_ACTIVITY				0x4000
#define	W218X_PWRMGT_CNTL_PWM_IDLE_TIMER							GENMASK(23, 16)			 // Idle time before Fast returns to Normal, about 370 us at 0xFF
#define	W218X_PWRMGT_CNTL_PWM_IDLE_TIMER_SHIFT						16
#define	W218X_PWRMGT_CNTL_UNK24										GENMASK(31, 24)			 // Writable, reset 0x0
#define	W218X_PWRMGT_CNTL_UNK24_SHIFT								24

/* Power management control 2; the power init sets bits 5, 8, 13 and 14 */
#define	W218X_PWRMGT_CNTL_2											0x009C
#define	W218X_PWRMGT_CNTL_2_PWM_TIMER_EXTENDED						GENMASK(3, 0)			 // Marvin map; writable on the W2182
#define	W218X_PWRMGT_CNTL_2_PWM_TIMER_EXTENDED_SHIFT				0
#define	W218X_PWRMGT_CNTL_2_SCLK_SEL_IGNORE_PWM						BIT(4)					 // Marvin map; writable on the W2182
#define	W218X_PWRMGT_CNTL_2_PCLK_SEL_IGNORE_PWM						BIT(5)					 // Marvin map; writable on the W2182
#define	W218X_PWRMGT_CNTL_2_SCLK_FREQ_CHANGE_ONLY_PLL_SRC			BIT(6)					 // SCLK from the reference clock follows the mode: 1 divides by SCLK_POST_DIV_FAST in Fast mode, 0 always by SCLK_POST_DIV_SLOW
#define	W218X_PWRMGT_CNTL_2_PWM_AUTO_SUSPEND_EN						BIT(7)					 // Marvin map; writable on the W2182
#define	W218X_PWRMGT_CNTL_2_PWM_WAKEUP_COND_EXT						BIT(8)					 // Marvin map; writable on the W2182
#define	W218X_PWRMGT_CNTL_2_UNK9									BIT(9)					 // Cleared by ati_set_power_state for standby
#define	W218X_PWRMGT_CNTL_2_UNK10									BIT(10)					 // Set by ati_set_power_state for standby mode 6 (PLL_32 off)
#define	W218X_PWRMGT_CNTL_2_UNK11									BIT(11)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_PWRMGT_CNTL_2_UNK12									BIT(12)					 // Set for OEM hwAutoFastTurboSwitch: one of the header names PWM_FAST0_FAST1_HW_EN, PWM_FAST1_FAST0_HW_EN
#define	W218X_PWRMGT_CNTL_2_VCLK_SEL_IGNORE_PWM						BIT(13)					 // Marvin map; writable on the W2182
#define	W218X_PWRMGT_CNTL_2_CCLK_SEL_IGNORE_PWM						BIT(14)					 // Marvin map; writable on the W2182
#define	W218X_PWRMGT_CNTL_2_UNK15									BIT(15)					 // Set for OEM hwAutoModeSwitch or hwAutoFastTurboSwitch
#define	W218X_PWRMGT_CNTL_2_PWM_BUSY_SUSPEND_TIMER					GENMASK(23, 16)			 // Marvin map; writable on the W2182
#define	W218X_PWRMGT_CNTL_2_PWM_BUSY_SUSPEND_TIMER_SHIFT			16
#define	W218X_PWRMGT_CNTL_2_UNK24									GENMASK(31, 24)			 // Writable, reset 0x0
#define	W218X_PWRMGT_CNTL_2_UNK24_SHIFT								24

/* Clock test status; bit 2 marks an invalid count */
#define	W218X_CLK_TEST_STATUS										0x00A0
#define	W218X_CLK_TEST_STATUS_UNK0									BIT(0)					 // Reads 1 after writing ones or zeros
#define	W218X_CLK_TEST_STATUS_UNK1									BIT(1)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CLK_TEST_STATUS_TEST_COUNT_INVALID					BIT(2)					 // CLK_TEST_CNTL.TEST_COUNT overflowed; the firmware then reports 0x100
#define	W218X_CLK_TEST_STATUS_UNK3									BIT(3)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CLK_TEST_STATUS_UNK4									BIT(4)					 // Reads 1 after writing ones or zeros
#define	W218X_CLK_TEST_STATUS_UNK5									GENMASK(15, 5)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CLK_TEST_STATUS_UNK5_SHIFT							5
#define	W218X_CLK_TEST_STATUS_UNK16									GENMASK(27, 16)			 // Writable, reset 0x0
#define	W218X_CLK_TEST_STATUS_UNK16_SHIFT							16
#define	W218X_CLK_TEST_STATUS_UNK28									GENMASK(31, 28)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CLK_TEST_STATUS_UNK28_SHIFT							28

/* PLL_32 reference and feedback dividers */
#define	W218X_PLL_32_REF_FB_DIV										0x00B4
#define	W218X_PLL_32_REF_FB_DIV_PLL_32_FB_DIV						GENMASK(7, 0)			 // Marvin map; writable on the W2182
#define	W218X_PLL_32_REF_FB_DIV_PLL_32_FB_DIV_SHIFT					0
#define	W218X_PLL_32_REF_FB_DIV_PLL_32_RESET_TIME					GENMASK(9, 8)			 // Marvin map; writable on the W2182
#define	W218X_PLL_32_REF_FB_DIV_PLL_32_RESET_TIME_SHIFT				8
#define	W218X_PLL_32_REF_FB_DIV_PLL_32_LOCK_TIME					GENMASK(15, 10)			 // Marvin map; writable on the W2182
#define	W218X_PLL_32_REF_FB_DIV_PLL_32_LOCK_TIME_SHIFT				10
#define	W218X_PLL_32_REF_FB_DIV_PLL_32_REF_DIV						GENMASK(17, 16)			 // Marvin map; writable on the W2182
#define	W218X_PLL_32_REF_FB_DIV_PLL_32_REF_DIV_SHIFT				16
#define	W218X_PLL_32_REF_FB_DIV_UNK18								BIT(18)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_PLL_32_REF_FB_DIV_UNK19								GENMASK(27, 19)			 // Writable, reset 0x20
#define	W218X_PLL_32_REF_FB_DIV_UNK19_SHIFT							19
#define	W218X_PLL_32_REF_FB_DIV_UNK28								GENMASK(29, 28)			 // Written 1 by ati_configure_pll32
#define	W218X_PLL_32_REF_FB_DIV_UNK28_SHIFT							28
#define	W218X_PLL_32_REF_FB_DIV_PLL_32_FB_DIV_HI					GENMASK(31, 30)			 // Feedback divider bits 9:8 (ati_configure_pll32)
#define	W218X_PLL_32_REF_FB_DIV_PLL_32_FB_DIV_HI_SHIFT				30

/* PLL_32 control */
#define	W218X_PLL_32_CNTL											0x00B8
#define	W218X_PLL_32_CNTL_PLL_32_PWDN								BIT(0)					 // Marvin map; writable on the W2182
#define	W218X_PLL_32_CNTL_PLL_32_RESET								BIT(1)					 // Marvin map; writable on the W2182
#define	W218X_PLL_32_CNTL_PLL_32_PM_EN								BIT(2)					 // Marvin map; writable on the W2182
#define	W218X_PLL_32_CNTL_PLL_32_PCP								GENMASK(5, 3)			 // Marvin map; writable on the W2182
#define	W218X_PLL_32_CNTL_PLL_32_PCP_SHIFT							3
#define	W218X_PLL_32_CNTL_PLL_32_PDC								GENMASK(7, 6)			 // Marvin map; writable on the W2182
#define	W218X_PLL_32_CNTL_PLL_32_PDC_SHIFT							6
#define	W218X_PLL_32_CNTL_PLL_32_MODE								BIT(8)					 // Marvin map; writable on the W2182
#define	W218X_PLL_32_CNTL_PLL_32_REFCLK_SEL							BIT(9)					 // Marvin map; writable on the W2182
#define	W218X_PLL_32_CNTL_PLL_32_FBCLK_SEL							BIT(10)					 // Marvin map; writable on the W2182
#define	W218X_PLL_32_CNTL_PLL_32_TMONEN								BIT(11)					 // Marvin map; writable on the W2182
#define	W218X_PLL_32_CNTL_PLL_32_PVG								GENMASK(15, 12)			 // Marvin map; writable on the W2182
#define	W218X_PLL_32_CNTL_PLL_32_PVG_SHIFT							12
#define	W218X_PLL_32_CNTL_UNK16										GENMASK(31, 16)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_PLL_32_CNTL_UNK16_SHIFT								16

/* CCLK source and divider */
#define	W218X_CCLK_CNTL												0x00BC
#define	W218X_CCLK_CNTL_CCLK_SRC_SEL								GENMASK(1, 0)			 // Marvin map; writable on the W2182
#define	W218X_CCLK_CNTL_CCLK_SRC_SEL_SHIFT							0
#define	W218X_CCLK_CNTL_CCLK_POST_DIV								GENMASK(4, 2)			 // Marvin map; writable on the W2182
#define	W218X_CCLK_CNTL_CCLK_POST_DIV_SHIFT							2
#define	W218X_CCLK_CNTL_UNK5										GENMASK(7, 5)			 // Writable, reset 0x0
#define	W218X_CCLK_CNTL_UNK5_SHIFT									5
#define	W218X_CCLK_CNTL_UNK8										GENMASK(31, 8)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CCLK_CNTL_UNK8_SHIFT									8

/* VIP clock control */
#define	W218X_VCLK_CNTL												0x00C0
#define	W218X_VCLK_CNTL_VCLK_SRC_SEL								GENMASK(1, 0)			 // Clock source
#define	W218X_VCLK_CNTL_VCLK_SRC_SEL_SHIFT							0
#define	W218X_VCLK_CNTL_VCLK_SRC_SEL_XTAL							0x0
#define	W218X_VCLK_CNTL_VCLK_SRC_SEL_PLL2							0x1
#define	W218X_VCLK_CNTL_VCLK_POST_DIV								GENMASK(5, 2)			 // Divider minus 1
#define	W218X_VCLK_CNTL_VCLK_POST_DIV_SHIFT							2
#define	W218X_VCLK_CNTL_VIPCLKO_EN									BIT(6)					 // Drive VCLK on the VIPCLKO camera clock pin
#define	W218X_VCLK_CNTL_UNK7										BIT(7)					 // Writable, reset 0
#define	W218X_VCLK_CNTL_UNK8										GENMASK(31, 8)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_VCLK_CNTL_UNK8_SHIFT									8

/* Dynamic core voltage control, set from AhiPwrMgtParms_t dynVolt* at power init; the firmware keeps it off */
#define	W218X_DYN_VOLT_CNTL											0x00C4
#define	W218X_DYN_VOLT_CNTL_DYN_VOLT_EN								BIT(0)					 // OEM dynVoltEn; the firmware rejects anything but 0
#define	W218X_DYN_VOLT_CNTL_UNK1									BIT(1)					 // Writable, reset 0
#define	W218X_DYN_VOLT_CNTL_DYN_VOLT_MODE							BIT(2)					 // OEM dynVoltMode: 0 VID or DAC, 1 PWM
#define	W218X_DYN_VOLT_CNTL_DYN_VOLT_THRESH							BIT(3)					 // OEM dynVoltThresh: 0 for 64 XCLK, 1 for 128 XCLK
#define	W218X_DYN_VOLT_CNTL_DYN_VOLT_DELAY_RISE						GENMASK(5, 4)			 // OEM dynVoltDelayRise: 0-3 for 260, 520, 780, 1040 XCLK
#define	W218X_DYN_VOLT_CNTL_DYN_VOLT_DELAY_RISE_SHIFT				4
#define	W218X_DYN_VOLT_CNTL_DYN_VOLT_DELAY_FALL						GENMASK(7, 6)			 // OEM dynVoltDelayFall: 0-3 for 260, 520, 780, 1040 XCLK
#define	W218X_DYN_VOLT_CNTL_DYN_VOLT_DELAY_FALL_SHIFT				6
#define	W218X_DYN_VOLT_CNTL_UNK8									BIT(8)					 // Applies the level of UNK9 by software; the firmware then waits 1 ms
#define	W218X_DYN_VOLT_CNTL_UNK9									GENMASK(10, 9)			 // Software level, 0 low or 1 high; written with UNK8
#define	W218X_DYN_VOLT_CNTL_UNK9_SHIFT								9
#define	W218X_DYN_VOLT_CNTL_DYN_VOLT_V0								GENMASK(15, 11)			 // OEM dynVoltV0: PWM duty, 0 low, 8 half, 16 and more high; 2 bits in VID mode
#define	W218X_DYN_VOLT_CNTL_DYN_VOLT_V0_SHIFT						11
#define	W218X_DYN_VOLT_CNTL_UNK16									GENMASK(18, 16)			 // Writable, reset 0x0
#define	W218X_DYN_VOLT_CNTL_UNK16_SHIFT								16
#define	W218X_DYN_VOLT_CNTL_DYN_VOLT_V1								GENMASK(23, 19)			 // OEM dynVoltV1, coded as DYN_VOLT_V0
#define	W218X_DYN_VOLT_CNTL_DYN_VOLT_V1_SHIFT						19
#define	W218X_DYN_VOLT_CNTL_UNK24									BIT(24)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DYN_VOLT_CNTL_UNK25									BIT(25)					 // Reads 1 after writing ones or zeros
#define	W218X_DYN_VOLT_CNTL_UNK26									GENMASK(28, 26)			 // Writable, reset 0x0
#define	W218X_DYN_VOLT_CNTL_UNK26_SHIFT								26
#define	W218X_DYN_VOLT_CNTL_UNK29									GENMASK(31, 29)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DYN_VOLT_CNTL_UNK29_SHIFT								29

/* TFT-CLI clock, VCLK_CNTL layout; set from the pixel clock and the CLI clocks per pixel; POST_DIV slows down the panel bus */
#define	W218X_TFT_CLI_CLK_CNTL										0x00CC
#define	W218X_TFT_CLI_CLK_CNTL_SRC_SEL								GENMASK(1, 0)			 // Clock source
#define	W218X_TFT_CLI_CLK_CNTL_SRC_SEL_SHIFT						0
#define	W218X_TFT_CLI_CLK_CNTL_SRC_SEL_XTAL							0x0
#define	W218X_TFT_CLI_CLK_CNTL_SRC_SEL_PLL2							0x1
#define	W218X_TFT_CLI_CLK_CNTL_POST_DIV								GENMASK(5, 2)			 // Divider minus 1
#define	W218X_TFT_CLI_CLK_CNTL_POST_DIV_SHIFT						2

/* PLL_32_I2S dividers (W2282 TRM Figure 3.64: 9-bit and 10-bit); programmed by ati_configure_pll32_i2s, left off on the W2182 */
#define	W218X_PLL_32_I2S_REF_FB_DIV									0x00D0
#define	W218X_PLL_32_I2S_REF_FB_DIV_FB_DIV							GENMASK(9, 0)			 // Divider - 1 from the clock table
#define	W218X_PLL_32_I2S_REF_FB_DIV_FB_DIV_SHIFT					0
#define	W218X_PLL_32_I2S_REF_FB_DIV_UNK10							GENMASK(11, 10)			 // From the clock table
#define	W218X_PLL_32_I2S_REF_FB_DIV_UNK10_SHIFT						10
#define	W218X_PLL_32_I2S_REF_FB_DIV_UNK12							GENMASK(18, 12)			 // Writable, reset 0x0
#define	W218X_PLL_32_I2S_REF_FB_DIV_UNK12_SHIFT						12
#define	W218X_PLL_32_I2S_REF_FB_DIV_REF_DIV							GENMASK(27, 19)			 // Divider - 1 from the clock table
#define	W218X_PLL_32_I2S_REF_FB_DIV_REF_DIV_SHIFT					19
#define	W218X_PLL_32_I2S_REF_FB_DIV_UNK28							BIT(28)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_PLL_32_I2S_REF_FB_DIV_UNK29							GENMASK(30, 29)			 // Written 3
#define	W218X_PLL_32_I2S_REF_FB_DIV_UNK29_SHIFT						29
#define	W218X_PLL_32_I2S_REF_FB_DIV_UNK31							BIT(31)					 // Reads 0 after writing ones or zeros (read only, write only or locked)

/* PLL_32_I2S control, PLL_32_CNTL layout (W2282 TRM Figure 3.64); left off on the W2182 */
#define	W218X_PLL_32_I2S_CNTL										0x00D4
#define	W218X_PLL_32_I2S_CNTL_PWDN									BIT(0)					 // Power down
#define	W218X_PLL_32_I2S_CNTL_RESET									BIT(1)					 // Reset
#define	W218X_PLL_32_I2S_CNTL_PM_EN									BIT(2)
#define	W218X_PLL_32_I2S_CNTL_PCP									GENMASK(5, 3)			 // Written 1
#define	W218X_PLL_32_I2S_CNTL_PCP_SHIFT								3
#define	W218X_PLL_32_I2S_CNTL_PDC									GENMASK(7, 6)			 // Written 2
#define	W218X_PLL_32_I2S_CNTL_PDC_SHIFT								6
#define	W218X_PLL_32_I2S_CNTL_UNK8									GENMASK(11, 8)			 // Writable, reset 0x0
#define	W218X_PLL_32_I2S_CNTL_UNK8_SHIFT							8
#define	W218X_PLL_32_I2S_CNTL_PVG									GENMASK(15, 12)			 // Written 4
#define	W218X_PLL_32_I2S_CNTL_PVG_SHIFT								12
#define	W218X_PLL_32_I2S_CNTL_UNK16									GENMASK(22, 16)			 // OEM value
#define	W218X_PLL_32_I2S_CNTL_UNK16_SHIFT							16
#define	W218X_PLL_32_I2S_CNTL_UNK23									BIT(23)					 // OEM flag
#define	W218X_PLL_32_I2S_CNTL_UNK24									GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_PLL_32_I2S_CNTL_UNK24_SHIFT							24

/* i2s_dac_cntl of W2282 TRM Figure 3.64: the 7-bit dividers of I2S_TX_CLK, I2S_RX_CLK and I2S_DAC_CLK from PLL_32_I2S; written only by ati_configure_i2s_clocks */
#define	W218X_I2S_DAC_CNTL											0x00D8
#define	W218X_I2S_DAC_CNTL_CLK0_DIV									GENMASK(6, 0)			 // Divider - 1 from the TIMER_COUNT clock to the bit clock of both ports (ati-audio)
#define	W218X_I2S_DAC_CNTL_CLK0_DIV_SHIFT							0
#define	W218X_I2S_DAC_CNTL_UNK7										BIT(7)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_I2S_DAC_CNTL_CLK1_DIV									GENMASK(14, 8)			 // Divider - 1 of one of I2S_TX_CLK, I2S_RX_CLK, I2S_DAC_CLK
#define	W218X_I2S_DAC_CNTL_CLK1_DIV_SHIFT							8
#define	W218X_I2S_DAC_CNTL_UNK15									GENMASK(19, 15)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_I2S_DAC_CNTL_UNK15_SHIFT								15
#define	W218X_I2S_DAC_CNTL_CLK2_DIV									GENMASK(26, 20)			 // Divider - 1 of one of I2S_TX_CLK, I2S_RX_CLK, I2S_DAC_CLK
#define	W218X_I2S_DAC_CNTL_CLK2_DIV_SHIFT							20
#define	W218X_I2S_DAC_CNTL_UNK27									GENMASK(31, 27)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_I2S_DAC_CNTL_UNK27_SHIFT								27

/* Audio clock selects, written only by ati_configure_i2s_clocks */
#define	W218X_AUDIO_CLK_CNTL										0x00DC
#define	W218X_AUDIO_CLK_CNTL_CLK0_SEL								GENMASK(1, 0)			 // Source select of the first audio clock
#define	W218X_AUDIO_CLK_CNTL_CLK0_SEL_SHIFT							0
#define	W218X_AUDIO_CLK_CNTL_UNK2									BIT(2)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_AUDIO_CLK_CNTL_UNK3									BIT(3)					 // Always set
#define	W218X_AUDIO_CLK_CNTL_UNK4									GENMASK(5, 4)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_AUDIO_CLK_CNTL_UNK4_SHIFT								4
#define	W218X_AUDIO_CLK_CNTL_UNK6									BIT(6)					 // Set by audio clock modes 0, 2, 4; together with CLK0_ON it samples the data to the host with the ATI clock and distorts it on a host clock
#define	W218X_AUDIO_CLK_CNTL_UNK7									BIT(7)					 // Set by every audio clock mode on chips with an OEM flag
#define	W218X_AUDIO_CLK_CNTL_CLK0_ON								GENMASK(9, 8)			 // First audio clock active, both bits
#define	W218X_AUDIO_CLK_CNTL_CLK0_ON_SHIFT							8
#define	W218X_AUDIO_CLK_CNTL_UNK10									GENMASK(11, 10)			 // Modes 0 and 1 without the OEM flag
#define	W218X_AUDIO_CLK_CNTL_UNK10_SHIFT							10
#define	W218X_AUDIO_CLK_CNTL_UNK12									GENMASK(14, 12)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_AUDIO_CLK_CNTL_UNK12_SHIFT							12
#define	W218X_AUDIO_CLK_CNTL_UNK15									BIT(15)					 // Set by mode 2
#define	W218X_AUDIO_CLK_CNTL_UNK16									BIT(16)					 // Set by every mode
#define	W218X_AUDIO_CLK_CNTL_UNK17									GENMASK(18, 17)			 // 1 for modes 0-1, 0 for 2-3, 2 for 4-5
#define	W218X_AUDIO_CLK_CNTL_UNK17_SHIFT							17
#define	W218X_AUDIO_CLK_CNTL_UNK19									BIT(19)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_AUDIO_CLK_CNTL_CLK1_ON								GENMASK(21, 20)			 // Second audio clock active, both bits
#define	W218X_AUDIO_CLK_CNTL_CLK1_ON_SHIFT							20
#define	W218X_AUDIO_CLK_CNTL_UNK22									GENMASK(23, 22)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_AUDIO_CLK_CNTL_UNK22_SHIFT							22
#define	W218X_AUDIO_CLK_CNTL_UNK24									BIT(24)					 // Cleared
#define	W218X_AUDIO_CLK_CNTL_CLK2_ON								BIT(25)					 // Third audio clock active
#define	W218X_AUDIO_CLK_CNTL_UNK26									GENMASK(31, 26)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_AUDIO_CLK_CNTL_UNK26_SHIFT							26

/* Engine status */
#define	W218X_RBBM_STATUS											0x0140
#define	W218X_RBBM_STATUS_CMDFIFO_AVAIL								GENMASK(6, 0)			 // Free entries of the 16-entry command FIFO
#define	W218X_RBBM_STATUS_CMDFIFO_AVAIL_SHIFT						0
#define	W218X_RBBM_STATUS_UNK7										BIT(7)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RBBM_STATUS_HIRQ_ON_RBB								BIT(8)					 // Marvin map; reads 1 after writes on the W2182
#define	W218X_RBBM_STATUS_CPRQ_ON_RBB								BIT(9)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_RBBM_STATUS_CFRQ_ON_RBB								BIT(10)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_RBBM_STATUS_HIRQ_IN_RTBUF								BIT(11)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_RBBM_STATUS_CPRQ_IN_RTBUF								BIT(12)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_RBBM_STATUS_CFRQ_IN_RTBUF								BIT(13)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_RBBM_STATUS_CF_PIPE_BUSY								BIT(14)					 // 1 while WAIT_UNTIL or a 2D operation holds the command FIFO
#define	W218X_RBBM_STATUS_ENG_EV_BUSY								BIT(15)					 // 1 while WAIT_UNTIL holds the command FIFO
#define	W218X_RBBM_STATUS_CP_CMDSTRM_BUSY							BIT(16)					 // 1 while the CP has a packet
#define	W218X_RBBM_STATUS_E2_BUSY									BIT(17)					 // 1 while a 2D operation runs or unused host data is left
#define	W218X_RBBM_STATUS_JM_BUSY									BIT(18)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_RBBM_STATUS_BM_NOT_CLEAN								BIT(19)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_RBBM_STATUS_E3_BUSY									BIT(20)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_RBBM_STATUS_SAB_BUSY									BIT(21)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_RBBM_STATUS_UNK22										GENMASK(30, 22)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RBBM_STATUS_UNK22_SHIFT								22
#define	W218X_RBBM_STATUS_GUI_ACTIVE								BIT(31)					 // CP, command FIFO or 2D engine busy

/* Register backbone control: settle and abort timing */
#define	W218X_RBBM_CNTL												0x0144
#define	W218X_RBBM_CNTL_RB_SETTLE									GENMASK(3, 0)			 // Marvin map; writable on the W2182
#define	W218X_RBBM_CNTL_RB_SETTLE_SHIFT								0
#define	W218X_RBBM_CNTL_ABORTCLKS_HI								GENMASK(6, 4)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_RBBM_CNTL_ABORTCLKS_HI_SHIFT							4
#define	W218X_RBBM_CNTL_UNK7										BIT(7)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RBBM_CNTL_ABORTCLKS_CP								GENMASK(10, 8)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_RBBM_CNTL_ABORTCLKS_CP_SHIFT							8
#define	W218X_RBBM_CNTL_UNK11										BIT(11)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RBBM_CNTL_ABORTCLKS_CFIFO								GENMASK(14, 12)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_RBBM_CNTL_ABORTCLKS_CFIFO_SHIFT						12
#define	W218X_RBBM_CNTL_UNK15										BIT(15)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RBBM_CNTL_CPQ_DATA_SWAP								BIT(16)					 // Marvin map; writable on the W2182
#define	W218X_RBBM_CNTL_NO_ABORT_I2C								BIT(17)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_RBBM_CNTL_NO_ABORT_E3									BIT(18)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_RBBM_CNTL_NO_ABORT_RTDMA								BIT(19)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_RBBM_CNTL_NO_ABORT_SAB								BIT(20)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_RBBM_CNTL_NO_ABORT_IDCT								BIT(21)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_RBBM_CNTL_NO_ABORT_USB								BIT(22)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_RBBM_CNTL_NO_ABORT_TS									BIT(23)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_RBBM_CNTL_NO_ABORT_CP									BIT(24)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_RBBM_CNTL_NO_ABORT_HI									BIT(25)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_RBBM_CNTL_NO_ABORT_SD									BIT(26)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_RBBM_CNTL_NO_ABORT_MC									BIT(27)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_RBBM_CNTL_NO_ABORT_BM									BIT(28)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_RBBM_CNTL_NO_ABORT_VIP								BIT(29)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_RBBM_CNTL_NO_ABORT_DISP								BIT(30)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_RBBM_CNTL_NO_ABORT_CG									BIT(31)					 // Marvin map; reads 0 after writes on the W2182

/* Block soft resets; bit 20 holds media DSP 0 */
#define	W218X_RBBM_SOFT_RESET										0x0148
#define	W218X_RBBM_SOFT_RESET_SOFT_RESET_CP							BIT(0)					 // Marvin map; writable on the W2182
#define	W218X_RBBM_SOFT_RESET_SOFT_RESET_HI							BIT(1)					 // Marvin map; writable on the W2182
#define	W218X_RBBM_SOFT_RESET_SOFT_RESET_TS							BIT(2)					 // Marvin map; writable on the W2182
#define	W218X_RBBM_SOFT_RESET_JPEG									BIT(3)					 // JPEG reset; a pulse before each encode lets the output channel finish (ati-vip)
#define	W218X_RBBM_SOFT_RESET_SOFT_RESET_E3							BIT(4)					 // Marvin map; writable on the W2182
#define	W218X_RBBM_SOFT_RESET_SOFT_RESET_E2							BIT(5)					 // Marvin map; writable on the W2182
#define	W218X_RBBM_SOFT_RESET_SOFT_RESET_USB						BIT(6)					 // Marvin map; writable on the W2182
#define	W218X_RBBM_SOFT_RESET_SOFT_RESET_SD							BIT(7)					 // Marvin map; writable on the W2182
#define	W218X_RBBM_SOFT_RESET_SOFT_RESET_MC							BIT(8)					 // Marvin map; writable on the W2182
#define	W218X_RBBM_SOFT_RESET_SOFT_RESET_BM							BIT(9)					 // Marvin map; writable on the W2182
#define	W218X_RBBM_SOFT_RESET_VIP									BIT(10)					 // VIP reset; a pulse rearms capture after a stop in mid-frame (ati-vip)
#define	W218X_RBBM_SOFT_RESET_SOFT_RESET_DISP						BIT(11)					 // Marvin map; writable on the W2182
#define	W218X_RBBM_SOFT_RESET_SOFT_RESET_CG							BIT(12)					 // Marvin map; writable on the W2182
#define	W218X_RBBM_SOFT_RESET_SOFT_RESET_SAB						BIT(13)					 // Marvin map; writable on the W2182
#define	W218X_RBBM_SOFT_RESET_SOFT_RESET_I2C						BIT(14)					 // Marvin map; writable on the W2182
#define	W218X_RBBM_SOFT_RESET_SOFT_RESET_QSPI						BIT(15)					 // Marvin map; writable on the W2182
#define	W218X_RBBM_SOFT_RESET_AUDIO									BIT(16)					 // Audio port reset; empties both queues and stops the buffers (ati-audio)
#define	W218X_RBBM_SOFT_RESET_UNK17									GENMASK(19, 17)			 // Writable, reset 0x0
#define	W218X_RBBM_SOFT_RESET_UNK17_SHIFT							17
#define	W218X_RBBM_SOFT_RESET_DSP0									BIT(20)					 // Hold media DSP 0 in reset
#define	W218X_RBBM_SOFT_RESET_DSP1									BIT(21)					 // Hold media DSP 1 in reset; releasing it boots the core (ati-media)
#define	W218X_RBBM_SOFT_RESET_UNK22									BIT(22)					 // Writable, reset 0
#define	W218X_RBBM_SOFT_RESET_UNK23									GENMASK(31, 23)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RBBM_SOFT_RESET_UNK23_SHIFT							23

/* Not referenced by host firmware; ati-host checks its reset value; reset 0x800 */
#define	W218X_MMREG_154												0x0154
#define	W218X_MMREG_154_UNK0										GENMASK(9, 0)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MMREG_154_UNK0_SHIFT									0
#define	W218X_MMREG_154_UNK10										GENMASK(31, 10)			 // Writable
#define	W218X_MMREG_154_UNK10_SHIFT									10

/* Host firmware writes 0x244 with the display interfaces (ati_configure_display_interfaces) */
#define	W218X_MMREG_158												0x0158
#define	W218X_MMREG_158_UNK0										GENMASK(31, 0)			 // Written 0x244 by host firmware
#define	W218X_MMREG_158_UNK0_SHIFT									0

/* Media DSP interrupt masks; the firmware clears a bit to let that core interrupt the host */
#define	W218X_DSP_INT_MASK											0x015C
#define	W218X_DSP_INT_MASK_UNK0										GENMASK(13, 0)			 // Writable, reset 0x0
#define	W218X_DSP_INT_MASK_UNK0_SHIFT								0
#define	W218X_DSP_INT_MASK_DSP0_INT_MASK							BIT(14)					 // Keep the DSP 0 interrupt off MM_INT0; GEN_INT_STATUS bit 14 still latches (ati-dsp-control)
#define	W218X_DSP_INT_MASK_UNK15									GENMASK(25, 15)			 // Writable, reset 0x0
#define	W218X_DSP_INT_MASK_UNK15_SHIFT								15
#define	W218X_DSP_INT_MASK_DSP1_INT_MASK							BIT(26)					 // Keep the DSP 1 interrupt off MM_INT0; GEN_INT_STATUS bit 26 still latches (ati-dsp-control)
#define	W218X_DSP_INT_MASK_UNK27									GENMASK(31, 27)			 // Writable, reset 0x0
#define	W218X_DSP_INT_MASK_UNK27_SHIFT								27

/* Memory controller channel enables; the firmware sets EN_MEM_CH1 and EN_MEM_CH2 */
#define	W218X_MEM_CNTL												0x0180
#define	W218X_MEM_CNTL_UNK0											BIT(0)					 // Writable, reset 1
#define	W218X_MEM_CNTL_EN_MEM_CH1									BIT(1)					 // Marvin map; writable on the W2182
#define	W218X_MEM_CNTL_EN_MEM_CH2									BIT(2)					 // Marvin map; writable on the W2182
#define	W218X_MEM_CNTL_INT_MEM_MAPPING								BIT(3)					 // Marvin map; writable on the W2182
#define	W218X_MEM_CNTL_MC_CIF_CLEAN_DELAY							GENMASK(5, 4)			 // Marvin map; writable on the W2182
#define	W218X_MEM_CNTL_MC_CIF_CLEAN_DELAY_SHIFT						4
#define	W218X_MEM_CNTL_UNK6											GENMASK(10, 6)			 // Writable, reset 0xD
#define	W218X_MEM_CNTL_UNK6_SHIFT									6
#define	W218X_MEM_CNTL_UNK11										GENMASK(31, 11)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MEM_CNTL_UNK11_SHIFT									11

/* Memory arbiter */
#define	W218X_MEM_ARB												0x0184
#define	W218X_MEM_ARB_DISP_TIME_SLOT								GENMASK(3, 0)			 // Marvin map; writable on the W2182
#define	W218X_MEM_ARB_DISP_TIME_SLOT_SHIFT							0
#define	W218X_MEM_ARB_DISP_TIMER									GENMASK(7, 4)			 // Marvin map; writable on the W2182
#define	W218X_MEM_ARB_DISP_TIMER_SHIFT								4
#define	W218X_MEM_ARB_ARB_OPTION									BIT(8)					 // Marvin map; writable on the W2182
#define	W218X_MEM_ARB_UNK9											BIT(9)					 // Writable, reset 0
#define	W218X_MEM_ARB_UNK10											GENMASK(31, 10)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MEM_ARB_UNK10_SHIFT									10

/* Frame buffer location in the chip address space */
#define	W218X_MC_FB_LOCATION										0x0188
#define	W218X_MC_FB_LOCATION_MC_FB_START							GENMASK(15, 0)			 // Start address bits 31:16
#define	W218X_MC_FB_LOCATION_MC_FB_START_SHIFT						0
#define	W218X_MC_FB_LOCATION_MC_FB_TOP								GENMASK(31, 16)			 // Last address bits 31:16
#define	W218X_MC_FB_LOCATION_MC_FB_TOP_SHIFT						16

/* External SDRAM control */
#define	W218X_MEM_EXT_CNTL											0x018C
#define	W218X_MEM_EXT_CNTL_MEM_EXT_ENABLE							BIT(0)					 // Wallaby map; writable on the W2182
#define	W218X_MEM_EXT_CNTL_MEM_AP_ENABLE							BIT(1)					 // Wallaby map; writable on the W2182
#define	W218X_MEM_EXT_CNTL_MEM_ADDR_MAPPING							GENMASK(3, 2)			 // Wallaby map; partly writable on the W2182
#define	W218X_MEM_EXT_CNTL_MEM_ADDR_MAPPING_SHIFT					2
#define	W218X_MEM_EXT_CNTL_MEM_WDOE_CNTL							GENMASK(5, 4)			 // Wallaby map; writable on the W2182
#define	W218X_MEM_EXT_CNTL_MEM_WDOE_CNTL_SHIFT						4
#define	W218X_MEM_EXT_CNTL_MEM_WDOE_EXTEND							BIT(6)					 // Wallaby map; writable on the W2182
#define	W218X_MEM_EXT_CNTL_UNK7										BIT(7)					 // Writable, reset 0
#define	W218X_MEM_EXT_CNTL_MEM_PAGE_TIMER							GENMASK(15, 8)			 // Wallaby map; writable on the W2182
#define	W218X_MEM_EXT_CNTL_MEM_PAGE_TIMER_SHIFT						8
#define	W218X_MEM_EXT_CNTL_MEM_DYNAMIC_CKE							BIT(16)					 // Wallaby map; writable on the W2182
#define	W218X_MEM_EXT_CNTL_MEM_SDRAM_TRI_EN							BIT(17)					 // Wallaby map; writable on the W2182
#define	W218X_MEM_EXT_CNTL_MEM_SELF_REFRESH_EN						BIT(18)					 // Wallaby map; writable on the W2182
#define	W218X_MEM_EXT_CNTL_MEM_POWER_DOWN							BIT(19)					 // Power the SDRAM down; clearing it powers the SDRAM up
#define	W218X_MEM_EXT_CNTL_MEM_HW_POWER_DOWN_EN						BIT(20)					 // Wallaby map; writable on the W2182
#define	W218X_MEM_EXT_CNTL_MEM_POWER_DOWN_STAT						BIT(21)					 // Wallaby map; writable on the W2182
#define	W218X_MEM_EXT_CNTL_UNK22									GENMASK(24, 22)			 // Writable, reset 0x0
#define	W218X_MEM_EXT_CNTL_UNK22_SHIFT								22
#define	W218X_MEM_EXT_CNTL_MEM_PD_MCK								BIT(25)					 // Wallaby map; writable on the W2182
#define	W218X_MEM_EXT_CNTL_MEM_PD_MA								BIT(26)					 // Wallaby map; writable on the W2182
#define	W218X_MEM_EXT_CNTL_MEM_PD_MDQ								BIT(27)					 // Wallaby map; writable on the W2182
#define	W218X_MEM_EXT_CNTL_MEM_TRISTATE_MCK							BIT(28)					 // Wallaby map; writable on the W2182
#define	W218X_MEM_EXT_CNTL_MEM_TRISTATE_MA							BIT(29)					 // Wallaby map; writable on the W2182
#define	W218X_MEM_EXT_CNTL_MEM_TRISTATE_MCKE						BIT(30)					 // Wallaby map; writable on the W2182
#define	W218X_MEM_EXT_CNTL_MEM_INVERT_MCK							BIT(31)					 // Wallaby map; writable on the W2182

/* External SDRAM location in the chip address space */
#define	W218X_MC_EXT_MEM_LOCATION									0x0190
#define	W218X_MC_EXT_MEM_LOCATION_MC_EXT_MEM_START					GENMASK(15, 0)			 // Start address bits 23:8
#define	W218X_MC_EXT_MEM_LOCATION_MC_EXT_MEM_START_SHIFT			0
#define	W218X_MC_EXT_MEM_LOCATION_MC_EXT_MEM_TOP					GENMASK(31, 16)			 // Last address bits 23:8
#define	W218X_MC_EXT_MEM_LOCATION_MC_EXT_MEM_TOP_SHIFT				16

/* External SDRAM timing; the firmware writes the refresh period to bits 31:24 */
#define	W218X_MEM_EXT_TIMING_CNTL									0x0194
#define	W218X_MEM_EXT_TIMING_CNTL_MEM_TRP							GENMASK(1, 0)			 // Wallaby map; writable on the W2182
#define	W218X_MEM_EXT_TIMING_CNTL_MEM_TRP_SHIFT						0
#define	W218X_MEM_EXT_TIMING_CNTL_MEM_TRCD							GENMASK(3, 2)			 // Wallaby map; writable on the W2182
#define	W218X_MEM_EXT_TIMING_CNTL_MEM_TRCD_SHIFT					2
#define	W218X_MEM_EXT_TIMING_CNTL_MEM_TRAS							GENMASK(6, 4)			 // Wallaby map; writable on the W2182
#define	W218X_MEM_EXT_TIMING_CNTL_MEM_TRAS_SHIFT					4
#define	W218X_MEM_EXT_TIMING_CNTL_UNK7								BIT(7)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MEM_EXT_TIMING_CNTL_MEM_TRRD							GENMASK(9, 8)			 // Wallaby map; writable on the W2182
#define	W218X_MEM_EXT_TIMING_CNTL_MEM_TRRD_SHIFT					8
#define	W218X_MEM_EXT_TIMING_CNTL_MEM_TR2W							GENMASK(11, 10)			 // Wallaby map; writable on the W2182
#define	W218X_MEM_EXT_TIMING_CNTL_MEM_TR2W_SHIFT					10
#define	W218X_MEM_EXT_TIMING_CNTL_MEM_TWR							GENMASK(13, 12)			 // Wallaby map; writable on the W2182
#define	W218X_MEM_EXT_TIMING_CNTL_MEM_TWR_SHIFT						12
#define	W218X_MEM_EXT_TIMING_CNTL_UNK14								GENMASK(17, 14)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MEM_EXT_TIMING_CNTL_UNK14_SHIFT						14
#define	W218X_MEM_EXT_TIMING_CNTL_MEM_TWR_MODE						BIT(18)					 // Wallaby map; writable on the W2182
#define	W218X_MEM_EXT_TIMING_CNTL_UNK19								BIT(19)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MEM_EXT_TIMING_CNTL_MEM_REFRESH_DIS					BIT(20)					 // Wallaby map; writable on the W2182
#define	W218X_MEM_EXT_TIMING_CNTL_UNK21								GENMASK(23, 21)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MEM_EXT_TIMING_CNTL_UNK21_SHIFT						21
#define	W218X_MEM_EXT_TIMING_CNTL_MEM_REFRESH_RATE					GENMASK(31, 24)			 // Wallaby map; writable on the W2182
#define	W218X_MEM_EXT_TIMING_CNTL_MEM_REFRESH_RATE_SHIFT			24

/* External SDRAM mode register; the firmware pulses bit 31 to load it */
#define	W218X_MEM_SDRAM_MODE_REG									0x0198
#define	W218X_MEM_SDRAM_MODE_REG_MEM_MODE_REG						GENMASK(13, 0)			 // Wallaby map; writable on the W2182
#define	W218X_MEM_SDRAM_MODE_REG_MEM_MODE_REG_SHIFT					0
#define	W218X_MEM_SDRAM_MODE_REG_UNK14								GENMASK(15, 14)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MEM_SDRAM_MODE_REG_UNK14_SHIFT						14
#define	W218X_MEM_SDRAM_MODE_REG_MEM_READ_LATENCY					GENMASK(17, 16)			 // Wallaby map; writable on the W2182
#define	W218X_MEM_SDRAM_MODE_REG_MEM_READ_LATENCY_SHIFT				16
#define	W218X_MEM_SDRAM_MODE_REG_MEM_SCHMEN_LATENCY					GENMASK(19, 18)			 // Wallaby map; writable on the W2182
#define	W218X_MEM_SDRAM_MODE_REG_MEM_SCHMEN_LATENCY_SHIFT			18
#define	W218X_MEM_SDRAM_MODE_REG_MEM_CAS_LATENCY					GENMASK(21, 20)			 // 2 for CL2, 3 for CL3; follows the CL of MEM_MODE_REG
#define	W218X_MEM_SDRAM_MODE_REG_MEM_CAS_LATENCY_SHIFT				20
#define	W218X_MEM_SDRAM_MODE_REG_MEM_SCHMEN_EXTEND					BIT(22)					 // Wallaby map; writable on the W2182
#define	W218X_MEM_SDRAM_MODE_REG_UNK23								BIT(23)					 // Writable, reset 0
#define	W218X_MEM_SDRAM_MODE_REG_DATA_BUS_32BIT						BIT(24)					 // Set for the x32 ExtMemCfg entries, clear for x16
#define	W218X_MEM_SDRAM_MODE_REG_UNK25								GENMASK(30, 25)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MEM_SDRAM_MODE_REG_UNK25_SHIFT						25
#define	W218X_MEM_SDRAM_MODE_REG_MEM_SDRAM_RESET					BIT(31)					 // Wallaby map; writable on the W2182

/* External memory pad control */
#define	W218X_MEM_IO_CNTL											0x019C
#define	W218X_MEM_IO_CNTL_MEM_SN_MCK								GENMASK(3, 0)			 // Wallaby map; writable on the W2182
#define	W218X_MEM_IO_CNTL_MEM_SN_MCK_SHIFT							0
#define	W218X_MEM_IO_CNTL_MEM_SN_MA									GENMASK(7, 4)			 // Wallaby map; writable on the W2182
#define	W218X_MEM_IO_CNTL_MEM_SN_MA_SHIFT							4
#define	W218X_MEM_IO_CNTL_MEM_SN_MDQ								GENMASK(11, 8)			 // Wallaby map; writable on the W2182
#define	W218X_MEM_IO_CNTL_MEM_SN_MDQ_SHIFT							8
#define	W218X_MEM_IO_CNTL_MEM_SRN_MCK								BIT(12)					 // Wallaby map; writable on the W2182
#define	W218X_MEM_IO_CNTL_MEM_SRN_MA								BIT(13)					 // Wallaby map; writable on the W2182
#define	W218X_MEM_IO_CNTL_MEM_SRN_MDQ								BIT(14)					 // Wallaby map; writable on the W2182
#define	W218X_MEM_IO_CNTL_UNK15										BIT(15)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MEM_IO_CNTL_MEM_SP_MCK								GENMASK(19, 16)			 // Wallaby map; writable on the W2182
#define	W218X_MEM_IO_CNTL_MEM_SP_MCK_SHIFT							16
#define	W218X_MEM_IO_CNTL_MEM_SP_MA									GENMASK(23, 20)			 // Wallaby map; writable on the W2182
#define	W218X_MEM_IO_CNTL_MEM_SP_MA_SHIFT							20
#define	W218X_MEM_IO_CNTL_MEM_SP_MDQ								GENMASK(27, 24)			 // Wallaby map; writable on the W2182
#define	W218X_MEM_IO_CNTL_MEM_SP_MDQ_SHIFT							24
#define	W218X_MEM_IO_CNTL_MEM_SRP_MCK								BIT(28)					 // Wallaby map; writable on the W2182
#define	W218X_MEM_IO_CNTL_MEM_SRP_MA								BIT(29)					 // Wallaby map; writable on the W2182
#define	W218X_MEM_IO_CNTL_MEM_SRP_MDQ								BIT(30)					 // Wallaby map; writable on the W2182
#define	W218X_MEM_IO_CNTL_UNK31										BIT(31)					 // Reads 0 after writing ones or zeros (read only, write only or locked)

/* External SDRAM geometry, set from OEM extMemCfg (asicextmemv1.cpp) */
#define	W218X_MC_EXT_BLK_CNTL										0x01A0
#define	W218X_MC_EXT_BLK_CNTL_UNK0									BIT(0)					 // Writable, reset 0
#define	W218X_MC_EXT_BLK_CNTL_UNK1									GENMASK(7, 1)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MC_EXT_BLK_CNTL_UNK1_SHIFT							1
#define	W218X_MC_EXT_BLK_CNTL_MEM_ENHIO_ENABLE						BIT(8)					 // Marvin map; writable on the W2182
#define	W218X_MC_EXT_BLK_CNTL_UNK9									GENMASK(15, 9)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MC_EXT_BLK_CNTL_UNK9_SHIFT							9
#define	W218X_MC_EXT_BLK_CNTL_COL_BITS								GENMASK(17, 16)			 // SDRAM column address bits minus 7
#define	W218X_MC_EXT_BLK_CNTL_COL_BITS_SHIFT						16
#define	W218X_MC_EXT_BLK_CNTL_ROW_BITS								GENMASK(19, 18)			 // SDRAM row address bits minus 9
#define	W218X_MC_EXT_BLK_CNTL_ROW_BITS_SHIFT						18
#define	W218X_MC_EXT_BLK_CNTL_BANKS_4								BIT(20)					 // 0 for 2 banks, 1 for 4
#define	W218X_MC_EXT_BLK_CNTL_UNK21									GENMASK(23, 21)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MC_EXT_BLK_CNTL_UNK21_SHIFT							21
#define	W218X_MC_EXT_BLK_CNTL_EXT_MEM_CFG24							BIT(24)					 // Clear only for extMemCfg 5 and 14: 7 column bits, CL3
#define	W218X_MC_EXT_BLK_CNTL_UNK25									BIT(25)					 // Writable, reset 0
#define	W218X_MC_EXT_BLK_CNTL_UNK26									GENMASK(31, 26)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MC_EXT_BLK_CNTL_UNK26_SHIFT							26

/* Memory controller built-in self test */
#define	W218X_MC_BIST_CNTL											0x01A4
#define	W218X_MC_BIST_CNTL_MC_BIST_CNTL								GENMASK(15, 0)			 // Marvin map; writable on the W2182
#define	W218X_MC_BIST_CNTL_MC_BIST_CNTL_SHIFT						0
#define	W218X_MC_BIST_CNTL_UNK16									GENMASK(22, 16)			 // Writable, reset 0x0
#define	W218X_MC_BIST_CNTL_UNK16_SHIFT								16
#define	W218X_MC_BIST_CNTL_UNK23									GENMASK(31, 23)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MC_BIST_CNTL_UNK23_SHIFT								23

/* Memory controller status */
#define	W218X_MC_STATUS												0x01B8
#define	W218X_MC_STATUS_MEM_POWER_UP_STAT							BIT(0)					 // The SDRAM power-up has completed
#define	W218X_MC_STATUS_MEM_POWER_DOWN_STAT							BIT(1)					 // The SDRAM power-down has completed
#define	W218X_MC_STATUS_UNK2										GENMASK(5, 2)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MC_STATUS_UNK2_SHIFT									2
#define	W218X_MC_STATUS_ENHIO_MEM_BUSY_STAT							BIT(6)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_MC_STATUS_UNK7										BIT(7)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MC_STATUS_INVALID_WRITE_STAT							BIT(8)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_MC_STATUS_INVALID_READ_STAT							BIT(9)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_MC_STATUS_READ_DATA_ERROR_STAT						BIT(10)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_MC_STATUS_UNK11										BIT(11)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MC_STATUS_INT_MEM_CH0_BUSY_STAT						BIT(12)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_MC_STATUS_INT_MEM_CH1_BUSY_STAT						BIT(13)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_MC_STATUS_INT_MEM_CH2_BUSY_STAT						BIT(14)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_MC_STATUS_UNK15										BIT(15)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MC_STATUS_UNK16										GENMASK(17, 16)			 // Reads 1 after writing ones or zeros
#define	W218X_MC_STATUS_UNK16_SHIFT									16
#define	W218X_MC_STATUS_UNK18										GENMASK(31, 18)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MC_STATUS_UNK18_SHIFT									18

/* Enhanced IO and SD location in the chip address space */
#define	W218X_MC_ENHIO_MEM_LOCATION									0x01C0
#define	W218X_MC_ENHIO_MEM_LOCATION_MC_ENHIO_MEM_START				GENMASK(15, 0)			 // Start address bits 31:16
#define	W218X_MC_ENHIO_MEM_LOCATION_MC_ENHIO_MEM_START_SHIFT		0
#define	W218X_MC_ENHIO_MEM_LOCATION_MC_ENHIO_MEM_TOP				GENMASK(31, 16)			 // Last address bits 31:16
#define	W218X_MC_ENHIO_MEM_LOCATION_MC_ENHIO_MEM_TOP_SHIFT			16

/* Memory controller debug; the power test toggles bit 0 */
#define	W218X_MC_DEBUG												0x01C4
#define	W218X_MC_DEBUG_UNK0											BIT(0)					 // Set by ati_set_power_state for standby, cleared on wake
#define	W218X_MC_DEBUG_UNK1											GENMASK(27, 1)			 // Writable, reset 0x7
#define	W218X_MC_DEBUG_UNK1_SHIFT									1
#define	W218X_MC_DEBUG_MC_DEBUG_SEL									GENMASK(31, 28)			 // Marvin map; writable on the W2182
#define	W218X_MC_DEBUG_MC_DEBUG_SEL_SHIFT							28

/* Not referenced by host firmware; ati-host checks its reset value; reset 0x1080 */
#define	W218X_MMREG_1C8												0x01C8
#define	W218X_MMREG_1C8_UNK0										GENMASK(15, 0)			 // Writable
#define	W218X_MMREG_1C8_UNK0_SHIFT									0
#define	W218X_MMREG_1C8_UNK16										GENMASK(31, 16)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MMREG_1C8_UNK16_SHIFT									16

/* External memory control, written after the SDRAM is ready: bits 29:24 and 23:8 = 0x03826A3C pattern */
#define	W218X_MMREG_1CC												0x01CC
#define	W218X_MMREG_1CC_UNK0										GENMASK(5, 0)			 // Written 0x3C at SDRAM init
#define	W218X_MMREG_1CC_UNK0_SHIFT									0
#define	W218X_MMREG_1CC_UNK6										GENMASK(7, 6)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MMREG_1CC_UNK6_SHIFT									6
#define	W218X_MMREG_1CC_UNK8										GENMASK(23, 8)			 // Written 0x826A at SDRAM init
#define	W218X_MMREG_1CC_UNK8_SHIFT									8
#define	W218X_MMREG_1CC_UNK24										GENMASK(30, 24)			 // Written 0x03 at SDRAM init
#define	W218X_MMREG_1CC_UNK24_SHIFT									24
#define	W218X_MMREG_1CC_UNK31										BIT(31)					 // Writable, reset 0

/* External memory control, written after the SDRAM is ready */
#define	W218X_MMREG_1F4												0x01F4
#define	W218X_MMREG_1F4_UNK0										GENMASK(3, 0)			 // Written 1 at SDRAM init
#define	W218X_MMREG_1F4_UNK0_SHIFT									0
#define	W218X_MMREG_1F4_UNK4										GENMASK(7, 4)			 // Set to 0xF at SDRAM init
#define	W218X_MMREG_1F4_UNK4_SHIFT									4
#define	W218X_MMREG_1F4_UNK8										GENMASK(17, 8)			 // Written 0x1FA at SDRAM init
#define	W218X_MMREG_1F4_UNK8_SHIFT									8
#define	W218X_MMREG_1F4_UNK18										GENMASK(31, 18)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MMREG_1F4_UNK18_SHIFT									18

/* Not referenced by host firmware; ati-host checks its reset value; reset 0x1FA00, the same as MMREG_1F4 */
#define	W218X_MMREG_1F8												0x01F8
#define	W218X_MMREG_1F8_UNK0										GENMASK(17, 0)			 // Writable
#define	W218X_MMREG_1F8_UNK0_SHIFT									0
#define	W218X_MMREG_1F8_UNK18										GENMASK(31, 18)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MMREG_1F8_UNK18_SHIFT									18

/* Interrupt enables */
#define	W218X_GEN_INT_CNTL											0x0200
#define	W218X_GEN_INT_CNTL_CRTC_VBLANK_INT_EN						BIT(0)					 // Drive MM_INT0 while CRTC_VBLANK_STAT is set (ati-irq)
#define	W218X_GEN_INT_CNTL_CRTC_VLINE_INT_EN						BIT(1)					 // Drive MM_INT0 while CRTC_VLINE_STAT is set (ati-irq)
#define	W218X_GEN_INT_CNTL_CRTC_HWINT1_INT_EN						BIT(2)					 // Marvin map; writable on the W2182
#define	W218X_GEN_INT_CNTL_CRTC_HWINT2_INT_EN						BIT(3)					 // Marvin map; writable on the W2182
#define	W218X_GEN_INT_CNTL_USB_MAIN_INT_EN							BIT(4)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_GEN_INT_CNTL_USB_TOP_INT_EN							BIT(5)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_GEN_INT_CNTL_USB_FUNC_INT_EN							BIT(6)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_GEN_INT_CNTL_USB_HOST_INT_EN							BIT(7)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_GEN_INT_CNTL_TS_EVENT_INT_EN							BIT(8)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_GEN_INT_CNTL_UNK9										BIT(9)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_GEN_INT_CNTL_I2C_DATA_INT_EN							BIT(10)					 // Marvin map; writable on the W2182
#define	W218X_GEN_INT_CNTL_CLI_ACTIVE_INT_EN						BIT(11)					 // Drive MM_INT0 while CLI_ACTIVE_STAT is set (ati-irq)
#define	W218X_GEN_INT_CNTL_UNK12									BIT(12)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_GEN_INT_CNTL_UNK13									BIT(13)					 // Writable, reset 0
#define	W218X_GEN_INT_CNTL_DSP0_INT_EN								BIT(14)					 // Drive MM_INT0 while DSP0_INT_STAT is set
#define	W218X_GEN_INT_CNTL_UNK15									GENMASK(16, 15)			 // Writable, reset 0x0
#define	W218X_GEN_INT_CNTL_UNK15_SHIFT								15
#define	W218X_GEN_INT_CNTL_VIP_INT_EN								BIT(17)					 // Marvin map; writable on the W2182
#define	W218X_GEN_INT_CNTL_RTDMA_INT_EN								BIT(18)					 // Marvin map; writable on the W2182
#define	W218X_GEN_INT_CNTL_GUI_IDLE_INT_EN							BIT(19)					 // Drive MM_INT0 while GUI_IDLE_STAT is set (ati-irq)
#define	W218X_GEN_INT_CNTL_RB_WATERMARK_INT_EN						BIT(20)					 // Marvin map; writable on the W2182
#define	W218X_GEN_INT_CNTL_TFT_CLI_FRAME_INT_EN						BIT(21)					 // Enable bit at the position of TFT_CLI_FRAME_STAT; writable, the interrupt is not measured
#define	W218X_GEN_INT_CNTL_UNK22									BIT(22)					 // Writable, reset 0
#define	W218X_GEN_INT_CNTL_UNK23									GENMASK(24, 23)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_GEN_INT_CNTL_UNK23_SHIFT								23
#define	W218X_GEN_INT_CNTL_SD_INT_EN								BIT(25)					 // Marvin map; writable on the W2182
#define	W218X_GEN_INT_CNTL_DSP1_INT_EN								BIT(26)					 // Drive MM_INT0 while DSP1_INT_STAT is set (ati-media)
#define	W218X_GEN_INT_CNTL_UNK27									BIT(27)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_GEN_INT_CNTL_PM4_IDLE_INT_EN							BIT(28)					 // Drive MM_INT0 while PM4_IDLE_INT_STAT is set (ati-irq)
#define	W218X_GEN_INT_CNTL_QSPI_INT_EN								BIT(29)					 // Marvin map; writable on the W2182
#define	W218X_GEN_INT_CNTL_DMA_INT_EN								BIT(30)					 // Marvin map; writable on the W2182
#define	W218X_GEN_INT_CNTL_UNK31									BIT(31)					 // Reads 0 after writing ones or zeros (read only, write only or locked)

/* Interrupt status; writing 1 acknowledges */
#define	W218X_GEN_INT_STATUS										0x0204
#define	W218X_GEN_INT_STATUS_CRTC_VBLANK_STAT						BIT(0)					 // End or start of the vertical blank, see DISP_INT_CNTL.VBLANK_INT_POL
#define	W218X_GEN_INT_STATUS_CRTC_VLINE_STAT						BIT(1)					 // Line DISP_INT_CNTL.VLINE_INT_POS
#define	W218X_GEN_INT_STATUS_CRTC_HWINT1_STAT						BIT(2)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_GEN_INT_STATUS_CRTC_HWINT2_STAT						BIT(3)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_GEN_INT_STATUS_USB_MAIN_STAT							BIT(4)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_GEN_INT_STATUS_USB_TOP_STAT							BIT(5)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_GEN_INT_STATUS_USB_FUNC_STAT							BIT(6)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_GEN_INT_STATUS_USB_HOST_STAT							BIT(7)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_GEN_INT_STATUS_TS_EVENT_STAT							BIT(8)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_GEN_INT_STATUS_UNK9									BIT(9)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_GEN_INT_STATUS_I2C_DATA_STAT							BIT(10)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_GEN_INT_STATUS_CLI_ACTIVE_STAT						BIT(11)					 // CLI transfer done
#define	W218X_GEN_INT_STATUS_UNK12									GENMASK(13, 12)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_GEN_INT_STATUS_UNK12_SHIFT							12
#define	W218X_GEN_INT_STATUS_DSP0_INT_STAT							BIT(14)					 // Media DSP 0 interrupt: latched by an event enabled in DSP0_CTRL_INT_ENABLE (ati-dsp-control)
#define	W218X_GEN_INT_STATUS_UNK15									GENMASK(16, 15)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_GEN_INT_STATUS_UNK15_SHIFT							15
#define	W218X_GEN_INT_STATUS_VIP_STAT								BIT(17)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_GEN_INT_STATUS_JPEG_STAT								BIT(18)					 // An RTDMA channel with INT_CNTRL.INT_EN finished a buffer; all channels share the bit (ati-vip checks the end of a JPEG encode)
#define	W218X_GEN_INT_STATUS_GUI_IDLE_STAT							BIT(19)					 // Engine idle; set after the CP has processed the ring (Marvin GEN_INT_STATUS layout)
#define	W218X_GEN_INT_STATUS_RB_WATERMARK_STAT						BIT(20)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_GEN_INT_STATUS_TFT_CLI_FRAME_STAT						BIT(21)					 // A triggered TFT-CLI frame is sent; stays 0 when the pixel clock overruns the panel bus (ati-display), but a small overrun loses pixels and still sets it
#define	W218X_GEN_INT_STATUS_UNK22									GENMASK(24, 22)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_GEN_INT_STATUS_UNK22_SHIFT							22
#define	W218X_GEN_INT_STATUS_SD_INT									BIT(25)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_GEN_INT_STATUS_DSP1_INT_STAT							BIT(26)					 // Media DSP 1 interrupt: latched by an event enabled in DSP1_CTRL_INT_ENABLE (ati-dsp-control)
#define	W218X_GEN_INT_STATUS_UNK27									BIT(27)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_GEN_INT_STATUS_PM4_IDLE_INT_STAT						BIT(28)					 // Command processor idle
#define	W218X_GEN_INT_STATUS_QSPI_INT_STAT							BIT(29)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_GEN_INT_STATUS_DMA_STAT								BIT(30)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_GEN_INT_STATUS_UNK31									BIT(31)					 // Reads 0 after writing ones or zeros (read only, write only or locked)

/* Ring buffer control */
#define	W218X_CP_RB_CNTL											0x0210
#define	W218X_CP_RB_CNTL_RB_BUFSZ									GENMASK(5, 0)			 // Ring size, 2^(RB_BUFSZ + 1) dwords
#define	W218X_CP_RB_CNTL_RB_BUFSZ_SHIFT								0
#define	W218X_CP_RB_CNTL_RB_WATERMARK								GENMASK(7, 6)			 // Marvin map; writable on the W2182
#define	W218X_CP_RB_CNTL_RB_WATERMARK_SHIFT							6
#define	W218X_CP_RB_CNTL_RB_BLKSZ									GENMASK(13, 8)			 // Marvin map; writable on the W2182
#define	W218X_CP_RB_CNTL_RB_BLKSZ_SHIFT								8
#define	W218X_CP_RB_CNTL_UNK14										GENMASK(15, 14)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CP_RB_CNTL_UNK14_SHIFT								14
#define	W218X_CP_RB_CNTL_BUF_SWAP									GENMASK(17, 16)			 // Marvin map; writable on the W2182
#define	W218X_CP_RB_CNTL_BUF_SWAP_SHIFT								16
#define	W218X_CP_RB_CNTL_MAX_FETCH									GENMASK(19, 18)			 // Marvin map; writable on the W2182
#define	W218X_CP_RB_CNTL_MAX_FETCH_SHIFT							18
#define	W218X_CP_RB_CNTL_UNK20										GENMASK(26, 20)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CP_RB_CNTL_UNK20_SHIFT								20
#define	W218X_CP_RB_CNTL_RB_NO_UPDATE								BIT(27)					 // Do not write the read pointer back to memory
#define	W218X_CP_RB_CNTL_UNK28										GENMASK(30, 28)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CP_RB_CNTL_UNK28_SHIFT								28
#define	W218X_CP_RB_CNTL_RB_RPTR_WR_ENA								BIT(31)					 // Marvin map; writable on the W2182

/* Ring buffer base address */
#define	W218X_CP_RB_BASE											0x0214
#define	W218X_CP_RB_BASE_UNK0										GENMASK(1, 0)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CP_RB_BASE_UNK0_SHIFT									0
#define	W218X_CP_RB_BASE_RB_BASE									GENMASK(23, 2)			 // Marvin map; writable on the W2182
#define	W218X_CP_RB_BASE_RB_BASE_SHIFT								2
#define	W218X_CP_RB_BASE_UNK24										GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CP_RB_BASE_UNK24_SHIFT								24

/* Ring buffer read pointer in dwords; CSQ_MODE OFF or a write of CP_RB_BASE clears it */
#define	W218X_CP_RB_RPTR											0x021C
#define	W218X_CP_RB_RPTR_RB_RPTR									GENMASK(22, 0)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_CP_RB_RPTR_RB_RPTR_SHIFT								0
#define	W218X_CP_RB_RPTR_UNK23										GENMASK(31, 23)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CP_RB_RPTR_UNK23_SHIFT								23

/* Ring buffer write pointer in dwords */
#define	W218X_CP_RB_WPTR											0x0220
#define	W218X_CP_RB_WPTR_RB_WPTR									GENMASK(22, 0)			 // Marvin map; writable on the W2182
#define	W218X_CP_RB_WPTR_RB_WPTR_SHIFT								0
#define	W218X_CP_RB_WPTR_UNK23										GENMASK(31, 23)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CP_RB_WPTR_UNK23_SHIFT								23

/* Indirect buffer address */
#define	W218X_CP_IB_BASE											0x0228
#define	W218X_CP_IB_BASE_UNK0										GENMASK(1, 0)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CP_IB_BASE_UNK0_SHIFT									0
#define	W218X_CP_IB_BASE_IB_BASE									GENMASK(23, 2)			 // Marvin map; writable on the W2182
#define	W218X_CP_IB_BASE_IB_BASE_SHIFT								2
#define	W218X_CP_IB_BASE_UNK24										GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CP_IB_BASE_UNK24_SHIFT								24

/* Indirect buffer size in dwords; writing it runs the buffer, reads 0 once consumed */
#define	W218X_CP_IB_BUFSZ											0x022C
#define	W218X_CP_IB_BUFSZ_IB_BUFSZ									GENMASK(22, 0)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_CP_IB_BUFSZ_IB_BUFSZ_SHIFT							0
#define	W218X_CP_IB_BUFSZ_UNK23										GENMASK(31, 23)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CP_IB_BUFSZ_UNK23_SHIFT								23

/* Command stream queue control */
#define	W218X_CP_CSQ_CNTL											0x0230
#define	W218X_CP_CSQ_CNTL_CSQ_CNT_PRIMARY							GENMASK(7, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_CP_CSQ_CNTL_CSQ_CNT_PRIMARY_SHIFT						0
#define	W218X_CP_CSQ_CNTL_CSQ_CNT_INDIRECT							GENMASK(15, 8)			 // Marvin map; partly writable on the W2182
#define	W218X_CP_CSQ_CNTL_CSQ_CNT_INDIRECT_SHIFT					8
#define	W218X_CP_CSQ_CNTL_UNK16										GENMASK(27, 16)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CP_CSQ_CNTL_UNK16_SHIFT								16
#define	W218X_CP_CSQ_CNTL_CSQ_MODE									GENMASK(31, 28)			 // Queue mode; OFF clears CP_RB_RPTR
#define	W218X_CP_CSQ_CNTL_CSQ_MODE_SHIFT							28
#define	W218X_CP_CSQ_CNTL_CSQ_MODE_OFF								0x0
#define	W218X_CP_CSQ_CNTL_CSQ_MODE_RING_INDIRECT					0x80000000

/* Micro engine control */
#define	W218X_CP_ME_CNTL											0x0240
#define	W218X_CP_ME_CNTL_ME_STAT									GENMASK(15, 0)			 // Internal state selected by ME_STATMUX
#define	W218X_CP_ME_CNTL_ME_STAT_SHIFT								0
#define	W218X_CP_ME_CNTL_ME_STATMUX									GENMASK(20, 16)			 // ME_STAT source
#define	W218X_CP_ME_CNTL_ME_STATMUX_SHIFT							16
#define	W218X_CP_ME_CNTL_ME_STATMUX_BASE							0x10000
#define	W218X_CP_ME_CNTL_ME_STATMUX_INDEX							0x30000
#define	W218X_CP_ME_CNTL_ME_STATMUX_INPUT_LO						0x40000
#define	W218X_CP_ME_CNTL_ME_STATMUX_INPUT_HI						0x50000
#define	W218X_CP_ME_CNTL_ME_STATMUX_ACC_LO							0x60000
#define	W218X_CP_ME_CNTL_ME_STATMUX_ACC_HI							0x70000
#define	W218X_CP_ME_CNTL_ME_STATMUX_SCR								0x80000
#define	W218X_CP_ME_CNTL_ME_STATMUX_PC								0xF0000
#define	W218X_CP_ME_CNTL_UNK21										GENMASK(28, 21)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CP_ME_CNTL_UNK21_SHIFT								21
#define	W218X_CP_ME_CNTL_ME_BUSY									BIT(29)					 // 1 while the CP has a packet
#define	W218X_CP_ME_CNTL_ME_MODE									BIT(30)					 // 1 runs the micro engine, 0 halts it (ati-cp-ring)
#define	W218X_CP_ME_CNTL_ME_STEP									BIT(31)					 // Marvin map; reads 0 after writes on the W2182

/* Micro engine RAM write address */
#define	W218X_CP_ME_RAM_ADDR										0x0244
#define	W218X_CP_ME_RAM_ADDR_ME_RAM_ADDR							GENMASK(7, 0)			 // Marvin map; writable on the W2182
#define	W218X_CP_ME_RAM_ADDR_ME_RAM_ADDR_SHIFT						0
#define	W218X_CP_ME_RAM_ADDR_UNK8									GENMASK(31, 8)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CP_ME_RAM_ADDR_UNK8_SHIFT								8

/* Micro engine RAM read address */
#define	W218X_CP_ME_RAM_RADDR										0x0248
#define	W218X_CP_ME_RAM_RADDR_ME_RAM_RADDR							GENMASK(7, 0)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_CP_ME_RAM_RADDR_ME_RAM_RADDR_SHIFT					0
#define	W218X_CP_ME_RAM_RADDR_UNK8									GENMASK(31, 8)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CP_ME_RAM_RADDR_UNK8_SHIFT							8

/* Micro engine RAM data bits 37:32 */
#define	W218X_CP_ME_RAM_DATAH										0x024C
#define	W218X_CP_ME_RAM_DATAH_ME_RAM_DATAH							GENMASK(5, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_CP_ME_RAM_DATAH_ME_RAM_DATAH_SHIFT					0
#define	W218X_CP_ME_RAM_DATAH_UNK6									GENMASK(31, 6)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CP_ME_RAM_DATAH_UNK6_SHIFT							6

/* Micro engine RAM data bits 31:0; a read advances the read address */
#define	W218X_CP_ME_RAM_DATAL										0x0250
#define	W218X_CP_ME_RAM_DATAL_ME_RAM_DATAL							GENMASK(31, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_CP_ME_RAM_DATAL_ME_RAM_DATAL_SHIFT					0

/* Scratch register 0, mirrored by the SCRATCH configuration register */
#define	W218X_SCRATCH_REG0											0x0260
#define	W218X_SCRATCH_REG0_SCRATCH_REG0								GENMASK(31, 0)			 // Marvin map; writable on the W2182
#define	W218X_SCRATCH_REG0_SCRATCH_REG0_SHIFT						0

/* Scratch register 1 */
#define	W218X_SCRATCH_REG1											0x0264
#define	W218X_SCRATCH_REG1_SCRATCH_REG1								GENMASK(31, 0)			 // Marvin map; writable on the W2182
#define	W218X_SCRATCH_REG1_SCRATCH_REG1_SHIFT						0

/* Scratch register 2 */
#define	W218X_SCRATCH_REG2											0x0268
#define	W218X_SCRATCH_REG2_SCRATCH_REG2								GENMASK(31, 0)			 // Marvin map; writable on the W2182
#define	W218X_SCRATCH_REG2_SCRATCH_REG2_SHIFT						0

/* Scratch register 3 */
#define	W218X_SCRATCH_REG3											0x026C
#define	W218X_SCRATCH_REG3_SCRATCH_REG3								GENMASK(31, 0)			 // Marvin map; writable on the W2182
#define	W218X_SCRATCH_REG3_SCRATCH_REG3_SHIFT						0

/* Scratch register 4 */
#define	W218X_SCRATCH_REG4											0x0270
#define	W218X_SCRATCH_REG4_SCRATCH_REG4								GENMASK(31, 0)			 // Marvin map; writable on the W2182
#define	W218X_SCRATCH_REG4_SCRATCH_REG4_SHIFT						0

/* Scratch register 5 */
#define	W218X_SCRATCH_REG5											0x0274
#define	W218X_SCRATCH_REG5_SCRATCH_REG5								GENMASK(31, 0)			 // Marvin map; writable on the W2182
#define	W218X_SCRATCH_REG5_SCRATCH_REG5_SHIFT						0

/* Bus master DMA status */
#define	W218X_DMA_STATUS											0x02B0
#define	W218X_DMA_STATUS_DTAQ_AVAIL									GENMASK(4, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_DMA_STATUS_DTAQ_AVAIL_SHIFT							0
#define	W218X_DMA_STATUS_UNK5										GENMASK(7, 5)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DMA_STATUS_UNK5_SHIFT									5
#define	W218X_DMA_STATUS_LAST_TABLE_NUM								GENMASK(11, 8)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_DMA_STATUS_LAST_TABLE_NUM_SHIFT						8
#define	W218X_DMA_STATUS_CURRENT_TABLE_NUM							GENMASK(15, 12)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_DMA_STATUS_CURRENT_TABLE_NUM_SHIFT					12
#define	W218X_DMA_STATUS_UNK16										GENMASK(19, 16)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DMA_STATUS_UNK16_SHIFT								16
#define	W218X_DMA_STATUS_ABORT_EN									BIT(20)					 // Marvin map; writable on the W2182
#define	W218X_DMA_STATUS_ACTIVE										BIT(21)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_DMA_STATUS_SWAP										GENMASK(23, 22)			 // Marvin map; writable on the W2182
#define	W218X_DMA_STATUS_SWAP_SHIFT									22
#define	W218X_DMA_STATUS_UNK24										GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DMA_STATUS_UNK24_SHIFT								24

/* Command stream queue pointers */
#define	W218X_CP_CSQ_STAT											0x02EC
#define	W218X_CP_CSQ_STAT_CSQ_RPTR_PRIMARY							GENMASK(7, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_CP_CSQ_STAT_CSQ_RPTR_PRIMARY_SHIFT					0
#define	W218X_CP_CSQ_STAT_CSQ_WPTR_PRIMARY							GENMASK(15, 8)			 // Marvin map; partly writable on the W2182
#define	W218X_CP_CSQ_STAT_CSQ_WPTR_PRIMARY_SHIFT					8
#define	W218X_CP_CSQ_STAT_CSQ_RPTR_INDIRECT							GENMASK(23, 16)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_CP_CSQ_STAT_CSQ_RPTR_INDIRECT_SHIFT					16
#define	W218X_CP_CSQ_STAT_CSQ_WPTR_INDIRECT							GENMASK(31, 24)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_CP_CSQ_STAT_CSQ_WPTR_INDIRECT_SHIFT					24

/* Command processor busy flags */
#define	W218X_CP_STAT												0x02F0
#define	W218X_CP_STAT_MRU_BUSY										BIT(0)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_CP_STAT_MWU_BUSY										BIT(1)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_CP_STAT_RSIU_BUSY										BIT(2)					 // Marvin map; reads 1 after writes on the W2182
#define	W218X_CP_STAT_RCIU_BUSY										BIT(3)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_CP_STAT_UNK4											GENMASK(8, 4)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CP_STAT_UNK4_SHIFT									4
#define	W218X_CP_STAT_CSF_PRIMARY_BUSY								BIT(9)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_CP_STAT_CSF_INDIRECT_BUSY								BIT(10)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_CP_STAT_CSQ_PRIMARY_BUSY								BIT(11)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_CP_STAT_CSQ_INDIRECT_BUSY								BIT(12)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_CP_STAT_CSI_BUSY										BIT(13)					 // 1 while the CP has a packet
#define	W218X_CP_STAT_UNK14											GENMASK(27, 14)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CP_STAT_UNK14_SHIFT									14
#define	W218X_CP_STAT_GUIDMA_BUSY									BIT(28)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_CP_STAT_VIDDMA_BUSY									BIT(29)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_CP_STAT_CMDSTRM_BUSY									BIT(30)					 // 1 while the CP has a packet
#define	W218X_CP_STAT_CP_BUSY										BIT(31)					 // 1 while the CP has a packet

/* Ring buffer read pointer write; no effect found on CP_RB_RPTR */
#define	W218X_CP_RB_RPTR_WR											0x02F8
#define	W218X_CP_RB_RPTR_WR_RB_RPTR_WR								GENMASK(22, 0)			 // Marvin map; writable on the W2182
#define	W218X_CP_RB_RPTR_WR_RB_RPTR_WR_SHIFT						0
#define	W218X_CP_RB_RPTR_WR_UNK23									GENMASK(31, 23)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CP_RB_RPTR_WR_UNK23_SHIFT								23

/* LCD panel format */
#define	W218X_LCD_FORMAT											0x0400
#define	W218X_LCD_FORMAT_LCD_TYPE									GENMASK(3, 0)			 // Panel type; TFT-CLI frames send 3 + type bits per colour channel for types 0-3 (ati-display)
#define	W218X_LCD_FORMAT_LCD_TYPE_SHIFT								0
#define	W218X_LCD_FORMAT_COLOR_TO_MONO								BIT(4)					 // Marvin map; writable on the W2182
#define	W218X_LCD_FORMAT_DATA_INV									BIT(5)					 // Marvin map; writable on the W2182
#define	W218X_LCD_FORMAT_STN_FM										GENMASK(7, 6)			 // Marvin map; writable on the W2182
#define	W218X_LCD_FORMAT_STN_FM_SHIFT								6
#define	W218X_LCD_FORMAT_TFT_FM										GENMASK(9, 8)			 // Marvin map; writable on the W2182
#define	W218X_LCD_FORMAT_TFT_FM_SHIFT								8
#define	W218X_LCD_FORMAT_SCAN_LR_EN									BIT(10)					 // Marvin map; writable on the W2182
#define	W218X_LCD_FORMAT_SCAN_UD_EN									BIT(11)					 // Marvin map; writable on the W2182
#define	W218X_LCD_FORMAT_POL_INV									BIT(12)					 // Marvin map; writable on the W2182
#define	W218X_LCD_FORMAT_RST_FM										BIT(13)					 // Marvin map; writable on the W2182
#define	W218X_LCD_FORMAT_YUV_TO_RGB									BIT(14)					 // Marvin map; writable on the W2182
#define	W218X_LCD_FORMAT_HR_TFT										BIT(15)					 // Marvin map; writable on the W2182
#define	W218X_LCD_FORMAT_ULC_PANEL									BIT(16)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_LCD_FORMAT_UNK17										GENMASK(31, 17)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_LCD_FORMAT_UNK17_SHIFT								17

/* Colour outside the graphic window */
#define	W218X_LCD_BACKGROUND_COLOR									0x0404
#define	W218X_LCD_BACKGROUND_COLOR_LCD_BG_RED						GENMASK(7, 0)			 // Marvin map; writable on the W2182
#define	W218X_LCD_BACKGROUND_COLOR_LCD_BG_RED_SHIFT					0
#define	W218X_LCD_BACKGROUND_COLOR_LCD_BG_GREEN						GENMASK(15, 8)			 // Marvin map; writable on the W2182
#define	W218X_LCD_BACKGROUND_COLOR_LCD_BG_GREEN_SHIFT				8
#define	W218X_LCD_BACKGROUND_COLOR_LCD_BG_BLUE						GENMASK(23, 16)			 // Marvin map; writable on the W2182
#define	W218X_LCD_BACKGROUND_COLOR_LCD_BG_BLUE_SHIFT				16
#define	W218X_LCD_BACKGROUND_COLOR_UNK24							GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_LCD_BACKGROUND_COLOR_UNK24_SHIFT						24

/* LCD data pad pull-down and drive strength */
#define	W218X_LCDD_CNTL1											0x0408
#define	W218X_LCDD_CNTL1_LCDD_PD									GENMASK(17, 0)			 // Marvin map; writable on the W2182
#define	W218X_LCDD_CNTL1_LCDD_PD_SHIFT								0
#define	W218X_LCDD_CNTL1_LCDD_SRP									BIT(18)					 // Marvin map; writable on the W2182
#define	W218X_LCDD_CNTL1_LCDD_SRN									BIT(19)					 // Marvin map; writable on the W2182
#define	W218X_LCDD_CNTL1_LCDD_SP									GENMASK(23, 20)			 // Marvin map; writable on the W2182
#define	W218X_LCDD_CNTL1_LCDD_SP_SHIFT								20
#define	W218X_LCDD_CNTL1_LCDD_SN									GENMASK(27, 24)			 // Marvin map; writable on the W2182
#define	W218X_LCDD_CNTL1_LCDD_SN_SHIFT								24
#define	W218X_LCDD_CNTL1_LCDD_ALIGN									BIT(28)					 // Marvin map; writable on the W2182
#define	W218X_LCDD_CNTL1_UNK29										GENMASK(31, 29)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_LCDD_CNTL1_UNK29_SHIFT								29

/* LCD data pad output enables, one bit per LCDD pad */
#define	W218X_LCDD_CNTL2											0x040C
#define	W218X_LCDD_CNTL2_LCDD_OE									GENMASK(17, 0)			 // Marvin map; writable on the W2182
#define	W218X_LCDD_CNTL2_LCDD_OE_SHIFT								0
#define	W218X_LCDD_CNTL2_UNK18										GENMASK(31, 18)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_LCDD_CNTL2_UNK18_SHIFT								18

/* LCD control pad configuration */
#define	W218X_GENLCD_CNTL1											0x0410
#define	W218X_GENLCD_CNTL1_DCLK_OE									BIT(0)					 // Drive the DCLK pad
#define	W218X_GENLCD_CNTL1_DCLK_PD									BIT(1)					 // Marvin map; writable on the W2182
#define	W218X_GENLCD_CNTL1_DCLK_SRP									BIT(2)					 // Marvin map; writable on the W2182
#define	W218X_GENLCD_CNTL1_DCLK_SRN									BIT(3)					 // Marvin map; writable on the W2182
#define	W218X_GENLCD_CNTL1_DCLK_SP									GENMASK(7, 4)			 // Marvin map; writable on the W2182
#define	W218X_GENLCD_CNTL1_DCLK_SP_SHIFT							4
#define	W218X_GENLCD_CNTL1_DCLK_SN									GENMASK(11, 8)			 // Marvin map; writable on the W2182
#define	W218X_GENLCD_CNTL1_DCLK_SN_SHIFT							8
#define	W218X_GENLCD_CNTL1_SS_OE									BIT(12)					 // Marvin map; writable on the W2182
#define	W218X_GENLCD_CNTL1_SS_PD									BIT(13)					 // Marvin map; writable on the W2182
#define	W218X_GENLCD_CNTL1_LS_OE									BIT(14)					 // Drive the LS pad
#define	W218X_GENLCD_CNTL1_LS_PD									BIT(15)					 // Marvin map; writable on the W2182
#define	W218X_GENLCD_CNTL1_GS_OE									BIT(16)					 // Drive the GS pad
#define	W218X_GENLCD_CNTL1_GS_PD									BIT(17)					 // Marvin map; writable on the W2182
#define	W218X_GENLCD_CNTL1_GOE_OE									BIT(18)					 // Marvin map; writable on the W2182
#define	W218X_GENLCD_CNTL1_GOE_PD									BIT(19)					 // Marvin map; writable on the W2182
#define	W218X_GENLCD_CNTL1_REV_OE									BIT(20)					 // Marvin map; writable on the W2182
#define	W218X_GENLCD_CNTL1_REV_PD									BIT(21)					 // Marvin map; writable on the W2182
#define	W218X_GENLCD_CNTL1_FRAME_OE									BIT(22)					 // Marvin map; writable on the W2182
#define	W218X_GENLCD_CNTL1_FRAME_PD									BIT(23)					 // Marvin map; writable on the W2182
#define	W218X_GENLCD_CNTL1_UNK24									GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_GENLCD_CNTL1_UNK24_SHIFT								24

/* LCD control pad configuration */
#define	W218X_GENLCD_CNTL2											0x0414
#define	W218X_GENLCD_CNTL2_GCLK_OE									BIT(0)					 // Drive the GCLK pad
#define	W218X_GENLCD_CNTL2_GCLK_PD									BIT(1)					 // Marvin map; writable on the W2182
#define	W218X_GENLCD_CNTL2_GCLK_SRP									BIT(2)					 // Marvin map; writable on the W2182
#define	W218X_GENLCD_CNTL2_GCLK_SRN									BIT(3)					 // Marvin map; writable on the W2182
#define	W218X_GENLCD_CNTL2_GCLK_SP									GENMASK(7, 4)			 // Marvin map; writable on the W2182
#define	W218X_GENLCD_CNTL2_GCLK_SP_SHIFT							4
#define	W218X_GENLCD_CNTL2_GCLK_SN									GENMASK(11, 8)			 // Marvin map; writable on the W2182
#define	W218X_GENLCD_CNTL2_GCLK_SN_SHIFT							8
#define	W218X_GENLCD_CNTL2_GENLCD_SRP								BIT(12)					 // Marvin map; writable on the W2182
#define	W218X_GENLCD_CNTL2_GENLCD_SRN								BIT(13)					 // Marvin map; writable on the W2182
#define	W218X_GENLCD_CNTL2_GENLCD_SP								GENMASK(17, 14)			 // Marvin map; writable on the W2182
#define	W218X_GENLCD_CNTL2_GENLCD_SP_SHIFT							14
#define	W218X_GENLCD_CNTL2_GENLCD_SN								GENMASK(21, 18)			 // Marvin map; writable on the W2182
#define	W218X_GENLCD_CNTL2_GENLCD_SN_SHIFT							18
#define	W218X_GENLCD_CNTL2_UNK22									GENMASK(31, 22)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_GENLCD_CNTL2_UNK22_SHIFT								22

/* LCD panel pad configuration */
#define	W218X_GENLCD_CNTL3											0x0418
#define	W218X_GENLCD_CNTL3_PS1_OE									BIT(0)					 // Marvin map; writable on the W2182
#define	W218X_GENLCD_CNTL3_PS1_PD									BIT(1)					 // Marvin map; writable on the W2182
#define	W218X_GENLCD_CNTL3_PS2_OE									BIT(2)					 // Marvin map; writable on the W2182
#define	W218X_GENLCD_CNTL3_PS2_PD									BIT(3)					 // Marvin map; writable on the W2182
#define	W218X_GENLCD_CNTL3_REV2_OE									BIT(4)					 // Marvin map; writable on the W2182
#define	W218X_GENLCD_CNTL3_REV2_PD									BIT(5)					 // Marvin map; writable on the W2182
#define	W218X_GENLCD_CNTL3_AWL_OE									BIT(6)					 // Marvin map; writable on the W2182
#define	W218X_GENLCD_CNTL3_AWL_PD									BIT(7)					 // Marvin map; writable on the W2182
#define	W218X_GENLCD_CNTL3_DINV_OE									BIT(8)					 // Marvin map; writable on the W2182
#define	W218X_GENLCD_CNTL3_DINV_PD									BIT(9)					 // Marvin map; writable on the W2182
#define	W218X_GENLCD_CNTL3_PSK_OUT									BIT(10)					 // Marvin map; writable on the W2182
#define	W218X_GENLCD_CNTL3_PSD_OUT									BIT(11)					 // Marvin map; writable on the W2182
#define	W218X_GENLCD_CNTL3_ECK_OUT									BIT(12)					 // Marvin map; writable on the W2182
#define	W218X_GENLCD_CNTL3_CV4_OUT									BIT(13)					 // Marvin map; writable on the W2182
#define	W218X_GENLCD_CNTL3_PS1_OUT									BIT(14)					 // Marvin map; writable on the W2182
#define	W218X_GENLCD_CNTL3_PS2_OUT									BIT(15)					 // Marvin map; writable on the W2182
#define	W218X_GENLCD_CNTL3_REV_OUT									BIT(16)					 // Marvin map; writable on the W2182
#define	W218X_GENLCD_CNTL3_REV2_OUT									BIT(17)					 // Marvin map; writable on the W2182
#define	W218X_GENLCD_CNTL3_UNK18									GENMASK(31, 18)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_GENLCD_CNTL3_UNK18_SHIFT								18

/* GPIO 0-15 data */
#define	W218X_GPIO_DATA												0x041C
#define	W218X_GPIO_DATA_GIO_OUT										GENMASK(15, 0)			 // Output value
#define	W218X_GPIO_DATA_GIO_OUT_SHIFT								0
#define	W218X_GPIO_DATA_GIO_OE										GENMASK(31, 16)			 // Output enable
#define	W218X_GPIO_DATA_GIO_OE_SHIFT								16

/* GPIO 16-31 data */
#define	W218X_GPIO_DATA2											0x0420
#define	W218X_GPIO_DATA2_GIO2_OUT									GENMASK(15, 0)			 // Output value
#define	W218X_GPIO_DATA2_GIO2_OUT_SHIFT								0
#define	W218X_GPIO_DATA2_GIO2_OE									GENMASK(31, 16)			 // Output enable
#define	W218X_GPIO_DATA2_GIO2_OE_SHIFT								16

/* GPIO 0-15 pad control */
#define	W218X_GPIO_CNTL1											0x0424
#define	W218X_GPIO_CNTL1_GIO_PD										GENMASK(15, 0)			 // Marvin map; writable on the W2182
#define	W218X_GPIO_CNTL1_GIO_PD_SHIFT								0
#define	W218X_GPIO_CNTL1_GIO_SCHMEN									GENMASK(31, 16)			 // Input receiver enable
#define	W218X_GPIO_CNTL1_GIO_SCHMEN_SHIFT							16

/* GPIO 0-15 input */
#define	W218X_GPIO_CNTL2											0x0428
#define	W218X_GPIO_CNTL2_GIO_IN										GENMASK(15, 0)			 // Pad level, 0 while the receiver is disabled
#define	W218X_GPIO_CNTL2_GIO_IN_SHIFT								0
#define	W218X_GPIO_CNTL2_GIO_SRP									BIT(16)					 // Marvin map; writable on the W2182
#define	W218X_GPIO_CNTL2_GIO_SRN									BIT(17)					 // Marvin map; writable on the W2182
#define	W218X_GPIO_CNTL2_GIO_SP										GENMASK(21, 18)			 // Marvin map; writable on the W2182
#define	W218X_GPIO_CNTL2_GIO_SP_SHIFT								18
#define	W218X_GPIO_CNTL2_GIO_SN										GENMASK(25, 22)			 // Marvin map; writable on the W2182
#define	W218X_GPIO_CNTL2_GIO_SN_SHIFT								22
#define	W218X_GPIO_CNTL2_UNK26										GENMASK(31, 26)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_GPIO_CNTL2_UNK26_SHIFT								26

/* GPIO 16-31 pad control */
#define	W218X_GPIO_CNTL3											0x042C
#define	W218X_GPIO_CNTL3_GIO2_PD									GENMASK(15, 0)			 // Marvin map; writable on the W2182
#define	W218X_GPIO_CNTL3_GIO2_PD_SHIFT								0
#define	W218X_GPIO_CNTL3_GIO2_SCHMEN								GENMASK(31, 16)			 // Input receiver enable
#define	W218X_GPIO_CNTL3_GIO2_SCHMEN_SHIFT							16

/* GPIO 16-31 input */
#define	W218X_GPIO_CNTL4											0x0430
#define	W218X_GPIO_CNTL4_GIO2_IN									GENMASK(15, 0)			 // Pad level, 0 while the receiver is disabled
#define	W218X_GPIO_CNTL4_GIO2_IN_SHIFT								0
#define	W218X_GPIO_CNTL4_GIO2_SRP									BIT(16)					 // Marvin map; writable on the W2182
#define	W218X_GPIO_CNTL4_GIO2_SRN									BIT(17)					 // Marvin map; writable on the W2182
#define	W218X_GPIO_CNTL4_GIO2_SP									GENMASK(21, 18)			 // Marvin map; writable on the W2182
#define	W218X_GPIO_CNTL4_GIO2_SP_SHIFT								18
#define	W218X_GPIO_CNTL4_GIO2_SN									GENMASK(25, 22)			 // Marvin map; writable on the W2182
#define	W218X_GPIO_CNTL4_GIO2_SN_SHIFT								22
#define	W218X_GPIO_CNTL4_UNK26										GENMASK(31, 26)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_GPIO_CNTL4_UNK26_SHIFT								26

/* GPIO 0-15 pad function select, 2 bits per GPIO (bits 2n+1:2n); 2 = CLI, 1 or 3 = PWM (ati_cli_set_data_width, ati_pwm_configure) */
#define	W218X_GPIO_FUNC1											0x044C
#define	W218X_GPIO_FUNC1_GPIO0_FUNC									GENMASK(1, 0)
#define	W218X_GPIO_FUNC1_GPIO0_FUNC_SHIFT							0
#define	W218X_GPIO_FUNC1_GPIO1_FUNC									GENMASK(3, 2)
#define	W218X_GPIO_FUNC1_GPIO1_FUNC_SHIFT							2
#define	W218X_GPIO_FUNC1_GPIO2_FUNC									GENMASK(5, 4)
#define	W218X_GPIO_FUNC1_GPIO2_FUNC_SHIFT							4
#define	W218X_GPIO_FUNC1_GPIO3_FUNC									GENMASK(7, 6)
#define	W218X_GPIO_FUNC1_GPIO3_FUNC_SHIFT							6
#define	W218X_GPIO_FUNC1_GPIO4_FUNC									GENMASK(9, 8)
#define	W218X_GPIO_FUNC1_GPIO4_FUNC_SHIFT							8
#define	W218X_GPIO_FUNC1_GPIO5_FUNC									GENMASK(11, 10)
#define	W218X_GPIO_FUNC1_GPIO5_FUNC_SHIFT							10
#define	W218X_GPIO_FUNC1_GPIO6_FUNC									GENMASK(13, 12)
#define	W218X_GPIO_FUNC1_GPIO6_FUNC_SHIFT							12
#define	W218X_GPIO_FUNC1_GPIO7_FUNC									GENMASK(15, 14)
#define	W218X_GPIO_FUNC1_GPIO7_FUNC_SHIFT							14
#define	W218X_GPIO_FUNC1_GPIO8_FUNC									GENMASK(17, 16)
#define	W218X_GPIO_FUNC1_GPIO8_FUNC_SHIFT							16
#define	W218X_GPIO_FUNC1_GPIO9_FUNC									GENMASK(19, 18)
#define	W218X_GPIO_FUNC1_GPIO9_FUNC_SHIFT							18
#define	W218X_GPIO_FUNC1_GPIO10_FUNC								GENMASK(21, 20)
#define	W218X_GPIO_FUNC1_GPIO10_FUNC_SHIFT							20
#define	W218X_GPIO_FUNC1_GPIO11_FUNC								GENMASK(23, 22)
#define	W218X_GPIO_FUNC1_GPIO11_FUNC_SHIFT							22
#define	W218X_GPIO_FUNC1_GPIO12_FUNC								GENMASK(25, 24)
#define	W218X_GPIO_FUNC1_GPIO12_FUNC_SHIFT							24
#define	W218X_GPIO_FUNC1_GPIO13_FUNC								GENMASK(27, 26)
#define	W218X_GPIO_FUNC1_GPIO13_FUNC_SHIFT							26
#define	W218X_GPIO_FUNC1_GPIO14_FUNC								GENMASK(29, 28)
#define	W218X_GPIO_FUNC1_GPIO14_FUNC_SHIFT							28
#define	W218X_GPIO_FUNC1_GPIO15_FUNC								GENMASK(31, 30)
#define	W218X_GPIO_FUNC1_GPIO15_FUNC_SHIFT							30

/* GPIO 16-19 pad function select; 1 = PWM (ati_pwm_configure) */
#define	W218X_GPIO_FUNC2											0x0450
#define	W218X_GPIO_FUNC2_UNK0										GENMASK(13, 0)			 // Writable, reset 0x0
#define	W218X_GPIO_FUNC2_UNK0_SHIFT									0
#define	W218X_GPIO_FUNC2_GPIO16_FUNC								GENMASK(15, 14)			 // PWM1 output when 1
#define	W218X_GPIO_FUNC2_GPIO16_FUNC_SHIFT							14
#define	W218X_GPIO_FUNC2_GPIO16_FUNC_PWM							0x4000
#define	W218X_GPIO_FUNC2_UNK16										GENMASK(17, 16)			 // Writable, reset 0x0
#define	W218X_GPIO_FUNC2_UNK16_SHIFT								16
#define	W218X_GPIO_FUNC2_GPIO17_FUNC								GENMASK(19, 18)			 // PWM2 output when 1
#define	W218X_GPIO_FUNC2_GPIO17_FUNC_SHIFT							18
#define	W218X_GPIO_FUNC2_GPIO17_FUNC_PWM							0x40000
#define	W218X_GPIO_FUNC2_GPIO18_FUNC								GENMASK(21, 20)			 // PWM3 output when 1
#define	W218X_GPIO_FUNC2_GPIO18_FUNC_SHIFT							20
#define	W218X_GPIO_FUNC2_GPIO18_FUNC_PWM							0x100000
#define	W218X_GPIO_FUNC2_GPIO19_FUNC								GENMASK(23, 22)			 // PWM4 output when 1
#define	W218X_GPIO_FUNC2_GPIO19_FUNC_SHIFT							22
#define	W218X_GPIO_FUNC2_GPIO19_FUNC_PWM							0x400000
#define	W218X_GPIO_FUNC2_UNK24										GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_GPIO_FUNC2_UNK24_SHIFT								24

/* Straps; bits 27:24 are writable, writing 1 to bit 28 cuts the host off the chip (ati-reg-probe-bits) */
#define	W218X_STRAPS												0x0458
#define	W218X_STRAPS_UNK0											GENMASK(21, 0)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_STRAPS_UNK0_SHIFT										0
#define	W218X_STRAPS_XCLK_SRC										BIT(22)					 // 0: the PLL_32 runs from the 32 kHz clock, 1: direct crystal (ati_initialize_clock_parameters)
#define	W218X_STRAPS_UNK23											BIT(23)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_STRAPS_UNK24											GENMASK(27, 24)			 // Writable, reset 0x0
#define	W218X_STRAPS_UNK24_SHIFT									24
#define	W218X_STRAPS_UNK28											BIT(28)					 // Writing 1 cuts the host off the chip until it is powered up again (ati-reg-probe-bits)
#define	W218X_STRAPS_UNK29											GENMASK(31, 29)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_STRAPS_UNK29_SHIFT									29

/* 6-bit RGB panel interface; not probed */
#define	W218X_RGB6_CNTL												0x046C
#define	W218X_RGB6_CNTL_RGB6_EN										BIT(0)					 // OEM rgb6BitEnable
#define	W218X_RGB6_CNTL_RGB6_IO_SELECT								GENMASK(2, 1)			 // OEM rgb6BitIoSelect
#define	W218X_RGB6_CNTL_RGB6_IO_SELECT_SHIFT						1
#define	W218X_RGB6_CNTL_RGB6_IO_SELECT_LCDD_5_0						0x0
#define	W218X_RGB6_CNTL_RGB6_IO_SELECT_LCDD_11_6					0x2
#define	W218X_RGB6_CNTL_RGB6_IO_SELECT_LCDD_17_12					0x4

/* LCD pad input enables (srmgpiov3 op 1) */
#define	W218X_LCD_PAD_IE											0x0470
#define	W218X_LCD_PAD_IE_PADS										GENMASK(25, 0)			 // Bit n = LCDD n (17:0); LS 18, GS 19, SS 20, pad 0x77 21, pad 0x78 22, DCLK 23, GCLK 24, pad 0x79 25
#define	W218X_LCD_PAD_IE_PADS_SHIFT									0
#define	W218X_LCD_PAD_IE_UNK26										GENMASK(31, 26)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_LCD_PAD_IE_UNK26_SHIFT								26

/* LCD pad control, srmgpiov3 op 5; same bit per pad as LCD_PAD_IE */
#define	W218X_MMREG_478												0x0478
#define	W218X_MMREG_478_UNK0										GENMASK(25, 0)			 // Function unknown
#define	W218X_MMREG_478_UNK0_SHIFT									0
#define	W218X_MMREG_478_UNK26										GENMASK(31, 26)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MMREG_478_UNK26_SHIFT									26

/* GPIO 0-19 control, srmgpiov3 op 5 */
#define	W218X_MMREG_480												0x0480
#define	W218X_MMREG_480_UNK0										GENMASK(19, 0)			 // Bit n = GPIO n, function unknown
#define	W218X_MMREG_480_UNK0_SHIFT									0
#define	W218X_MMREG_480_UNK20										GENMASK(31, 20)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MMREG_480_UNK20_SHIFT									20

/* Not referenced by host firmware; reset 0x3FFFF, 18 bits like the LCDD pad masks */
#define	W218X_MMREG_488												0x0488
#define	W218X_MMREG_488_UNK0										GENMASK(17, 0)			 // Writable
#define	W218X_MMREG_488_UNK0_SHIFT									0
#define	W218X_MMREG_488_UNK18										GENMASK(31, 18)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MMREG_488_UNK18_SHIFT									18

/* LCD pad GPIO output levels */
#define	W218X_LCD_PAD_OUT											0x048C
#define	W218X_LCD_PAD_OUT_PADS										GENMASK(25, 0)			 // Bit n = srmgpiov3 LCD pad n: LCDD0-17 in bits 17:0, DCLK 18, SS 19, LS 20, GS 21, GCLK 22, pads 0x77-0x79 in 23-25
#define	W218X_LCD_PAD_OUT_PADS_SHIFT								0
#define	W218X_LCD_PAD_OUT_UNK26										GENMASK(30, 26)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_LCD_PAD_OUT_UNK26_SHIFT								26
#define	W218X_LCD_PAD_OUT_GPIO_ALL									BIT(31)					 // Put every LCD pad in GPIO mode; used instead of LCD_PAD_GPIO on revision 0 chips

/* LCD pad input levels, read only */
#define	W218X_LCD_PAD_IN											0x0490
#define	W218X_LCD_PAD_IN_PADS										GENMASK(25, 0)			 // Bit n = srmgpiov3 LCD pad n: LCDD0-17 in bits 17:0, DCLK 18, SS 19, LS 20, GS 21, GCLK 22, pads 0x77-0x79 in 23-25
#define	W218X_LCD_PAD_IN_PADS_SHIFT									0
#define	W218X_LCD_PAD_IN_UNK26										GENMASK(31, 26)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_LCD_PAD_IN_UNK26_SHIFT								26

/* Per-pad GPIO mode: a set bit drives that LCD pad from LCD_PAD_OUT while the others stay with the CLI core (ati_gpio_apply) */
#define	W218X_LCD_PAD_GPIO											0x0494
#define	W218X_LCD_PAD_GPIO_PADS										GENMASK(25, 0)			 // Bit n = srmgpiov3 LCD pad n: LCDD0-17 in bits 17:0, DCLK 18, SS 19, LS 20, GS 21, GCLK 22, pads 0x77-0x79 in 23-25
#define	W218X_LCD_PAD_GPIO_PADS_SHIFT								0
#define	W218X_LCD_PAD_GPIO_UNK26									GENMASK(31, 26)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_LCD_PAD_GPIO_UNK26_SHIFT								26

/* Display status */
#define	W218X_GEN_STATUS											0x04B0
#define	W218X_GEN_STATUS_LINE										GENMASK(9, 0)			 // Line that the CRTC scans now, 0 to CRTC_V_TOTAL (ati-display)
#define	W218X_GEN_STATUS_LINE_SHIFT									0
#define	W218X_GEN_STATUS_ACTIVE_V									BIT(10)					 // LINE is in ACTIVE_V_DISP, one line later (ati-display)
#define	W218X_GEN_STATUS_UNK11										GENMASK(15, 11)			 // Bits 13 and 14 change with the scan position; partly writable
#define	W218X_GEN_STATUS_UNK11_SHIFT								11
#define	W218X_GEN_STATUS_CLI_CLK_SEL								BIT(16)					 // Reads 1 once the display clock runs from the CLI clock (ati-display)
#define	W218X_GEN_STATUS_UNK17										GENMASK(31, 17)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_GEN_STATUS_UNK17_SHIFT								17

/* Graphic window control (shadow in the driver context; also written by PM4 as index 0x12D) */
#define	W218X_GRAPHIC_CNTL											0x04B4
#define	W218X_GRAPHIC_CNTL_EN_CRTC									BIT(0)					 // CRTC enable (Marvin GRAPHIC_CTRL bit 10)
#define	W218X_GRAPHIC_CNTL_UNK1										BIT(1)					 // Set and cleared with bits 0 and 2 by ati_set_display_engine_active
#define	W218X_GRAPHIC_CNTL_EN_GRAPHIC								BIT(2)					 // Graphic window enable (Marvin GRAPHIC_CTRL bit 12)
#define	W218X_GRAPHIC_CNTL_UNK3										BIT(3)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_GRAPHIC_CNTL_FORMAT									GENMASK(9, 4)			 // 4 ARGB4444, 5 ARGB1555, 6 RGB565
#define	W218X_GRAPHIC_CNTL_FORMAT_SHIFT								4
#define	W218X_GRAPHIC_CNTL_FORMAT_ARGB4444							0x40
#define	W218X_GRAPHIC_CNTL_FORMAT_ARGB1555							0x50
#define	W218X_GRAPHIC_CNTL_FORMAT_RGB565							0x60
#define	W218X_GRAPHIC_CNTL_UNK10									GENMASK(11, 10)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_GRAPHIC_CNTL_UNK10_SHIFT								10
#define	W218X_GRAPHIC_CNTL_LINE_WORDS								GENMASK(21, 12)			 // Window line length in 32-bit words; width unknown beyond the firmware values
#define	W218X_GRAPHIC_CNTL_LINE_WORDS_SHIFT							12
#define	W218X_GRAPHIC_CNTL_UNK22									GENMASK(23, 22)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_GRAPHIC_CNTL_UNK22_SHIFT								22
#define	W218X_GRAPHIC_CNTL_UNK24									GENMASK(25, 24)			 // Writable, reset 0x0
#define	W218X_GRAPHIC_CNTL_UNK24_SHIFT								24
#define	W218X_GRAPHIC_CNTL_UNK26									GENMASK(29, 26)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_GRAPHIC_CNTL_UNK26_SHIFT								26
#define	W218X_GRAPHIC_CNTL_UNK30									GENMASK(31, 30)			 // Writable, reset 0x0
#define	W218X_GRAPHIC_CNTL_UNK30_SHIFT								30

/* Graphic window rotation, bits 1:0 */
#define	W218X_GRAPHIC_ROTATE										0x04B8
#define	W218X_GRAPHIC_ROTATE_ROTATE									GENMASK(1, 0)			 // 0 none, 1 90, 3 180, 2 270 degrees
#define	W218X_GRAPHIC_ROTATE_ROTATE_SHIFT							0
#define	W218X_GRAPHIC_ROTATE_UNK2									GENMASK(3, 2)			 // Writable, reset 0x0
#define	W218X_GRAPHIC_ROTATE_UNK2_SHIFT								2
#define	W218X_GRAPHIC_ROTATE_UNK4									GENMASK(31, 4)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_GRAPHIC_ROTATE_UNK4_SHIFT								4

/* Graphic surface address */
#define	W218X_GRAPHIC_OFFSET										0x04BC
#define	W218X_GRAPHIC_OFFSET_GRAPHIC_OFFSET							GENMASK(23, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_GRAPHIC_OFFSET_GRAPHIC_OFFSET_SHIFT					0
#define	W218X_GRAPHIC_OFFSET_UNK24									GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_GRAPHIC_OFFSET_UNK24_SHIFT							24

/* Graphic register double buffering */
#define	W218X_GRAPHIC_DB_BUF_CNTL									0x04D0
#define	W218X_GRAPHIC_DB_BUF_CNTL_EN_DB_BUF							BIT(0)					 // Latch the graphic registers at the next frame (AHI ASIC_GRAPHIC_DB_BUF_CNTL__DB_BUF_EN)
#define	W218X_GRAPHIC_DB_BUF_CNTL_UPDATE_DB_BUF_DONE				BIT(1)					 // Latched graphic registers wait for the next frame
#define	W218X_GRAPHIC_DB_BUF_CNTL_UNK2								GENMASK(3, 2)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_GRAPHIC_DB_BUF_CNTL_UNK2_SHIFT						2
#define	W218X_GRAPHIC_DB_BUF_CNTL_DB_BUF_CNTL						GENMASK(11, 4)			 // Register groups to latch (AHI ASIC_GRAPHIC_DB_BUF_CNTL__DB_BUF_CNTL)
#define	W218X_GRAPHIC_DB_BUF_CNTL_DB_BUF_CNTL_SHIFT					4
#define	W218X_GRAPHIC_DB_BUF_CNTL_DB_BUF_CNTL_UPDATE				0x7F0
#define	W218X_GRAPHIC_DB_BUF_CNTL_UNK12								GENMASK(31, 12)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_GRAPHIC_DB_BUF_CNTL_UNK12_SHIFT						12

/* Graphic surface pitch in bytes */
#define	W218X_GRAPHIC_PITCH											0x04D4
#define	W218X_GRAPHIC_PITCH_GRAPHIC_PITCH							GENMASK(11, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_GRAPHIC_PITCH_GRAPHIC_PITCH_SHIFT						0
#define	W218X_GRAPHIC_PITCH_UNK12									GENMASK(31, 12)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_GRAPHIC_PITCH_UNK12_SHIFT								12

/* Graphic window horizontal position */
#define	W218X_GRAPHIC_H_DISP										0x04D8
#define	W218X_GRAPHIC_H_DISP_GRAPHIC_H_START						GENMASK(10, 0)			 // First pixel
#define	W218X_GRAPHIC_H_DISP_GRAPHIC_H_START_SHIFT					0
#define	W218X_GRAPHIC_H_DISP_UNK11									GENMASK(15, 11)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_GRAPHIC_H_DISP_UNK11_SHIFT							11
#define	W218X_GRAPHIC_H_DISP_GRAPHIC_H_END							GENMASK(26, 16)			 // Pixel after the last one
#define	W218X_GRAPHIC_H_DISP_GRAPHIC_H_END_SHIFT					16
#define	W218X_GRAPHIC_H_DISP_UNK27									GENMASK(31, 27)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_GRAPHIC_H_DISP_UNK27_SHIFT							27

/* Graphic window vertical position */
#define	W218X_GRAPHIC_V_DISP										0x04DC
#define	W218X_GRAPHIC_V_DISP_GRAPHIC_V_START						GENMASK(9, 0)			 // First line
#define	W218X_GRAPHIC_V_DISP_GRAPHIC_V_START_SHIFT					0
#define	W218X_GRAPHIC_V_DISP_UNK10									GENMASK(15, 10)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_GRAPHIC_V_DISP_UNK10_SHIFT							10
#define	W218X_GRAPHIC_V_DISP_GRAPHIC_V_END							GENMASK(25, 16)			 // Line after the last one
#define	W218X_GRAPHIC_V_DISP_GRAPHIC_V_END_SHIFT					16
#define	W218X_GRAPHIC_V_DISP_UNK26									GENMASK(31, 26)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_GRAPHIC_V_DISP_UNK26_SHIFT							26

/* Active area horizontal position */
#define	W218X_ACTIVE_H_DISP											0x04E0
#define	W218X_ACTIVE_H_DISP_ACTIVE_H_START							GENMASK(10, 0)			 // First pixel
#define	W218X_ACTIVE_H_DISP_ACTIVE_H_START_SHIFT					0
#define	W218X_ACTIVE_H_DISP_UNK11									GENMASK(15, 11)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_ACTIVE_H_DISP_UNK11_SHIFT								11
#define	W218X_ACTIVE_H_DISP_ACTIVE_H_END							GENMASK(26, 16)			 // Pixel after the last one
#define	W218X_ACTIVE_H_DISP_ACTIVE_H_END_SHIFT						16
#define	W218X_ACTIVE_H_DISP_UNK27									GENMASK(31, 27)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_ACTIVE_H_DISP_UNK27_SHIFT								27

/* Active area vertical position */
#define	W218X_ACTIVE_V_DISP											0x04E4
#define	W218X_ACTIVE_V_DISP_ACTIVE_V_START							GENMASK(9, 0)			 // First line
#define	W218X_ACTIVE_V_DISP_ACTIVE_V_START_SHIFT					0
#define	W218X_ACTIVE_V_DISP_UNK10									GENMASK(15, 10)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_ACTIVE_V_DISP_UNK10_SHIFT								10
#define	W218X_ACTIVE_V_DISP_ACTIVE_V_END							GENMASK(25, 16)			 // Line after the last one
#define	W218X_ACTIVE_V_DISP_ACTIVE_V_END_SHIFT						16
#define	W218X_ACTIVE_V_DISP_UNK26									GENMASK(31, 26)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_ACTIVE_V_DISP_UNK26_SHIFT								26

/* Lines of the CRTC events, Marvin layout (ati-display) */
#define	W218X_DISP_INT_CNTL											0x04E8
#define	W218X_DISP_INT_CNTL_VLINE_INT_POS							GENMASK(9, 0)			 // Line that sets CRTC_VLINE_STAT; no event past CRTC_V_TOTAL
#define	W218X_DISP_INT_CNTL_VLINE_INT_POS_SHIFT						0
#define	W218X_DISP_INT_CNTL_UNK10									GENMASK(15, 10)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DISP_INT_CNTL_UNK10_SHIFT								10
#define	W218X_DISP_INT_CNTL_HPOS_INT_POS							GENMASK(25, 16)			 // Marvin map; no effect on the VBLANK and VLINE events
#define	W218X_DISP_INT_CNTL_HPOS_INT_POS_SHIFT						16
#define	W218X_DISP_INT_CNTL_UNK26									GENMASK(27, 26)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DISP_INT_CNTL_UNK26_SHIFT								26
#define	W218X_DISP_INT_CNTL_UNK28									GENMASK(29, 28)			 // Writable, reset 0x0
#define	W218X_DISP_INT_CNTL_UNK28_SHIFT								28
#define	W218X_DISP_INT_CNTL_VBLANK_INT_POL							BIT(30)					 // CRTC_VBLANK_STAT is set by line ACTIVE_V_START (0) or ACTIVE_V_END (1)
#define	W218X_DISP_INT_CNTL_FRAME_INT_POL							BIT(31)					 // Marvin map; no effect on the VBLANK and VLINE events

/* Scan area size */
#define	W218X_CRTC_TOTAL											0x04F0
#define	W218X_CRTC_TOTAL_CRTC_H_TOTAL								GENMASK(10, 0)			 // Pixels per line minus 1
#define	W218X_CRTC_TOTAL_CRTC_H_TOTAL_SHIFT							0
#define	W218X_CRTC_TOTAL_UNK11										GENMASK(15, 11)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CRTC_TOTAL_UNK11_SHIFT								11
#define	W218X_CRTC_TOTAL_CRTC_V_TOTAL								GENMASK(25, 16)			 // Lines per frame minus 1
#define	W218X_CRTC_TOTAL_CRTC_V_TOTAL_SHIFT							16
#define	W218X_CRTC_TOTAL_UNK26										GENMASK(31, 26)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CRTC_TOTAL_UNK26_SHIFT								26

/* Scan start signal */
#define	W218X_CRTC_SS												0x04F4
#define	W218X_CRTC_SS_SS_START										GENMASK(10, 0)			 // Marvin map; writable on the W2182
#define	W218X_CRTC_SS_SS_START_SHIFT								0
#define	W218X_CRTC_SS_UNK11											GENMASK(15, 11)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CRTC_SS_UNK11_SHIFT									11
#define	W218X_CRTC_SS_SS_END										GENMASK(26, 16)			 // Marvin map; writable on the W2182
#define	W218X_CRTC_SS_SS_END_SHIFT									16
#define	W218X_CRTC_SS_UNK27											BIT(27)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CRTC_SS_SS_ALIGN										BIT(28)					 // Marvin map; writable on the W2182
#define	W218X_CRTC_SS_SS_POL										BIT(29)					 // Marvin map; writable on the W2182
#define	W218X_CRTC_SS_SS_RUN_MODE									BIT(30)					 // Marvin map; writable on the W2182
#define	W218X_CRTC_SS_SS_EN											BIT(31)					 // Marvin map; writable on the W2182

/* Latch start signal */
#define	W218X_CRTC_LS												0x04F8
#define	W218X_CRTC_LS_LS_START										GENMASK(10, 0)			 // Marvin map; writable on the W2182
#define	W218X_CRTC_LS_LS_START_SHIFT								0
#define	W218X_CRTC_LS_UNK11											GENMASK(15, 11)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CRTC_LS_UNK11_SHIFT									11
#define	W218X_CRTC_LS_LS_END										GENMASK(26, 16)			 // Marvin map; writable on the W2182
#define	W218X_CRTC_LS_LS_END_SHIFT									16
#define	W218X_CRTC_LS_UNK27											BIT(27)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CRTC_LS_LS_ALIGN										BIT(28)					 // Marvin map; writable on the W2182
#define	W218X_CRTC_LS_LS_POL										BIT(29)					 // Marvin map; writable on the W2182
#define	W218X_CRTC_LS_LS_RUN_MODE									BIT(30)					 // Marvin map; writable on the W2182
#define	W218X_CRTC_LS_LS_EN											BIT(31)					 // Marvin map; writable on the W2182

/* REV signal */
#define	W218X_CRTC_REV												0x04FC
#define	W218X_CRTC_REV_REV_POS										GENMASK(10, 0)			 // Marvin map; writable on the W2182
#define	W218X_CRTC_REV_REV_POS_SHIFT								0
#define	W218X_CRTC_REV_UNK11										GENMASK(15, 11)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CRTC_REV_UNK11_SHIFT									11
#define	W218X_CRTC_REV_REV_ALIGN									BIT(16)					 // Marvin map; writable on the W2182
#define	W218X_CRTC_REV_REV_FREQ_NREF								GENMASK(21, 17)			 // Marvin map; writable on the W2182
#define	W218X_CRTC_REV_REV_FREQ_NREF_SHIFT							17
#define	W218X_CRTC_REV_REV_EN										BIT(22)					 // Marvin map; writable on the W2182
#define	W218X_CRTC_REV_UNK23										GENMASK(31, 23)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CRTC_REV_UNK23_SHIFT									23

/* DCLK signal */
#define	W218X_CRTC_DCLK												0x0500
#define	W218X_CRTC_DCLK_DCLK_START									GENMASK(10, 0)			 // Marvin map; writable on the W2182
#define	W218X_CRTC_DCLK_DCLK_START_SHIFT							0
#define	W218X_CRTC_DCLK_UNK11										GENMASK(15, 11)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CRTC_DCLK_UNK11_SHIFT									11
#define	W218X_CRTC_DCLK_DCLK_END									GENMASK(26, 16)			 // Marvin map; writable on the W2182
#define	W218X_CRTC_DCLK_DCLK_END_SHIFT								16
#define	W218X_CRTC_DCLK_DCLK_RUN_MODE								GENMASK(28, 27)			 // Marvin map; writable on the W2182
#define	W218X_CRTC_DCLK_DCLK_RUN_MODE_SHIFT							27
#define	W218X_CRTC_DCLK_DCLK_POL									BIT(29)					 // Marvin map; writable on the W2182
#define	W218X_CRTC_DCLK_DCLK_ALIGN									BIT(30)					 // Marvin map; writable on the W2182
#define	W218X_CRTC_DCLK_DCLK_EN										BIT(31)					 // Marvin map; writable on the W2182

/* Gate start signal */
#define	W218X_CRTC_GS												0x0504
#define	W218X_CRTC_GS_GS_START										GENMASK(10, 0)			 // Marvin map; writable on the W2182
#define	W218X_CRTC_GS_GS_START_SHIFT								0
#define	W218X_CRTC_GS_UNK11											GENMASK(15, 11)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CRTC_GS_UNK11_SHIFT									11
#define	W218X_CRTC_GS_GS_END										GENMASK(26, 16)			 // Marvin map; writable on the W2182
#define	W218X_CRTC_GS_GS_END_SHIFT									16
#define	W218X_CRTC_GS_UNK27											GENMASK(28, 27)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CRTC_GS_UNK27_SHIFT									27
#define	W218X_CRTC_GS_GS_ALIGN										BIT(29)					 // Marvin map; writable on the W2182
#define	W218X_CRTC_GS_GS_POL										BIT(30)					 // Marvin map; writable on the W2182
#define	W218X_CRTC_GS_GS_EN											BIT(31)					 // Marvin map; writable on the W2182

/* Gate start vertical position */
#define	W218X_CRTC_VPOS_GS											0x0508
#define	W218X_CRTC_VPOS_GS_GS_VPOS_START							GENMASK(9, 0)			 // Marvin map; writable on the W2182
#define	W218X_CRTC_VPOS_GS_GS_VPOS_START_SHIFT						0
#define	W218X_CRTC_VPOS_GS_UNK10									GENMASK(15, 10)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CRTC_VPOS_GS_UNK10_SHIFT								10
#define	W218X_CRTC_VPOS_GS_GS_VPOS_END								GENMASK(25, 16)			 // Marvin map; writable on the W2182
#define	W218X_CRTC_VPOS_GS_GS_VPOS_END_SHIFT						16
#define	W218X_CRTC_VPOS_GS_UNK26									GENMASK(31, 26)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CRTC_VPOS_GS_UNK26_SHIFT								26

/* GCLK signal */
#define	W218X_CRTC_GCLK												0x050C
#define	W218X_CRTC_GCLK_GCLK_START									GENMASK(10, 0)			 // Marvin map; writable on the W2182
#define	W218X_CRTC_GCLK_GCLK_START_SHIFT							0
#define	W218X_CRTC_GCLK_UNK11										GENMASK(15, 11)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CRTC_GCLK_UNK11_SHIFT									11
#define	W218X_CRTC_GCLK_GCLK_END									GENMASK(26, 16)			 // Marvin map; writable on the W2182
#define	W218X_CRTC_GCLK_GCLK_END_SHIFT								16
#define	W218X_CRTC_GCLK_UNK27										GENMASK(28, 27)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CRTC_GCLK_UNK27_SHIFT									27
#define	W218X_CRTC_GCLK_GCLK_ALIGN									BIT(29)					 // Marvin map; writable on the W2182
#define	W218X_CRTC_GCLK_GCLK_POL									BIT(30)					 // Marvin map; writable on the W2182
#define	W218X_CRTC_GCLK_GCLK_EN										BIT(31)					 // Marvin map; writable on the W2182

/* Gate output enable signal */
#define	W218X_CRTC_GOE												0x0510
#define	W218X_CRTC_GOE_GOE_START									GENMASK(10, 0)			 // Marvin map; writable on the W2182
#define	W218X_CRTC_GOE_GOE_START_SHIFT								0
#define	W218X_CRTC_GOE_UNK11										GENMASK(15, 11)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CRTC_GOE_UNK11_SHIFT									11
#define	W218X_CRTC_GOE_GOE_END										GENMASK(26, 16)			 // Marvin map; writable on the W2182
#define	W218X_CRTC_GOE_GOE_END_SHIFT								16
#define	W218X_CRTC_GOE_UNK27										GENMASK(28, 27)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CRTC_GOE_UNK27_SHIFT									27
#define	W218X_CRTC_GOE_GOE_ALIGN									BIT(29)					 // Marvin map; writable on the W2182
#define	W218X_CRTC_GOE_GOE_POL										BIT(30)					 // Marvin map; writable on the W2182
#define	W218X_CRTC_GOE_GOE_EN										BIT(31)					 // Marvin map; writable on the W2182

/* FRAME signal */
#define	W218X_CRTC_FRAME											0x0514
#define	W218X_CRTC_FRAME_CRTC_FR_START								GENMASK(10, 0)			 // Marvin map; writable on the W2182
#define	W218X_CRTC_FRAME_CRTC_FR_START_SHIFT						0
#define	W218X_CRTC_FRAME_UNK11										GENMASK(15, 11)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CRTC_FRAME_UNK11_SHIFT								11
#define	W218X_CRTC_FRAME_CRTC_FR_END								GENMASK(26, 16)			 // Marvin map; writable on the W2182
#define	W218X_CRTC_FRAME_CRTC_FR_END_SHIFT							16
#define	W218X_CRTC_FRAME_UNK27										GENMASK(29, 27)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CRTC_FRAME_UNK27_SHIFT								27
#define	W218X_CRTC_FRAME_CRTC_FRAME_EN								BIT(30)					 // Marvin map; writable on the W2182
#define	W218X_CRTC_FRAME_CRTC_FRAME_ALIGN							BIT(31)					 // Marvin map; writable on the W2182

/* FRAME signal vertical position */
#define	W218X_CRTC_FRAME_VPOS										0x0518
#define	W218X_CRTC_FRAME_VPOS_CRTC_FR_VPOS							GENMASK(9, 0)			 // Marvin map; writable on the W2182
#define	W218X_CRTC_FRAME_VPOS_CRTC_FR_VPOS_SHIFT					0
#define	W218X_CRTC_FRAME_VPOS_UNK10									GENMASK(31, 10)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CRTC_FRAME_VPOS_UNK10_SHIFT							10

/* CRTC counter value while stopped */
#define	W218X_CRTC_DEFAULT_COUNT									0x0550
#define	W218X_CRTC_DEFAULT_COUNT_CRTC_HCOUNT_DEF					GENMASK(10, 0)			 // Marvin map; writable on the W2182
#define	W218X_CRTC_DEFAULT_COUNT_CRTC_HCOUNT_DEF_SHIFT				0
#define	W218X_CRTC_DEFAULT_COUNT_UNK11								GENMASK(15, 11)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CRTC_DEFAULT_COUNT_UNK11_SHIFT						11
#define	W218X_CRTC_DEFAULT_COUNT_CRTC_VCOUNT_DEF					GENMASK(25, 16)			 // Marvin map; writable on the W2182
#define	W218X_CRTC_DEFAULT_COUNT_CRTC_VCOUNT_DEF_SHIFT				16
#define	W218X_CRTC_DEFAULT_COUNT_UNK26								GENMASK(31, 26)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CRTC_DEFAULT_COUNT_UNK26_SHIFT						26

/* YUV to RGB conversion of the overlays (AHI ahioverlayv1 VIDEO_CTRL) */
#define	W218X_DISP_YUV_CNTL											0x0590
#define	W218X_DISP_YUV_CNTL_YUV2RGB_EN								BIT(0)					 // Convert; the firmware sets it for the YUV overlay formats
#define	W218X_DISP_YUV_CNTL_YUV2RGB_OPTION							BIT(1)					 // AHI sets it for a colour temperature of 9800 K
#define	W218X_DISP_YUV_CNTL_UNK2									GENMASK(3, 2)			 // Writable, reset 0x0
#define	W218X_DISP_YUV_CNTL_UNK2_SHIFT								2
#define	W218X_DISP_YUV_CNTL_UNK4									GENMASK(31, 4)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DISP_YUV_CNTL_UNK4_SHIFT								4

/* Gamma correction enables (W2294 TRM 3.10.3.4 GAMMA CTRL); not probed */
#define	W218X_GAMMA_CNTL											0x0598
#define	W218X_GAMMA_CNTL_GRAPHIC_EN									BIT(0)					 // Graphics; set for rgbGammaSelect 2 and 3
#define	W218X_GAMMA_CNTL_OV1_EN										BIT(1)					 // Overlay 1; set with OV2_EN for rgbGammaSelect 1 and 3
#define	W218X_GAMMA_CNTL_OV2_EN										BIT(2)					 // Overlay 2

/* Red curve points 1-4, Marvin layout; OEM redGammaValue1; not probed */
#define	W218X_GAMMA_VALUE1											0x059C
#define	W218X_GAMMA_VALUE1_GAMMA1									GENMASK(7, 0)
#define	W218X_GAMMA_VALUE1_GAMMA1_SHIFT								0
#define	W218X_GAMMA_VALUE1_GAMMA2									GENMASK(15, 8)
#define	W218X_GAMMA_VALUE1_GAMMA2_SHIFT								8
#define	W218X_GAMMA_VALUE1_GAMMA3									GENMASK(23, 16)
#define	W218X_GAMMA_VALUE1_GAMMA3_SHIFT								16
#define	W218X_GAMMA_VALUE1_GAMMA4									GENMASK(31, 24)
#define	W218X_GAMMA_VALUE1_GAMMA4_SHIFT								24

/* Red curve points 5-8, Marvin layout; OEM redGammaValue2; not probed */
#define	W218X_GAMMA_VALUE2											0x05A0
#define	W218X_GAMMA_VALUE2_GAMMA5									GENMASK(7, 0)
#define	W218X_GAMMA_VALUE2_GAMMA5_SHIFT								0
#define	W218X_GAMMA_VALUE2_GAMMA6									GENMASK(15, 8)
#define	W218X_GAMMA_VALUE2_GAMMA6_SHIFT								8
#define	W218X_GAMMA_VALUE2_GAMMA7									GENMASK(23, 16)
#define	W218X_GAMMA_VALUE2_GAMMA7_SHIFT								16
#define	W218X_GAMMA_VALUE2_GAMMA8									GENMASK(31, 24)
#define	W218X_GAMMA_VALUE2_GAMMA8_SHIFT								24

/* Red curve segment slopes, Marvin layout; OEM redGammaSlope; not probed */
#define	W218X_GAMMA_SLOPE											0x05A4
#define	W218X_GAMMA_SLOPE_SLOPE1									GENMASK(2, 0)
#define	W218X_GAMMA_SLOPE_SLOPE1_SHIFT								0
#define	W218X_GAMMA_SLOPE_SLOPE2									GENMASK(5, 3)
#define	W218X_GAMMA_SLOPE_SLOPE2_SHIFT								3
#define	W218X_GAMMA_SLOPE_SLOPE3									GENMASK(8, 6)
#define	W218X_GAMMA_SLOPE_SLOPE3_SHIFT								6
#define	W218X_GAMMA_SLOPE_SLOPE4									GENMASK(11, 9)
#define	W218X_GAMMA_SLOPE_SLOPE4_SHIFT								9
#define	W218X_GAMMA_SLOPE_SLOPE5									GENMASK(14, 12)
#define	W218X_GAMMA_SLOPE_SLOPE5_SHIFT								12
#define	W218X_GAMMA_SLOPE_SLOPE6									GENMASK(17, 15)
#define	W218X_GAMMA_SLOPE_SLOPE6_SHIFT								15
#define	W218X_GAMMA_SLOPE_SLOPE7									GENMASK(20, 18)
#define	W218X_GAMMA_SLOPE_SLOPE7_SHIFT								18
#define	W218X_GAMMA_SLOPE_SLOPE8									GENMASK(23, 21)
#define	W218X_GAMMA_SLOPE_SLOPE8_SHIFT								21

/* Green curve points 1-4, Marvin layout; OEM greenGammaValue1; not probed */
#define	W218X_GAMMA_VALUE1_GREEN									0x05A8
#define	W218X_GAMMA_VALUE1_GREEN_GAMMA1								GENMASK(7, 0)
#define	W218X_GAMMA_VALUE1_GREEN_GAMMA1_SHIFT						0
#define	W218X_GAMMA_VALUE1_GREEN_GAMMA2								GENMASK(15, 8)
#define	W218X_GAMMA_VALUE1_GREEN_GAMMA2_SHIFT						8
#define	W218X_GAMMA_VALUE1_GREEN_GAMMA3								GENMASK(23, 16)
#define	W218X_GAMMA_VALUE1_GREEN_GAMMA3_SHIFT						16
#define	W218X_GAMMA_VALUE1_GREEN_GAMMA4								GENMASK(31, 24)
#define	W218X_GAMMA_VALUE1_GREEN_GAMMA4_SHIFT						24

/* Green curve points 5-8, Marvin layout; OEM greenGammaValue2; not probed */
#define	W218X_GAMMA_VALUE2_GREEN									0x05AC
#define	W218X_GAMMA_VALUE2_GREEN_GAMMA5								GENMASK(7, 0)
#define	W218X_GAMMA_VALUE2_GREEN_GAMMA5_SHIFT						0
#define	W218X_GAMMA_VALUE2_GREEN_GAMMA6								GENMASK(15, 8)
#define	W218X_GAMMA_VALUE2_GREEN_GAMMA6_SHIFT						8
#define	W218X_GAMMA_VALUE2_GREEN_GAMMA7								GENMASK(23, 16)
#define	W218X_GAMMA_VALUE2_GREEN_GAMMA7_SHIFT						16
#define	W218X_GAMMA_VALUE2_GREEN_GAMMA8								GENMASK(31, 24)
#define	W218X_GAMMA_VALUE2_GREEN_GAMMA8_SHIFT						24

/* Green curve segment slopes, Marvin layout; OEM greenGammaSlope; not probed */
#define	W218X_GAMMA_SLOPE_GREEN										0x05B0
#define	W218X_GAMMA_SLOPE_GREEN_SLOPE1								GENMASK(2, 0)
#define	W218X_GAMMA_SLOPE_GREEN_SLOPE1_SHIFT						0
#define	W218X_GAMMA_SLOPE_GREEN_SLOPE2								GENMASK(5, 3)
#define	W218X_GAMMA_SLOPE_GREEN_SLOPE2_SHIFT						3
#define	W218X_GAMMA_SLOPE_GREEN_SLOPE3								GENMASK(8, 6)
#define	W218X_GAMMA_SLOPE_GREEN_SLOPE3_SHIFT						6
#define	W218X_GAMMA_SLOPE_GREEN_SLOPE4								GENMASK(11, 9)
#define	W218X_GAMMA_SLOPE_GREEN_SLOPE4_SHIFT						9
#define	W218X_GAMMA_SLOPE_GREEN_SLOPE5								GENMASK(14, 12)
#define	W218X_GAMMA_SLOPE_GREEN_SLOPE5_SHIFT						12
#define	W218X_GAMMA_SLOPE_GREEN_SLOPE6								GENMASK(17, 15)
#define	W218X_GAMMA_SLOPE_GREEN_SLOPE6_SHIFT						15
#define	W218X_GAMMA_SLOPE_GREEN_SLOPE7								GENMASK(20, 18)
#define	W218X_GAMMA_SLOPE_GREEN_SLOPE7_SHIFT						18
#define	W218X_GAMMA_SLOPE_GREEN_SLOPE8								GENMASK(23, 21)
#define	W218X_GAMMA_SLOPE_GREEN_SLOPE8_SHIFT						21

/* Blue curve points 1-4, Marvin layout; OEM blueGammaValue1; not probed */
#define	W218X_GAMMA_VALUE1_BLUE										0x05B4
#define	W218X_GAMMA_VALUE1_BLUE_GAMMA1								GENMASK(7, 0)
#define	W218X_GAMMA_VALUE1_BLUE_GAMMA1_SHIFT						0
#define	W218X_GAMMA_VALUE1_BLUE_GAMMA2								GENMASK(15, 8)
#define	W218X_GAMMA_VALUE1_BLUE_GAMMA2_SHIFT						8
#define	W218X_GAMMA_VALUE1_BLUE_GAMMA3								GENMASK(23, 16)
#define	W218X_GAMMA_VALUE1_BLUE_GAMMA3_SHIFT						16
#define	W218X_GAMMA_VALUE1_BLUE_GAMMA4								GENMASK(31, 24)
#define	W218X_GAMMA_VALUE1_BLUE_GAMMA4_SHIFT						24

/* Blue curve points 5-8, Marvin layout; OEM blueGammaValue2; not probed */
#define	W218X_GAMMA_VALUE2_BLUE										0x05B8
#define	W218X_GAMMA_VALUE2_BLUE_GAMMA5								GENMASK(7, 0)
#define	W218X_GAMMA_VALUE2_BLUE_GAMMA5_SHIFT						0
#define	W218X_GAMMA_VALUE2_BLUE_GAMMA6								GENMASK(15, 8)
#define	W218X_GAMMA_VALUE2_BLUE_GAMMA6_SHIFT						8
#define	W218X_GAMMA_VALUE2_BLUE_GAMMA7								GENMASK(23, 16)
#define	W218X_GAMMA_VALUE2_BLUE_GAMMA7_SHIFT						16
#define	W218X_GAMMA_VALUE2_BLUE_GAMMA8								GENMASK(31, 24)
#define	W218X_GAMMA_VALUE2_BLUE_GAMMA8_SHIFT						24

/* Blue curve segment slopes, Marvin layout; OEM blueGammaSlope; not probed */
#define	W218X_GAMMA_SLOPE_BLUE										0x05BC
#define	W218X_GAMMA_SLOPE_BLUE_SLOPE1								GENMASK(2, 0)
#define	W218X_GAMMA_SLOPE_BLUE_SLOPE1_SHIFT							0
#define	W218X_GAMMA_SLOPE_BLUE_SLOPE2								GENMASK(5, 3)
#define	W218X_GAMMA_SLOPE_BLUE_SLOPE2_SHIFT							3
#define	W218X_GAMMA_SLOPE_BLUE_SLOPE3								GENMASK(8, 6)
#define	W218X_GAMMA_SLOPE_BLUE_SLOPE3_SHIFT							6
#define	W218X_GAMMA_SLOPE_BLUE_SLOPE4								GENMASK(11, 9)
#define	W218X_GAMMA_SLOPE_BLUE_SLOPE4_SHIFT							9
#define	W218X_GAMMA_SLOPE_BLUE_SLOPE5								GENMASK(14, 12)
#define	W218X_GAMMA_SLOPE_BLUE_SLOPE5_SHIFT							12
#define	W218X_GAMMA_SLOPE_BLUE_SLOPE6								GENMASK(17, 15)
#define	W218X_GAMMA_SLOPE_BLUE_SLOPE6_SHIFT							15
#define	W218X_GAMMA_SLOPE_BLUE_SLOPE7								GENMASK(20, 18)
#define	W218X_GAMMA_SLOPE_BLUE_SLOPE7_SHIFT							18
#define	W218X_GAMMA_SLOPE_BLUE_SLOPE8								GENMASK(23, 21)
#define	W218X_GAMMA_SLOPE_BLUE_SLOPE8_SHIFT							21

/* Display clock control (shadow in the driver context) */
#define	W218X_DISP_CLK_CNTL											0x05C0
#define	W218X_DISP_CLK_CNTL_CLK_EN									GENMASK(1, 0)			 // Display clocks on, set and cleared together (ati_set_display_clock_gate)
#define	W218X_DISP_CLK_CNTL_CLK_EN_SHIFT							0
#define	W218X_DISP_CLK_CNTL_UNK2									BIT(2)					 // Set with the display engine; also toggled by the OEM hook 0xC006. While it is gated, GEN_STATUS and the CRTC events stand still but the scan goes on (ati-display)
#define	W218X_DISP_CLK_CNTL_UNK3									BIT(3)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DISP_CLK_CNTL_PCLK_RUNNING							BIT(4)					 // State of CLK_EN bit 0, which stops the scan; every state bit reads 1 unless SCLK_FORCE_MUX is GATED (ati-display)
#define	W218X_DISP_CLK_CNTL_UNK5									BIT(5)					 // State of CLK_EN bit 1
#define	W218X_DISP_CLK_CNTL_SCLK_RUNNING							BIT(6)					 // State of UNK16 bit 0; S75 V30.x polls it after clearing UNK2
#define	W218X_DISP_CLK_CNTL_UNK7									BIT(7)					 // State of UNK16 bit 1
#define	W218X_DISP_CLK_CNTL_UNK8									GENMASK(9, 8)			 // Writable, reset 0x0
#define	W218X_DISP_CLK_CNTL_UNK8_SHIFT								8
#define	W218X_DISP_CLK_CNTL_LOW_POWER_ON							BIT(10)					 // Marvin GRAPHIC_CTRL bit 5 from the OEM display mode
#define	W218X_DISP_CLK_CNTL_UNK11									BIT(11)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DISP_CLK_CNTL_REQ_FREQ								GENMASK(15, 12)			 // Marvin GRAPHIC_CTRL bits 9:6 from the OEM display mode
#define	W218X_DISP_CLK_CNTL_REQ_FREQ_SHIFT							12
#define	W218X_DISP_CLK_CNTL_UNK16									GENMASK(18, 16)			 // Clock enables with the state in SCLK_RUNNING, UNK7 and UNK20
#define	W218X_DISP_CLK_CNTL_UNK16_SHIFT								16
#define	W218X_DISP_CLK_CNTL_UNK19									BIT(19)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DISP_CLK_CNTL_UNK20									BIT(20)					 // State of UNK16 bit 2; also 1 while CLI_CNTL.EN_CLI is set
#define	W218X_DISP_CLK_CNTL_UNK21									BIT(21)					 // State of UNK2
#define	W218X_DISP_CLK_CNTL_UNK22									GENMASK(31, 22)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DISP_CLK_CNTL_UNK22_SHIFT								22

/* Written once with 0x000C0000 by ati_configure_display_interfaces; Marvin has PWM_CNTL here, the W218x PWM is at 0x770 */
#define	W218X_MMREG_5C4												0x05C4
#define	W218X_MMREG_5C4_UNK0										GENMASK(31, 0)			 // Reset 0x07E3FFFF
#define	W218X_MMREG_5C4_UNK0_SHIFT									0

/* Not referenced by host firmware; reset 0x07E3FFFF, the same as MMREG_5C4 */
#define	W218X_MMREG_5C8												0x05C8
#define	W218X_MMREG_5C8_UNK0										GENMASK(17, 0)			 // Read only, reads 0x3FFFF
#define	W218X_MMREG_5C8_UNK0_SHIFT									0
#define	W218X_MMREG_5C8_UNK18										GENMASK(20, 18)			 // Writable, reset 0
#define	W218X_MMREG_5C8_UNK18_SHIFT									18
#define	W218X_MMREG_5C8_UNK21										GENMASK(26, 21)			 // Read only, reads 0x3F
#define	W218X_MMREG_5C8_UNK21_SHIFT									21
#define	W218X_MMREG_5C8_UNK27										GENMASK(31, 27)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MMREG_5C8_UNK27_SHIFT									27

/* Display debug control */
#define	W218X_DISP_DEBUG											0x0604
#define	W218X_DISP_DEBUG_EN_CUR1_START_FIRST_LINE					BIT(0)					 // Marvin map; writable on the W2182
#define	W218X_DISP_DEBUG_EN_CUR2_START_FIRST_LINE					BIT(1)					 // Marvin map; writable on the W2182
#define	W218X_DISP_DEBUG_EN_GFX_START_FIRST_LINE					BIT(2)					 // Marvin map; writable on the W2182
#define	W218X_DISP_DEBUG_EN_VID_START_FIRST_LINE					BIT(3)					 // Marvin map; writable on the W2182
#define	W218X_DISP_DEBUG_EN_OVERLAY_COL_DEPTHS						BIT(4)					 // Marvin map; writable on the W2182
#define	W218X_DISP_DEBUG_OVERLAY_COL_DEPTHS							GENMASK(7, 5)			 // Marvin map; partly writable on the W2182
#define	W218X_DISP_DEBUG_OVERLAY_COL_DEPTHS_SHIFT					5
#define	W218X_DISP_DEBUG_EN_OVERLAY_COL_DEPTHS_565					BIT(8)					 // Marvin map; writable on the W2182
#define	W218X_DISP_DEBUG_EN_MODE_332								BIT(9)					 // Marvin map; writable on the W2182
#define	W218X_DISP_DEBUG_DISP_RESV0									GENMASK(14, 10)			 // Marvin map; partly writable on the W2182
#define	W218X_DISP_DEBUG_DISP_RESV0_SHIFT							10
#define	W218X_DISP_DEBUG_R_SEL										BIT(15)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_DISP_DEBUG_G_SEL										BIT(16)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_DISP_DEBUG_B_SEL										BIT(17)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_DISP_DEBUG_SWAP_R_B									BIT(18)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_DISP_DEBUG_DISP_RESV									GENMASK(31, 19)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_DISP_DEBUG_DISP_RESV_SHIFT							19

/* Overlay 1 control (AHI ASIC_REG_OV1_VIDEO_CNTL) */
#define	W218X_OV1_VIDEO_CNTL										0x0610
#define	W218X_OV1_VIDEO_CNTL_ENABLE									GENMASK(1, 0)			 // Overlay on, both bits
#define	W218X_OV1_VIDEO_CNTL_ENABLE_SHIFT							0
#define	W218X_OV1_VIDEO_CNTL_GRAPHIC_KEY_EN							BIT(2)					 // Compare the graphics with OV1_GRAPHIC_KEY
#define	W218X_OV1_VIDEO_CNTL_VIDEO_KEY_EN							BIT(3)					 // Compare the video with OV1_VIDEO_KEY
#define	W218X_OV1_VIDEO_CNTL_FORMAT									GENMASK(9, 4)			 // 1 4bpp, 2 8bpp, 4 ARGB4444, 5 ARGB1555, 6 RGB565, 0x20 YUV422, 0x21 YUV420, 0x28 YUYV, 0x2A YVYU, 0x2C UYVY, 0x2E VYUY, 0x31 NV12
#define	W218X_OV1_VIDEO_CNTL_FORMAT_SHIFT							4
#define	W218X_OV1_VIDEO_CNTL_UNK10									GENMASK(11, 10)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_VIDEO_CNTL_UNK10_SHIFT							10
#define	W218X_OV1_VIDEO_CNTL_LINE_WORDS								GENMASK(21, 12)			 // Line length in 32-bit words
#define	W218X_OV1_VIDEO_CNTL_LINE_WORDS_SHIFT						12
#define	W218X_OV1_VIDEO_CNTL_UNK22									GENMASK(23, 22)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_VIDEO_CNTL_UNK22_SHIFT							22
#define	W218X_OV1_VIDEO_CNTL_UNK24									GENMASK(25, 24)			 // Writable, reset 0x0
#define	W218X_OV1_VIDEO_CNTL_UNK24_SHIFT							24
#define	W218X_OV1_VIDEO_CNTL_UNK26									GENMASK(28, 26)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_VIDEO_CNTL_UNK26_SHIFT							26
#define	W218X_OV1_VIDEO_CNTL_UNK29									GENMASK(31, 29)			 // Writable, reset 0x0
#define	W218X_OV1_VIDEO_CNTL_UNK29_SHIFT							29

/* Overlay 1 horizontal window (ati_overlay_set_window_scale) */
#define	W218X_OV1_H_WINDOW											0x0614
#define	W218X_OV1_H_WINDOW_START									GENMASK(10, 0)			 // First pixel, counted from the graphic start
#define	W218X_OV1_H_WINDOW_START_SHIFT								0
#define	W218X_OV1_H_WINDOW_UNK11									GENMASK(15, 11)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_H_WINDOW_UNK11_SHIFT								11
#define	W218X_OV1_H_WINDOW_END										GENMASK(26, 16)			 // Pixel after the last one
#define	W218X_OV1_H_WINDOW_END_SHIFT								16
#define	W218X_OV1_H_WINDOW_UNK27									GENMASK(31, 27)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_H_WINDOW_UNK27_SHIFT								27

/* Overlay 1 vertical window (ati_overlay_set_window_scale) */
#define	W218X_OV1_V_WINDOW											0x0618
#define	W218X_OV1_V_WINDOW_START									GENMASK(9, 0)			 // First line, counted from the graphic start
#define	W218X_OV1_V_WINDOW_START_SHIFT								0
#define	W218X_OV1_V_WINDOW_UNK10									GENMASK(15, 10)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_V_WINDOW_UNK10_SHIFT								10
#define	W218X_OV1_V_WINDOW_END										GENMASK(25, 16)			 // Line after the last one
#define	W218X_OV1_V_WINDOW_END_SHIFT								16
#define	W218X_OV1_V_WINDOW_UNK26									GENMASK(31, 26)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_V_WINDOW_UNK26_SHIFT								26

/* Overlay 1 Y or packed plane pitch */
#define	W218X_OV1_Y_PITCH											0x061C
#define	W218X_OV1_Y_PITCH_UNK0										GENMASK(1, 0)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_Y_PITCH_UNK0_SHIFT								0
#define	W218X_OV1_Y_PITCH_PITCH										GENMASK(11, 2)			 // Pitch, bits 11:2
#define	W218X_OV1_Y_PITCH_PITCH_SHIFT								2
#define	W218X_OV1_Y_PITCH_UNK12										GENMASK(31, 12)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_Y_PITCH_UNK12_SHIFT								12

/* Overlay 1 U plane pitch */
#define	W218X_OV1_U_PITCH											0x0620
#define	W218X_OV1_U_PITCH_UNK0										GENMASK(1, 0)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_U_PITCH_UNK0_SHIFT								0
#define	W218X_OV1_U_PITCH_PITCH										GENMASK(11, 2)			 // Pitch, bits 11:2
#define	W218X_OV1_U_PITCH_PITCH_SHIFT								2
#define	W218X_OV1_U_PITCH_UNK12										GENMASK(31, 12)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_U_PITCH_UNK12_SHIFT								12

/* Overlay 1 V plane pitch */
#define	W218X_OV1_V_PITCH											0x0624
#define	W218X_OV1_V_PITCH_UNK0										GENMASK(1, 0)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_V_PITCH_UNK0_SHIFT								0
#define	W218X_OV1_V_PITCH_PITCH										GENMASK(11, 2)			 // Pitch, bits 11:2
#define	W218X_OV1_V_PITCH_PITCH_SHIFT								2
#define	W218X_OV1_V_PITCH_UNK12										GENMASK(31, 12)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_V_PITCH_UNK12_SHIFT								12

/* Overlay 1 buffer 0 Y plane address */
#define	W218X_OV1_BUF0_Y_PNTR										0x0628
#define	W218X_OV1_BUF0_Y_PNTR_UNK0									GENMASK(1, 0)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_BUF0_Y_PNTR_UNK0_SHIFT							0
#define	W218X_OV1_BUF0_Y_PNTR_PNTR									GENMASK(23, 2)			 // Chip address, bits 23:2
#define	W218X_OV1_BUF0_Y_PNTR_PNTR_SHIFT							2
#define	W218X_OV1_BUF0_Y_PNTR_UNK24									GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_BUF0_Y_PNTR_UNK24_SHIFT							24

/* Overlay 1 buffer 0 U plane address */
#define	W218X_OV1_BUF0_U_PNTR										0x062C
#define	W218X_OV1_BUF0_U_PNTR_UNK0									GENMASK(1, 0)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_BUF0_U_PNTR_UNK0_SHIFT							0
#define	W218X_OV1_BUF0_U_PNTR_PNTR									GENMASK(23, 2)			 // Chip address, bits 23:2
#define	W218X_OV1_BUF0_U_PNTR_PNTR_SHIFT							2
#define	W218X_OV1_BUF0_U_PNTR_UNK24									GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_BUF0_U_PNTR_UNK24_SHIFT							24

/* Overlay 1 buffer 0 V plane address */
#define	W218X_OV1_BUF0_V_PNTR										0x0630
#define	W218X_OV1_BUF0_V_PNTR_UNK0									GENMASK(1, 0)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_BUF0_V_PNTR_UNK0_SHIFT							0
#define	W218X_OV1_BUF0_V_PNTR_PNTR									GENMASK(23, 2)			 // Chip address, bits 23:2
#define	W218X_OV1_BUF0_V_PNTR_PNTR_SHIFT							2
#define	W218X_OV1_BUF0_V_PNTR_UNK24									GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_BUF0_V_PNTR_UNK24_SHIFT							24

/* Overlay 1 buffer 1 Y plane address */
#define	W218X_OV1_BUF1_Y_PNTR										0x0634
#define	W218X_OV1_BUF1_Y_PNTR_UNK0									GENMASK(1, 0)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_BUF1_Y_PNTR_UNK0_SHIFT							0
#define	W218X_OV1_BUF1_Y_PNTR_PNTR									GENMASK(23, 2)			 // Chip address, bits 23:2
#define	W218X_OV1_BUF1_Y_PNTR_PNTR_SHIFT							2
#define	W218X_OV1_BUF1_Y_PNTR_UNK24									GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_BUF1_Y_PNTR_UNK24_SHIFT							24

/* Overlay 1 buffer 1 U plane address */
#define	W218X_OV1_BUF1_U_PNTR										0x0638
#define	W218X_OV1_BUF1_U_PNTR_UNK0									GENMASK(1, 0)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_BUF1_U_PNTR_UNK0_SHIFT							0
#define	W218X_OV1_BUF1_U_PNTR_PNTR									GENMASK(23, 2)			 // Chip address, bits 23:2
#define	W218X_OV1_BUF1_U_PNTR_PNTR_SHIFT							2
#define	W218X_OV1_BUF1_U_PNTR_UNK24									GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_BUF1_U_PNTR_UNK24_SHIFT							24

/* Overlay 1 buffer 1 V plane address */
#define	W218X_OV1_BUF1_V_PNTR										0x063C
#define	W218X_OV1_BUF1_V_PNTR_UNK0									GENMASK(1, 0)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_BUF1_V_PNTR_UNK0_SHIFT							0
#define	W218X_OV1_BUF1_V_PNTR_PNTR									GENMASK(23, 2)			 // Chip address, bits 23:2
#define	W218X_OV1_BUF1_V_PNTR_PNTR_SHIFT							2
#define	W218X_OV1_BUF1_V_PNTR_UNK24									GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_BUF1_V_PNTR_UNK24_SHIFT							24

/* Overlay 1 buffer 2 Y plane address */
#define	W218X_OV1_BUF2_Y_PNTR										0x0640
#define	W218X_OV1_BUF2_Y_PNTR_UNK0									GENMASK(1, 0)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_BUF2_Y_PNTR_UNK0_SHIFT							0
#define	W218X_OV1_BUF2_Y_PNTR_PNTR									GENMASK(23, 2)			 // Chip address, bits 23:2
#define	W218X_OV1_BUF2_Y_PNTR_PNTR_SHIFT							2
#define	W218X_OV1_BUF2_Y_PNTR_UNK24									GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_BUF2_Y_PNTR_UNK24_SHIFT							24

/* Overlay 1 buffer 2 U plane address */
#define	W218X_OV1_BUF2_U_PNTR										0x0644
#define	W218X_OV1_BUF2_U_PNTR_UNK0									GENMASK(1, 0)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_BUF2_U_PNTR_UNK0_SHIFT							0
#define	W218X_OV1_BUF2_U_PNTR_PNTR									GENMASK(23, 2)			 // Chip address, bits 23:2
#define	W218X_OV1_BUF2_U_PNTR_PNTR_SHIFT							2
#define	W218X_OV1_BUF2_U_PNTR_UNK24									GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_BUF2_U_PNTR_UNK24_SHIFT							24

/* Overlay 1 buffer 2 V plane address */
#define	W218X_OV1_BUF2_V_PNTR										0x0648
#define	W218X_OV1_BUF2_V_PNTR_UNK0									GENMASK(1, 0)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_BUF2_V_PNTR_UNK0_SHIFT							0
#define	W218X_OV1_BUF2_V_PNTR_PNTR									GENMASK(23, 2)			 // Chip address, bits 23:2
#define	W218X_OV1_BUF2_V_PNTR_PNTR_SHIFT							2
#define	W218X_OV1_BUF2_V_PNTR_UNK24									GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_BUF2_V_PNTR_UNK24_SHIFT							24

/* Overlay 1 buffer without OV1_BUF_SOURCE.HARDWARE_SELECT */
#define	W218X_OV1_BUF_SELECT										0x064C
#define	W218X_OV1_BUF_SELECT_BUF									GENMASK(1, 0)			 // Buffer number
#define	W218X_OV1_BUF_SELECT_BUF_SHIFT								0
#define	W218X_OV1_BUF_SELECT_UNK2									GENMASK(31, 2)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_BUF_SELECT_UNK2_SHIFT								2

/* Overlay 1 register double buffering */
#define	W218X_OV1_DB_BUF_CNTL										0x0650
#define	W218X_OV1_DB_BUF_CNTL_EN_DB_BUF								BIT(0)					 // Latch the overlay registers at the next frame; without it a request stays pending (ati-display)
#define	W218X_OV1_DB_BUF_CNTL_UPDATE_DB_BUF_DONE					BIT(1)					 // Latched overlay registers wait for the next frame
#define	W218X_OV1_DB_BUF_CNTL_UNK2									GENMASK(3, 2)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_DB_BUF_CNTL_UNK2_SHIFT							2
#define	W218X_OV1_DB_BUF_CNTL_DB_BUF_CNTL							GENMASK(13, 4)			 // Register groups to latch (GRAPHIC_DB_BUF_CNTL layout)
#define	W218X_OV1_DB_BUF_CNTL_DB_BUF_CNTL_SHIFT						4
#define	W218X_OV1_DB_BUF_CNTL_DB_BUF_CNTL_UPDATE					0x1FF0
#define	W218X_OV1_DB_BUF_CNTL_UNK14									GENMASK(31, 14)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_DB_BUF_CNTL_UNK14_SHIFT							14

/* Overlay 1 buffer selection (ati_overlay_configure) */
#define	W218X_OV1_BUF_SOURCE										0x0654
#define	W218X_OV1_BUF_SOURCE_HARDWARE_SELECT						BIT(0)					 // Show the buffer that the RTDMA channel of SOURCE filled last
#define	W218X_OV1_BUF_SOURCE_UNK1									BIT(1)					 // Writable, reset 0
#define	W218X_OV1_BUF_SOURCE_UNK2									GENMASK(3, 2)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_BUF_SOURCE_UNK2_SHIFT								2
#define	W218X_OV1_BUF_SOURCE_SOURCE									GENMASK(7, 4)			 // Channel that fills the buffers; the names follow the firmware, which selects 0 or 1
#define	W218X_OV1_BUF_SOURCE_SOURCE_SHIFT							4
#define	W218X_OV1_BUF_SOURCE_SOURCE_VIP								0x0
#define	W218X_OV1_BUF_SOURCE_SOURCE_VP_WR							0x10
#define	W218X_OV1_BUF_SOURCE_UNK8									GENMASK(31, 8)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_BUF_SOURCE_UNK8_SHIFT								8

/* Overlay 1 rotation and mirroring (ati_overlay_configure) */
#define	W218X_OV1_ROTATE											0x0658
#define	W218X_OV1_ROTATE_ROTATION									GENMASK(1, 0)			 // Firmware rotation 1, 2, 3 written as 1, 3, 2
#define	W218X_OV1_ROTATE_ROTATION_SHIFT								0
#define	W218X_OV1_ROTATE_FLIP										GENMASK(3, 2)			 // Firmware flip 1, 2, 3 written as 2, 1, 3
#define	W218X_OV1_ROTATE_FLIP_SHIFT									2
#define	W218X_OV1_ROTATE_UNK4										BIT(4)					 // Set for the rotations 1 and 2 of a wide window
#define	W218X_OV1_ROTATE_UNK5										GENMASK(31, 5)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_ROTATE_UNK5_SHIFT									5

/* Overlay 1 scaler control */
#define	W218X_OV1_SCALE_CNTL										0x065C
#define	W218X_OV1_SCALE_CNTL_SCALE_EN								BIT(0)					 // Step through the source by OV1_H_STEP and OV1_V_STEP
#define	W218X_OV1_SCALE_CNTL_UNK1									GENMASK(3, 1)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_SCALE_CNTL_UNK1_SHIFT								1
#define	W218X_OV1_SCALE_CNTL_FILTER_HORZ							BIT(4)					 // AHIFLAG_FILTER_HORZ
#define	W218X_OV1_SCALE_CNTL_UNK5									BIT(5)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_SCALE_CNTL_FILTER_VERT							BIT(6)					 // AHIFLAG_FILTER_VERT; the firmware also sets it for a wide window
#define	W218X_OV1_SCALE_CNTL_UNK7									BIT(7)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_SCALE_CNTL_ROTATE_PERF_MODE						BIT(8)					 // AHIFLAG_ROTATE_PERF_MODE: less bandwidth for 90 and 270 degrees with downscaling
#define	W218X_OV1_SCALE_CNTL_UNK9									GENMASK(31, 9)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_SCALE_CNTL_UNK9_SHIFT								9

/* Overlay 1 horizontal source step per output pixel */
#define	W218X_OV1_H_STEP											0x0660
#define	W218X_OV1_H_STEP_STEP										GENMASK(14, 0)			 // Step in 1/4096 of a source pixel
#define	W218X_OV1_H_STEP_STEP_SHIFT									0
#define	W218X_OV1_H_STEP_UNK15										GENMASK(31, 15)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_H_STEP_UNK15_SHIFT								15

/* Overlay 1 vertical source step per output pixel */
#define	W218X_OV1_V_STEP											0x0664
#define	W218X_OV1_V_STEP_STEP										GENMASK(14, 0)			 // Step in 1/4096 of a source pixel
#define	W218X_OV1_V_STEP_STEP_SHIFT									0
#define	W218X_OV1_V_STEP_UNK15										GENMASK(31, 15)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_V_STEP_UNK15_SHIFT								15

/* Overlay 1 source width in pixels */
#define	W218X_OV1_SRC_WIDTH											0x0668
#define	W218X_OV1_SRC_WIDTH_SIZE									GENMASK(11, 0)			 // Size
#define	W218X_OV1_SRC_WIDTH_SIZE_SHIFT								0
#define	W218X_OV1_SRC_WIDTH_UNK12									GENMASK(31, 12)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_SRC_WIDTH_UNK12_SHIFT								12

/* Overlay 1 source height in lines */
#define	W218X_OV1_SRC_HEIGHT										0x066C
#define	W218X_OV1_SRC_HEIGHT_SIZE									GENMASK(11, 0)			 // Size
#define	W218X_OV1_SRC_HEIGHT_SIZE_SHIFT								0
#define	W218X_OV1_SRC_HEIGHT_UNK12									GENMASK(31, 12)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_OV1_SRC_HEIGHT_UNK12_SHIFT							12

/* Not referenced by host firmware */
#define	W218X_MMREG_670												0x0670
#define	W218X_MMREG_670_UNK0										GENMASK(9, 0)			 // Writable, reset 0x0
#define	W218X_MMREG_670_UNK0_SHIFT									0
#define	W218X_MMREG_670_UNK10										GENMASK(31, 10)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MMREG_670_UNK10_SHIFT									10

/* Graphics colour key: with GRAPHIC_KEY_EN overlay 1 shows where the graphics pixel matches */
#define	W218X_OV1_GRAPHIC_KEY										0x0674
#define	W218X_OV1_GRAPHIC_KEY_VALUE									GENMASK(15, 0)			 // RGB565 pixel
#define	W218X_OV1_GRAPHIC_KEY_VALUE_SHIFT							0
#define	W218X_OV1_GRAPHIC_KEY_MASK									GENMASK(31, 16)			 // Compared pixel bits
#define	W218X_OV1_GRAPHIC_KEY_MASK_SHIFT							16

/* Video colour key, enabled by VIDEO_KEY_EN */
#define	W218X_OV1_VIDEO_KEY											0x0678
#define	W218X_OV1_VIDEO_KEY_VALUE									GENMASK(15, 0)			 // Pixel value
#define	W218X_OV1_VIDEO_KEY_VALUE_SHIFT								0
#define	W218X_OV1_VIDEO_KEY_MASK									GENMASK(31, 16)			 // Compared pixel bits
#define	W218X_OV1_VIDEO_KEY_MASK_SHIFT								16

/* Not referenced by host firmware */
#define	W218X_MMREG_67C												0x067C
#define	W218X_MMREG_67C_UNK0										BIT(0)					 // Writable, reset 0
#define	W218X_MMREG_67C_UNK1										GENMASK(31, 1)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MMREG_67C_UNK1_SHIFT									1

/* CLI command and data bytes */
#define	W218X_CLI_OFFSET											0x0758
#define	W218X_CLI_OFFSET_CLI_OFFSET									GENMASK(23, 0)			 // Chip address of the bytes
#define	W218X_CLI_OFFSET_CLI_OFFSET_SHIFT							0
#define	W218X_CLI_OFFSET_UNK24										BIT(24)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CLI_OFFSET_TRIGGER_CLI								BIT(25)					 // Start the transfer; reads 0
#define	W218X_CLI_OFFSET_UNK26										GENMASK(31, 26)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CLI_OFFSET_UNK26_SHIFT								26

/* CLI command byte count */
#define	W218X_CLI_COMMAND_LENGTH									0x075C
#define	W218X_CLI_COMMAND_LENGTH_COMMAND_LENGTH						GENMASK(17, 0)			 // Command byte count; 18 bits on the W218x (property 0x40003)
#define	W218X_CLI_COMMAND_LENGTH_COMMAND_LENGTH_SHIFT				0
#define	W218X_CLI_COMMAND_LENGTH_UNK18								GENMASK(21, 18)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CLI_COMMAND_LENGTH_UNK18_SHIFT						18
#define	W218X_CLI_COMMAND_LENGTH_UNK22								BIT(22)					 // Reads 0; a command count of 1 completes with it set; no effect on the byte time (ati-cli)
#define	W218X_CLI_COMMAND_LENGTH_UNK23								GENMASK(28, 23)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CLI_COMMAND_LENGTH_UNK23_SHIFT						23
#define	W218X_CLI_COMMAND_LENGTH_UNK29								BIT(29)					 // Reads 0; a command count of 1 completes with it set (ati-cli)
#define	W218X_CLI_COMMAND_LENGTH_UNK30								BIT(30)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CLI_COMMAND_LENGTH_UNK31								BIT(31)					 // Reads 0; a command count of 1 completes with it set (ati-cli)

/* CLI data byte count */
#define	W218X_CLI_DATA_LENGTH										0x0760
#define	W218X_CLI_DATA_LENGTH_DATA_LENGTH							GENMASK(17, 0)			 // Data byte count; 18 bits on the W218x (property 0x40002)
#define	W218X_CLI_DATA_LENGTH_DATA_LENGTH_SHIFT						0
#define	W218X_CLI_DATA_LENGTH_UNK18									GENMASK(21, 18)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CLI_DATA_LENGTH_UNK18_SHIFT							18
#define	W218X_CLI_DATA_LENGTH_UNK22									BIT(22)					 // Reads 0; no effect on the byte time; an odd count still never completes (ati-cli)
#define	W218X_CLI_DATA_LENGTH_UNK23									GENMASK(31, 23)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CLI_DATA_LENGTH_UNK23_SHIFT							23

/* CLI control */
#define	W218X_CLI_CNTL												0x0764
#define	W218X_CLI_CNTL_EN_CLI										BIT(0)					 // Enable the CLI and the PWM clock
#define	W218X_CLI_CNTL_CLI_DEBUG									BIT(1)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_CLI_CNTL_RESET_CLI									BIT(2)					 // 0 holds the CLI in reset; transfers do not complete
#define	W218X_CLI_CNTL_CSB_CNTL										BIT(3)					 // Marvin map; writable on the W2182
#define	W218X_CLI_CNTL_CCLK_POL										BIT(4)					 // Marvin map; writable on the W2182
#define	W218X_CLI_CNTL_CCLK_CLK_OPT									GENMASK(6, 5)			 // Marvin map; writable on the W2182
#define	W218X_CLI_CNTL_CCLK_CLK_OPT_SHIFT							5
#define	W218X_CLI_CNTL_RESET_PRIORITY								BIT(7)					 // Marvin map; writable on the W2182
#define	W218X_CLI_CNTL_UNK8											BIT(8)					 // Writable, reset 0
#define	W218X_CLI_CNTL_UNK9											GENMASK(31, 9)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CLI_CNTL_UNK9_SHIFT									9

/* CLI clock pad control; property 0x40009 (ASIC_PROP_CLI_IO_CNTRL1) writes it raw; Marvin offset + 0x1AC */
#define	W218X_CLI_IO_CNTL1											0x0768
#define	W218X_CLI_IO_CNTL1_CCLK_OE									BIT(0)					 // Marvin map; writable on the W2182
#define	W218X_CLI_IO_CNTL1_CCLK_PD									BIT(1)					 // Marvin map; writable on the W2182
#define	W218X_CLI_IO_CNTL1_CCLK_SRP									BIT(2)					 // Marvin map; writable on the W2182
#define	W218X_CLI_IO_CNTL1_CCLK_SRN									BIT(3)					 // Marvin map; writable on the W2182
#define	W218X_CLI_IO_CNTL1_CCLK_SP									GENMASK(7, 4)			 // Marvin map; writable on the W2182
#define	W218X_CLI_IO_CNTL1_CCLK_SP_SHIFT							4
#define	W218X_CLI_IO_CNTL1_CCLK_SN									GENMASK(11, 8)			 // Marvin map; writable on the W2182
#define	W218X_CLI_IO_CNTL1_CCLK_SN_SHIFT							8
#define	W218X_CLI_IO_CNTL1_UNK12									GENMASK(31, 12)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CLI_IO_CNTL1_UNK12_SHIFT								12

/* CLI pad control; ati_cli_acquire and property 0x4000A set the five output enables (| 0x155) */
#define	W218X_CLI_IO_CNTL2											0x076C
#define	W218X_CLI_IO_CNTL2_CMD_OE									BIT(0)					 // Marvin map; writable on the W2182
#define	W218X_CLI_IO_CNTL2_CMD_PD									BIT(1)					 // Marvin map; writable on the W2182
#define	W218X_CLI_IO_CNTL2_DOUT_OE									BIT(2)					 // Marvin map; writable on the W2182
#define	W218X_CLI_IO_CNTL2_DOUT_PD									BIT(3)					 // Marvin map; writable on the W2182
#define	W218X_CLI_IO_CNTL2_CSB_OE									BIT(4)					 // Marvin map; writable on the W2182
#define	W218X_CLI_IO_CNTL2_CSB_PD									BIT(5)					 // Marvin map; writable on the W2182
#define	W218X_CLI_IO_CNTL2_CSB2_OE									BIT(6)					 // Marvin map; writable on the W2182
#define	W218X_CLI_IO_CNTL2_CSB2_PD									BIT(7)					 // Marvin map; writable on the W2182
#define	W218X_CLI_IO_CNTL2_RST_OE									BIT(8)					 // Marvin map; writable on the W2182
#define	W218X_CLI_IO_CNTL2_RST_PD									BIT(9)					 // Marvin map; writable on the W2182
#define	W218X_CLI_IO_CNTL2_GEN_CLI_SRP								BIT(10)					 // Marvin map; writable on the W2182
#define	W218X_CLI_IO_CNTL2_GEN_CLI_SRN								BIT(11)					 // Marvin map; writable on the W2182
#define	W218X_CLI_IO_CNTL2_GEN_CLI_SP								GENMASK(15, 12)			 // Marvin map; writable on the W2182
#define	W218X_CLI_IO_CNTL2_GEN_CLI_SP_SHIFT							12
#define	W218X_CLI_IO_CNTL2_GEN_CLI_SN								GENMASK(19, 16)			 // Marvin map; writable on the W2182
#define	W218X_CLI_IO_CNTL2_GEN_CLI_SN_SHIFT							16
#define	W218X_CLI_IO_CNTL2_UNK20									GENMASK(31, 20)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CLI_IO_CNTL2_UNK20_SHIFT								20

/* PWM modulator 1 */
#define	W218X_PWM_CNTL												0x0770
#define	W218X_PWM_CNTL_PWM_REF_DIV									GENMASK(15, 0)			 // Period in reference clocks / 16
#define	W218X_PWM_CNTL_PWM_REF_DIV_SHIFT							0
#define	W218X_PWM_CNTL_PWM_DUTY_CNTL								GENMASK(23, 16)			 // High time in sixteenths of the period; bits 23:20 are ignored
#define	W218X_PWM_CNTL_PWM_DUTY_CNTL_SHIFT							16
#define	W218X_PWM_CNTL_EN_PWM										BIT(24)					 // Enable the modulator
#define	W218X_PWM_CNTL_UNK25										GENMASK(31, 25)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_PWM_CNTL_UNK25_SHIFT									25

/* Not referenced by host firmware; at Marvin CLI_CRC + 0x1AC, but its reset value 0x1FFFF does not fit that layout */
#define	W218X_MMREG_774												0x0774
#define	W218X_MMREG_774_UNK0										GENMASK(16, 0)			 // Read only, reads 0x1FFFF
#define	W218X_MMREG_774_UNK0_SHIFT									0
#define	W218X_MMREG_774_UNK17										BIT(17)					 // Writable, reset 0
#define	W218X_MMREG_774_UNK18										GENMASK(31, 18)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MMREG_774_UNK18_SHIFT									18

/* CLI port configuration; fields set by the firmware ASIC_PROP_CLI_* properties (AHI asiccommon.h) */
#define	W218X_CLI_PORT_CNTL											0x0778
#define	W218X_CLI_PORT_CNTL_LCD_TYPE								GENMASK(1, 0)			 // ASIC_PROP_CLI_LCD_TYPE: panel type 1-4 as 0-3
#define	W218X_CLI_PORT_CNTL_LCD_TYPE_SHIFT							0
#define	W218X_CLI_PORT_CNTL_LCD_BUS_WIDTH							GENMASK(3, 2)			 // ASIC_PROP_CLI_LCD_BUS_WIDTH: argument 1 sets 2, argument 2 sets 3; also sets the CLI pad mux; selects the byte time
#define	W218X_CLI_PORT_CNTL_LCD_BUS_WIDTH_SHIFT						2
#define	W218X_CLI_PORT_CNTL_UNK4									BIT(4)					 // Set only for the RGB format pair (5, 3) by property RGB_FORMAT
#define	W218X_CLI_PORT_CNTL_UNK5									BIT(5)					 // Cleared by property RGB_FORMAT
#define	W218X_CLI_PORT_CNTL_SWAP_WE_WITH_CSB						BIT(6)					 // OEM tftCliSwapWeWithCsb
#define	W218X_CLI_PORT_CNTL_UNK7									BIT(7)					 // Writable, reset 0
#define	W218X_CLI_PORT_CNTL_UNK8									BIT(8)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CLI_PORT_CNTL_REDBLUE_SWAP							BIT(9)					 // ASIC_PROP_CLI_REDBLUE_SWAP
#define	W218X_CLI_PORT_CNTL_COLOR_MSB_LSB_FLIP						BIT(10)					 // ASIC_PROP_CLI_COLOR_MSB_LSB_FLIP
#define	W218X_CLI_PORT_CNTL_RGB_FORMAT								GENMASK(13, 11)			 // ASIC_PROP_CLI_RGB_FORMAT: format 0 as 7, 2 as 3, 3 as 0, 5 as 1
#define	W218X_CLI_PORT_CNTL_RGB_FORMAT_SHIFT						11
#define	W218X_CLI_PORT_CNTL_COMMAND_IMAGE_PHASE_INVERT				BIT(14)					 // ASIC_PROP_CLI_COMMAND_IMAGE_PHASE_INVERT
#define	W218X_CLI_PORT_CNTL_CHIP_SELECT_INVERT						BIT(15)					 // OEM tftCliChipSelectInvert: 0 active low
#define	W218X_CLI_PORT_CNTL_WRITE_ENABLE_INVERT						BIT(16)					 // ASIC_PROP_CLI_WRITE_ENABLE_INVERT
#define	W218X_CLI_PORT_CNTL_UNK17									BIT(17)					 // Writable, reset 0
#define	W218X_CLI_PORT_CNTL_SOFTWARE_PACK_DATA						BIT(18)					 // ASIC_PROP_CLI_SOFTWARE_PACK_DATA
#define	W218X_CLI_PORT_CNTL_UNK19									GENMASK(24, 19)			 // Writable, reset 0x0
#define	W218X_CLI_PORT_CNTL_UNK19_SHIFT								19
#define	W218X_CLI_PORT_CNTL_UNK25									BIT(25)					 // Cleared by property RGB_FORMAT; reset 1; no effect on the byte time (ati-cli)
#define	W218X_CLI_PORT_CNTL_UNK26									BIT(26)					 // Writable, reset 0
#define	W218X_CLI_PORT_CNTL_VIP_TRIGGER								BIT(27)					 // ASIC_PROP_CLI_VIP_TRIGGER
#define	W218X_CLI_PORT_CNTL_COMMAND_SWAP_MODE2						BIT(28)					 // ASIC_PROP_CLI_COMMAND_SWAP argument 2
#define	W218X_CLI_PORT_CNTL_DATA_SWAP_MODE2							BIT(29)					 // ASIC_PROP_CLI_DATA_SWAP argument 2
#define	W218X_CLI_PORT_CNTL_COMMAND_SWAP_MODE1						BIT(30)					 // ASIC_PROP_CLI_COMMAND_SWAP argument 1
#define	W218X_CLI_PORT_CNTL_DATA_SWAP_MODE1							BIT(31)					 // ASIC_PROP_CLI_DATA_SWAP argument 1

/* CLI signal timing, TFT_CLI_SIGNAL_ADJUST layout; firmware property 0x4000B (AHI ASIC_PROP_CLI_SUBDISPLAYSIGNALADJUST) writes it */
#define	W218X_CLI_SIGNAL_ADJUST										0x077C
#define	W218X_CLI_SIGNAL_ADJUST_UNK0								GENMASK(7, 0)			 // Writable, reset 0x55
#define	W218X_CLI_SIGNAL_ADJUST_UNK0_SHIFT							0
#define	W218X_CLI_SIGNAL_ADJUST_UNK8								GENMASK(10, 8)			 // Copied from TFT_CLI_SIGNAL_ADJUST in CLI bypass
#define	W218X_CLI_SIGNAL_ADJUST_UNK8_SHIFT							8
#define	W218X_CLI_SIGNAL_ADJUST_UNK11								GENMASK(13, 11)			 // Copied from TFT_CLI_SIGNAL_ADJUST in CLI bypass
#define	W218X_CLI_SIGNAL_ADJUST_UNK11_SHIFT							11
#define	W218X_CLI_SIGNAL_ADJUST_UNK14								GENMASK(16, 14)			 // Writable, reset 0x0
#define	W218X_CLI_SIGNAL_ADJUST_UNK14_SHIFT							14
#define	W218X_CLI_SIGNAL_ADJUST_UNK17								GENMASK(31, 17)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CLI_SIGNAL_ADJUST_UNK17_SHIFT							17

/* CLI data source address */
#define	W218X_CLI_DATA_OFFSET										0x0780
#define	W218X_CLI_DATA_OFFSET_DATA_OFFSET							GENMASK(23, 0)			 // Local memory address; SENDCOMMAND writes command start + command length
#define	W218X_CLI_DATA_OFFSET_DATA_OFFSET_SHIFT						0
#define	W218X_CLI_DATA_OFFSET_UNK24									GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CLI_DATA_OFFSET_UNK24_SHIFT							24

/* Second VIP data buffer for the CLI (property 0x40013 SETVIP) */
#define	W218X_CLI_VIP_OFFSET										0x0784
#define	W218X_CLI_VIP_OFFSET_VIP_OFFSET								GENMASK(23, 0)
#define	W218X_CLI_VIP_OFFSET_VIP_OFFSET_SHIFT						0
#define	W218X_CLI_VIP_OFFSET_UNK24									GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CLI_VIP_OFFSET_UNK24_SHIFT							24

/* PWM modulator 2 */
#define	W218X_PWM_CNTL2												0x0788
#define	W218X_PWM_CNTL2_PWM_REF_DIV									GENMASK(15, 0)			 // Period bits 15:0
#define	W218X_PWM_CNTL2_PWM_REF_DIV_SHIFT							0
#define	W218X_PWM_CNTL2_PWM_DUTY_CNTL								GENMASK(23, 16)
#define	W218X_PWM_CNTL2_PWM_DUTY_CNTL_SHIFT							16
#define	W218X_PWM_CNTL2_EN_PWM										BIT(24)
#define	W218X_PWM_CNTL2_UNK25										GENMASK(31, 25)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_PWM_CNTL2_UNK25_SHIFT									25

/* PWM modulator 3 */
#define	W218X_PWM_CNTL3												0x078C
#define	W218X_PWM_CNTL3_PWM_REF_DIV									GENMASK(15, 0)			 // Period bits 15:0
#define	W218X_PWM_CNTL3_PWM_REF_DIV_SHIFT							0
#define	W218X_PWM_CNTL3_PWM_DUTY_CNTL								GENMASK(23, 16)
#define	W218X_PWM_CNTL3_PWM_DUTY_CNTL_SHIFT							16
#define	W218X_PWM_CNTL3_EN_PWM										BIT(24)
#define	W218X_PWM_CNTL3_UNK25										GENMASK(31, 25)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_PWM_CNTL3_UNK25_SHIFT									25

/* PWM modulator 4 */
#define	W218X_PWM_CNTL4												0x0790
#define	W218X_PWM_CNTL4_PWM_REF_DIV									GENMASK(15, 0)			 // Period bits 15:0
#define	W218X_PWM_CNTL4_PWM_REF_DIV_SHIFT							0
#define	W218X_PWM_CNTL4_PWM_DUTY_CNTL								GENMASK(23, 16)
#define	W218X_PWM_CNTL4_PWM_DUTY_CNTL_SHIFT							16
#define	W218X_PWM_CNTL4_EN_PWM										BIT(24)
#define	W218X_PWM_CNTL4_UNK25										GENMASK(31, 25)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_PWM_CNTL4_UNK25_SHIFT									25

/* Period bits 23:16 of the PWM modulators (ati_pwm_configure) */
#define	W218X_PWM_PERIOD_HI											0x0794
#define	W218X_PWM_PERIOD_HI_PWM1_PERIOD_HI							GENMASK(7, 0)
#define	W218X_PWM_PERIOD_HI_PWM1_PERIOD_HI_SHIFT					0
#define	W218X_PWM_PERIOD_HI_PWM2_PERIOD_HI							GENMASK(15, 8)
#define	W218X_PWM_PERIOD_HI_PWM2_PERIOD_HI_SHIFT					8
#define	W218X_PWM_PERIOD_HI_PWM3_PERIOD_HI							GENMASK(23, 16)
#define	W218X_PWM_PERIOD_HI_PWM3_PERIOD_HI_SHIFT					16
#define	W218X_PWM_PERIOD_HI_PWM4_PERIOD_HI							GENMASK(31, 24)
#define	W218X_PWM_PERIOD_HI_PWM4_PERIOD_HI_SHIFT					24

/* Write 1 to send one display frame through TFT-CLI; completion raises GEN_INT_STATUS bit 21 */
#define	W218X_TFT_CLI_FRAME_START									0x0798
#define	W218X_TFT_CLI_FRAME_START_START								BIT(0)
#define	W218X_TFT_CLI_FRAME_START_UNK1								GENMASK(31, 1)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_TFT_CLI_FRAME_START_UNK1_SHIFT						1

/* Command bytes sent before each CLI transfer (property 0x40019) */
#define	W218X_CLI_CMD_PREFIX										0x079C
#define	W218X_CLI_CMD_PREFIX_COUNT									GENMASK(17, 0)			 // Prefix byte count; twice the item count in 16-bit mode
#define	W218X_CLI_CMD_PREFIX_COUNT_SHIFT							0
#define	W218X_CLI_CMD_PREFIX_UNK18									GENMASK(30, 18)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CLI_CMD_PREFIX_UNK18_SHIFT							18
#define	W218X_CLI_CMD_PREFIX_ENABLE									BIT(31)					 // Send the prefix

/* TFT-CLI port configuration (firmware asictftcliv2.cpp); the firmware writes it with CLI register access enabled, but writes take effect without it (ati-cli) */
#define	W218X_TFT_CLI_CNTL											0x07A4
#define	W218X_TFT_CLI_CNTL_STREAM_EN								BIT(0)					 // Feed TFT-CLI from the display engine (CLI bypass mode 0)
#define	W218X_TFT_CLI_CNTL_CLOCK_MODE								GENMASK(2, 1)			 // TFT-CLI clock mode, property 0x40009 values 0, 1, 3
#define	W218X_TFT_CLI_CNTL_CLOCK_MODE_SHIFT							1
#define	W218X_TFT_CLI_CNTL_CHIP_SELECT								GENMASK(5, 3)			 // OEM tftCliChipSelect: 0 LCDD17, 1 DCLK, 2 SS, 3 GCLK pad
#define	W218X_TFT_CLI_CNTL_CHIP_SELECT_SHIFT						3
#define	W218X_TFT_CLI_CNTL_CHIP_SELECT_LCDD17						0x0
#define	W218X_TFT_CLI_CNTL_CHIP_SELECT_DCLK							0x8
#define	W218X_TFT_CLI_CNTL_CHIP_SELECT_SS							0x10
#define	W218X_TFT_CLI_CNTL_CHIP_SELECT_GCLK							0x18
#define	W218X_TFT_CLI_CNTL_UNK6										GENMASK(7, 6)			 // Writable, reset 0x2
#define	W218X_TFT_CLI_CNTL_UNK6_SHIFT								6
#define	W218X_TFT_CLI_CNTL_NATIVE_666								BIT(8)					 // Send RGB666 natively (LCD_FORMAT 3 and OEM tftCliEn_666_native)
#define	W218X_TFT_CLI_CNTL_UNK9										BIT(9)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_TFT_CLI_CNTL_UNK10									BIT(10)					 // From an OEM field beyond the AHI header
#define	W218X_TFT_CLI_CNTL_UNK11									GENMASK(22, 11)			 // Writable, reset 0x1
#define	W218X_TFT_CLI_CNTL_UNK11_SHIFT								11
#define	W218X_TFT_CLI_CNTL_UNK23									GENMASK(31, 23)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_TFT_CLI_CNTL_UNK23_SHIFT								23

/* TFT-CLI port format, CLI_PORT_CNTL layout; property 0x4000A writes it from the OEM tftCli* fields */
#define	W218X_TFT_CLI_PORT_CNTL										0x07A8
#define	W218X_TFT_CLI_PORT_CNTL_LCD_TYPE							GENMASK(1, 0)			 // OEM tftCliLCDType
#define	W218X_TFT_CLI_PORT_CNTL_LCD_TYPE_SHIFT						0
#define	W218X_TFT_CLI_PORT_CNTL_LCD_BUS_WIDTH						GENMASK(3, 2)			 // Bit 3 = 1; bit 2 = OEM tftCliDataBusWidth != 1. 0 and 1 give an 8-bit panel no byte (ati-tft-cli)
#define	W218X_TFT_CLI_PORT_CNTL_LCD_BUS_WIDTH_SHIFT					2
#define	W218X_TFT_CLI_PORT_CNTL_LCD_BUS_WIDTH_8BIT					0x8
#define	W218X_TFT_CLI_PORT_CNTL_LCD_BUS_WIDTH_16BIT					0xC
#define	W218X_TFT_CLI_PORT_CNTL_UNK4								GENMASK(5, 4)			 // Writable, reset 0x0
#define	W218X_TFT_CLI_PORT_CNTL_UNK4_SHIFT							4
#define	W218X_TFT_CLI_PORT_CNTL_SWAP_WE_WITH_CSB					BIT(6)					 // OEM tftCliSwapWeWithCsb
#define	W218X_TFT_CLI_PORT_CNTL_UNK7								BIT(7)					 // Writable, reset 0
#define	W218X_TFT_CLI_PORT_CNTL_UNK8								BIT(8)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_TFT_CLI_PORT_CNTL_REDBLUE_SWAP						BIT(9)
#define	W218X_TFT_CLI_PORT_CNTL_COLOR_MSB_LSB_FLIP					BIT(10)
#define	W218X_TFT_CLI_PORT_CNTL_RGB_FORMAT							GENMASK(13, 11)			 // From LCD_FORMAT: 0 -> 3, 1 -> 0, 3 -> 1, 4 with NATIVE_666. 0: RGB444 packed (8 lines) or a word (16 lines), 1: RGB565, 2: 0RGB444 word, 3: RGB332, 4: RGB666, 5-7: as 2 on 8 lines, not measured on 16 (ati-tft-cli)
#define	W218X_TFT_CLI_PORT_CNTL_RGB_FORMAT_SHIFT					11
#define	W218X_TFT_CLI_PORT_CNTL_COMMAND_IMAGE_PHASE_INVERT			BIT(14)
#define	W218X_TFT_CLI_PORT_CNTL_CHIP_SELECT_INVERT					BIT(15)					 // OEM tftCliChipSelectInvert: 0 active low
#define	W218X_TFT_CLI_PORT_CNTL_WRITE_ENABLE_INVERT					BIT(16)
#define	W218X_TFT_CLI_PORT_CNTL_UNK17								BIT(17)					 // Writable, reset 0
#define	W218X_TFT_CLI_PORT_CNTL_SOFTWARE_PACK_DATA					BIT(18)
#define	W218X_TFT_CLI_PORT_CNTL_UNK19								GENMASK(27, 19)			 // Writable, reset 0x40
#define	W218X_TFT_CLI_PORT_CNTL_UNK19_SHIFT							19
#define	W218X_TFT_CLI_PORT_CNTL_COMMAND_SWAP_MODE2					BIT(28)					 // Applied only when copied into CLI_PORT_CNTL
#define	W218X_TFT_CLI_PORT_CNTL_DATA_SWAP_MODE2						BIT(29)
#define	W218X_TFT_CLI_PORT_CNTL_COMMAND_SWAP_MODE1					BIT(30)
#define	W218X_TFT_CLI_PORT_CNTL_DATA_SWAP_MODE1						BIT(31)

/* TFT-CLI signal timing (OEM tftCliSignalAdjust, AHI default 0x1055) */
#define	W218X_TFT_CLI_SIGNAL_ADJUST									0x07AC
#define	W218X_TFT_CLI_SIGNAL_ADJUST_UNK0							GENMASK(7, 0)			 // Writable, reset 0x55
#define	W218X_TFT_CLI_SIGNAL_ADJUST_UNK0_SHIFT						0
#define	W218X_TFT_CLI_SIGNAL_ADJUST_UNK8							GENMASK(10, 8)			 // OEM value - 1 when both extra OEM timing values are set
#define	W218X_TFT_CLI_SIGNAL_ADJUST_UNK8_SHIFT						8
#define	W218X_TFT_CLI_SIGNAL_ADJUST_UNK11							GENMASK(13, 11)			 // OEM value - 1 when both extra OEM timing values are set
#define	W218X_TFT_CLI_SIGNAL_ADJUST_UNK11_SHIFT						11
#define	W218X_TFT_CLI_SIGNAL_ADJUST_UNK14							GENMASK(16, 14)			 // Writable, reset 0x0
#define	W218X_TFT_CLI_SIGNAL_ADJUST_UNK14_SHIFT						14
#define	W218X_TFT_CLI_SIGNAL_ADJUST_UNK17							GENMASK(31, 17)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_TFT_CLI_SIGNAL_ADJUST_UNK17_SHIFT						17

/* Not referenced by host firmware; same bits as MMREG_774 */
#define	W218X_MMREG_7B0												0x07B0
#define	W218X_MMREG_7B0_UNK0										GENMASK(16, 0)			 // Read only, reads 0x1FFFF
#define	W218X_MMREG_7B0_UNK0_SHIFT									0
#define	W218X_MMREG_7B0_UNK17										BIT(17)					 // Writable, reset 0
#define	W218X_MMREG_7B0_UNK18										GENMASK(31, 18)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MMREG_7B0_UNK18_SHIFT									18

/* Command prefix items 0-3 (8-bit mode) or 0-1 (16-bit mode), property 0x40019 */
#define	W218X_CLI_CMD_PREFIX_DATA0									0x07B4
#define	W218X_CLI_CMD_PREFIX_DATA0_DATA								GENMASK(31, 0)
#define	W218X_CLI_CMD_PREFIX_DATA0_DATA_SHIFT						0

/* Command prefix items 4-7 (8-bit mode) or 2-3 (16-bit mode) */
#define	W218X_CLI_CMD_PREFIX_DATA1									0x07B8
#define	W218X_CLI_CMD_PREFIX_DATA1_DATA								GENMASK(31, 0)
#define	W218X_CLI_CMD_PREFIX_DATA1_DATA_SHIFT						0

/* Command prefix item types */
#define	W218X_CLI_CMD_PREFIX_TYPE									0x07BC
#define	W218X_CLI_CMD_PREFIX_TYPE_UNK0								GENMASK(1, 0)			 // Cleared when a prefix is programmed
#define	W218X_CLI_CMD_PREFIX_TYPE_UNK0_SHIFT						0
#define	W218X_CLI_CMD_PREFIX_TYPE_UNK2								GENMASK(3, 2)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CLI_CMD_PREFIX_TYPE_UNK2_SHIFT						2
#define	W218X_CLI_CMD_PREFIX_TYPE_DATA_ITEM							GENMASK(11, 4)			 // Item is data (AhiCliCommandData): one bit per byte in 8-bit mode, two bits per halfword in 16-bit mode
#define	W218X_CLI_CMD_PREFIX_TYPE_DATA_ITEM_SHIFT					4
#define	W218X_CLI_CMD_PREFIX_TYPE_UNK12								GENMASK(19, 12)			 // Writable, reset 0x0
#define	W218X_CLI_CMD_PREFIX_TYPE_UNK12_SHIFT						12
#define	W218X_CLI_CMD_PREFIX_TYPE_UNK20								GENMASK(31, 20)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CLI_CMD_PREFIX_TYPE_UNK20_SHIFT						20

/* CLI bypass control */
#define	W218X_CLIBYP												0x07C0
#define	W218X_CLIBYP_CLIBYP_ENABLE									BIT(0)					 // Let the selected pin switch the bypass
#define	W218X_CLIBYP_CLIBYP_PIN										GENMASK(2, 1)			 // Control pin: MR, GPIO2, GPIO18 or GPIO19
#define	W218X_CLIBYP_CLIBYP_PIN_SHIFT								1
#define	W218X_CLIBYP_CLIBYP_PIN_POL									BIT(3)					 // Bypass control pin active high
#define	W218X_CLIBYP_CLIBYP_CLI_PORT_SELECT							BIT(4)					 // Route the bypassed signals to CLI2 instead of CLI1
#define	W218X_CLIBYP_CLIBYP_DATA_BYTE_SWAP							BIT(5)					 // Take the bypassed panel data from DQ15:8 (TRM bypass mode 2)
#define	W218X_CLIBYP_CLIBYP_PIN_SELECT								BIT(6)					 // Take the control pin from CLIBYP SEC PIN instead of CLIBYP PIN
#define	W218X_CLIBYP_UNK7											BIT(7)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CLIBYP_CLIBYP_SEC_PIN									GENMASK(13, 8)			 // Control pin: 0 AD2, 0x1F MR, 0x20 + n GPIOn
#define	W218X_CLIBYP_CLIBYP_SEC_PIN_SHIFT							8
#define	W218X_CLIBYP_CLIBYP_SEC_PIN_AD2								0x0
#define	W218X_CLIBYP_CLIBYP_SEC_PIN_MR								0x1F00
#define	W218X_CLIBYP_UNK14											BIT(14)					 // Reads the inverse of the last write
#define	W218X_CLIBYP_UNK15											GENMASK(31, 15)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CLIBYP_UNK15_SHIFT									15

/* CLI port access */
#define	W218X_CLI_ACCESS_CNTL										0x07C4
#define	W218X_CLI_ACCESS_CNTL_CLI1_ON_TFT_PORT						BIT(0)					 // CLI1 drives the TFT-CLI port (CPU bypass mode)
#define	W218X_CLI_ACCESS_CNTL_REG_ACCESS							GENMASK(2, 1)			 // Register access unlock, set with bit 4
#define	W218X_CLI_ACCESS_CNTL_REG_ACCESS_SHIFT						1
#define	W218X_CLI_ACCESS_CNTL_UNK3									BIT(3)					 // Writable, reset 1
#define	W218X_CLI_ACCESS_CNTL_REG_ACCESS4							BIT(4)					 // Register access unlock, set with bits 2:1
#define	W218X_CLI_ACCESS_CNTL_UNK5									GENMASK(15, 5)			 // Writable, reset 0x0
#define	W218X_CLI_ACCESS_CNTL_UNK5_SHIFT							5
#define	W218X_CLI_ACCESS_CNTL_UNK16									BIT(16)					 // Cleared when CLI1_ON_TFT_PORT is set
#define	W218X_CLI_ACCESS_CNTL_UNK17									GENMASK(31, 17)			 // Writable, reset 0x4
#define	W218X_CLI_ACCESS_CNTL_UNK17_SHIFT							17

/* CLI ownership of the LCD pads, read only (ati_gpio_check_cli_pin_free) */
#define	W218X_CLI_PAD_OWNER											0x07C8
#define	W218X_CLI_PAD_OWNER_ACTIVE									BIT(0)					 // CLI owns pads
#define	W218X_CLI_PAD_OWNER_UNK1									GENMASK(3, 1)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CLI_PAD_OWNER_UNK1_SHIFT								1
#define	W218X_CLI_PAD_OWNER_CTRL_PADS								GENMASK(6, 4)			 // Owner of pads 0x70-0x79; non-zero blocks GPIO use
#define	W218X_CLI_PAD_OWNER_CTRL_PADS_SHIFT							4
#define	W218X_CLI_PAD_OWNER_UNK7									BIT(7)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CLI_PAD_OWNER_UNK8									GENMASK(10, 8)			 // Writable, reset 0x0
#define	W218X_CLI_PAD_OWNER_UNK8_SHIFT								8
#define	W218X_CLI_PAD_OWNER_UNK11									BIT(11)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CLI_PAD_OWNER_LCDD0_7									GENMASK(14, 12)			 // Owner of LCDD0-7
#define	W218X_CLI_PAD_OWNER_LCDD0_7_SHIFT							12
#define	W218X_CLI_PAD_OWNER_UNK15									BIT(15)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CLI_PAD_OWNER_LCDD8_15								GENMASK(18, 16)			 // Owner of LCDD8-15
#define	W218X_CLI_PAD_OWNER_LCDD8_15_SHIFT							16
#define	W218X_CLI_PAD_OWNER_UNK19									BIT(19)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CLI_PAD_OWNER_UNK20									GENMASK(22, 20)			 // Writable, reset 0x0
#define	W218X_CLI_PAD_OWNER_UNK20_SHIFT								20
#define	W218X_CLI_PAD_OWNER_UNK23									GENMASK(31, 23)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CLI_PAD_OWNER_UNK23_SHIFT								23

/* VIP vertical capture window */
#define	W218X_VIP_V_WINDOW											0x0808
#define	W218X_VIP_V_WINDOW_START									GENMASK(11, 0)			 // First line
#define	W218X_VIP_V_WINDOW_START_SHIFT								0
#define	W218X_VIP_V_WINDOW_UNK12									GENMASK(15, 12)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_VIP_V_WINDOW_UNK12_SHIFT								12
#define	W218X_VIP_V_WINDOW_END										GENMASK(27, 16)			 // Last line minus 1
#define	W218X_VIP_V_WINDOW_END_SHIFT								16
#define	W218X_VIP_V_WINDOW_UNK28									GENMASK(31, 28)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_VIP_V_WINDOW_UNK28_SHIFT								28

/* VIP horizontal capture window */
#define	W218X_VIP_H_WINDOW											0x080C
#define	W218X_VIP_H_WINDOW_OFFSET									GENMASK(11, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_VIP_H_WINDOW_OFFSET_SHIFT								0
#define	W218X_VIP_H_WINDOW_UNK12									GENMASK(15, 12)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_VIP_H_WINDOW_UNK12_SHIFT								12
#define	W218X_VIP_H_WINDOW_WIDTH									GENMASK(27, 16)			 // Marvin map; partly writable on the W2182
#define	W218X_VIP_H_WINDOW_WIDTH_SHIFT								16
#define	W218X_VIP_H_WINDOW_UNK28									BIT(28)					 // Writable, reset 0
#define	W218X_VIP_H_WINDOW_UNK29									GENMASK(31, 29)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_VIP_H_WINDOW_UNK29_SHIFT								29

/* VIP port configuration */
#define	W218X_VIP_PORT_CONF											0x0810
#define	W218X_VIP_PORT_CONF_FORMAT									GENMASK(2, 0)			 // Port format; 0 syncs on the VIPHREF/VIPVSYNC lines (firmware codes its format flags 1, 2, 4, 8 as 0-3; ati-vip)
#define	W218X_VIP_PORT_CONF_FORMAT_SHIFT							0
#define	W218X_VIP_PORT_CONF_UNK3									BIT(3)					 // Writable, reset 0
#define	W218X_VIP_PORT_CONF_Y_ONLY_LINE								BIT(4)					 // Marvin map; writable on the W2182
#define	W218X_VIP_PORT_CONF_INV_VIP_CLK								BIT(5)					 // Marvin map; writable on the W2182
#define	W218X_VIP_PORT_CONF_SCHMIDT_EN								BIT(6)					 // Marvin map; writable on the W2182
#define	W218X_VIP_PORT_CONF_INPUT_EN								BIT(7)					 // Without it no frame arrives; the firmware sets it when it opens the VIP (ati-vip)
#define	W218X_VIP_PORT_CONF_UNK8									GENMASK(14, 8)			 // Writable, reset 0x0
#define	W218X_VIP_PORT_CONF_UNK8_SHIFT								8
#define	W218X_VIP_PORT_CONF_UNK15									GENMASK(31, 15)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_VIP_PORT_CONF_UNK15_SHIFT								15

/* VIP capture configuration; bits 14:12 prescaler */
#define	W218X_VIP_CAPTURE_CONF										0x0814
#define	W218X_VIP_CAPTURE_CONF_ONE_FRAME							BIT(0)					 // Capture one frame, then the channel goes idle (ati-vip)
#define	W218X_VIP_CAPTURE_CONF_FIELD_MODE							BIT(1)					 // Marvin map; writable on the W2182
#define	W218X_VIP_CAPTURE_CONF_START_FIELD							BIT(2)					 // Marvin map; writable on the W2182
#define	W218X_VIP_CAPTURE_CONF_BUF_MODE								GENMASK(4, 3)			 // Marvin map; writable on the W2182
#define	W218X_VIP_CAPTURE_CONF_BUF_MODE_SHIFT						3
#define	W218X_VIP_CAPTURE_CONF_UNK5									GENMASK(19, 5)			 // Writable, reset 0x0
#define	W218X_VIP_CAPTURE_CONF_UNK5_SHIFT							5
#define	W218X_VIP_CAPTURE_CONF_UNK20								GENMASK(31, 20)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_VIP_CAPTURE_CONF_UNK20_SHIFT							20

/* VIP invalid pixel code */
#define	W218X_VIP_INVALID_PIXEL_CODE_CNTL							0x0818
#define	W218X_VIP_INVALID_PIXEL_CODE_CNTL_INVALID_PIX_CODE			GENMASK(7, 0)			 // Code
#define	W218X_VIP_INVALID_PIXEL_CODE_CNTL_INVALID_PIX_CODE_SHIFT	0
#define	W218X_VIP_INVALID_PIXEL_CODE_CNTL_INVALID_PIX_CODE_EN		BIT(8)					 // Enable the code
#define	W218X_VIP_INVALID_PIXEL_CODE_CNTL_UNK9						GENMASK(31, 9)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_VIP_INVALID_PIXEL_CODE_CNTL_UNK9_SHIFT				9

/* VIP field control (Marvin VIP_FIELD_CNTL); ati_jpeg_rtdma_start writes 4 before a direct VIP to JPEG encode; bit 2 is Marvin FIELD_CNTL_EN */
#define	W218X_VIP_FIELD_CNTL										0x081C
#define	W218X_VIP_FIELD_CNTL_FIELD_CNTL								GENMASK(1, 0)			 // Marvin map; the firmware writes 1 for the viewfinder; with 1 channel 0 captures also while TO_JPEG is set
#define	W218X_VIP_FIELD_CNTL_FIELD_CNTL_SHIFT						0
#define	W218X_VIP_FIELD_CNTL_TO_JPEG								BIT(2)					 // Sends VIP frames to the JPEG path instead of RTDMA channel 0 while FIELD_CNTL is 0; the firmware sets it to encode straight from the camera (ati-vip)
#define	W218X_VIP_FIELD_CNTL_UNK3									GENMASK(31, 3)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_VIP_FIELD_CNTL_UNK3_SHIFT								3

/* VIP capture control */
#define	W218X_VIP_CAPTURE_CNTL										0x0820
#define	W218X_VIP_CAPTURE_CNTL_START								BIT(0)					 // Start the capture; reads 0
#define	W218X_VIP_CAPTURE_CNTL_UNK1									GENMASK(31, 1)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_VIP_CAPTURE_CNTL_UNK1_SHIFT							1

/* VIP FIFO setup */
#define	W218X_VIP_FIFO_CNTL											0x0824
#define	W218X_VIP_FIFO_CNTL_WATERMARK								GENMASK(3, 0)			 // Marvin map; writable on the W2182
#define	W218X_VIP_FIFO_CNTL_WATERMARK_SHIFT							0
#define	W218X_VIP_FIFO_CNTL_BLOCK_SIZE								BIT(4)					 // Pixels per block of the RTDMA stream: 0 for 8 pixels (8 Y, 4 Cb, 4 Cr bytes), 1 for 16 pixels (16 Y, 8 Cb, 8 Cr); measured with a probe
#define	W218X_VIP_FIFO_CNTL_UNK5									GENMASK(31, 5)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_VIP_FIFO_CNTL_UNK5_SHIFT								5

/* VIP status; not probed */
#define	W218X_VIP_STA												0x0828
#define	W218X_VIP_STA_OVERFLOW										BIT(0)					 // Marvin map
#define	W218X_VIP_STA_FLUSH_ERROR									BIT(1)					 // Marvin map
#define	W218X_VIP_STA_UNK8											BIT(8)					 // Cleared by the flash controller init

/* Not referenced by host firmware; reset 0x200 */
#define	W218X_MMREG_82C												0x082C
#define	W218X_MMREG_82C_UNK0										GENMASK(8, 0)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MMREG_82C_UNK0_SHIFT									0
#define	W218X_MMREG_82C_UNK9										BIT(9)					 // Keeps 1 when written alone; writing all ones makes the register read 0
#define	W218X_MMREG_82C_UNK10										GENMASK(31, 10)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MMREG_82C_UNK10_SHIFT									10

/* GPIOC data, GPIO_DATA layout */
#define	W218X_GPIOC_DATA											0x0830
#define	W218X_GPIOC_DATA_GIOC_OUT									GENMASK(15, 0)			 // Output levels
#define	W218X_GPIOC_DATA_GIOC_OUT_SHIFT								0
#define	W218X_GPIOC_DATA_GIOC_OE									GENMASK(31, 16)			 // Output enables
#define	W218X_GPIOC_DATA_GIOC_OE_SHIFT								16

/* GPIOC pad control, GPIO_CNTL1 layout */
#define	W218X_GPIOC_CNTL1											0x0834
#define	W218X_GPIOC_CNTL1_GIOC_PD									GENMASK(15, 0)			 // Pull-down enables (srmgpiov3 AHI_GPIO_PULLDOWN_ENABLE)
#define	W218X_GPIOC_CNTL1_GIOC_PD_SHIFT								0
#define	W218X_GPIOC_CNTL1_GIOC_IE									GENMASK(31, 16)			 // Input enables
#define	W218X_GPIOC_CNTL1_GIOC_IE_SHIFT								16

/* GPIOC input and pad drive, GPIO_CNTL2 layout */
#define	W218X_GPIOC_CNTL2											0x0838
#define	W218X_GPIOC_CNTL2_GIOC_IN									GENMASK(15, 0)			 // Pad level, 0 while the receiver is disabled (ati-gpio)
#define	W218X_GPIOC_CNTL2_GIOC_IN_SHIFT								0
#define	W218X_GPIOC_CNTL2_UNK16										GENMASK(17, 16)			 // Writable, reset 0x0
#define	W218X_GPIOC_CNTL2_UNK16_SHIFT								16
#define	W218X_GPIOC_CNTL2_GIOC_SP									GENMASK(21, 18)			 // Drive strength; the firmware writes 0xF
#define	W218X_GPIOC_CNTL2_GIOC_SP_SHIFT								18
#define	W218X_GPIOC_CNTL2_UNK22										GENMASK(25, 22)			 // Writable, reset 0x0
#define	W218X_GPIOC_CNTL2_UNK22_SHIFT								22
#define	W218X_GPIOC_CNTL2_UNK26										GENMASK(31, 26)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_GPIOC_CNTL2_UNK26_SHIFT								26

/* Camera interface clock and pads (ati_update_camera_clock, OEM AhiCameraParms_t) */
#define	W218X_CAMERA_CNTL											0x083C
#define	W218X_CAMERA_CNTL_UNK0										GENMASK(3, 0)			 // Writable, reset 0x0
#define	W218X_CAMERA_CNTL_UNK0_SHIFT								0
#define	W218X_CAMERA_CNTL_VIPCLKO_OE								BIT(4)					 // Drive the VIPCLKO pad; VIPCLKO also needs VCLK_CNTL.VIPCLKO_EN (ati-i2c); set while the camera is open
#define	W218X_CAMERA_CNTL_CAMERA_PD									BIT(5)					 // OEM cameraPd
#define	W218X_CAMERA_CNTL_CAMERA_SRP								BIT(6)					 // OEM cameraSrp
#define	W218X_CAMERA_CNTL_CAMERA_SRN								BIT(7)					 // OEM cameraSrn
#define	W218X_CAMERA_CNTL_CAMERA_SP									GENMASK(11, 8)			 // OEM cameraSp
#define	W218X_CAMERA_CNTL_CAMERA_SP_SHIFT							8
#define	W218X_CAMERA_CNTL_CAMERA_SN									GENMASK(15, 12)			 // OEM cameraSn
#define	W218X_CAMERA_CNTL_CAMERA_SN_SHIFT							12
#define	W218X_CAMERA_CNTL_UNK16										BIT(16)					 // Set while the camera is open
#define	W218X_CAMERA_CNTL_UNK17										BIT(17)					 // Writable, reset 0
#define	W218X_CAMERA_CNTL_UNK18										GENMASK(31, 18)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CAMERA_CNTL_UNK18_SHIFT								18

/* Camera flash start (flashlight_v3.cpp); not probed */
#define	W218X_FLASH_START											0x0858
#define	W218X_FLASH_START_START										BIT(0)					 // Set after the flash setup, cleared to stop

/* Camera flash controller (W2294 TRM section 3 flash control: VSYNC or FLASH_IN trigger, preflash and mainflash delays, pulse counts, frames to capture; FLASH_OUT on GPIO17, GPIO18 or GPIO3); OEM flashGpioPin, flashPinPolarity */
#define	W218X_FLASH_CNTL											0x085C
#define	W218X_FLASH_CNTL_UNK0										BIT(0)					 // Set from an extra OEM camera field
#define	W218X_FLASH_CNTL_UNK1										BIT(1)
#define	W218X_FLASH_CNTL_UNK2										BIT(2)					 // Set at init
#define	W218X_FLASH_CNTL_UNK3										BIT(3)					 // Writable, reset 0
#define	W218X_FLASH_CNTL_FLASH_OUT_GPIO17_EN						BIT(4)					 // Flash on GPIO17
#define	W218X_FLASH_CNTL_FLASH_OUT_GPIO17_POL						BIT(5)
#define	W218X_FLASH_CNTL_FLASH_OUT_GPIO18_EN						BIT(6)					 // Flash on GPIO18
#define	W218X_FLASH_CNTL_FLASH_OUT_GPIO18_POL						BIT(7)
#define	W218X_FLASH_CNTL_FRAMES_PREFLASH_TO_MAINFLASH				GENMASK(15, 8)			 // AHI redEyeSkipFrame; read back plus 1
#define	W218X_FLASH_CNTL_FRAMES_PREFLASH_TO_MAINFLASH_SHIFT			8
#define	W218X_FLASH_CNTL_UNK16										GENMASK(23, 16)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_FLASH_CNTL_UNK16_SHIFT								16
#define	W218X_FLASH_CNTL_FRAMES_FLASH_TO_CAPTURE					GENMASK(27, 24)			 // AHI flashSkipFrame; read back plus 1
#define	W218X_FLASH_CNTL_FRAMES_FLASH_TO_CAPTURE_SHIFT				24
#define	W218X_FLASH_CNTL_UNK28										BIT(28)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_FLASH_CNTL_FLASH_OUT_GPIO3_EN							BIT(29)					 // Flash on GPIO3
#define	W218X_FLASH_CNTL_FLASH_OUT_GPIO3_POL						BIT(30)
#define	W218X_FLASH_CNTL_FLASH_RESET								BIT(31)					 // Holds the flash controller in reset (W2294 TRM); set at init and after flash off, cleared before capture

/* Camera flash time base; not probed */
#define	W218X_FLASH_TICK											0x0860
#define	W218X_FLASH_TICK_TICK_DIV									GENMASK(15, 0)			 // VIPCLK periods per tick; the firmware writes VIPCLK in kHz for a 1 ms tick
#define	W218X_FLASH_TICK_TICK_DIV_SHIFT								0

/* Preflash (red-eye) pulse timing in ticks; not probed */
#define	W218X_PREFLASH_PULSE										0x0864
#define	W218X_PREFLASH_PULSE_PULSE_DELAY							GENMASK(15, 0)			 // AHI redEyePulseDelay, the pause between pulses
#define	W218X_PREFLASH_PULSE_PULSE_DELAY_SHIFT						0
#define	W218X_PREFLASH_PULSE_PULSE_WIDTH							GENMASK(31, 16)			 // AHI redEyePulseWidth
#define	W218X_PREFLASH_PULSE_PULSE_WIDTH_SHIFT						16

/* Main flash pulse timing in ticks; not probed */
#define	W218X_FLASH_PULSE											0x0868
#define	W218X_FLASH_PULSE_UNK0										GENMASK(15, 0)			 // Written 0; the firmware reads flashPulseDelay back from here although it writes it to 0x86C
#define	W218X_FLASH_PULSE_UNK0_SHIFT								0
#define	W218X_FLASH_PULSE_PULSE_WIDTH								GENMASK(31, 16)			 // AHI flashPulseWidth
#define	W218X_FLASH_PULSE_PULSE_WIDTH_SHIFT							16

/* Main flash delay in ticks; not probed */
#define	W218X_FLASH_DELAY											0x086C
#define	W218X_FLASH_DELAY_UNK0										GENMASK(15, 0)			 // Written 0
#define	W218X_FLASH_DELAY_UNK0_SHIFT								0
#define	W218X_FLASH_DELAY_FLASH_DELAY								GENMASK(31, 16)			 // AHI flashPulseDelay, from the VSYNC
#define	W218X_FLASH_DELAY_FLASH_DELAY_SHIFT							16

/* Camera flash pulse counts; not probed */
#define	W218X_FLASH_PULSE_COUNT										0x0870
#define	W218X_FLASH_PULSE_COUNT_PREFLASH_PULSES						GENMASK(7, 0)			 // AHI redEyePulseCount, at most 15; read back plus 1
#define	W218X_FLASH_PULSE_COUNT_PREFLASH_PULSES_SHIFT				0
#define	W218X_FLASH_PULSE_COUNT_UNK8								GENMASK(15, 8)			 // Written 1
#define	W218X_FLASH_PULSE_COUNT_UNK8_SHIFT							8

/* SD pad drive strength (srmiodrv SetIODrvSDCClck/Cmd/Dq); same layout as Marvin */
#define	W218X_SD_IO_CNTL											0x0908
#define	W218X_SD_IO_CNTL_SDCCLK_SRP									BIT(0)					 // Marvin map; writable on the W2182
#define	W218X_SD_IO_CNTL_SDCCLK_SRN									BIT(1)					 // Marvin map; writable on the W2182
#define	W218X_SD_IO_CNTL_SDCCLK_SP									GENMASK(5, 2)			 // Marvin map; writable on the W2182
#define	W218X_SD_IO_CNTL_SDCCLK_SP_SHIFT							2
#define	W218X_SD_IO_CNTL_SDCCLK_SN									GENMASK(9, 6)			 // Marvin map; writable on the W2182
#define	W218X_SD_IO_CNTL_SDCCLK_SN_SHIFT							6
#define	W218X_SD_IO_CNTL_SDCCMD_SRP									BIT(10)					 // Marvin map; writable on the W2182
#define	W218X_SD_IO_CNTL_SDCCMD_SRN									BIT(11)					 // Marvin map; writable on the W2182
#define	W218X_SD_IO_CNTL_SDCCMD_SP									GENMASK(15, 12)			 // Marvin map; writable on the W2182
#define	W218X_SD_IO_CNTL_SDCCMD_SP_SHIFT							12
#define	W218X_SD_IO_CNTL_SDCCMD_SN									GENMASK(19, 16)			 // Marvin map; writable on the W2182
#define	W218X_SD_IO_CNTL_SDCCMD_SN_SHIFT							16
#define	W218X_SD_IO_CNTL_SDCDQ_SRP									BIT(20)					 // Marvin map; writable on the W2182
#define	W218X_SD_IO_CNTL_SDCDQ_SRN									BIT(21)					 // Marvin map; writable on the W2182
#define	W218X_SD_IO_CNTL_SDCDQ_SP									GENMASK(25, 22)			 // Marvin map; writable on the W2182
#define	W218X_SD_IO_CNTL_SDCDQ_SP_SHIFT								22
#define	W218X_SD_IO_CNTL_SDCDQ_SN									GENMASK(29, 26)			 // Marvin map; writable on the W2182
#define	W218X_SD_IO_CNTL_SDCDQ_SN_SHIFT								26
#define	W218X_SD_IO_CNTL_DIS_IO_AFTER_C0DAT3_DETECTION				BIT(30)					 // Marvin map; writable on the W2182
#define	W218X_SD_IO_CNTL_UNK31										BIT(31)					 // Reads 0 after writing ones or zeros (read only, write only or locked)

/* SD status; the 0x900 block is the Marvin SD block; not referenced by the firmware */
#define	W218X_SD_STATUS												0x0910
#define	W218X_SD_STATUS_WRITE_PROT_CARD_0							BIT(0)					 // Marvin map; reads 1 after writes on the W2182
#define	W218X_SD_STATUS_UNK1										BIT(1)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_SD_STATUS_CARD_DETECTED_TO_SDC0CD_PIN					BIT(2)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_SD_STATUS_UNK3										BIT(3)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_SD_STATUS_CARD_DETECTED_TO_SDC0DAT3_PIN				BIT(4)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_SD_STATUS_UNK5										BIT(5)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_SD_STATUS_ERR_BE_INVALID								BIT(6)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_SD_STATUS_SD_STATUS_SPARE								GENMASK(9, 7)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_SD_STATUS_SD_STATUS_SPARE_SHIFT						7
#define	W218X_SD_STATUS_CLR_W										BIT(10)					 // Marvin map; writable on the W2182
#define	W218X_SD_STATUS_UNK11										GENMASK(14, 11)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_SD_STATUS_UNK11_SHIFT									11
#define	W218X_SD_STATUS_SD_DISABLE									BIT(15)					 // Marvin map; writable on the W2182
#define	W218X_SD_STATUS_EN_FAST_CORE_OP								BIT(16)					 // Marvin map; writable on the W2182
#define	W218X_SD_STATUS_FAST_CORE_WR_LATENCY						BIT(17)					 // Marvin map; writable on the W2182
#define	W218X_SD_STATUS_UNK18										GENMASK(19, 18)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_SD_STATUS_UNK18_SHIFT									18
#define	W218X_SD_STATUS_ERR_ADDR_OUT_OF_RANGE						BIT(20)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_SD_STATUS_INV_CLKIN									BIT(21)					 // Marvin map; writable on the W2182
#define	W218X_SD_STATUS_DLY_CLKIN									BIT(22)					 // Marvin map; writable on the W2182
#define	W218X_SD_STATUS_MEM_EN_SEL									GENMASK(24, 23)			 // Marvin map; writable on the W2182
#define	W218X_SD_STATUS_MEM_EN_SEL_SHIFT							23
#define	W218X_SD_STATUS_EN_DIV3_SDCLK								BIT(25)					 // Marvin map; writable on the W2182
#define	W218X_SD_STATUS_EN_DIV1_SDCLK								BIT(26)					 // Marvin map; writable on the W2182
#define	W218X_SD_STATUS_SD_SPARE_WRITE								GENMASK(29, 27)			 // Marvin map; writable on the W2182
#define	W218X_SD_STATUS_SD_SPARE_WRITE_SHIFT						27
#define	W218X_SD_STATUS_SD_CORE_PWR									GENMASK(31, 30)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_SD_STATUS_SD_CORE_PWR_SHIFT							30

/* Not referenced by host firmware; reset 0x920F0 */
#define	W218X_MMREG_914												0x0914
#define	W218X_MMREG_914_UNK0										GENMASK(20, 0)			 // Writable
#define	W218X_MMREG_914_UNK0_SHIFT									0
#define	W218X_MMREG_914_UNK21										GENMASK(31, 21)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MMREG_914_UNK21_SHIFT									21

/* Media DSP power (ASIC_ACTION_PWRMGT_VCOD_PWR_SET): two enables, each sets a pair of bits; it reads 0 after writing 0x01010101 and DSP loads from 0x9FFE0000 still never complete */
#define	W218X_VCOD_PWR_CNTL											0x0A54
#define	W218X_VCOD_PWR_CNTL_ENABLE0									BIT(0)					 // First enable; set around audio DSP use
#define	W218X_VCOD_PWR_CNTL_ENABLE0_B								BIT(8)					 // Written with ENABLE0
#define	W218X_VCOD_PWR_CNTL_ENABLE1_B								BIT(16)					 // Written with ENABLE1
#define	W218X_VCOD_PWR_CNTL_ENABLE1									BIT(24)					 // Second enable

/* No register of its own: reads return JM_CONTROL (ati-host reset table) */
#define	W218X_MMREG_C00												0x0C00
#define	W218X_MMREG_C00_JM_CONTROL									GENMASK(31, 0)			 // Reads JM_CONTROL
#define	W218X_MMREG_C00_JM_CONTROL_SHIFT							0

/* No register of its own: reads return JM_CONTROL (ati-host reset table) */
#define	W218X_MMREG_C08												0x0C08
#define	W218X_MMREG_C08_JM_CONTROL									GENMASK(31, 0)			 // Reads JM_CONTROL
#define	W218X_MMREG_C08_JM_CONTROL_SHIFT							0

/* JPEG codec control */
#define	W218X_JM_CONTROL											0x0C10
#define	W218X_JM_CONTROL_JM_SOFT_RESET								BIT(0)					 // Hold the codec in reset
#define	W218X_JM_CONTROL_JM_CTL_MODE								GENMASK(3, 1)			 // Mode: 1 encode, 2 YUV scaling (ati-vip)
#define	W218X_JM_CONTROL_JM_CTL_MODE_SHIFT							1
#define	W218X_JM_CONTROL_JM_CTL_MODE_IDCT							0x0
#define	W218X_JM_CONTROL_JM_CTL_MODE_JPEG_ENCODE					0x2
#define	W218X_JM_CONTROL_JM_CTL_MODE_JPEG_PREVIEW					0x4
#define	W218X_JM_CONTROL_JM_CTL_MODE_MPEG_ENCODE					0x6
#define	W218X_JM_CONTROL_JM_CTL_MODE_MPEG_DIFF_ENCODE				0x8
#define	W218X_JM_CONTROL_JM_CTL_INPUT_FMT							GENMASK(5, 4)			 // YUV input format
#define	W218X_JM_CONTROL_JM_CTL_INPUT_FMT_SHIFT						4
#define	W218X_JM_CONTROL_JM_CTL_INPUT_FMT_YUV420					0x0
#define	W218X_JM_CONTROL_JM_CTL_INPUT_FMT_YUV422					0x10
#define	W218X_JM_CONTROL_JM_CTL_FMT_CONV							GENMASK(7, 6)			 // Output format
#define	W218X_JM_CONTROL_JM_CTL_FMT_CONV_SHIFT						6
#define	W218X_JM_CONTROL_JM_CTL_FMT_CONV_YUV420						0x40
#define	W218X_JM_CONTROL_JM_DECODE_SCALE							GENMASK(9, 8)			 // Mode 2 output scale 1/2^n; 1/1 copies the planes exactly (ati-vip)
#define	W218X_JM_CONTROL_JM_DECODE_SCALE_SHIFT						8
#define	W218X_JM_CONTROL_JM_CTL_RESTART_FREQ						GENMASK(12, 10)			 // Marvin map; writable on the W2182
#define	W218X_JM_CONTROL_JM_CTL_RESTART_FREQ_SHIFT					10
#define	W218X_JM_CONTROL_JM_CTL_ENABLE_EOI							BIT(13)					 // Marvin map; writable on the W2182
#define	W218X_JM_CONTROL_JM_QTABLE_SELECT							GENMASK(15, 14)			 // Table that JM_QTABLE writes fill: 0 luma, 1 chroma (ati-vip)
#define	W218X_JM_CONTROL_JM_QTABLE_SELECT_SHIFT						14
#define	W218X_JM_CONTROL_JM_CTL_WR_WMK								GENMASK(19, 16)			 // Marvin map; reads 1 after writes on the W2182
#define	W218X_JM_CONTROL_JM_CTL_WR_WMK_SHIFT						16
#define	W218X_JM_CONTROL_JM_CTL_RD_WMK								GENMASK(23, 20)			 // Marvin map; reads 1 after writes on the W2182
#define	W218X_JM_CONTROL_JM_CTL_RD_WMK_SHIFT						20
#define	W218X_JM_CONTROL_JM_CTL_BIGENDIAN							BIT(24)					 // Marvin map; writable on the W2182
#define	W218X_JM_CONTROL_JM_CTL_AUTO_MS_EN							BIT(25)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_JM_CONTROL_UNK26										GENMASK(31, 26)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_JM_CONTROL_UNK26_SHIFT								26

/* JPEG quantizer table, four reciprocals per write */
#define	W218X_JM_QTABLE												0x0C14
#define	W218X_JM_QTABLE_JM_QT_VALUE3								GENMASK(7, 0)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_JM_QTABLE_JM_QT_VALUE3_SHIFT							0
#define	W218X_JM_QTABLE_JM_QT_VALUE2								GENMASK(15, 8)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_JM_QTABLE_JM_QT_VALUE2_SHIFT							8
#define	W218X_JM_QTABLE_JM_QT_VALUE1								GENMASK(23, 16)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_JM_QTABLE_JM_QT_VALUE1_SHIFT							16
#define	W218X_JM_QTABLE_JM_QT_VALUE0								GENMASK(31, 24)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_JM_QTABLE_JM_QT_VALUE0_SHIFT							24

/* No register of its own: reads return JM_CONTROL (ati-host reset table) */
#define	W218X_MMREG_C18												0x0C18
#define	W218X_MMREG_C18_JM_CONTROL									GENMASK(31, 0)			 // Reads JM_CONTROL
#define	W218X_MMREG_C18_JM_CONTROL_SHIFT							0

/* JPEG image size and output type */
#define	W218X_JM_IMAGE_CNTRL										0x0C1C
#define	W218X_JM_IMAGE_CNTRL_HEIGHT									GENMASK(11, 0)			 // Image height (ati-vip)
#define	W218X_JM_IMAGE_CNTRL_HEIGHT_SHIFT							0
#define	W218X_JM_IMAGE_CNTRL_UNK12									GENMASK(15, 12)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_JM_IMAGE_CNTRL_UNK12_SHIFT							12
#define	W218X_JM_IMAGE_CNTRL_WIDTH									GENMASK(27, 16)			 // Image width (ati-vip)
#define	W218X_JM_IMAGE_CNTRL_WIDTH_SHIFT							16
#define	W218X_JM_IMAGE_CNTRL_UNK28									GENMASK(30, 28)			 // Writable, reset 0x0
#define	W218X_JM_IMAGE_CNTRL_UNK28_SHIFT							28
#define	W218X_JM_IMAGE_CNTRL_UNK31									BIT(31)					 // Reads 0 after writing ones or zeros (read only, write only or locked)

/* JPEG output word count */
#define	W218X_JM_JPEG_CNT											0x0C20
#define	W218X_JM_JPEG_CNT_JM_JPEG_CNT								GENMASK(19, 0)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_JM_JPEG_CNT_JM_JPEG_CNT_SHIFT							0
#define	W218X_JM_JPEG_CNT_UNK20										GENMASK(31, 20)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_JM_JPEG_CNT_UNK20_SHIFT								20

/* JPEG output options */
#define	W218X_JM_OUTPUT_CNTL										0x0C24
#define	W218X_JM_OUTPUT_CNTL_UNK0									BIT(0)					 // Writable, reset 0
#define	W218X_JM_OUTPUT_CNTL_NV12									BIT(1)					 // Semi-planar NV12 output (ati_jpeg_set_output_format)
#define	W218X_JM_OUTPUT_CNTL_UNK2									GENMASK(31, 2)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_JM_OUTPUT_CNTL_UNK2_SHIFT								2

/* Digital zoom (ati_dz_set_zoom) */
#define	W218X_DZ_CNTL												0x0C28
#define	W218X_DZ_CNTL_ZOOM											GENMASK(3, 0)			 // Enlarge n input pixels to 16, 16 stored as 0
#define	W218X_DZ_CNTL_ZOOM_SHIFT									0
#define	W218X_DZ_CNTL_MODE											GENMASK(5, 4)			 // Horizontal filter: 0 repeats pixels, 1 interpolates linearly, 2 is sharper than 1
#define	W218X_DZ_CNTL_MODE_SHIFT									4
#define	W218X_DZ_CNTL_V_FILTER										BIT(6)					 // Interpolate vertically, otherwise lines repeat
#define	W218X_DZ_CNTL_UNK7											BIT(7)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DZ_CNTL_ENABLE										BIT(8)					 // Pass the data of channel 2 through the zoom; needs the DZ_CHANNEL_SELECT value of the firmware, otherwise the output never completes
#define	W218X_DZ_CNTL_UNK9											GENMASK(31, 9)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DZ_CNTL_UNK9_SHIFT									9

/* Function unknown; the firmware writes 0x2A15 to bits 13:8 and 5:0 when it opens the JPEG codec */
#define	W218X_MMREG_C2C												0x0C2C
#define	W218X_MMREG_C2C_UNK0										GENMASK(5, 0)			 // From JPEG property 0x40000C02, default 0x15
#define	W218X_MMREG_C2C_UNK0_SHIFT									0
#define	W218X_MMREG_C2C_UNK6										GENMASK(7, 6)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MMREG_C2C_UNK6_SHIFT									6
#define	W218X_MMREG_C2C_UNK8										GENMASK(13, 8)			 // From JPEG property 0x40000C02, default 0x2A
#define	W218X_MMREG_C2C_UNK8_SHIFT									8
#define	W218X_MMREG_C2C_UNK14										GENMASK(31, 14)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MMREG_C2C_UNK14_SHIFT									14

/* No register of its own: reads return JM_CONTROL (ati-host reset table) */
#define	W218X_MMREG_C40												0x0C40
#define	W218X_MMREG_C40_JM_CONTROL									GENMASK(31, 0)			 // Reads JM_CONTROL
#define	W218X_MMREG_C40_JM_CONTROL_SHIFT							0

/* No register of its own: reads return JM_CONTROL (ati-host reset table) */
#define	W218X_MMREG_C48												0x0C48
#define	W218X_MMREG_C48_JM_CONTROL									GENMASK(31, 0)			 // Reads JM_CONTROL
#define	W218X_MMREG_C48_JM_CONTROL_SHIFT							0

/* No register of its own: reads return JM_CONTROL (ati-host reset table) */
#define	W218X_MMREG_C50												0x0C50
#define	W218X_MMREG_C50_JM_CONTROL									GENMASK(31, 0)			 // Reads JM_CONTROL
#define	W218X_MMREG_C50_JM_CONTROL_SHIFT							0

/* No register of its own: reads return JM_CONTROL (ati-host reset table) */
#define	W218X_MMREG_C58												0x0C58
#define	W218X_MMREG_C58_JM_CONTROL									GENMASK(31, 0)			 // Reads JM_CONTROL
#define	W218X_MMREG_C58_JM_CONTROL_SHIFT							0

/* I2C master control and status */
#define	W218X_I2C_CNTL_0											0x0F08
#define	W218X_I2C_CNTL_0_I2C_DONE									BIT(0)					 // Transfer done
#define	W218X_I2C_CNTL_0_I2C_NACK									BIT(1)					 // Slave did not acknowledge
#define	W218X_I2C_CNTL_0_I2C_HALT									BIT(2)					 // Transfer halted on timeout
#define	W218X_I2C_CNTL_0_UNK3										GENMASK(4, 3)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_I2C_CNTL_0_UNK3_SHIFT									3
#define	W218X_I2C_CNTL_0_I2C_SOFT_RST								BIT(5)					 // Reset the I2C master and the FIFO indexes, reads 0
#define	W218X_I2C_CNTL_0_I2C_DRIVE_EN								BIT(6)					 // Drive SCL actively
#define	W218X_I2C_CNTL_0_I2C_DRIVE_SEL								BIT(7)					 // SCL drive selection
#define	W218X_I2C_CNTL_0_I2C_START									BIT(8)					 // Send a start condition
#define	W218X_I2C_CNTL_0_I2C_STOP									BIT(9)					 // Send a stop condition
#define	W218X_I2C_CNTL_0_I2C_RECEIVE								BIT(10)					 // Read from the slave
#define	W218X_I2C_CNTL_0_I2C_ABORT									BIT(11)					 // Stop the running transfer, I2C_DONE follows
#define	W218X_I2C_CNTL_0_I2C_GO										BIT(12)					 // Start the transfer, clears together with the status bit at its end
#define	W218X_I2C_CNTL_0_UNK13										GENMASK(15, 13)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_I2C_CNTL_0_UNK13_SHIFT								13
#define	W218X_I2C_CNTL_0_I2C_PRESCALE								GENMASK(31, 16)			 // An SCL period is 4 * bits 7:0 * bits 15:8 SCLK clocks
#define	W218X_I2C_CNTL_0_I2C_PRESCALE_SHIFT							16

/* I2C transfer lengths */
#define	W218X_I2C_CNTL_1											0x0F0C
#define	W218X_I2C_CNTL_1_I2C_DATA_COUNT								GENMASK(4, 0)			 // Data bytes, 1 to 15; 0 never ends, 16 to 18 work as 15
#define	W218X_I2C_CNTL_1_I2C_DATA_COUNT_SHIFT						0
#define	W218X_I2C_CNTL_1_UNK5										GENMASK(7, 5)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_I2C_CNTL_1_UNK5_SHIFT									5
#define	W218X_I2C_CNTL_1_I2C_ADDR_COUNT								GENMASK(10, 8)			 // Address bytes
#define	W218X_I2C_CNTL_1_I2C_ADDR_COUNT_SHIFT						8
#define	W218X_I2C_CNTL_1_UNK11										GENMASK(15, 11)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_I2C_CNTL_1_UNK11_SHIFT								11
#define	W218X_I2C_CNTL_1_I2C_SEL									BIT(16)					 // Marvin map; writable on the W2182
#define	W218X_I2C_CNTL_1_UNK17										GENMASK(18, 17)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_I2C_CNTL_1_UNK17_SHIFT								17
#define	W218X_I2C_CNTL_1_I2C_ACK_WAIT								BIT(19)					 // Marvin map; writable on the W2182
#define	W218X_I2C_CNTL_1_I2C_ACK_COUNT								GENMASK(23, 20)			 // Marvin map; writable on the W2182
#define	W218X_I2C_CNTL_1_I2C_ACK_COUNT_SHIFT						20
#define	W218X_I2C_CNTL_1_I2C_TIME_LIMIT								GENMASK(31, 24)			 // Transfer timeout
#define	W218X_I2C_CNTL_1_I2C_TIME_LIMIT_SHIFT						24

/* I2C data FIFO */
#define	W218X_I2C_DATA												0x0F10
#define	W218X_I2C_DATA_I2C_DATA										GENMASK(7, 0)			 // Next byte of the 16-byte FIFO; the host has separate read and write indexes, the end of a transfer resets them
#define	W218X_I2C_DATA_I2C_DATA_SHIFT								0
#define	W218X_I2C_DATA_UNK8											GENMASK(31, 8)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_I2C_DATA_UNK8_SHIFT									8

/* I2C pad control */
#define	W218X_I2C_PAD												0x0F18
#define	W218X_I2C_PAD_I2C_SRN										BIT(0)					 // Marvin map; writable on the W2182
#define	W218X_I2C_PAD_I2C_SRP										BIT(1)					 // Marvin map; writable on the W2182
#define	W218X_I2C_PAD_I2C_SP										GENMASK(5, 2)			 // Marvin map; writable on the W2182
#define	W218X_I2C_PAD_I2C_SP_SHIFT									2
#define	W218X_I2C_PAD_I2C_SN										GENMASK(9, 6)			 // Marvin map; writable on the W2182
#define	W218X_I2C_PAD_I2C_SN_SHIFT									6
#define	W218X_I2C_PAD_I2C_SCHMEN									BIT(10)					 // Marvin map; writable on the W2182
#define	W218X_I2C_PAD_UNK11											BIT(11)					 // Writable, reset 0
#define	W218X_I2C_PAD_UNK12											GENMASK(31, 12)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_I2C_PAD_UNK12_SHIFT									12

/* Reads 0 from the host; from the DSP only bit 26 (DSP 0: bit 14) keeps a written value; it neither reflects nor changes GEN_INT_STATUS, INT_STATUS or the doorbell */
#define	W218X_DSP0_CTRL_UNK00										0x1000
#define	W218X_DSP0_CTRL_UNK00_UNK0									GENMASK(13, 0)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP0_CTRL_UNK00_UNK0_SHIFT							0
#define	W218X_DSP0_CTRL_UNK00_UNK14									BIT(14)					 // DSP 0 block: keeps a value written by the DSP; the host reads 0
#define	W218X_DSP0_CTRL_UNK00_UNK15									GENMASK(25, 15)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP0_CTRL_UNK00_UNK15_SHIFT							15
#define	W218X_DSP0_CTRL_UNK00_UNK26									BIT(26)					 // DSP 1 block: keeps a value written by the DSP; the host reads 0
#define	W218X_DSP0_CTRL_UNK00_UNK27									GENMASK(31, 27)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP0_CTRL_UNK00_UNK27_SHIFT							27

/* No writable bits */
#define	W218X_DSP0_CTRL_UNK04										0x1004
#define	W218X_DSP0_CTRL_UNK04_UNK0									GENMASK(31, 0)			 // No writable bits
#define	W218X_DSP0_CTRL_UNK04_UNK0_SHIFT							0

/* Host interrupt enables; an enabled event latches GEN_INT_STATUS bit 14 (DSP 0) or 26 (DSP 1) */
#define	W218X_DSP0_CTRL_INT_ENABLE									0x1008
#define	W218X_DSP0_CTRL_INT_ENABLE_UNMAPPED_ACCESS					BIT(0)					 // Latch the host interrupt on INT_STATUS.UNMAPPED_ACCESS
#define	W218X_DSP0_CTRL_INT_ENABLE_MEMORY_READ						BIT(1)					 // Latch the host interrupt on INT_STATUS.MEMORY_READ
#define	W218X_DSP0_CTRL_INT_ENABLE_MEMORY_WRITE						BIT(2)					 // Latch the host interrupt on INT_STATUS.MEMORY_WRITE
#define	W218X_DSP0_CTRL_INT_ENABLE_UNK3								BIT(3)					 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP0_CTRL_INT_ENABLE_DOORBELL							BIT(4)					 // Latch the host interrupt on a non-zero DOORBELL write
#define	W218X_DSP0_CTRL_INT_ENABLE_UNK1C_ZERO						BIT(5)					 // Latch the host interrupt on INT_STATUS.UNK1C_ZERO
#define	W218X_DSP0_CTRL_INT_ENABLE_UNK6								GENMASK(31, 6)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP0_CTRL_INT_ENABLE_UNK6_SHIFT						6

/* Host interrupt status; write 1 to clear, from the host or the DSP */
#define	W218X_DSP0_CTRL_INT_STATUS									0x100C
#define	W218X_DSP0_CTRL_INT_STATUS_UNMAPPED_ACCESS					BIT(0)					 // The core accessed an address without a register or memory, for example 0x9FFD0010
#define	W218X_DSP0_CTRL_INT_STATUS_MEMORY_READ						BIT(1)					 // The core fetched or loaded from ATI memory; register accesses do not count
#define	W218X_DSP0_CTRL_INT_STATUS_MEMORY_WRITE						BIT(2)					 // The core stored to ATI memory; register accesses do not count
#define	W218X_DSP0_CTRL_INT_STATUS_UNK3								BIT(3)					 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP0_CTRL_INT_STATUS_DOORBELL							BIT(4)					 // A non-zero write to DOORBELL happened
#define	W218X_DSP0_CTRL_INT_STATUS_UNK1C_ZERO						BIT(5)					 // Set by UNK1C.UNK8 = 0; stays set until 1 is written with a non-zero UNK8
#define	W218X_DSP0_CTRL_INT_STATUS_UNK6								GENMASK(31, 6)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP0_CTRL_INT_STATUS_UNK6_SHIFT						6

/* Software interrupt word; a non-zero write from the DSP or the host stores it and sets INT_STATUS.DOORBELL */
#define	W218X_DSP0_CTRL_DOORBELL									0x1010
#define	W218X_DSP0_CTRL_DOORBELL_VALUE								GENMASK(31, 0)			 // Last value written
#define	W218X_DSP0_CTRL_DOORBELL_VALUE_SHIFT						0

/* Core run control */
#define	W218X_DSP0_CTRL_RUN											0x1014
#define	W218X_DSP0_CTRL_RUN_RUN										BIT(0)					 // 0 freezes the core, 1 runs it; out of reset with RUN 0 the core waits at the reset vector
#define	W218X_DSP0_CTRL_RUN_UNK1									BIT(1)					 // Writable, no visible effect
#define	W218X_DSP0_CTRL_RUN_HALT									BIT(2)					 // Stop the core even with RUN set; resumes in place only when RUN was cleared with it, with RUN set a pending bus access never completes and the core hangs until a reset
#define	W218X_DSP0_CTRL_RUN_UNK3									GENMASK(31, 3)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP0_CTRL_RUN_UNK3_SHIFT								3

/* Read-only status; bits 8, 2:0 read 1 */
#define	W218X_DSP0_CTRL_UNK18										0x1018
#define	W218X_DSP0_CTRL_UNK18_UNK0									GENMASK(2, 0)			 // Reads 1 after host writes of ones or zeros
#define	W218X_DSP0_CTRL_UNK18_UNK0_SHIFT							0
#define	W218X_DSP0_CTRL_UNK18_UNK3									GENMASK(7, 3)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP0_CTRL_UNK18_UNK3_SHIFT							3
#define	W218X_DSP0_CTRL_UNK18_UNK8									BIT(8)					 // Reads 1 after host writes of ones or zeros
#define	W218X_DSP0_CTRL_UNK18_UNK9									GENMASK(15, 9)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP0_CTRL_UNK18_UNK9_SHIFT							9
#define	W218X_DSP0_CTRL_UNK18_RELEASED								BIT(16)					 // 0 in reset and while RUN.HALT is set, 1 otherwise
#define	W218X_DSP0_CTRL_UNK18_UNK17									GENMASK(19, 17)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP0_CTRL_UNK18_UNK17_SHIFT							17
#define	W218X_DSP0_CTRL_UNK18_UNK20									GENMASK(22, 20)			 // Changes while the core runs or is frozen by RUN
#define	W218X_DSP0_CTRL_UNK18_UNK20_SHIFT							20
#define	W218X_DSP0_CTRL_UNK18_UNK23									GENMASK(31, 23)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP0_CTRL_UNK18_UNK23_SHIFT							23

/* Writable, reset 0xFF0F; doorbells, semaphores and mailbox writes do not change it */
#define	W218X_DSP0_CTRL_UNK1C										0x101C
#define	W218X_DSP0_CTRL_UNK1C_UNK0									GENMASK(4, 0)			 // Writable, function unknown
#define	W218X_DSP0_CTRL_UNK1C_UNK0_SHIFT							0
#define	W218X_DSP0_CTRL_UNK1C_UNK5									GENMASK(7, 5)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP0_CTRL_UNK1C_UNK5_SHIFT							5
#define	W218X_DSP0_CTRL_UNK1C_UNK8									GENMASK(15, 8)			 // INT_STATUS.UNK1C_ZERO is set while this field is 0
#define	W218X_DSP0_CTRL_UNK1C_UNK8_SHIFT							8
#define	W218X_DSP0_CTRL_UNK1C_UNK16									GENMASK(31, 16)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP0_CTRL_UNK1C_UNK16_SHIFT							16

/* Plain 32-bit storage; the firmware passes shared block addresses and message masks here */
#define	W218X_DSP0_MAILBOX(n)										(0x1020 + ((n) * 0x4))
#define	W218X_DSP0_MAILBOX_DATA										GENMASK(31, 0)
#define	W218X_DSP0_MAILBOX_DATA_SHIFT								0

/* Cacheable window 0 (DSP 0x60xxxxxx): base in ATI memory */
#define	W218X_DSP0_PMB_CACHE_OFFSET0								0x1040
#define	W218X_DSP0_PMB_CACHE_OFFSET0_UNK0							GENMASK(2, 0)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP0_PMB_CACHE_OFFSET0_UNK0_SHIFT						0
#define	W218X_DSP0_PMB_CACHE_OFFSET0_ADDR							GENMASK(23, 3)			 // Base address bits 23:3
#define	W218X_DSP0_PMB_CACHE_OFFSET0_ADDR_SHIFT						3
#define	W218X_DSP0_PMB_CACHE_OFFSET0_UNK24							GENMASK(31, 24)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP0_PMB_CACHE_OFFSET0_UNK24_SHIFT					24

/* Cacheable window 0 size; accesses are not checked against it */
#define	W218X_DSP0_PMB_CACHE_SIZE0									0x1044
#define	W218X_DSP0_PMB_CACHE_SIZE0_UNK0								GENMASK(2, 0)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP0_PMB_CACHE_SIZE0_UNK0_SHIFT						0
#define	W218X_DSP0_PMB_CACHE_SIZE0_SIZE								GENMASK(23, 3)			 // Size bits 23:3
#define	W218X_DSP0_PMB_CACHE_SIZE0_SIZE_SHIFT						3
#define	W218X_DSP0_PMB_CACHE_SIZE0_UNK24							GENMASK(31, 24)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP0_PMB_CACHE_SIZE0_UNK24_SHIFT						24

/* Cacheable window 1 (DSP 0x61xxxxxx): base in ATI memory */
#define	W218X_DSP0_PMB_CACHE_OFFSET1								0x1048
#define	W218X_DSP0_PMB_CACHE_OFFSET1_UNK0							GENMASK(2, 0)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP0_PMB_CACHE_OFFSET1_UNK0_SHIFT						0
#define	W218X_DSP0_PMB_CACHE_OFFSET1_ADDR							GENMASK(23, 3)			 // Base address bits 23:3
#define	W218X_DSP0_PMB_CACHE_OFFSET1_ADDR_SHIFT						3
#define	W218X_DSP0_PMB_CACHE_OFFSET1_UNK24							GENMASK(31, 24)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP0_PMB_CACHE_OFFSET1_UNK24_SHIFT					24

/* Cacheable window 1 size; accesses are not checked against it */
#define	W218X_DSP0_PMB_CACHE_SIZE1									0x104C
#define	W218X_DSP0_PMB_CACHE_SIZE1_UNK0								GENMASK(2, 0)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP0_PMB_CACHE_SIZE1_UNK0_SHIFT						0
#define	W218X_DSP0_PMB_CACHE_SIZE1_SIZE								GENMASK(23, 3)			 // Size bits 23:3
#define	W218X_DSP0_PMB_CACHE_SIZE1_SIZE_SHIFT						3
#define	W218X_DSP0_PMB_CACHE_SIZE1_UNK24							GENMASK(31, 24)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP0_PMB_CACHE_SIZE1_UNK24_SHIFT						24

/* Cacheable window 2 (DSP 0x62xxxxxx): base in ATI memory */
#define	W218X_DSP0_PMB_CACHE_OFFSET2								0x1050
#define	W218X_DSP0_PMB_CACHE_OFFSET2_UNK0							GENMASK(2, 0)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP0_PMB_CACHE_OFFSET2_UNK0_SHIFT						0
#define	W218X_DSP0_PMB_CACHE_OFFSET2_ADDR							GENMASK(23, 3)			 // Base address bits 23:3
#define	W218X_DSP0_PMB_CACHE_OFFSET2_ADDR_SHIFT						3
#define	W218X_DSP0_PMB_CACHE_OFFSET2_UNK24							GENMASK(31, 24)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP0_PMB_CACHE_OFFSET2_UNK24_SHIFT					24

/* Cacheable window 2 size; accesses are not checked against it */
#define	W218X_DSP0_PMB_CACHE_SIZE2									0x1054
#define	W218X_DSP0_PMB_CACHE_SIZE2_UNK0								GENMASK(2, 0)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP0_PMB_CACHE_SIZE2_UNK0_SHIFT						0
#define	W218X_DSP0_PMB_CACHE_SIZE2_SIZE								GENMASK(23, 3)			 // Size bits 23:3
#define	W218X_DSP0_PMB_CACHE_SIZE2_SIZE_SHIFT						3
#define	W218X_DSP0_PMB_CACHE_SIZE2_UNK24							GENMASK(31, 24)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP0_PMB_CACHE_SIZE2_UNK24_SHIFT						24

/* Cacheable window 3 (DSP 0x63xxxxxx): base in ATI memory */
#define	W218X_DSP0_PMB_CACHE_OFFSET3								0x1058
#define	W218X_DSP0_PMB_CACHE_OFFSET3_UNK0							GENMASK(2, 0)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP0_PMB_CACHE_OFFSET3_UNK0_SHIFT						0
#define	W218X_DSP0_PMB_CACHE_OFFSET3_ADDR							GENMASK(23, 3)			 // Base address bits 23:3
#define	W218X_DSP0_PMB_CACHE_OFFSET3_ADDR_SHIFT						3
#define	W218X_DSP0_PMB_CACHE_OFFSET3_UNK24							GENMASK(31, 24)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP0_PMB_CACHE_OFFSET3_UNK24_SHIFT					24

/* Cacheable window 3 size; accesses are not checked against it */
#define	W218X_DSP0_PMB_CACHE_SIZE3									0x105C
#define	W218X_DSP0_PMB_CACHE_SIZE3_UNK0								GENMASK(2, 0)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP0_PMB_CACHE_SIZE3_UNK0_SHIFT						0
#define	W218X_DSP0_PMB_CACHE_SIZE3_SIZE								GENMASK(23, 3)			 // Size bits 23:3
#define	W218X_DSP0_PMB_CACHE_SIZE3_SIZE_SHIFT						3
#define	W218X_DSP0_PMB_CACHE_SIZE3_UNK24							GENMASK(31, 24)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP0_PMB_CACHE_SIZE3_UNK24_SHIFT						24

/* Non-cacheable window 0 (DSP 0x8xxxxxxx, 0xAxxxxxxx): base in ATI memory */
#define	W218X_DSP0_PMB_NONCACHE_OFFSET0								0x1060
#define	W218X_DSP0_PMB_NONCACHE_OFFSET0_UNK0						GENMASK(2, 0)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP0_PMB_NONCACHE_OFFSET0_UNK0_SHIFT					0
#define	W218X_DSP0_PMB_NONCACHE_OFFSET0_ADDR						GENMASK(23, 3)			 // Base address bits 23:3
#define	W218X_DSP0_PMB_NONCACHE_OFFSET0_ADDR_SHIFT					3
#define	W218X_DSP0_PMB_NONCACHE_OFFSET0_UNK24						GENMASK(31, 24)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP0_PMB_NONCACHE_OFFSET0_UNK24_SHIFT					24

/* Non-cacheable window 0 size; accesses are not checked against it */
#define	W218X_DSP0_PMB_NONCACHE_SIZE0								0x1064
#define	W218X_DSP0_PMB_NONCACHE_SIZE0_UNK0							GENMASK(2, 0)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP0_PMB_NONCACHE_SIZE0_UNK0_SHIFT					0
#define	W218X_DSP0_PMB_NONCACHE_SIZE0_SIZE							GENMASK(23, 3)			 // Size bits 23:3
#define	W218X_DSP0_PMB_NONCACHE_SIZE0_SIZE_SHIFT					3
#define	W218X_DSP0_PMB_NONCACHE_SIZE0_UNK24							GENMASK(31, 24)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP0_PMB_NONCACHE_SIZE0_UNK24_SHIFT					24

/* Non-cacheable window 1 (DSP 0xCxxxxxxx, 0xExxxxxxx): base in ATI memory */
#define	W218X_DSP0_PMB_NONCACHE_OFFSET1								0x1068
#define	W218X_DSP0_PMB_NONCACHE_OFFSET1_UNK0						GENMASK(2, 0)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP0_PMB_NONCACHE_OFFSET1_UNK0_SHIFT					0
#define	W218X_DSP0_PMB_NONCACHE_OFFSET1_ADDR						GENMASK(23, 3)			 // Base address bits 23:3
#define	W218X_DSP0_PMB_NONCACHE_OFFSET1_ADDR_SHIFT					3
#define	W218X_DSP0_PMB_NONCACHE_OFFSET1_UNK24						GENMASK(31, 24)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP0_PMB_NONCACHE_OFFSET1_UNK24_SHIFT					24

/* Non-cacheable window 1 size; accesses are not checked against it */
#define	W218X_DSP0_PMB_NONCACHE_SIZE1								0x106C
#define	W218X_DSP0_PMB_NONCACHE_SIZE1_UNK0							GENMASK(2, 0)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP0_PMB_NONCACHE_SIZE1_UNK0_SHIFT					0
#define	W218X_DSP0_PMB_NONCACHE_SIZE1_SIZE							GENMASK(23, 3)			 // Size bits 23:3
#define	W218X_DSP0_PMB_NONCACHE_SIZE1_SIZE_SHIFT					3
#define	W218X_DSP0_PMB_NONCACHE_SIZE1_UNK24							GENMASK(31, 24)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP0_PMB_NONCACHE_SIZE1_UNK24_SHIFT					24

/* Stretches every DSP access through the bridge; the firmware writes 1 (no delay) */
#define	W218X_DSP0_PMB_ACCESS_DELAY									0x107C
#define	W218X_DSP0_PMB_ACCESS_DELAY_DELAY0							GENMASK(9, 0)			 // Values above 8 add about 5 cycles per unit to a memory load, 2 to a store or block read
#define	W218X_DSP0_PMB_ACCESS_DELAY_DELAY0_SHIFT					0
#define	W218X_DSP0_PMB_ACCESS_DELAY_UNK10							GENMASK(19, 10)			 // Writable, no visible effect
#define	W218X_DSP0_PMB_ACCESS_DELAY_UNK10_SHIFT						10
#define	W218X_DSP0_PMB_ACCESS_DELAY_DELAY1							GENMASK(29, 20)			 // Same effect as DELAY0
#define	W218X_DSP0_PMB_ACCESS_DELAY_DELAY1_SHIFT					20
#define	W218X_DSP0_PMB_ACCESS_DELAY_UNK30							GENMASK(31, 30)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP0_PMB_ACCESS_DELAY_UNK30_SHIFT						30

/* A read returns the state and takes the semaphore; a write with bit 0 = 0 releases it */
#define	W218X_DSP0_SEMAPHORE(n)										(0x1080 + ((n) * 0x4))
#define	W218X_DSP0_SEMAPHORE_LOCKED									BIT(0)					 // The semaphore was already taken
#define	W218X_DSP0_SEMAPHORE_UNK1									GENMASK(31, 1)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP0_SEMAPHORE_UNK1_SHIFT								1

/* Read-only trace status: depends on the pipeline position (0x048, 0x188, 0x3C8 at PC +0, +3, +6 of a loop), not on the destination register */
#define	W218X_DSP0_DEBUG_UNK00										0x10C0
#define	W218X_DSP0_DEBUG_UNK00_UNK0									GENMASK(31, 0)			 // Trace status
#define	W218X_DSP0_DEBUG_UNK00_UNK0_SHIFT							0

/* Read-only value of the last register write (trace port data), held while the core is frozen */
#define	W218X_DSP0_DEBUG_TRACE_DATA									0x10C4
#define	W218X_DSP0_DEBUG_TRACE_DATA_DATA							GENMASK(31, 0)			 // Value of the last register write
#define	W218X_DSP0_DEBUG_TRACE_DATA_DATA_SHIFT						0

/* Read-only fetch-stage PC; 0 in reset, 0x60000180 when released but stopped */
#define	W218X_DSP0_DEBUG_PC_FETCH									0x10C8
#define	W218X_DSP0_DEBUG_PC_FETCH_PC								GENMASK(31, 0)
#define	W218X_DSP0_DEBUG_PC_FETCH_PC_SHIFT							0

/* Read-only, constant in reset and while frozen */
#define	W218X_DSP0_DEBUG_UNK20										0x10E0
#define	W218X_DSP0_DEBUG_UNK20_INST									GENMASK(7, 0)			 // First byte of the instruction at PC_EXECUTE; 0xF0 at a taken-jump target
#define	W218X_DSP0_DEBUG_UNK20_INST_SHIFT							0
#define	W218X_DSP0_DEBUG_UNK20_UNK8									GENMASK(31, 8)			 // Depends on the PC position, not on the instruction
#define	W218X_DSP0_DEBUG_UNK20_UNK8_SHIFT							8

/* Read-only PC of a later pipeline stage */
#define	W218X_DSP0_DEBUG_PC_EXECUTE									0x10E4
#define	W218X_DSP0_DEBUG_PC_EXECUTE_PC								GENMASK(31, 0)
#define	W218X_DSP0_DEBUG_PC_EXECUTE_PC_SHIFT						0

/* Read-only ATI memory address of the current fetch */
#define	W218X_DSP0_DEBUG_FETCH_ADDR									0x10F0
#define	W218X_DSP0_DEBUG_FETCH_ADDR_ADDR							GENMASK(31, 0)
#define	W218X_DSP0_DEBUG_FETCH_ADDR_ADDR_SHIFT						0

/* Read-only, changes while the core runs */
#define	W218X_DSP0_DEBUG_UNK34										0x10F4
#define	W218X_DSP0_DEBUG_UNK34_UNK0									GENMASK(1, 0)			 // Reads 1 after host writes of ones or zeros
#define	W218X_DSP0_DEBUG_UNK34_UNK0_SHIFT							0
#define	W218X_DSP0_DEBUG_UNK34_UNK2									GENMASK(7, 2)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP0_DEBUG_UNK34_UNK2_SHIFT							2
#define	W218X_DSP0_DEBUG_UNK34_READ_COUNT							GENMASK(10, 8)			 // Increments on every host read of this word, wrapping after 7
#define	W218X_DSP0_DEBUG_UNK34_READ_COUNT_SHIFT						8
#define	W218X_DSP0_DEBUG_UNK34_UNK11								BIT(11)					 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP0_DEBUG_UNK34_UNK12								GENMASK(14, 12)			 // Changes between freezes of the core
#define	W218X_DSP0_DEBUG_UNK34_UNK12_SHIFT							12
#define	W218X_DSP0_DEBUG_UNK34_UNK15								GENMASK(31, 15)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP0_DEBUG_UNK34_UNK15_SHIFT							15

/* Read-only address of the last bus transaction, fetch or data */
#define	W218X_DSP0_DEBUG_BUS_ADDR									0x10F8
#define	W218X_DSP0_DEBUG_BUS_ADDR_ADDR								GENMASK(31, 0)
#define	W218X_DSP0_DEBUG_BUS_ADDR_ADDR_SHIFT						0

/* Writable, reset 0xFF000010; changes nothing in the other DEBUG words */
#define	W218X_DSP0_DEBUG_UNK3C										0x10FC
#define	W218X_DSP0_DEBUG_UNK3C_UNK0									GENMASK(31, 0)			 // Writable, reset 0xFF000010
#define	W218X_DSP0_DEBUG_UNK3C_UNK0_SHIFT							0

/* 100 us timer counter, counts the PLL_32 output; the firmware writes 0 to restart it */
#define	W218X_TIMER_COUNT											0x1108
#define	W218X_TIMER_COUNT_COUNT										GENMASK(31, 0)
#define	W218X_TIMER_COUNT_COUNT_SHIFT								0

/* 100 us timer period in timer clocks - 1 (ati_configure_timer_period_us) */
#define	W218X_TIMER_PERIOD											0x110C
#define	W218X_TIMER_PERIOD_PERIOD									GENMASK(31, 0)
#define	W218X_TIMER_PERIOD_PERIOD_SHIFT								0

/* 100 us timer control */
#define	W218X_TIMER_CNTL											0x1114
#define	W218X_TIMER_CNTL_TIMER_EN									BIT(0)
#define	W218X_TIMER_CNTL_UNK1										GENMASK(31, 1)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_TIMER_CNTL_UNK1_SHIFT									1

/* Reads 0 from the host; from the DSP only bit 26 (DSP 0: bit 14) keeps a written value; it neither reflects nor changes GEN_INT_STATUS, INT_STATUS or the doorbell */
#define	W218X_DSP1_CTRL_UNK00										0x1200
#define	W218X_DSP1_CTRL_UNK00_UNK0									GENMASK(13, 0)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP1_CTRL_UNK00_UNK0_SHIFT							0
#define	W218X_DSP1_CTRL_UNK00_UNK14									BIT(14)					 // DSP 0 block: keeps a value written by the DSP; the host reads 0
#define	W218X_DSP1_CTRL_UNK00_UNK15									GENMASK(25, 15)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP1_CTRL_UNK00_UNK15_SHIFT							15
#define	W218X_DSP1_CTRL_UNK00_UNK26									BIT(26)					 // DSP 1 block: keeps a value written by the DSP; the host reads 0
#define	W218X_DSP1_CTRL_UNK00_UNK27									GENMASK(31, 27)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP1_CTRL_UNK00_UNK27_SHIFT							27

/* No writable bits */
#define	W218X_DSP1_CTRL_UNK04										0x1204
#define	W218X_DSP1_CTRL_UNK04_UNK0									GENMASK(31, 0)			 // No writable bits
#define	W218X_DSP1_CTRL_UNK04_UNK0_SHIFT							0

/* Host interrupt enables; an enabled event latches GEN_INT_STATUS bit 14 (DSP 0) or 26 (DSP 1) */
#define	W218X_DSP1_CTRL_INT_ENABLE									0x1208
#define	W218X_DSP1_CTRL_INT_ENABLE_UNMAPPED_ACCESS					BIT(0)					 // Latch the host interrupt on INT_STATUS.UNMAPPED_ACCESS
#define	W218X_DSP1_CTRL_INT_ENABLE_MEMORY_READ						BIT(1)					 // Latch the host interrupt on INT_STATUS.MEMORY_READ
#define	W218X_DSP1_CTRL_INT_ENABLE_MEMORY_WRITE						BIT(2)					 // Latch the host interrupt on INT_STATUS.MEMORY_WRITE
#define	W218X_DSP1_CTRL_INT_ENABLE_UNK3								BIT(3)					 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP1_CTRL_INT_ENABLE_DOORBELL							BIT(4)					 // Latch the host interrupt on a non-zero DOORBELL write
#define	W218X_DSP1_CTRL_INT_ENABLE_UNK1C_ZERO						BIT(5)					 // Latch the host interrupt on INT_STATUS.UNK1C_ZERO
#define	W218X_DSP1_CTRL_INT_ENABLE_UNK6								GENMASK(31, 6)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP1_CTRL_INT_ENABLE_UNK6_SHIFT						6

/* Host interrupt status; write 1 to clear, from the host or the DSP */
#define	W218X_DSP1_CTRL_INT_STATUS									0x120C
#define	W218X_DSP1_CTRL_INT_STATUS_UNMAPPED_ACCESS					BIT(0)					 // The core accessed an address without a register or memory, for example 0x9FFD0010
#define	W218X_DSP1_CTRL_INT_STATUS_MEMORY_READ						BIT(1)					 // The core fetched or loaded from ATI memory; register accesses do not count
#define	W218X_DSP1_CTRL_INT_STATUS_MEMORY_WRITE						BIT(2)					 // The core stored to ATI memory; register accesses do not count
#define	W218X_DSP1_CTRL_INT_STATUS_UNK3								BIT(3)					 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP1_CTRL_INT_STATUS_DOORBELL							BIT(4)					 // A non-zero write to DOORBELL happened
#define	W218X_DSP1_CTRL_INT_STATUS_UNK1C_ZERO						BIT(5)					 // Set by UNK1C.UNK8 = 0; stays set until 1 is written with a non-zero UNK8
#define	W218X_DSP1_CTRL_INT_STATUS_UNK6								GENMASK(31, 6)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP1_CTRL_INT_STATUS_UNK6_SHIFT						6

/* Software interrupt word; a non-zero write from the DSP or the host stores it and sets INT_STATUS.DOORBELL */
#define	W218X_DSP1_CTRL_DOORBELL									0x1210
#define	W218X_DSP1_CTRL_DOORBELL_VALUE								GENMASK(31, 0)			 // Last value written
#define	W218X_DSP1_CTRL_DOORBELL_VALUE_SHIFT						0

/* Core run control */
#define	W218X_DSP1_CTRL_RUN											0x1214
#define	W218X_DSP1_CTRL_RUN_RUN										BIT(0)					 // 0 freezes the core, 1 runs it; out of reset with RUN 0 the core waits at the reset vector
#define	W218X_DSP1_CTRL_RUN_UNK1									BIT(1)					 // Writable, no visible effect
#define	W218X_DSP1_CTRL_RUN_HALT									BIT(2)					 // Stop the core even with RUN set; resumes in place only when RUN was cleared with it, with RUN set a pending bus access never completes and the core hangs until a reset
#define	W218X_DSP1_CTRL_RUN_UNK3									GENMASK(31, 3)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP1_CTRL_RUN_UNK3_SHIFT								3

/* Read-only status; bits 8, 2:0 read 1 */
#define	W218X_DSP1_CTRL_UNK18										0x1218
#define	W218X_DSP1_CTRL_UNK18_UNK0									GENMASK(2, 0)			 // Reads 1 after host writes of ones or zeros
#define	W218X_DSP1_CTRL_UNK18_UNK0_SHIFT							0
#define	W218X_DSP1_CTRL_UNK18_UNK3									GENMASK(7, 3)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP1_CTRL_UNK18_UNK3_SHIFT							3
#define	W218X_DSP1_CTRL_UNK18_UNK8									BIT(8)					 // Reads 1 after host writes of ones or zeros
#define	W218X_DSP1_CTRL_UNK18_UNK9									GENMASK(15, 9)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP1_CTRL_UNK18_UNK9_SHIFT							9
#define	W218X_DSP1_CTRL_UNK18_RELEASED								BIT(16)					 // 0 in reset and while RUN.HALT is set, 1 otherwise
#define	W218X_DSP1_CTRL_UNK18_UNK17									GENMASK(19, 17)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP1_CTRL_UNK18_UNK17_SHIFT							17
#define	W218X_DSP1_CTRL_UNK18_UNK20									GENMASK(22, 20)			 // Changes while the core runs or is frozen by RUN
#define	W218X_DSP1_CTRL_UNK18_UNK20_SHIFT							20
#define	W218X_DSP1_CTRL_UNK18_UNK23									GENMASK(31, 23)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP1_CTRL_UNK18_UNK23_SHIFT							23

/* Writable, reset 0xFF0F; doorbells, semaphores and mailbox writes do not change it */
#define	W218X_DSP1_CTRL_UNK1C										0x121C
#define	W218X_DSP1_CTRL_UNK1C_UNK0									GENMASK(4, 0)			 // Writable, function unknown
#define	W218X_DSP1_CTRL_UNK1C_UNK0_SHIFT							0
#define	W218X_DSP1_CTRL_UNK1C_UNK5									GENMASK(7, 5)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP1_CTRL_UNK1C_UNK5_SHIFT							5
#define	W218X_DSP1_CTRL_UNK1C_UNK8									GENMASK(15, 8)			 // INT_STATUS.UNK1C_ZERO is set while this field is 0
#define	W218X_DSP1_CTRL_UNK1C_UNK8_SHIFT							8
#define	W218X_DSP1_CTRL_UNK1C_UNK16									GENMASK(31, 16)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP1_CTRL_UNK1C_UNK16_SHIFT							16

/* Plain 32-bit storage; the firmware passes shared block addresses and message masks here */
#define	W218X_DSP1_MAILBOX(n)										(0x1220 + ((n) * 0x4))
#define	W218X_DSP1_MAILBOX_DATA										GENMASK(31, 0)
#define	W218X_DSP1_MAILBOX_DATA_SHIFT								0

/* Cacheable window 0 (DSP 0x60xxxxxx): base in ATI memory */
#define	W218X_DSP1_PMB_CACHE_OFFSET0								0x1240
#define	W218X_DSP1_PMB_CACHE_OFFSET0_UNK0							GENMASK(2, 0)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP1_PMB_CACHE_OFFSET0_UNK0_SHIFT						0
#define	W218X_DSP1_PMB_CACHE_OFFSET0_ADDR							GENMASK(23, 3)			 // Base address bits 23:3
#define	W218X_DSP1_PMB_CACHE_OFFSET0_ADDR_SHIFT						3
#define	W218X_DSP1_PMB_CACHE_OFFSET0_UNK24							GENMASK(31, 24)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP1_PMB_CACHE_OFFSET0_UNK24_SHIFT					24

/* Cacheable window 0 size; accesses are not checked against it */
#define	W218X_DSP1_PMB_CACHE_SIZE0									0x1244
#define	W218X_DSP1_PMB_CACHE_SIZE0_UNK0								GENMASK(2, 0)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP1_PMB_CACHE_SIZE0_UNK0_SHIFT						0
#define	W218X_DSP1_PMB_CACHE_SIZE0_SIZE								GENMASK(23, 3)			 // Size bits 23:3
#define	W218X_DSP1_PMB_CACHE_SIZE0_SIZE_SHIFT						3
#define	W218X_DSP1_PMB_CACHE_SIZE0_UNK24							GENMASK(31, 24)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP1_PMB_CACHE_SIZE0_UNK24_SHIFT						24

/* Cacheable window 1 (DSP 0x61xxxxxx): base in ATI memory */
#define	W218X_DSP1_PMB_CACHE_OFFSET1								0x1248
#define	W218X_DSP1_PMB_CACHE_OFFSET1_UNK0							GENMASK(2, 0)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP1_PMB_CACHE_OFFSET1_UNK0_SHIFT						0
#define	W218X_DSP1_PMB_CACHE_OFFSET1_ADDR							GENMASK(23, 3)			 // Base address bits 23:3
#define	W218X_DSP1_PMB_CACHE_OFFSET1_ADDR_SHIFT						3
#define	W218X_DSP1_PMB_CACHE_OFFSET1_UNK24							GENMASK(31, 24)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP1_PMB_CACHE_OFFSET1_UNK24_SHIFT					24

/* Cacheable window 1 size; accesses are not checked against it */
#define	W218X_DSP1_PMB_CACHE_SIZE1									0x124C
#define	W218X_DSP1_PMB_CACHE_SIZE1_UNK0								GENMASK(2, 0)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP1_PMB_CACHE_SIZE1_UNK0_SHIFT						0
#define	W218X_DSP1_PMB_CACHE_SIZE1_SIZE								GENMASK(23, 3)			 // Size bits 23:3
#define	W218X_DSP1_PMB_CACHE_SIZE1_SIZE_SHIFT						3
#define	W218X_DSP1_PMB_CACHE_SIZE1_UNK24							GENMASK(31, 24)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP1_PMB_CACHE_SIZE1_UNK24_SHIFT						24

/* Cacheable window 2 (DSP 0x62xxxxxx): base in ATI memory */
#define	W218X_DSP1_PMB_CACHE_OFFSET2								0x1250
#define	W218X_DSP1_PMB_CACHE_OFFSET2_UNK0							GENMASK(2, 0)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP1_PMB_CACHE_OFFSET2_UNK0_SHIFT						0
#define	W218X_DSP1_PMB_CACHE_OFFSET2_ADDR							GENMASK(23, 3)			 // Base address bits 23:3
#define	W218X_DSP1_PMB_CACHE_OFFSET2_ADDR_SHIFT						3
#define	W218X_DSP1_PMB_CACHE_OFFSET2_UNK24							GENMASK(31, 24)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP1_PMB_CACHE_OFFSET2_UNK24_SHIFT					24

/* Cacheable window 2 size; accesses are not checked against it */
#define	W218X_DSP1_PMB_CACHE_SIZE2									0x1254
#define	W218X_DSP1_PMB_CACHE_SIZE2_UNK0								GENMASK(2, 0)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP1_PMB_CACHE_SIZE2_UNK0_SHIFT						0
#define	W218X_DSP1_PMB_CACHE_SIZE2_SIZE								GENMASK(23, 3)			 // Size bits 23:3
#define	W218X_DSP1_PMB_CACHE_SIZE2_SIZE_SHIFT						3
#define	W218X_DSP1_PMB_CACHE_SIZE2_UNK24							GENMASK(31, 24)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP1_PMB_CACHE_SIZE2_UNK24_SHIFT						24

/* Cacheable window 3 (DSP 0x63xxxxxx): base in ATI memory */
#define	W218X_DSP1_PMB_CACHE_OFFSET3								0x1258
#define	W218X_DSP1_PMB_CACHE_OFFSET3_UNK0							GENMASK(2, 0)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP1_PMB_CACHE_OFFSET3_UNK0_SHIFT						0
#define	W218X_DSP1_PMB_CACHE_OFFSET3_ADDR							GENMASK(23, 3)			 // Base address bits 23:3
#define	W218X_DSP1_PMB_CACHE_OFFSET3_ADDR_SHIFT						3
#define	W218X_DSP1_PMB_CACHE_OFFSET3_UNK24							GENMASK(31, 24)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP1_PMB_CACHE_OFFSET3_UNK24_SHIFT					24

/* Cacheable window 3 size; accesses are not checked against it */
#define	W218X_DSP1_PMB_CACHE_SIZE3									0x125C
#define	W218X_DSP1_PMB_CACHE_SIZE3_UNK0								GENMASK(2, 0)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP1_PMB_CACHE_SIZE3_UNK0_SHIFT						0
#define	W218X_DSP1_PMB_CACHE_SIZE3_SIZE								GENMASK(23, 3)			 // Size bits 23:3
#define	W218X_DSP1_PMB_CACHE_SIZE3_SIZE_SHIFT						3
#define	W218X_DSP1_PMB_CACHE_SIZE3_UNK24							GENMASK(31, 24)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP1_PMB_CACHE_SIZE3_UNK24_SHIFT						24

/* Non-cacheable window 0 (DSP 0x8xxxxxxx, 0xAxxxxxxx): base in ATI memory */
#define	W218X_DSP1_PMB_NONCACHE_OFFSET0								0x1260
#define	W218X_DSP1_PMB_NONCACHE_OFFSET0_UNK0						GENMASK(2, 0)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP1_PMB_NONCACHE_OFFSET0_UNK0_SHIFT					0
#define	W218X_DSP1_PMB_NONCACHE_OFFSET0_ADDR						GENMASK(23, 3)			 // Base address bits 23:3
#define	W218X_DSP1_PMB_NONCACHE_OFFSET0_ADDR_SHIFT					3
#define	W218X_DSP1_PMB_NONCACHE_OFFSET0_UNK24						GENMASK(31, 24)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP1_PMB_NONCACHE_OFFSET0_UNK24_SHIFT					24

/* Non-cacheable window 0 size; accesses are not checked against it */
#define	W218X_DSP1_PMB_NONCACHE_SIZE0								0x1264
#define	W218X_DSP1_PMB_NONCACHE_SIZE0_UNK0							GENMASK(2, 0)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP1_PMB_NONCACHE_SIZE0_UNK0_SHIFT					0
#define	W218X_DSP1_PMB_NONCACHE_SIZE0_SIZE							GENMASK(23, 3)			 // Size bits 23:3
#define	W218X_DSP1_PMB_NONCACHE_SIZE0_SIZE_SHIFT					3
#define	W218X_DSP1_PMB_NONCACHE_SIZE0_UNK24							GENMASK(31, 24)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP1_PMB_NONCACHE_SIZE0_UNK24_SHIFT					24

/* Non-cacheable window 1 (DSP 0xCxxxxxxx, 0xExxxxxxx): base in ATI memory */
#define	W218X_DSP1_PMB_NONCACHE_OFFSET1								0x1268
#define	W218X_DSP1_PMB_NONCACHE_OFFSET1_UNK0						GENMASK(2, 0)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP1_PMB_NONCACHE_OFFSET1_UNK0_SHIFT					0
#define	W218X_DSP1_PMB_NONCACHE_OFFSET1_ADDR						GENMASK(23, 3)			 // Base address bits 23:3
#define	W218X_DSP1_PMB_NONCACHE_OFFSET1_ADDR_SHIFT					3
#define	W218X_DSP1_PMB_NONCACHE_OFFSET1_UNK24						GENMASK(31, 24)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP1_PMB_NONCACHE_OFFSET1_UNK24_SHIFT					24

/* Non-cacheable window 1 size; accesses are not checked against it */
#define	W218X_DSP1_PMB_NONCACHE_SIZE1								0x126C
#define	W218X_DSP1_PMB_NONCACHE_SIZE1_UNK0							GENMASK(2, 0)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP1_PMB_NONCACHE_SIZE1_UNK0_SHIFT					0
#define	W218X_DSP1_PMB_NONCACHE_SIZE1_SIZE							GENMASK(23, 3)			 // Size bits 23:3
#define	W218X_DSP1_PMB_NONCACHE_SIZE1_SIZE_SHIFT					3
#define	W218X_DSP1_PMB_NONCACHE_SIZE1_UNK24							GENMASK(31, 24)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP1_PMB_NONCACHE_SIZE1_UNK24_SHIFT					24

/* Stretches every DSP access through the bridge; the firmware writes 1 (no delay) */
#define	W218X_DSP1_PMB_ACCESS_DELAY									0x127C
#define	W218X_DSP1_PMB_ACCESS_DELAY_DELAY0							GENMASK(9, 0)			 // Values above 8 add about 5 cycles per unit to a memory load, 2 to a store or block read
#define	W218X_DSP1_PMB_ACCESS_DELAY_DELAY0_SHIFT					0
#define	W218X_DSP1_PMB_ACCESS_DELAY_UNK10							GENMASK(19, 10)			 // Writable, no visible effect
#define	W218X_DSP1_PMB_ACCESS_DELAY_UNK10_SHIFT						10
#define	W218X_DSP1_PMB_ACCESS_DELAY_DELAY1							GENMASK(29, 20)			 // Same effect as DELAY0
#define	W218X_DSP1_PMB_ACCESS_DELAY_DELAY1_SHIFT					20
#define	W218X_DSP1_PMB_ACCESS_DELAY_UNK30							GENMASK(31, 30)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP1_PMB_ACCESS_DELAY_UNK30_SHIFT						30

/* A read returns the state and takes the semaphore; a write with bit 0 = 0 releases it */
#define	W218X_DSP1_SEMAPHORE(n)										(0x1280 + ((n) * 0x4))
#define	W218X_DSP1_SEMAPHORE_LOCKED									BIT(0)					 // The semaphore was already taken
#define	W218X_DSP1_SEMAPHORE_UNK1									GENMASK(31, 1)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP1_SEMAPHORE_UNK1_SHIFT								1

/* Read-only trace status: depends on the pipeline position (0x048, 0x188, 0x3C8 at PC +0, +3, +6 of a loop), not on the destination register */
#define	W218X_DSP1_DEBUG_UNK00										0x12C0
#define	W218X_DSP1_DEBUG_UNK00_UNK0									GENMASK(31, 0)			 // Trace status
#define	W218X_DSP1_DEBUG_UNK00_UNK0_SHIFT							0

/* Read-only value of the last register write (trace port data), held while the core is frozen */
#define	W218X_DSP1_DEBUG_TRACE_DATA									0x12C4
#define	W218X_DSP1_DEBUG_TRACE_DATA_DATA							GENMASK(31, 0)			 // Value of the last register write
#define	W218X_DSP1_DEBUG_TRACE_DATA_DATA_SHIFT						0

/* Read-only fetch-stage PC; 0 in reset, 0x60000180 when released but stopped */
#define	W218X_DSP1_DEBUG_PC_FETCH									0x12C8
#define	W218X_DSP1_DEBUG_PC_FETCH_PC								GENMASK(31, 0)
#define	W218X_DSP1_DEBUG_PC_FETCH_PC_SHIFT							0

/* Read-only, constant in reset and while frozen */
#define	W218X_DSP1_DEBUG_UNK20										0x12E0
#define	W218X_DSP1_DEBUG_UNK20_INST									GENMASK(7, 0)			 // First byte of the instruction at PC_EXECUTE; 0xF0 at a taken-jump target
#define	W218X_DSP1_DEBUG_UNK20_INST_SHIFT							0
#define	W218X_DSP1_DEBUG_UNK20_UNK8									GENMASK(31, 8)			 // Depends on the PC position, not on the instruction
#define	W218X_DSP1_DEBUG_UNK20_UNK8_SHIFT							8

/* Read-only PC of a later pipeline stage */
#define	W218X_DSP1_DEBUG_PC_EXECUTE									0x12E4
#define	W218X_DSP1_DEBUG_PC_EXECUTE_PC								GENMASK(31, 0)
#define	W218X_DSP1_DEBUG_PC_EXECUTE_PC_SHIFT						0

/* Read-only ATI memory address of the current fetch */
#define	W218X_DSP1_DEBUG_FETCH_ADDR									0x12F0
#define	W218X_DSP1_DEBUG_FETCH_ADDR_ADDR							GENMASK(31, 0)
#define	W218X_DSP1_DEBUG_FETCH_ADDR_ADDR_SHIFT						0

/* Read-only, changes while the core runs */
#define	W218X_DSP1_DEBUG_UNK34										0x12F4
#define	W218X_DSP1_DEBUG_UNK34_UNK0									GENMASK(1, 0)			 // Reads 1 after host writes of ones or zeros
#define	W218X_DSP1_DEBUG_UNK34_UNK0_SHIFT							0
#define	W218X_DSP1_DEBUG_UNK34_UNK2									GENMASK(7, 2)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP1_DEBUG_UNK34_UNK2_SHIFT							2
#define	W218X_DSP1_DEBUG_UNK34_READ_COUNT							GENMASK(10, 8)			 // Increments on every host read of this word, wrapping after 7
#define	W218X_DSP1_DEBUG_UNK34_READ_COUNT_SHIFT						8
#define	W218X_DSP1_DEBUG_UNK34_UNK11								BIT(11)					 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP1_DEBUG_UNK34_UNK12								GENMASK(14, 12)			 // Changes between freezes of the core
#define	W218X_DSP1_DEBUG_UNK34_UNK12_SHIFT							12
#define	W218X_DSP1_DEBUG_UNK34_UNK15								GENMASK(31, 15)			 // Reads 0 after host writes of ones or zeros
#define	W218X_DSP1_DEBUG_UNK34_UNK15_SHIFT							15

/* Read-only address of the last bus transaction, fetch or data */
#define	W218X_DSP1_DEBUG_BUS_ADDR									0x12F8
#define	W218X_DSP1_DEBUG_BUS_ADDR_ADDR								GENMASK(31, 0)
#define	W218X_DSP1_DEBUG_BUS_ADDR_ADDR_SHIFT						0

/* Writable, reset 0xFF000010; changes nothing in the other DEBUG words */
#define	W218X_DSP1_DEBUG_UNK3C										0x12FC
#define	W218X_DSP1_DEBUG_UNK3C_UNK0									GENMASK(31, 0)			 // Writable, reset 0xFF000010
#define	W218X_DSP1_DEBUG_UNK3C_UNK0_SHIFT							0

/* VIP channel configuration */
#define	W218X_RTDMA_VIP_BUF											0x1308
#define	W218X_RTDMA_VIP_BUF_NUM_OF_BUF								GENMASK(1, 0)			 // Marvin map; writable on the W2182
#define	W218X_RTDMA_VIP_BUF_NUM_OF_BUF_SHIFT						0
#define	W218X_RTDMA_VIP_BUF_START_BUF								GENMASK(3, 2)			 // Marvin map; writable on the W2182
#define	W218X_RTDMA_VIP_BUF_START_BUF_SHIFT							2
#define	W218X_RTDMA_VIP_BUF_NUM_OF_PLANES							GENMASK(5, 4)			 // Marvin map; writable on the W2182
#define	W218X_RTDMA_VIP_BUF_NUM_OF_PLANES_SHIFT						4
#define	W218X_RTDMA_VIP_BUF_NUM_OF_PLANES_PACKED					0x0
#define	W218X_RTDMA_VIP_BUF_NUM_OF_PLANES_PLANAR					0x20
#define	W218X_RTDMA_VIP_BUF_BUF_FORMAT								GENMASK(7, 6)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VIP_BUF_BUF_FORMAT_SHIFT						6
#define	W218X_RTDMA_VIP_BUF_BUF_FORMAT_YUV422						0x0
#define	W218X_RTDMA_VIP_BUF_BUF_FORMAT_YUV420						0x40
#define	W218X_RTDMA_VIP_BUF_BUF_FORMAT_RGB16						0x80
#define	W218X_RTDMA_VIP_BUF_BUF_FORMAT_RGB8							0xC0
#define	W218X_RTDMA_VIP_BUF_Y_ONLY_LINE								BIT(8)					 // Marvin map; writable on the W2182
#define	W218X_RTDMA_VIP_BUF_MIRROR									BIT(9)					 // Marvin map; writable on the W2182
#define	W218X_RTDMA_VIP_BUF_UNK10									BIT(10)					 // Writable, reset 0
#define	W218X_RTDMA_VIP_BUF_UNK11									GENMASK(12, 11)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VIP_BUF_UNK11_SHIFT								11
#define	W218X_RTDMA_VIP_BUF_SKIP_BUSY								BIT(13)					 // Fill only buffers that are free in BUF_STATUS.BUSY; with all four busy the frame is dropped (ati-vip)
#define	W218X_RTDMA_VIP_BUF_UNK14									BIT(14)					 // Writable, reset 0
#define	W218X_RTDMA_VIP_BUF_BUSY_INIT								GENMASK(18, 15)			 // Buffers that become busy with the first filled one; the firmware marks buffers 2 and 3
#define	W218X_RTDMA_VIP_BUF_BUSY_INIT_SHIFT							15
#define	W218X_RTDMA_VIP_BUF_UNK19									GENMASK(31, 19)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VIP_BUF_UNK19_SHIFT								19

/* Buffer 0 Y plane address */
#define	W218X_RTDMA_VIP_BUF0_Y_PNTR									0x130C
#define	W218X_RTDMA_VIP_BUF0_Y_PNTR_PNTR							GENMASK(23, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VIP_BUF0_Y_PNTR_PNTR_SHIFT						0
#define	W218X_RTDMA_VIP_BUF0_Y_PNTR_UNK24							GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VIP_BUF0_Y_PNTR_UNK24_SHIFT						24

/* Buffer 0 U plane address */
#define	W218X_RTDMA_VIP_BUF0_U_PNTR									0x1310
#define	W218X_RTDMA_VIP_BUF0_U_PNTR_PNTR							GENMASK(23, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VIP_BUF0_U_PNTR_PNTR_SHIFT						0
#define	W218X_RTDMA_VIP_BUF0_U_PNTR_UNK24							GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VIP_BUF0_U_PNTR_UNK24_SHIFT						24

/* Buffer 0 V plane address */
#define	W218X_RTDMA_VIP_BUF0_V_PNTR									0x1314
#define	W218X_RTDMA_VIP_BUF0_V_PNTR_PNTR							GENMASK(23, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VIP_BUF0_V_PNTR_PNTR_SHIFT						0
#define	W218X_RTDMA_VIP_BUF0_V_PNTR_UNK24							GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VIP_BUF0_V_PNTR_UNK24_SHIFT						24

/* Buffer 1 Y plane address */
#define	W218X_RTDMA_VIP_BUF1_Y_PNTR									0x1318
#define	W218X_RTDMA_VIP_BUF1_Y_PNTR_PNTR							GENMASK(23, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VIP_BUF1_Y_PNTR_PNTR_SHIFT						0
#define	W218X_RTDMA_VIP_BUF1_Y_PNTR_UNK24							GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VIP_BUF1_Y_PNTR_UNK24_SHIFT						24

/* Buffer 1 U plane address */
#define	W218X_RTDMA_VIP_BUF1_U_PNTR									0x131C
#define	W218X_RTDMA_VIP_BUF1_U_PNTR_PNTR							GENMASK(23, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VIP_BUF1_U_PNTR_PNTR_SHIFT						0
#define	W218X_RTDMA_VIP_BUF1_U_PNTR_UNK24							GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VIP_BUF1_U_PNTR_UNK24_SHIFT						24

/* Buffer 1 V plane address */
#define	W218X_RTDMA_VIP_BUF1_V_PNTR									0x1320
#define	W218X_RTDMA_VIP_BUF1_V_PNTR_PNTR							GENMASK(23, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VIP_BUF1_V_PNTR_PNTR_SHIFT						0
#define	W218X_RTDMA_VIP_BUF1_V_PNTR_UNK24							GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VIP_BUF1_V_PNTR_UNK24_SHIFT						24

/* Buffer 2 Y plane address */
#define	W218X_RTDMA_VIP_BUF2_Y_PNTR									0x1324
#define	W218X_RTDMA_VIP_BUF2_Y_PNTR_PNTR							GENMASK(23, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VIP_BUF2_Y_PNTR_PNTR_SHIFT						0
#define	W218X_RTDMA_VIP_BUF2_Y_PNTR_UNK24							GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VIP_BUF2_Y_PNTR_UNK24_SHIFT						24

/* Buffer 2 U plane address */
#define	W218X_RTDMA_VIP_BUF2_U_PNTR									0x1328
#define	W218X_RTDMA_VIP_BUF2_U_PNTR_PNTR							GENMASK(23, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VIP_BUF2_U_PNTR_PNTR_SHIFT						0
#define	W218X_RTDMA_VIP_BUF2_U_PNTR_UNK24							GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VIP_BUF2_U_PNTR_UNK24_SHIFT						24

/* Buffer 2 V plane address */
#define	W218X_RTDMA_VIP_BUF2_V_PNTR									0x132C
#define	W218X_RTDMA_VIP_BUF2_V_PNTR_PNTR							GENMASK(23, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VIP_BUF2_V_PNTR_PNTR_SHIFT						0
#define	W218X_RTDMA_VIP_BUF2_V_PNTR_UNK24							GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VIP_BUF2_V_PNTR_UNK24_SHIFT						24

/* Buffer 3 Y plane address */
#define	W218X_RTDMA_VIP_BUF3_Y_PNTR									0x1330
#define	W218X_RTDMA_VIP_BUF3_Y_PNTR_PNTR							GENMASK(23, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VIP_BUF3_Y_PNTR_PNTR_SHIFT						0
#define	W218X_RTDMA_VIP_BUF3_Y_PNTR_UNK24							GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VIP_BUF3_Y_PNTR_UNK24_SHIFT						24

/* Buffer 3 U plane address */
#define	W218X_RTDMA_VIP_BUF3_U_PNTR									0x1334
#define	W218X_RTDMA_VIP_BUF3_U_PNTR_PNTR							GENMASK(23, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VIP_BUF3_U_PNTR_PNTR_SHIFT						0
#define	W218X_RTDMA_VIP_BUF3_U_PNTR_UNK24							GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VIP_BUF3_U_PNTR_UNK24_SHIFT						24

/* Buffer 3 V plane address */
#define	W218X_RTDMA_VIP_BUF3_V_PNTR									0x1338
#define	W218X_RTDMA_VIP_BUF3_V_PNTR_PNTR							GENMASK(23, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VIP_BUF3_V_PNTR_PNTR_SHIFT						0
#define	W218X_RTDMA_VIP_BUF3_V_PNTR_UNK24							GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VIP_BUF3_V_PNTR_UNK24_SHIFT						24

/* Pitch */
#define	W218X_RTDMA_VIP_BUF_PITCH									0x133C
#define	W218X_RTDMA_VIP_BUF_PITCH_PITCH								GENMASK(12, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VIP_BUF_PITCH_PITCH_SHIFT						0
#define	W218X_RTDMA_VIP_BUF_PITCH_UNK13								GENMASK(31, 13)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VIP_BUF_PITCH_UNK13_SHIFT						13

/* Plane size minus 1 */
#define	W218X_RTDMA_VIP_PLANE_SIZE									0x1340
#define	W218X_RTDMA_VIP_PLANE_SIZE_PLANE_HSIZE						GENMASK(11, 0)			 // Marvin map; writable on the W2182
#define	W218X_RTDMA_VIP_PLANE_SIZE_PLANE_HSIZE_SHIFT				0
#define	W218X_RTDMA_VIP_PLANE_SIZE_UNK12							GENMASK(15, 12)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VIP_PLANE_SIZE_UNK12_SHIFT						12
#define	W218X_RTDMA_VIP_PLANE_SIZE_PLANE_VSIZE						GENMASK(27, 16)			 // Marvin map; writable on the W2182
#define	W218X_RTDMA_VIP_PLANE_SIZE_PLANE_VSIZE_SHIFT				16
#define	W218X_RTDMA_VIP_PLANE_SIZE_UNK28							GENMASK(31, 28)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VIP_PLANE_SIZE_UNK28_SHIFT						28

/* Block count minus 1 */
#define	W218X_RTDMA_VIP_BLOCK_SIZE									0x1344
#define	W218X_RTDMA_VIP_BLOCK_SIZE_BLOCK_HSIZE						GENMASK(11, 0)			 // Marvin map; writable on the W2182
#define	W218X_RTDMA_VIP_BLOCK_SIZE_BLOCK_HSIZE_SHIFT				0
#define	W218X_RTDMA_VIP_BLOCK_SIZE_UNK12							GENMASK(15, 12)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VIP_BLOCK_SIZE_UNK12_SHIFT						12
#define	W218X_RTDMA_VIP_BLOCK_SIZE_BLOCK_VSIZE						GENMASK(27, 16)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_RTDMA_VIP_BLOCK_SIZE_BLOCK_VSIZE_SHIFT				16
#define	W218X_RTDMA_VIP_BLOCK_SIZE_UNK28							GENMASK(31, 28)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VIP_BLOCK_SIZE_UNK28_SHIFT						28

/* Watermark */
#define	W218X_RTDMA_VIP_WATERMARK									0x1348
#define	W218X_RTDMA_VIP_WATERMARK_WATERMARK							GENMASK(7, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VIP_WATERMARK_WATERMARK_SHIFT					0
#define	W218X_RTDMA_VIP_WATERMARK_UNK8								GENMASK(31, 8)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VIP_WATERMARK_UNK8_SHIFT						8

/* Interrupt control */
#define	W218X_RTDMA_VIP_INT_CNTRL									0x134C
#define	W218X_RTDMA_VIP_INT_CNTRL_INT_EN							BIT(0)					 // Marvin map; writable on the W2182
#define	W218X_RTDMA_VIP_INT_CNTRL_INT_NUM_OF_BUF					GENMASK(2, 1)			 // Marvin map; writable on the W2182
#define	W218X_RTDMA_VIP_INT_CNTRL_INT_NUM_OF_BUF_SHIFT				1
#define	W218X_RTDMA_VIP_INT_CNTRL_UNK3								GENMASK(7, 3)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VIP_INT_CNTRL_UNK3_SHIFT						3
#define	W218X_RTDMA_VIP_INT_CNTRL_UNK8								BIT(8)					 // Writable, reset 0
#define	W218X_RTDMA_VIP_INT_CNTRL_UNK9								GENMASK(31, 9)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VIP_INT_CNTRL_UNK9_SHIFT						9

/* Status; writing 1 acknowledges */
#define	W218X_RTDMA_VIP_STA_ACK										0x1350
#define	W218X_RTDMA_VIP_STA_ACK_INT_STA								BIT(0)					 // A buffer is finished; set without INT_CNTRL.INT_EN too
#define	W218X_RTDMA_VIP_STA_ACK_BUF0_STA							BIT(1)					 // Buffer 0 finished
#define	W218X_RTDMA_VIP_STA_ACK_BUF1_STA							BIT(2)					 // Buffer 1 finished
#define	W218X_RTDMA_VIP_STA_ACK_BUF2_STA							BIT(3)					 // Buffer 2 finished
#define	W218X_RTDMA_VIP_STA_ACK_BUF3_STA							BIT(4)					 // Buffer 3 finished
#define	W218X_RTDMA_VIP_STA_ACK_INT_BUF								GENMASK(6, 5)			 // Buffer finished last
#define	W218X_RTDMA_VIP_STA_ACK_INT_BUF_SHIFT						5
#define	W218X_RTDMA_VIP_STA_ACK_INT_TAG								BIT(7)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_RTDMA_VIP_STA_ACK_IDLE								BIT(8)					 // Channel idle
#define	W218X_RTDMA_VIP_STA_ACK_BUF_DONE							BIT(9)					 // Set with every finished buffer; the firmware acknowledges it apart from the other bits
#define	W218X_RTDMA_VIP_STA_ACK_UNK10								BIT(10)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VIP_STA_ACK_FRAME_COUNT							GENMASK(15, 11)			 // Buffers finished since the channel reset, wraps
#define	W218X_RTDMA_VIP_STA_ACK_FRAME_COUNT_SHIFT					11
#define	W218X_RTDMA_VIP_STA_ACK_UNK16								GENMASK(31, 16)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VIP_STA_ACK_UNK16_SHIFT							16

/* VP write channel configuration */
#define	W218X_RTDMA_VP_WR_BUF										0x1354
#define	W218X_RTDMA_VP_WR_BUF_NUM_OF_BUF							GENMASK(1, 0)			 // Marvin map; writable on the W2182
#define	W218X_RTDMA_VP_WR_BUF_NUM_OF_BUF_SHIFT						0
#define	W218X_RTDMA_VP_WR_BUF_START_BUF								GENMASK(3, 2)			 // Marvin map; writable on the W2182
#define	W218X_RTDMA_VP_WR_BUF_START_BUF_SHIFT						2
#define	W218X_RTDMA_VP_WR_BUF_NUM_OF_PLANES							GENMASK(5, 4)			 // Marvin map; writable on the W2182
#define	W218X_RTDMA_VP_WR_BUF_NUM_OF_PLANES_SHIFT					4
#define	W218X_RTDMA_VP_WR_BUF_NUM_OF_PLANES_PACKED					0x0
#define	W218X_RTDMA_VP_WR_BUF_NUM_OF_PLANES_PLANAR					0x20
#define	W218X_RTDMA_VP_WR_BUF_BUF_FORMAT							GENMASK(7, 6)			 // Marvin map; writable on the W2182
#define	W218X_RTDMA_VP_WR_BUF_BUF_FORMAT_SHIFT						6
#define	W218X_RTDMA_VP_WR_BUF_BUF_FORMAT_YUV422						0x0
#define	W218X_RTDMA_VP_WR_BUF_BUF_FORMAT_YUV420						0x40
#define	W218X_RTDMA_VP_WR_BUF_BUF_FORMAT_RGB16						0x80
#define	W218X_RTDMA_VP_WR_BUF_BUF_FORMAT_RGB8						0xC0
#define	W218X_RTDMA_VP_WR_BUF_Y_ONLY_LINE							BIT(8)					 // Marvin map; writable on the W2182
#define	W218X_RTDMA_VP_WR_BUF_MIRROR								BIT(9)					 // Marvin map; writable on the W2182
#define	W218X_RTDMA_VP_WR_BUF_UNK10									GENMASK(12, 10)			 // Writable, reset 0x0
#define	W218X_RTDMA_VP_WR_BUF_UNK10_SHIFT							10
#define	W218X_RTDMA_VP_WR_BUF_SKIP_BUSY								BIT(13)					 // Selects the DSP buffer handshake; changes an image started by RTDMA_CNTL.START only together with DROP_BUSY
#define	W218X_RTDMA_VP_WR_BUF_DROP_BUSY								BIT(14)					 // With SKIP_BUSY: drop the image when all four buffers are busy, otherwise it goes to START_BUF even if that one is busy (ati-vip)
#define	W218X_RTDMA_VP_WR_BUF_BUSY_INIT								GENMASK(18, 15)			 // Buffers that become busy with the first filled one; the firmware marks buffers 2 and 3
#define	W218X_RTDMA_VP_WR_BUF_BUSY_INIT_SHIFT						15
#define	W218X_RTDMA_VP_WR_BUF_UNK19									GENMASK(31, 19)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_WR_BUF_UNK19_SHIFT							19

/* Buffer 0 Y plane address */
#define	W218X_RTDMA_VP_WR_BUF0_Y_PNTR								0x1358
#define	W218X_RTDMA_VP_WR_BUF0_Y_PNTR_PNTR							GENMASK(23, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VP_WR_BUF0_Y_PNTR_PNTR_SHIFT					0
#define	W218X_RTDMA_VP_WR_BUF0_Y_PNTR_UNK24							GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_WR_BUF0_Y_PNTR_UNK24_SHIFT					24

/* Buffer 0 U plane address */
#define	W218X_RTDMA_VP_WR_BUF0_U_PNTR								0x135C
#define	W218X_RTDMA_VP_WR_BUF0_U_PNTR_PNTR							GENMASK(23, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VP_WR_BUF0_U_PNTR_PNTR_SHIFT					0
#define	W218X_RTDMA_VP_WR_BUF0_U_PNTR_UNK24							GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_WR_BUF0_U_PNTR_UNK24_SHIFT					24

/* Buffer 0 V plane address */
#define	W218X_RTDMA_VP_WR_BUF0_V_PNTR								0x1360
#define	W218X_RTDMA_VP_WR_BUF0_V_PNTR_PNTR							GENMASK(23, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VP_WR_BUF0_V_PNTR_PNTR_SHIFT					0
#define	W218X_RTDMA_VP_WR_BUF0_V_PNTR_UNK24							GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_WR_BUF0_V_PNTR_UNK24_SHIFT					24

/* Buffer 1 Y plane address */
#define	W218X_RTDMA_VP_WR_BUF1_Y_PNTR								0x1364
#define	W218X_RTDMA_VP_WR_BUF1_Y_PNTR_PNTR							GENMASK(23, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VP_WR_BUF1_Y_PNTR_PNTR_SHIFT					0
#define	W218X_RTDMA_VP_WR_BUF1_Y_PNTR_UNK24							GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_WR_BUF1_Y_PNTR_UNK24_SHIFT					24

/* Buffer 1 U plane address */
#define	W218X_RTDMA_VP_WR_BUF1_U_PNTR								0x1368
#define	W218X_RTDMA_VP_WR_BUF1_U_PNTR_PNTR							GENMASK(23, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VP_WR_BUF1_U_PNTR_PNTR_SHIFT					0
#define	W218X_RTDMA_VP_WR_BUF1_U_PNTR_UNK24							GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_WR_BUF1_U_PNTR_UNK24_SHIFT					24

/* Buffer 1 V plane address */
#define	W218X_RTDMA_VP_WR_BUF1_V_PNTR								0x136C
#define	W218X_RTDMA_VP_WR_BUF1_V_PNTR_PNTR							GENMASK(23, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VP_WR_BUF1_V_PNTR_PNTR_SHIFT					0
#define	W218X_RTDMA_VP_WR_BUF1_V_PNTR_UNK24							GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_WR_BUF1_V_PNTR_UNK24_SHIFT					24

/* Buffer 2 Y plane address */
#define	W218X_RTDMA_VP_WR_BUF2_Y_PNTR								0x1370
#define	W218X_RTDMA_VP_WR_BUF2_Y_PNTR_PNTR							GENMASK(23, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VP_WR_BUF2_Y_PNTR_PNTR_SHIFT					0
#define	W218X_RTDMA_VP_WR_BUF2_Y_PNTR_UNK24							GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_WR_BUF2_Y_PNTR_UNK24_SHIFT					24

/* Buffer 2 U plane address */
#define	W218X_RTDMA_VP_WR_BUF2_U_PNTR								0x1374
#define	W218X_RTDMA_VP_WR_BUF2_U_PNTR_PNTR							GENMASK(23, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VP_WR_BUF2_U_PNTR_PNTR_SHIFT					0
#define	W218X_RTDMA_VP_WR_BUF2_U_PNTR_UNK24							GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_WR_BUF2_U_PNTR_UNK24_SHIFT					24

/* Buffer 2 V plane address */
#define	W218X_RTDMA_VP_WR_BUF2_V_PNTR								0x1378
#define	W218X_RTDMA_VP_WR_BUF2_V_PNTR_PNTR							GENMASK(23, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VP_WR_BUF2_V_PNTR_PNTR_SHIFT					0
#define	W218X_RTDMA_VP_WR_BUF2_V_PNTR_UNK24							GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_WR_BUF2_V_PNTR_UNK24_SHIFT					24

/* Buffer 3 Y plane address */
#define	W218X_RTDMA_VP_WR_BUF3_Y_PNTR								0x137C
#define	W218X_RTDMA_VP_WR_BUF3_Y_PNTR_PNTR							GENMASK(23, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VP_WR_BUF3_Y_PNTR_PNTR_SHIFT					0
#define	W218X_RTDMA_VP_WR_BUF3_Y_PNTR_UNK24							GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_WR_BUF3_Y_PNTR_UNK24_SHIFT					24

/* Buffer 3 U plane address */
#define	W218X_RTDMA_VP_WR_BUF3_U_PNTR								0x1380
#define	W218X_RTDMA_VP_WR_BUF3_U_PNTR_PNTR							GENMASK(23, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VP_WR_BUF3_U_PNTR_PNTR_SHIFT					0
#define	W218X_RTDMA_VP_WR_BUF3_U_PNTR_UNK24							GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_WR_BUF3_U_PNTR_UNK24_SHIFT					24

/* Buffer 3 V plane address */
#define	W218X_RTDMA_VP_WR_BUF3_V_PNTR								0x1384
#define	W218X_RTDMA_VP_WR_BUF3_V_PNTR_PNTR							GENMASK(23, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VP_WR_BUF3_V_PNTR_PNTR_SHIFT					0
#define	W218X_RTDMA_VP_WR_BUF3_V_PNTR_UNK24							GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_WR_BUF3_V_PNTR_UNK24_SHIFT					24

/* Pitch */
#define	W218X_RTDMA_VP_WR_BUF_PITCH									0x1388
#define	W218X_RTDMA_VP_WR_BUF_PITCH_PITCH							GENMASK(12, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VP_WR_BUF_PITCH_PITCH_SHIFT						0
#define	W218X_RTDMA_VP_WR_BUF_PITCH_UNK13							GENMASK(31, 13)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_WR_BUF_PITCH_UNK13_SHIFT						13

/* Plane size minus 1 */
#define	W218X_RTDMA_VP_WR_PLANE_SIZE								0x138C
#define	W218X_RTDMA_VP_WR_PLANE_SIZE_PLANE_HSIZE					GENMASK(11, 0)			 // Marvin map; writable on the W2182
#define	W218X_RTDMA_VP_WR_PLANE_SIZE_PLANE_HSIZE_SHIFT				0
#define	W218X_RTDMA_VP_WR_PLANE_SIZE_UNK12							GENMASK(15, 12)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_WR_PLANE_SIZE_UNK12_SHIFT					12
#define	W218X_RTDMA_VP_WR_PLANE_SIZE_PLANE_VSIZE					GENMASK(27, 16)			 // Marvin map; writable on the W2182
#define	W218X_RTDMA_VP_WR_PLANE_SIZE_PLANE_VSIZE_SHIFT				16
#define	W218X_RTDMA_VP_WR_PLANE_SIZE_UNK28							GENMASK(31, 28)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_WR_PLANE_SIZE_UNK28_SHIFT					28

/* Block size minus 1 */
#define	W218X_RTDMA_VP_WR_BLOCK_SIZE								0x1390
#define	W218X_RTDMA_VP_WR_BLOCK_SIZE_BLOCK_HSIZE					GENMASK(11, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VP_WR_BLOCK_SIZE_BLOCK_HSIZE_SHIFT				0
#define	W218X_RTDMA_VP_WR_BLOCK_SIZE_UNK12							GENMASK(15, 12)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_WR_BLOCK_SIZE_UNK12_SHIFT					12
#define	W218X_RTDMA_VP_WR_BLOCK_SIZE_BLOCK_VSIZE					GENMASK(27, 16)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VP_WR_BLOCK_SIZE_BLOCK_VSIZE_SHIFT				16
#define	W218X_RTDMA_VP_WR_BLOCK_SIZE_UNK28							GENMASK(31, 28)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_WR_BLOCK_SIZE_UNK28_SHIFT					28

/* Watermark */
#define	W218X_RTDMA_VP_WR_WATERMARK									0x1394
#define	W218X_RTDMA_VP_WR_WATERMARK_WATERMARK						GENMASK(7, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VP_WR_WATERMARK_WATERMARK_SHIFT					0
#define	W218X_RTDMA_VP_WR_WATERMARK_UNK8							GENMASK(31, 8)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_WR_WATERMARK_UNK8_SHIFT						8

/* Enable, bits 0 and 8 */
#define	W218X_RTDMA_VP_WR_INT_CNTRL									0x1398
#define	W218X_RTDMA_VP_WR_INT_CNTRL_INT_EN							BIT(0)					 // Marvin map; writable on the W2182
#define	W218X_RTDMA_VP_WR_INT_CNTRL_INT_NUM_OF_BUF					GENMASK(2, 1)			 // Marvin map; writable on the W2182
#define	W218X_RTDMA_VP_WR_INT_CNTRL_INT_NUM_OF_BUF_SHIFT			1
#define	W218X_RTDMA_VP_WR_INT_CNTRL_UNK3							GENMASK(7, 3)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_WR_INT_CNTRL_UNK3_SHIFT						3
#define	W218X_RTDMA_VP_WR_INT_CNTRL_UNK8							BIT(8)					 // Writable, reset 0
#define	W218X_RTDMA_VP_WR_INT_CNTRL_UNK9							GENMASK(31, 9)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_WR_INT_CNTRL_UNK9_SHIFT						9

/* Status; writing 1 acknowledges */
#define	W218X_RTDMA_VP_WR_STA_ACK									0x139C
#define	W218X_RTDMA_VP_WR_STA_ACK_INT_STA							BIT(0)					 // A buffer is finished; set without INT_CNTRL.INT_EN too
#define	W218X_RTDMA_VP_WR_STA_ACK_BUF0_STA							BIT(1)					 // Buffer 0 finished
#define	W218X_RTDMA_VP_WR_STA_ACK_BUF1_STA							BIT(2)					 // Buffer 1 finished
#define	W218X_RTDMA_VP_WR_STA_ACK_BUF2_STA							BIT(3)					 // Buffer 2 finished
#define	W218X_RTDMA_VP_WR_STA_ACK_BUF3_STA							BIT(4)					 // Buffer 3 finished
#define	W218X_RTDMA_VP_WR_STA_ACK_INT_BUF							GENMASK(6, 5)			 // Buffer finished last
#define	W218X_RTDMA_VP_WR_STA_ACK_INT_BUF_SHIFT						5
#define	W218X_RTDMA_VP_WR_STA_ACK_INT_TAG							BIT(7)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_RTDMA_VP_WR_STA_ACK_IDLE								BIT(8)					 // Channel idle
#define	W218X_RTDMA_VP_WR_STA_ACK_BUF_DONE							BIT(9)					 // Set with every finished buffer; the firmware acknowledges it apart from the other bits
#define	W218X_RTDMA_VP_WR_STA_ACK_UNK10								BIT(10)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_WR_STA_ACK_FRAME_COUNT						GENMASK(15, 11)			 // Buffers finished since the channel reset, wraps
#define	W218X_RTDMA_VP_WR_STA_ACK_FRAME_COUNT_SHIFT					11
#define	W218X_RTDMA_VP_WR_STA_ACK_UNK16								GENMASK(31, 16)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_WR_STA_ACK_UNK16_SHIFT						16

/* VP read channel configuration; bit 14 FIFO mode */
#define	W218X_RTDMA_VP_RD_BUF										0x13A0
#define	W218X_RTDMA_VP_RD_BUF_NUM_OF_BUF							GENMASK(1, 0)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_RTDMA_VP_RD_BUF_NUM_OF_BUF_SHIFT						0
#define	W218X_RTDMA_VP_RD_BUF_START_BUF								GENMASK(3, 2)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_RTDMA_VP_RD_BUF_START_BUF_SHIFT						2
#define	W218X_RTDMA_VP_RD_BUF_NUM_OF_PLANES							GENMASK(5, 4)			 // Marvin map; writable on the W2182
#define	W218X_RTDMA_VP_RD_BUF_NUM_OF_PLANES_SHIFT					4
#define	W218X_RTDMA_VP_RD_BUF_NUM_OF_PLANES_PACKED					0x0
#define	W218X_RTDMA_VP_RD_BUF_NUM_OF_PLANES_PLANAR					0x20
#define	W218X_RTDMA_VP_RD_BUF_BUF_FORMAT							GENMASK(7, 6)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VP_RD_BUF_BUF_FORMAT_SHIFT						6
#define	W218X_RTDMA_VP_RD_BUF_BUF_FORMAT_YUV422						0x0
#define	W218X_RTDMA_VP_RD_BUF_BUF_FORMAT_YUV420						0x40
#define	W218X_RTDMA_VP_RD_BUF_BUF_FORMAT_RGB16						0x80
#define	W218X_RTDMA_VP_RD_BUF_BUF_FORMAT_RGB8						0xC0
#define	W218X_RTDMA_VP_RD_BUF_Y_ONLY_LINE							BIT(8)					 // Marvin map; writable on the W2182
#define	W218X_RTDMA_VP_RD_BUF_MIRROR								BIT(9)					 // Marvin map; writable on the W2182
#define	W218X_RTDMA_VP_RD_BUF_INIT_AUTO								BIT(10)					 // Marvin map; writable on the W2182
#define	W218X_RTDMA_VP_RD_BUF_UNK11									GENMASK(12, 11)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_RD_BUF_UNK11_SHIFT							11
#define	W218X_RTDMA_VP_RD_BUF_FOLLOW_VIP							BIT(13)					 // Channels 1 and 2 process every buffer that the VIP fills, without RTDMA_CNTL.START
#define	W218X_RTDMA_VP_RD_BUF_FIFO_MODE								BIT(14)					 // Read the buffers of the VIP in turn instead of one plane
#define	W218X_RTDMA_VP_RD_BUF_UNK15									BIT(15)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_RD_BUF_UNK16									GENMASK(21, 16)			 // Reset 0x8, kept by the firmware; with 0 in FIFO_MODE two zoomed images finish per camera frame (ati-vip needs 8)
#define	W218X_RTDMA_VP_RD_BUF_UNK16_SHIFT							16
#define	W218X_RTDMA_VP_RD_BUF_UNK22									GENMASK(31, 22)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_RD_BUF_UNK22_SHIFT							22

/* Buffer 0 Y plane address */
#define	W218X_RTDMA_VP_RD_BUF0_Y_PNTR								0x13A4
#define	W218X_RTDMA_VP_RD_BUF0_Y_PNTR_PNTR							GENMASK(23, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VP_RD_BUF0_Y_PNTR_PNTR_SHIFT					0
#define	W218X_RTDMA_VP_RD_BUF0_Y_PNTR_UNK24							GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_RD_BUF0_Y_PNTR_UNK24_SHIFT					24

/* Buffer 0 U plane address */
#define	W218X_RTDMA_VP_RD_BUF0_U_PNTR								0x13A8
#define	W218X_RTDMA_VP_RD_BUF0_U_PNTR_PNTR							GENMASK(23, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VP_RD_BUF0_U_PNTR_PNTR_SHIFT					0
#define	W218X_RTDMA_VP_RD_BUF0_U_PNTR_UNK24							GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_RD_BUF0_U_PNTR_UNK24_SHIFT					24

/* Buffer 0 V plane address */
#define	W218X_RTDMA_VP_RD_BUF0_V_PNTR								0x13AC
#define	W218X_RTDMA_VP_RD_BUF0_V_PNTR_PNTR							GENMASK(23, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VP_RD_BUF0_V_PNTR_PNTR_SHIFT					0
#define	W218X_RTDMA_VP_RD_BUF0_V_PNTR_UNK24							GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_RD_BUF0_V_PNTR_UNK24_SHIFT					24

/* Buffer 1 Y plane address */
#define	W218X_RTDMA_VP_RD_BUF1_Y_PNTR								0x13B0
#define	W218X_RTDMA_VP_RD_BUF1_Y_PNTR_PNTR							GENMASK(23, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VP_RD_BUF1_Y_PNTR_PNTR_SHIFT					0
#define	W218X_RTDMA_VP_RD_BUF1_Y_PNTR_UNK24							GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_RD_BUF1_Y_PNTR_UNK24_SHIFT					24

/* Buffer 1 U plane address */
#define	W218X_RTDMA_VP_RD_BUF1_U_PNTR								0x13B4
#define	W218X_RTDMA_VP_RD_BUF1_U_PNTR_PNTR							GENMASK(23, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VP_RD_BUF1_U_PNTR_PNTR_SHIFT					0
#define	W218X_RTDMA_VP_RD_BUF1_U_PNTR_UNK24							GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_RD_BUF1_U_PNTR_UNK24_SHIFT					24

/* Buffer 1 V plane address */
#define	W218X_RTDMA_VP_RD_BUF1_V_PNTR								0x13B8
#define	W218X_RTDMA_VP_RD_BUF1_V_PNTR_PNTR							GENMASK(23, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VP_RD_BUF1_V_PNTR_PNTR_SHIFT					0
#define	W218X_RTDMA_VP_RD_BUF1_V_PNTR_UNK24							GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_RD_BUF1_V_PNTR_UNK24_SHIFT					24

/* Buffer 2 Y plane address */
#define	W218X_RTDMA_VP_RD_BUF2_Y_PNTR								0x13BC
#define	W218X_RTDMA_VP_RD_BUF2_Y_PNTR_PNTR							GENMASK(23, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VP_RD_BUF2_Y_PNTR_PNTR_SHIFT					0
#define	W218X_RTDMA_VP_RD_BUF2_Y_PNTR_UNK24							GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_RD_BUF2_Y_PNTR_UNK24_SHIFT					24

/* Buffer 2 U plane address */
#define	W218X_RTDMA_VP_RD_BUF2_U_PNTR								0x13C0
#define	W218X_RTDMA_VP_RD_BUF2_U_PNTR_PNTR							GENMASK(23, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VP_RD_BUF2_U_PNTR_PNTR_SHIFT					0
#define	W218X_RTDMA_VP_RD_BUF2_U_PNTR_UNK24							GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_RD_BUF2_U_PNTR_UNK24_SHIFT					24

/* Buffer 2 V plane address */
#define	W218X_RTDMA_VP_RD_BUF2_V_PNTR								0x13C4
#define	W218X_RTDMA_VP_RD_BUF2_V_PNTR_PNTR							GENMASK(23, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VP_RD_BUF2_V_PNTR_PNTR_SHIFT					0
#define	W218X_RTDMA_VP_RD_BUF2_V_PNTR_UNK24							GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_RD_BUF2_V_PNTR_UNK24_SHIFT					24

/* Buffer 3 Y plane address */
#define	W218X_RTDMA_VP_RD_BUF3_Y_PNTR								0x13C8
#define	W218X_RTDMA_VP_RD_BUF3_Y_PNTR_PNTR							GENMASK(23, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VP_RD_BUF3_Y_PNTR_PNTR_SHIFT					0
#define	W218X_RTDMA_VP_RD_BUF3_Y_PNTR_UNK24							GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_RD_BUF3_Y_PNTR_UNK24_SHIFT					24

/* Buffer 3 U plane address */
#define	W218X_RTDMA_VP_RD_BUF3_U_PNTR								0x13CC
#define	W218X_RTDMA_VP_RD_BUF3_U_PNTR_PNTR							GENMASK(23, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VP_RD_BUF3_U_PNTR_PNTR_SHIFT					0
#define	W218X_RTDMA_VP_RD_BUF3_U_PNTR_UNK24							GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_RD_BUF3_U_PNTR_UNK24_SHIFT					24

/* Buffer 3 V plane address */
#define	W218X_RTDMA_VP_RD_BUF3_V_PNTR								0x13D0
#define	W218X_RTDMA_VP_RD_BUF3_V_PNTR_PNTR							GENMASK(23, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VP_RD_BUF3_V_PNTR_PNTR_SHIFT					0
#define	W218X_RTDMA_VP_RD_BUF3_V_PNTR_UNK24							GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_RD_BUF3_V_PNTR_UNK24_SHIFT					24

/* Pitch */
#define	W218X_RTDMA_VP_RD_BUF_PITCH									0x13D4
#define	W218X_RTDMA_VP_RD_BUF_PITCH_PITCH							GENMASK(12, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VP_RD_BUF_PITCH_PITCH_SHIFT						0
#define	W218X_RTDMA_VP_RD_BUF_PITCH_UNK13							GENMASK(31, 13)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_RD_BUF_PITCH_UNK13_SHIFT						13

/* Plane size minus 1 */
#define	W218X_RTDMA_VP_RD_PLANE_SIZE								0x13D8
#define	W218X_RTDMA_VP_RD_PLANE_SIZE_PLANE_HSIZE					GENMASK(11, 0)			 // Marvin map; writable on the W2182
#define	W218X_RTDMA_VP_RD_PLANE_SIZE_PLANE_HSIZE_SHIFT				0
#define	W218X_RTDMA_VP_RD_PLANE_SIZE_UNK12							GENMASK(15, 12)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_RD_PLANE_SIZE_UNK12_SHIFT					12
#define	W218X_RTDMA_VP_RD_PLANE_SIZE_PLANE_VSIZE					GENMASK(27, 16)			 // Marvin map; writable on the W2182
#define	W218X_RTDMA_VP_RD_PLANE_SIZE_PLANE_VSIZE_SHIFT				16
#define	W218X_RTDMA_VP_RD_PLANE_SIZE_UNK28							GENMASK(31, 28)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_RD_PLANE_SIZE_UNK28_SHIFT					28

/* Block size minus 1 */
#define	W218X_RTDMA_VP_RD_BLOCK_SIZE								0x13DC
#define	W218X_RTDMA_VP_RD_BLOCK_SIZE_BLOCK_HSIZE					GENMASK(11, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VP_RD_BLOCK_SIZE_BLOCK_HSIZE_SHIFT				0
#define	W218X_RTDMA_VP_RD_BLOCK_SIZE_UNK12							GENMASK(15, 12)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_RD_BLOCK_SIZE_UNK12_SHIFT					12
#define	W218X_RTDMA_VP_RD_BLOCK_SIZE_BLOCK_VSIZE					GENMASK(27, 16)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VP_RD_BLOCK_SIZE_BLOCK_VSIZE_SHIFT				16
#define	W218X_RTDMA_VP_RD_BLOCK_SIZE_UNK28							GENMASK(31, 28)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_RD_BLOCK_SIZE_UNK28_SHIFT					28

/* Watermark */
#define	W218X_RTDMA_VP_RD_WATERMARK									0x13E0
#define	W218X_RTDMA_VP_RD_WATERMARK_WATERMARK						GENMASK(7, 0)			 // Marvin map; partly writable on the W2182
#define	W218X_RTDMA_VP_RD_WATERMARK_WATERMARK_SHIFT					0
#define	W218X_RTDMA_VP_RD_WATERMARK_UNK8							GENMASK(31, 8)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_RD_WATERMARK_UNK8_SHIFT						8

/* Enable */
#define	W218X_RTDMA_VP_RD_INT_CNTRL									0x13E4
#define	W218X_RTDMA_VP_RD_INT_CNTRL_INT_EN							BIT(0)					 // Marvin map; writable on the W2182
#define	W218X_RTDMA_VP_RD_INT_CNTRL_INT_NUM_OF_BUF					GENMASK(2, 1)			 // Marvin map; writable on the W2182
#define	W218X_RTDMA_VP_RD_INT_CNTRL_INT_NUM_OF_BUF_SHIFT			1
#define	W218X_RTDMA_VP_RD_INT_CNTRL_UNK3							GENMASK(7, 3)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_RD_INT_CNTRL_UNK3_SHIFT						3
#define	W218X_RTDMA_VP_RD_INT_CNTRL_UNK8							BIT(8)					 // Writable, reset 0
#define	W218X_RTDMA_VP_RD_INT_CNTRL_UNK9							GENMASK(31, 9)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_RD_INT_CNTRL_UNK9_SHIFT						9

/* Status; writing 1 acknowledges */
#define	W218X_RTDMA_VP_RD_STA_ACK									0x13E8
#define	W218X_RTDMA_VP_RD_STA_ACK_INT_STA							BIT(0)					 // A buffer is finished; set without INT_CNTRL.INT_EN too
#define	W218X_RTDMA_VP_RD_STA_ACK_BUF0_STA							BIT(1)					 // Buffer 0 finished
#define	W218X_RTDMA_VP_RD_STA_ACK_BUF1_STA							BIT(2)					 // Buffer 1 finished
#define	W218X_RTDMA_VP_RD_STA_ACK_BUF2_STA							BIT(3)					 // Buffer 2 finished
#define	W218X_RTDMA_VP_RD_STA_ACK_BUF3_STA							BIT(4)					 // Buffer 3 finished
#define	W218X_RTDMA_VP_RD_STA_ACK_INT_BUF							GENMASK(6, 5)			 // Buffer finished last
#define	W218X_RTDMA_VP_RD_STA_ACK_INT_BUF_SHIFT						5
#define	W218X_RTDMA_VP_RD_STA_ACK_INT_TAG							BIT(7)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_RTDMA_VP_RD_STA_ACK_IDLE								BIT(8)					 // Channel idle
#define	W218X_RTDMA_VP_RD_STA_ACK_BUF_DONE							BIT(9)					 // Set with every finished buffer
#define	W218X_RTDMA_VP_RD_STA_ACK_UNK10								GENMASK(31, 10)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_VP_RD_STA_ACK_UNK10_SHIFT						10

/* Selects the digital zoom for channels 1 and 2: the firmware (dz_v2.cpp) writes 0x56 with DZ_CNTL.ENABLE and 0 without it; other pairs do not finish */
#define	W218X_DZ_CHANNEL_SELECT										0x13EC
#define	W218X_DZ_CHANNEL_SELECT_UNK0								GENMASK(1, 0)			 // 2 with the digital zoom
#define	W218X_DZ_CHANNEL_SELECT_UNK0_SHIFT							0
#define	W218X_DZ_CHANNEL_SELECT_UNK2								GENMASK(3, 2)			 // 1 with the digital zoom
#define	W218X_DZ_CHANNEL_SELECT_UNK2_SHIFT							2
#define	W218X_DZ_CHANNEL_SELECT_UNK4								GENMASK(5, 4)			 // 1 with the digital zoom
#define	W218X_DZ_CHANNEL_SELECT_UNK4_SHIFT							4
#define	W218X_DZ_CHANNEL_SELECT_UNK6								GENMASK(7, 6)			 // 1 with the digital zoom
#define	W218X_DZ_CHANNEL_SELECT_UNK6_SHIFT							6
#define	W218X_DZ_CHANNEL_SELECT_UNK8								GENMASK(31, 8)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DZ_CHANNEL_SELECT_UNK8_SHIFT							8

/* RTDMA channels 1 and 2 control */
#define	W218X_RTDMA_CNTL											0x13F0
#define	W218X_RTDMA_CNTL_START										BIT(0)					 // Starts channels 1 and 2 on every write of 1; reads 0
#define	W218X_RTDMA_CNTL_UNK1										GENMASK(2, 1)			 // Channel 2 configuration byte bits 1:0 (guess: source)
#define	W218X_RTDMA_CNTL_UNK1_SHIFT									1
#define	W218X_RTDMA_CNTL_UNK3										GENMASK(31, 3)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_RTDMA_CNTL_UNK3_SHIFT									3

/* Not referenced by host firmware; reset 4 */
#define	W218X_MMREG_13F4											0x13F4
#define	W218X_MMREG_13F4_UNK0										GENMASK(3, 0)			 // Writable
#define	W218X_MMREG_13F4_UNK0_SHIFT									0
#define	W218X_MMREG_13F4_UNK4										GENMASK(31, 4)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MMREG_13F4_UNK4_SHIFT									4

/* VIP channel buffer ownership */
#define	W218X_RTDMA_VIP_BUF_STATUS									0x13F8
#define	W218X_RTDMA_VIP_BUF_STATUS_BUSY								GENMASK(3, 0)			 // Buffer n is filled and not released; writing 1 releases it, writing RTDMA_VIP_BUF clears all (ati-vip)
#define	W218X_RTDMA_VIP_BUF_STATUS_BUSY_SHIFT						0
#define	W218X_RTDMA_VIP_BUF_STATUS_UNK4								GENMASK(7, 4)			 // Reads 0
#define	W218X_RTDMA_VIP_BUF_STATUS_UNK4_SHIFT						4
#define	W218X_RTDMA_VIP_BUF_STATUS_UNK8								GENMASK(11, 8)			 // Buffers filled at least once; releasing them does not clear the bits
#define	W218X_RTDMA_VIP_BUF_STATUS_UNK8_SHIFT						8
#define	W218X_RTDMA_VIP_BUF_STATUS_UNK12							GENMASK(31, 12)			 // Reads 0
#define	W218X_RTDMA_VIP_BUF_STATUS_UNK12_SHIFT						12

/* Entries in RTDMA_VIP_DONE_FIFO */
#define	W218X_RTDMA_VIP_DONE_COUNT									0x13FC
#define	W218X_RTDMA_VIP_DONE_COUNT_COUNT							GENMASK(31, 0)			 // 0 to 4
#define	W218X_RTDMA_VIP_DONE_COUNT_COUNT_SHIFT						0

/* Drained by the firmware like the VP write channel; stayed empty during VIP capture */
#define	W218X_RTDMA_VIP_DONE_FIFO									0x1400
#define	W218X_RTDMA_VIP_DONE_FIFO_BUF								GENMASK(1, 0)			 // Buffer number
#define	W218X_RTDMA_VIP_DONE_FIFO_BUF_SHIFT							0
#define	W218X_RTDMA_VIP_DONE_FIFO_UNK2								GENMASK(31, 2)			 // Read 0
#define	W218X_RTDMA_VIP_DONE_FIFO_UNK2_SHIFT						2

/* VP write channel buffer ownership */
#define	W218X_RTDMA_VP_WR_BUF_STATUS								0x1408
#define	W218X_RTDMA_VP_WR_BUF_STATUS_BUSY							GENMASK(3, 0)			 // Buffer n is filled and not released; writing 1 releases it, writing RTDMA_VP_WR_BUF clears all (ati-vip)
#define	W218X_RTDMA_VP_WR_BUF_STATUS_BUSY_SHIFT						0
#define	W218X_RTDMA_VP_WR_BUF_STATUS_UNK4							GENMASK(7, 4)			 // Reads 0
#define	W218X_RTDMA_VP_WR_BUF_STATUS_UNK4_SHIFT						4
#define	W218X_RTDMA_VP_WR_BUF_STATUS_UNK8							GENMASK(11, 8)			 // Reads 0
#define	W218X_RTDMA_VP_WR_BUF_STATUS_UNK8_SHIFT						8
#define	W218X_RTDMA_VP_WR_BUF_STATUS_UNK12							GENMASK(31, 12)			 // Reads 0
#define	W218X_RTDMA_VP_WR_BUF_STATUS_UNK12_SHIFT					12

/* Entries in RTDMA_VP_WR_DONE_FIFO */
#define	W218X_RTDMA_VP_WR_DONE_COUNT								0x140C
#define	W218X_RTDMA_VP_WR_DONE_COUNT_COUNT							GENMASK(31, 0)			 // 0 to 4
#define	W218X_RTDMA_VP_WR_DONE_COUNT_COUNT_SHIFT					0

/* Finished buffers, four entries, more are lost; a read removes the oldest one, an empty FIFO repeats it (ati-vip) */
#define	W218X_RTDMA_VP_WR_DONE_FIFO									0x1410
#define	W218X_RTDMA_VP_WR_DONE_FIFO_BUF								GENMASK(1, 0)			 // Buffer number
#define	W218X_RTDMA_VP_WR_DONE_FIFO_BUF_SHIFT						0
#define	W218X_RTDMA_VP_WR_DONE_FIFO_UNK2							GENMASK(31, 2)			 // 0xB for a 64 pixel wide plane, 0x9 for 32 pixels
#define	W218X_RTDMA_VP_WR_DONE_FIFO_UNK2_SHIFT						2

/* Not referenced by host firmware */
#define	W218X_MMREG_1D0C											0x1D0C
#define	W218X_MMREG_1D0C_UNK0										GENMASK(31, 0)			 // Read only, reads 0x44
#define	W218X_MMREG_1D0C_UNK0_SHIFT									0

/* Audio port enables */
#define	W218X_AUDIO_ENABLE											0x1D14
#define	W218X_AUDIO_ENABLE_UNK0										BIT(0)					 // Set with SSI_EN, cleared when I2S or port 2 is enabled
#define	W218X_AUDIO_ENABLE_I2S_EN									BIT(1)					 // Transmit port; once set, the host I2S reaches port 1 about 12 dB quieter until a chip soft reset
#define	W218X_AUDIO_ENABLE_PORT2_EN									BIT(2)					 // Receive port
#define	W218X_AUDIO_ENABLE_SSI_EN									BIT(3)
#define	W218X_AUDIO_ENABLE_UNK4										GENMASK(31, 4)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_AUDIO_ENABLE_UNK4_SHIFT								4

/* I2S format (ati_audio_i2s_configure_format) */
#define	W218X_I2S_FORMAT											0x1D18
#define	W218X_I2S_FORMAT_MODE										GENMASK(1, 0)
#define	W218X_I2S_FORMAT_MODE_SHIFT									0
#define	W218X_I2S_FORMAT_UNK2										BIT(2)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_I2S_FORMAT_WORD_LEN									GENMASK(5, 3)			 // 16 0, 18 1, 20 2, 24 3, 32 4, 8 5, 13 6, 14 7 bits
#define	W218X_I2S_FORMAT_WORD_LEN_SHIFT								3
#define	W218X_I2S_FORMAT_SLOT_WIDTH									GENMASK(7, 6)			 // 16 0, 32 1, 24 2, 32 3 bits
#define	W218X_I2S_FORMAT_SLOT_WIDTH_SHIFT							6
#define	W218X_I2S_FORMAT_UNK8										BIT(8)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_I2S_FORMAT_UNK9										BIT(9)					 // Writable, reset 0
#define	W218X_I2S_FORMAT_UNK10										BIT(10)
#define	W218X_I2S_FORMAT_UNK11										BIT(11)					 // Cleared when a port is configured
#define	W218X_I2S_FORMAT_UNK12										GENMASK(15, 12)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_I2S_FORMAT_UNK12_SHIFT								12
#define	W218X_I2S_FORMAT_UNK16										BIT(16)					 // Writable, reset 1
#define	W218X_I2S_FORMAT_UNK17										GENMASK(18, 17)			 // Cleared when a port is configured
#define	W218X_I2S_FORMAT_UNK17_SHIFT								17
#define	W218X_I2S_FORMAT_UNK19										GENMASK(31, 19)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_I2S_FORMAT_UNK19_SHIFT								19

/* I2S clock */
#define	W218X_I2S_CLOCK												0x1D1C
#define	W218X_I2S_CLOCK_UNK0										BIT(0)					 // Writable, reset 0
#define	W218X_I2S_CLOCK_UNK1										BIT(1)					 // Format flag (guess: clock master or polarity)
#define	W218X_I2S_CLOCK_UNK2										BIT(2)					 // Format flag
#define	W218X_I2S_CLOCK_UNK3										BIT(3)					 // Writable, reset 0
#define	W218X_I2S_CLOCK_DIV											GENMASK(7, 4)			 // Clock divider / 2; no effect on the ATI clock (ati-audio)
#define	W218X_I2S_CLOCK_DIV_SHIFT									4
#define	W218X_I2S_CLOCK_DIV_EN										BIT(8)					 // Divider enable
#define	W218X_I2S_CLOCK_UNK9										BIT(9)					 // Always cleared
#define	W218X_I2S_CLOCK_UNK10										GENMASK(31, 10)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_I2S_CLOCK_UNK10_SHIFT									10

/* Audio port 2 format (ati_audio_port2_configure_format) */
#define	W218X_PORT2_FORMAT											0x1D24
#define	W218X_PORT2_FORMAT_UNK0										GENMASK(1, 0)			 // Writable, reset 0x0
#define	W218X_PORT2_FORMAT_UNK0_SHIFT								0
#define	W218X_PORT2_FORMAT_UNK2										BIT(2)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_PORT2_FORMAT_WORD_LEN									GENMASK(5, 3)			 // 16 0, 18 1, 20 2, 24 3, 32 4 bits; 16 bits fit two samples in a buffer word, the other codes, 5 to 7 included, one (ati-audio)
#define	W218X_PORT2_FORMAT_WORD_LEN_SHIFT							3
#define	W218X_PORT2_FORMAT_SLOT_WIDTH								GENMASK(7, 6)			 // 16 0, 32 1, 24 2, 24 3 bits; a longer sample fills no buffer (ati-audio)
#define	W218X_PORT2_FORMAT_SLOT_WIDTH_SHIFT							6
#define	W218X_PORT2_FORMAT_UNK8										BIT(8)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_PORT2_FORMAT_UNK9										BIT(9)					 // Writable, reset 0
#define	W218X_PORT2_FORMAT_MODE										GENMASK(11, 10)			 // 1 takes every sample one bit clock later than 0; bit 11 has no visible effect (ati-audio-input)
#define	W218X_PORT2_FORMAT_MODE_SHIFT								10
#define	W218X_PORT2_FORMAT_UNK12									GENMASK(15, 12)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_PORT2_FORMAT_UNK12_SHIFT								12
#define	W218X_PORT2_FORMAT_UNK16									BIT(16)					 // Writable, reset 1
#define	W218X_PORT2_FORMAT_UNK17									GENMASK(18, 17)			 // Cleared when the port is configured
#define	W218X_PORT2_FORMAT_UNK17_SHIFT								17
#define	W218X_PORT2_FORMAT_UNK19									BIT(19)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_PORT2_FORMAT_UNK20									BIT(20)					 // Writable, reset 0
#define	W218X_PORT2_FORMAT_UNK21									GENMASK(31, 21)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_PORT2_FORMAT_UNK21_SHIFT								21

/* Audio port 2 clock (ati_audio_port2_configure_clock) */
#define	W218X_PORT2_CLOCK											0x1D2C
#define	W218X_PORT2_CLOCK_UNK0										BIT(0)					 // Writable, reset 0
#define	W218X_PORT2_CLOCK_SWAP_BYTES								BIT(1)					 // Swap the bytes of every sample
#define	W218X_PORT2_CLOCK_SWAP_CHANNELS								BIT(2)					 // Left sample in bits 15:0; 0 puts it in bits 31:16
#define	W218X_PORT2_CLOCK_UNK3										BIT(3)					 // Writable, reset 0
#define	W218X_PORT2_CLOCK_DIV										GENMASK(7, 4)			 // Clock divider / 2; no effect on the ATI clock (ati-audio)
#define	W218X_PORT2_CLOCK_DIV_SHIFT									4
#define	W218X_PORT2_CLOCK_UNK8										GENMASK(31, 8)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_PORT2_CLOCK_UNK8_SHIFT								8

/* SSI configuration (ati_audio_ssi_configure) */
#define	W218X_SSI_CNTL												0x1D30
#define	W218X_SSI_CNTL_SSI_EN										BIT(0)
#define	W218X_SSI_CNTL_UNK1											BIT(1)					 // Format bit 30
#define	W218X_SSI_CNTL_RX_EN										BIT(2)					 // The SSI receiver fills buffers only with this bit, on the audio clock of the ATI (ati-audio-output)
#define	W218X_SSI_CNTL_UNK3											GENMASK(4, 3)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_SSI_CNTL_UNK3_SHIFT									3
#define	W218X_SSI_CNTL_SLOTS										GENMASK(7, 5)			 // Slots per frame - 1, reset 3; the I2S transmitter on an external clock uses it too and sends in one slot of the frame (ati-audio-output)
#define	W218X_SSI_CNTL_SLOTS_SHIFT									5
#define	W218X_SSI_CNTL_UNK8											GENMASK(10, 8)			 // Format value
#define	W218X_SSI_CNTL_UNK8_SHIFT									8
#define	W218X_SSI_CNTL_UNK11										BIT(11)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_SSI_CNTL_UNK12										BIT(12)					 // Writable, reset 0
#define	W218X_SSI_CNTL_ROUTE										GENMASK(14, 13)			 // 1 connects the SSI port to the lines of the processor, 0 and 2 do not; takes effect with the next write of AUDIO_ROUTE_CNTL (ati-audio-output). Path type 3 -> 2, type 4 -> 1
#define	W218X_SSI_CNTL_ROUTE_SHIFT									13
#define	W218X_SSI_CNTL_UNK15										GENMASK(16, 15)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_SSI_CNTL_UNK15_SHIFT									15
#define	W218X_SSI_CNTL_UNK17										GENMASK(19, 17)			 // Format value
#define	W218X_SSI_CNTL_UNK17_SHIFT									17
#define	W218X_SSI_CNTL_UNK20										GENMASK(22, 20)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_SSI_CNTL_UNK20_SHIFT									20
#define	W218X_SSI_CNTL_WORD_LEN										GENMASK(25, 23)			 // 16 0, 8 1, 13 2, 14 3 bits, sent from the top bit of the slot (ati-audio-output)
#define	W218X_SSI_CNTL_WORD_LEN_SHIFT								23
#define	W218X_SSI_CNTL_UNK26										GENMASK(27, 26)			 // Cleared for 16-bit samples
#define	W218X_SSI_CNTL_UNK26_SHIFT									26
#define	W218X_SSI_CNTL_UNK28										GENMASK(31, 28)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_SSI_CNTL_UNK28_SHIFT									28

/* Audio receive buffers (ati_audio_set_rx_buffer) */
#define	W218X_AUDIO_RX_BUF_SIZE										0x1D40
#define	W218X_AUDIO_RX_BUF_SIZE_SIZE								GENMASK(15, 0)			 // Buffer size in words - 1
#define	W218X_AUDIO_RX_BUF_SIZE_SIZE_SHIFT							0
#define	W218X_AUDIO_RX_BUF_SIZE_COUNT								GENMASK(18, 16)			 // Buffer count - 1
#define	W218X_AUDIO_RX_BUF_SIZE_COUNT_SHIFT							16
#define	W218X_AUDIO_RX_BUF_SIZE_UNK19								GENMASK(31, 19)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_AUDIO_RX_BUF_SIZE_UNK19_SHIFT							19

/* Audio receive buffer address */
#define	W218X_AUDIO_RX_BUF_ADDR										0x1D44
#define	W218X_AUDIO_RX_BUF_ADDR_ADDR								GENMASK(23, 0)
#define	W218X_AUDIO_RX_BUF_ADDR_ADDR_SHIFT							0
#define	W218X_AUDIO_RX_BUF_ADDR_UNK24								GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_AUDIO_RX_BUF_ADDR_UNK24_SHIFT							24

/* Finished receive buffers; a read removes the oldest entry (ati-audio) */
#define	W218X_AUDIO_RX_DONE_FIFO									0x1D48
#define	W218X_AUDIO_RX_DONE_FIFO_BUF								GENMASK(2, 0)			 // Buffer number
#define	W218X_AUDIO_RX_DONE_FIFO_BUF_SHIFT							0
#define	W218X_AUDIO_RX_DONE_FIFO_OVERRUN							BIT(3)					 // First buffer after the ring was full
#define	W218X_AUDIO_RX_DONE_FIFO_PARTIAL							BIT(4)					 // Buffer that ended because the port was disabled
#define	W218X_AUDIO_RX_DONE_FIFO_UNK5								GENMASK(15, 5)			 // Read 0
#define	W218X_AUDIO_RX_DONE_FIFO_UNK5_SHIFT							5
#define	W218X_AUDIO_RX_DONE_FIFO_SIZE								GENMASK(31, 16)			 // Received words - 1; equal to AUDIO_RX_BUF_SIZE.SIZE unless PARTIAL is set
#define	W218X_AUDIO_RX_DONE_FIFO_SIZE_SHIFT							16

/* TIMER_COUNT of the oldest AUDIO_RX_DONE_FIFO entry; reading it removes nothing */
#define	W218X_AUDIO_RX_DONE_TIME									0x1D4C

/* Receive buffer counters; both wrap below 0 */
#define	W218X_AUDIO_RX_LEVEL										0x1D50
#define	W218X_AUDIO_RX_LEVEL_DONE									GENMASK(3, 0)			 // Entries in AUDIO_RX_DONE_FIFO
#define	W218X_AUDIO_RX_LEVEL_DONE_SHIFT								0
#define	W218X_AUDIO_RX_LEVEL_BUSY									GENMASK(7, 4)			 // Filled buffers that were not released; reception stops when all are busy
#define	W218X_AUDIO_RX_LEVEL_BUSY_SHIFT								4

/* Receive buffer commands, reads 0; the firmware writes 0xF2 per consumed buffer */
#define	W218X_AUDIO_RX_CNTL											0x1D54
#define	W218X_AUDIO_RX_CNTL_RELEASE									BIT(1)					 // Release one buffer
#define	W218X_AUDIO_RX_CNTL_RESET									BIT(2)					 // Clear both counters; the ring continues with the next buffer

/* Audio transmit buffer (ati_audio_set_tx_buffer_size) */
#define	W218X_AUDIO_TX_BUF_SIZE										0x1D5C
#define	W218X_AUDIO_TX_BUF_SIZE_SIZE								GENMASK(15, 0)			 // Buffer size in words - 1
#define	W218X_AUDIO_TX_BUF_SIZE_SIZE_SHIFT							0
#define	W218X_AUDIO_TX_BUF_SIZE_UNK16								BIT(16)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_AUDIO_TX_BUF_SIZE_UNK17								GENMASK(18, 17)			 // Cleared by the firmware
#define	W218X_AUDIO_TX_BUF_SIZE_UNK17_SHIFT							17
#define	W218X_AUDIO_TX_BUF_SIZE_UNK19								GENMASK(31, 19)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_AUDIO_TX_BUF_SIZE_UNK19_SHIFT							19

/* Appends a transmit buffer to the queue, reads 0 (ati-audio) */
#define	W218X_AUDIO_TX_BUF_ADDR										0x1D60
#define	W218X_AUDIO_TX_BUF_ADDR_ADDR								GENMASK(23, 0)			 // Buffer address
#define	W218X_AUDIO_TX_BUF_ADDR_ADDR_SHIFT							0
#define	W218X_AUDIO_TX_BUF_ADDR_TIMED								BIT(31)					 // Start the buffer when TIMER_COUNT reaches AUDIO_TX_START_TIME; a past time starts it at once

/* TIMER_COUNT value that starts a TIMED buffer; reads 0, reset 0 */
#define	W218X_AUDIO_TX_START_TIME									0x1D64

/* Transmit queue counters; both wrap to 0 with the 16th buffer */
#define	W218X_AUDIO_TX_LEVEL										0x1D68
#define	W218X_AUDIO_TX_LEVEL_WAITING								GENMASK(3, 0)			 // Queued buffers whose data fetch has not started
#define	W218X_AUDIO_TX_LEVEL_WAITING_SHIFT							0
#define	W218X_AUDIO_TX_LEVEL_BUSY									GENMASK(7, 4)			 // Queued buffers whose data fetch has not finished
#define	W218X_AUDIO_TX_LEVEL_BUSY_SHIFT								4

/* Transmit queue commands, reads 0; the firmware writes 0xC or 4 */
#define	W218X_AUDIO_TX_CNTL											0x1D6C
#define	W218X_AUDIO_TX_CNTL_RESET									BIT(2)					 // Empty the queue
#define	W218X_AUDIO_TX_CNTL_UNK3									BIT(3)					 // No visible effect

/* TIMER_COUNT - AUDIO_TX_START_TIME when the current buffer started */
#define	W218X_AUDIO_TX_TIME											0x1D70

/* Audio routing enable; write it after the port routes, which it applies (ati-audio-input); the OEM default is 0x800000F3 */
#define	W218X_AUDIO_ROUTE_CNTL										0x1D84
#define	W218X_AUDIO_ROUTE_CNTL_ROUTE0								GENMASK(1, 0)			 // Bit 0 passes the data of the host, bit 1 the data to the host (ati-audio-input, ati-audio-output)
#define	W218X_AUDIO_ROUTE_CNTL_ROUTE0_SHIFT							0
#define	W218X_AUDIO_ROUTE_CNTL_UNK2									GENMASK(3, 2)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_AUDIO_ROUTE_CNTL_UNK2_SHIFT							2
#define	W218X_AUDIO_ROUTE_CNTL_ROUTE4								GENMASK(5, 4)			 // Bit 4 passes the data of the host, bit 5 the data to the host (ati-audio-input, ati-audio-output)
#define	W218X_AUDIO_ROUTE_CNTL_ROUTE4_SHIFT							4
#define	W218X_AUDIO_ROUTE_CNTL_ROUTE6								GENMASK(7, 6)			 // Bit 6 passes the data of the audio chip, bit 7 the sound to it (ati-audio-microphone, ati-audio-route)
#define	W218X_AUDIO_ROUTE_CNTL_ROUTE6_SHIFT							6
#define	W218X_AUDIO_ROUTE_CNTL_UNK8									GENMASK(30, 8)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_AUDIO_ROUTE_CNTL_UNK8_SHIFT							8
#define	W218X_AUDIO_ROUTE_CNTL_ROUTE_EN								BIT(31)					 // Always set

/* Audio route of port 0, the data to the host on GPIOC7 with its clock on GPIOC5 (ati_audio_path_configure_i2s/_ssi) */
#define	W218X_AUDIO_PORT0_ROUTE										0x1D88
#define	W218X_AUDIO_PORT0_ROUTE_EXT_CLOCK							BIT(0)					 // 1 takes the bit clock and word select from the source; 0 silences port 1 while it takes the same source; the firmware clears it for the active sub-port 1
#define	W218X_AUDIO_PORT0_ROUTE_UNK1								GENMASK(3, 1)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_AUDIO_PORT0_ROUTE_UNK1_SHIFT							1
#define	W218X_AUDIO_PORT0_ROUTE_SRC_SEL								GENMASK(5, 4)			 // Source: 0 host I2S, 1 audio chip, 2 ATI I2S transmitter
#define	W218X_AUDIO_PORT0_ROUTE_SRC_SEL_SHIFT						4
#define	W218X_AUDIO_PORT0_ROUTE_UNK6								GENMASK(7, 6)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_AUDIO_PORT0_ROUTE_UNK6_SHIFT							6
#define	W218X_AUDIO_PORT0_ROUTE_FMT31								BIT(8)					 // Format bit 31
#define	W218X_AUDIO_PORT0_ROUTE_FMT30								BIT(9)					 // Format bit 30
#define	W218X_AUDIO_PORT0_ROUTE_FMT29								BIT(10)					 // Format bit 29
#define	W218X_AUDIO_PORT0_ROUTE_UNK11								GENMASK(31, 11)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_AUDIO_PORT0_ROUTE_UNK11_SHIFT							11

/* Audio route of port 1, the audio chip on GPIOD0-2 (ati_audio_path_configure_i2s/_ssi) */
#define	W218X_AUDIO_PORT1_ROUTE										0x1D8C
#define	W218X_AUDIO_PORT1_ROUTE_EXT_CLOCK							BIT(0)					 // 1 takes the bit clock and word select from the source, the audio chip gets no sound with 0 (ati-audio-route); the firmware clears it for the active sub-port 0
#define	W218X_AUDIO_PORT1_ROUTE_UNK1								GENMASK(3, 1)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_AUDIO_PORT1_ROUTE_UNK1_SHIFT							1
#define	W218X_AUDIO_PORT1_ROUTE_SRC_SEL								GENMASK(5, 4)			 // Source, 0 for the host I2S, 2 for the ATI I2S transmitter; 1 and 3 are silent (ati-audio-route)
#define	W218X_AUDIO_PORT1_ROUTE_SRC_SEL_SHIFT						4
#define	W218X_AUDIO_PORT1_ROUTE_UNK6								GENMASK(7, 6)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_AUDIO_PORT1_ROUTE_UNK6_SHIFT							6
#define	W218X_AUDIO_PORT1_ROUTE_FMT31								BIT(8)					 // Format bit 31
#define	W218X_AUDIO_PORT1_ROUTE_FMT30								BIT(9)					 // Format bit 30
#define	W218X_AUDIO_PORT1_ROUTE_FMT29								BIT(10)					 // Format bit 29
#define	W218X_AUDIO_PORT1_ROUTE_UNK11								GENMASK(31, 11)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_AUDIO_PORT1_ROUTE_UNK11_SHIFT							11

/* Audio route of port 2 (ati_audio_path_configure_i2s/_ssi); the reset value 0x10 takes the audio chip on the ATI clock and stops the clock of the audio chip (ati-audio-output) */
#define	W218X_AUDIO_PORT2_ROUTE										0x1D90
#define	W218X_AUDIO_PORT2_ROUTE_EXT_CLOCK							BIT(0)					 // 1 takes the bit clock and word select from the source, 0 from the ATI clock (ati-audio-input); 0 silences port 1 while it takes the same source; the firmware clears it for the active sub-port 2
#define	W218X_AUDIO_PORT2_ROUTE_UNK1								GENMASK(3, 1)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_AUDIO_PORT2_ROUTE_UNK1_SHIFT							1
#define	W218X_AUDIO_PORT2_ROUTE_SRC_SEL								GENMASK(5, 4)			 // Source, 0 for the host I2S on GPIOC2-4; 0-2 by path type
#define	W218X_AUDIO_PORT2_ROUTE_SRC_SEL_SHIFT						4
#define	W218X_AUDIO_PORT2_ROUTE_UNK6								GENMASK(7, 6)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_AUDIO_PORT2_ROUTE_UNK6_SHIFT							6
#define	W218X_AUDIO_PORT2_ROUTE_FMT31								BIT(8)					 // Format bit 31
#define	W218X_AUDIO_PORT2_ROUTE_FMT30								BIT(9)					 // Format bit 30
#define	W218X_AUDIO_PORT2_ROUTE_FMT29								BIT(10)					 // Format bit 29
#define	W218X_AUDIO_PORT2_ROUTE_UNK11								GENMASK(31, 11)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_AUDIO_PORT2_ROUTE_UNK11_SHIFT							11

/* Format flags of the routed ports */
#define	W218X_AUDIO_PORT_FLAGS										0x1D94
#define	W218X_AUDIO_PORT_FLAGS_PORT0_FLAGS							GENMASK(1, 0)			 // Format bits 31:30
#define	W218X_AUDIO_PORT_FLAGS_PORT0_FLAGS_SHIFT					0
#define	W218X_AUDIO_PORT_FLAGS_UNK2									GENMASK(3, 2)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_AUDIO_PORT_FLAGS_UNK2_SHIFT							2
#define	W218X_AUDIO_PORT_FLAGS_PORT1_FLAGS							GENMASK(5, 4)			 // Format bits 31:30
#define	W218X_AUDIO_PORT_FLAGS_PORT1_FLAGS_SHIFT					4
#define	W218X_AUDIO_PORT_FLAGS_UNK6									GENMASK(7, 6)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_AUDIO_PORT_FLAGS_UNK6_SHIFT							6
#define	W218X_AUDIO_PORT_FLAGS_PORT2_FLAGS							GENMASK(9, 8)			 // Format bits 31:30
#define	W218X_AUDIO_PORT_FLAGS_PORT2_FLAGS_SHIFT					8
#define	W218X_AUDIO_PORT_FLAGS_UNK10								GENMASK(31, 10)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_AUDIO_PORT_FLAGS_UNK10_SHIFT							10

/* Not referenced by host firmware */
#define	W218X_MMREG_1D98											0x1D98
#define	W218X_MMREG_1D98_UNK0										GENMASK(31, 0)			 // Reads 0, no writable bits
#define	W218X_MMREG_1D98_UNK0_SHIFT									0

/* Not referenced by host firmware */
#define	W218X_MMREG_1D9C											0x1D9C
#define	W218X_MMREG_1D9C_UNK0										GENMASK(31, 0)			 // Reads 0, no writable bits
#define	W218X_MMREG_1D9C_UNK0_SHIFT									0

/* Not referenced by host firmware */
#define	W218X_MMREG_1DA0											0x1DA0
#define	W218X_MMREG_1DA0_UNK0										GENMASK(31, 0)			 // Reads 0, no writable bits
#define	W218X_MMREG_1DA0_UNK0_SHIFT									0

/* Audio path control */
#define	W218X_AUDIO_PATH0_CNTL										0x1DA4
#define	W218X_AUDIO_PATH0_CNTL_UNK0									GENMASK(9, 0)			 // Writable, reset 0x183
#define	W218X_AUDIO_PATH0_CNTL_UNK0_SHIFT							0
#define	W218X_AUDIO_PATH0_CNTL_UNK10								GENMASK(11, 10)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_AUDIO_PATH0_CNTL_UNK10_SHIFT							10
#define	W218X_AUDIO_PATH0_CNTL_ENABLES								GENMASK(14, 12)			 // Written as !enable by ati_audio_path_set_enable
#define	W218X_AUDIO_PATH0_CNTL_ENABLES_SHIFT						12
#define	W218X_AUDIO_PATH0_CNTL_UNK15								GENMASK(16, 15)
#define	W218X_AUDIO_PATH0_CNTL_UNK15_SHIFT							15
#define	W218X_AUDIO_PATH0_CNTL_UNK17								BIT(17)					 // Writable, reset 0
#define	W218X_AUDIO_PATH0_CNTL_UNK18								GENMASK(22, 18)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_AUDIO_PATH0_CNTL_UNK18_SHIFT							18
#define	W218X_AUDIO_PATH0_CNTL_PATH_EN								BIT(23)
#define	W218X_AUDIO_PATH0_CNTL_OEM_FLAGS							GENMASK(26, 24)			 // OEM flags, any set means busy
#define	W218X_AUDIO_PATH0_CNTL_OEM_FLAGS_SHIFT						24
#define	W218X_AUDIO_PATH0_CNTL_UNK27								GENMASK(31, 27)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_AUDIO_PATH0_CNTL_UNK27_SHIFT							27

/* Audio path control */
#define	W218X_AUDIO_PATH1_CNTL										0x1DA8
#define	W218X_AUDIO_PATH1_CNTL_UNK0									GENMASK(9, 0)			 // Writable, reset 0x183
#define	W218X_AUDIO_PATH1_CNTL_UNK0_SHIFT							0
#define	W218X_AUDIO_PATH1_CNTL_UNK10								GENMASK(11, 10)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_AUDIO_PATH1_CNTL_UNK10_SHIFT							10
#define	W218X_AUDIO_PATH1_CNTL_ENABLES								GENMASK(14, 12)			 // Written as !enable by ati_audio_path_set_enable
#define	W218X_AUDIO_PATH1_CNTL_ENABLES_SHIFT						12
#define	W218X_AUDIO_PATH1_CNTL_UNK15								GENMASK(17, 15)
#define	W218X_AUDIO_PATH1_CNTL_UNK15_SHIFT							15
#define	W218X_AUDIO_PATH1_CNTL_UNK18								GENMASK(23, 18)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_AUDIO_PATH1_CNTL_UNK18_SHIFT							18
#define	W218X_AUDIO_PATH1_CNTL_OEM_FLAGS							GENMASK(26, 24)
#define	W218X_AUDIO_PATH1_CNTL_OEM_FLAGS_SHIFT						24
#define	W218X_AUDIO_PATH1_CNTL_UNK27								GENMASK(31, 27)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_AUDIO_PATH1_CNTL_UNK27_SHIFT							27

/* Audio path control */
#define	W218X_AUDIO_PATH2_CNTL										0x1DAC
#define	W218X_AUDIO_PATH2_CNTL_UNK0									BIT(0)					 // Set when on
#define	W218X_AUDIO_PATH2_CNTL_UNK1									BIT(1)					 // Set when off
#define	W218X_AUDIO_PATH2_CNTL_UNK2									BIT(2)					 // Cleared
#define	W218X_AUDIO_PATH2_CNTL_UNK3									BIT(3)
#define	W218X_AUDIO_PATH2_CNTL_UNK4									GENMASK(31, 4)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_AUDIO_PATH2_CNTL_UNK4_SHIFT							4

/* Audio path selects */
#define	W218X_AUDIO_PATH3_CNTL										0x1DB0
#define	W218X_AUDIO_PATH3_CNTL_UNK0									GENMASK(9, 0)			 // Writable, reset 0x183
#define	W218X_AUDIO_PATH3_CNTL_UNK0_SHIFT							0
#define	W218X_AUDIO_PATH3_CNTL_UNK10								GENMASK(11, 10)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_AUDIO_PATH3_CNTL_UNK10_SHIFT							10
#define	W218X_AUDIO_PATH3_CNTL_SEL0									GENMASK(14, 12)
#define	W218X_AUDIO_PATH3_CNTL_SEL0_SHIFT							12
#define	W218X_AUDIO_PATH3_CNTL_UNK15								BIT(15)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_AUDIO_PATH3_CNTL_SEL1									GENMASK(18, 16)
#define	W218X_AUDIO_PATH3_CNTL_SEL1_SHIFT							16
#define	W218X_AUDIO_PATH3_CNTL_UNK19								BIT(19)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_AUDIO_PATH3_CNTL_SEL2									GENMASK(22, 20)			 // Written 1
#define	W218X_AUDIO_PATH3_CNTL_SEL2_SHIFT							20
#define	W218X_AUDIO_PATH3_CNTL_UNK23								GENMASK(31, 23)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_AUDIO_PATH3_CNTL_UNK23_SHIFT							23

/* Audio path selects */
#define	W218X_AUDIO_PATH4_CNTL										0x1DB4
#define	W218X_AUDIO_PATH4_CNTL_UNK0									GENMASK(9, 0)			 // Writable, reset 0x183
#define	W218X_AUDIO_PATH4_CNTL_UNK0_SHIFT							0
#define	W218X_AUDIO_PATH4_CNTL_UNK10								GENMASK(11, 10)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_AUDIO_PATH4_CNTL_UNK10_SHIFT							10
#define	W218X_AUDIO_PATH4_CNTL_SEL0									GENMASK(14, 12)
#define	W218X_AUDIO_PATH4_CNTL_SEL0_SHIFT							12
#define	W218X_AUDIO_PATH4_CNTL_UNK15								BIT(15)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_AUDIO_PATH4_CNTL_SEL1									GENMASK(18, 16)
#define	W218X_AUDIO_PATH4_CNTL_SEL1_SHIFT							16
#define	W218X_AUDIO_PATH4_CNTL_UNK19								BIT(19)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_AUDIO_PATH4_CNTL_SEL2									GENMASK(22, 20)			 // Written 2
#define	W218X_AUDIO_PATH4_CNTL_SEL2_SHIFT							20
#define	W218X_AUDIO_PATH4_CNTL_UNK23								GENMASK(31, 23)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_AUDIO_PATH4_CNTL_UNK23_SHIFT							23

/* Audio path control */
#define	W218X_AUDIO_PATH5_CNTL										0x1DB8
#define	W218X_AUDIO_PATH5_CNTL_UNK0									GENMASK(9, 0)			 // Writable, reset 0x183
#define	W218X_AUDIO_PATH5_CNTL_UNK0_SHIFT							0
#define	W218X_AUDIO_PATH5_CNTL_UNK10								GENMASK(11, 10)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_AUDIO_PATH5_CNTL_UNK10_SHIFT							10
#define	W218X_AUDIO_PATH5_CNTL_UNK12								BIT(12)					 // Written as !enable
#define	W218X_AUDIO_PATH5_CNTL_UNK13								GENMASK(14, 13)			 // Writable, reset 0x2
#define	W218X_AUDIO_PATH5_CNTL_UNK13_SHIFT							13
#define	W218X_AUDIO_PATH5_CNTL_UNK15								GENMASK(31, 15)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_AUDIO_PATH5_CNTL_UNK15_SHIFT							15

/* Destination chip address */
#define	W218X_DST_OFFSET											0x2004
#define	W218X_DST_OFFSET_DST_OFFSET									GENMASK(23, 0)			 // Bits 3:0 read 0
#define	W218X_DST_OFFSET_DST_OFFSET_SHIFT							0
#define	W218X_DST_OFFSET_UNK24										GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DST_OFFSET_UNK24_SHIFT								24

/* Destination pitch in pixels */
#define	W218X_DST_PITCH												0x2008
#define	W218X_DST_PITCH_DST_PITCH									GENMASK(13, 0)			 // Bits 2:0 read 0
#define	W218X_DST_PITCH_DST_PITCH_SHIFT								0
#define	W218X_DST_PITCH_MC_DST_PITCH_MUL							GENMASK(15, 14)			 // Marvin map; writable on the W2182
#define	W218X_DST_PITCH_MC_DST_PITCH_MUL_SHIFT						14
#define	W218X_DST_PITCH_UNK16										GENMASK(31, 16)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DST_PITCH_UNK16_SHIFT									16

/* Source pitch and offset; set by microcode for GMC_SRC_PITCH_OFFSET_CNTL */
#define	W218X_SRC_PITCH_OFFSET										0x2028
#define	W218X_SRC_PITCH_OFFSET_SRC_OFFSET							GENMASK(19, 0)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_SRC_PITCH_OFFSET_SRC_OFFSET_SHIFT						0
#define	W218X_SRC_PITCH_OFFSET_SRC_PITCH							GENMASK(29, 20)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_SRC_PITCH_OFFSET_SRC_PITCH_SHIFT						20
#define	W218X_SRC_PITCH_OFFSET_SRC_PITCH_MUL						GENMASK(31, 30)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_SRC_PITCH_OFFSET_SRC_PITCH_MUL_SHIFT					30

/* Destination pitch and offset; set by microcode for GMC_DST_PITCH_OFFSET_CNTL */
#define	W218X_DST_PITCH_OFFSET										0x202C
#define	W218X_DST_PITCH_OFFSET_DST_OFFSET							GENMASK(19, 0)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_DST_PITCH_OFFSET_DST_OFFSET_SHIFT						0
#define	W218X_DST_PITCH_OFFSET_DST_PITCH							GENMASK(29, 20)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_DST_PITCH_OFFSET_DST_PITCH_SHIFT						20
#define	W218X_DST_PITCH_OFFSET_MC_DST_PITCH_MUL						GENMASK(31, 30)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_DST_PITCH_OFFSET_MC_DST_PITCH_MUL_SHIFT				30

/* Destination position, Y in bits 31:16 */
#define	W218X_DST_Y_X												0x2038
#define	W218X_DST_Y_X_DST_X											GENMASK(13, 0)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_DST_Y_X_DST_X_SHIFT									0
#define	W218X_DST_Y_X_UNK14											GENMASK(15, 14)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DST_Y_X_UNK14_SHIFT									14
#define	W218X_DST_Y_X_DST_Y											GENMASK(29, 16)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_DST_Y_X_DST_Y_SHIFT									16
#define	W218X_DST_Y_X_UNK30											GENMASK(31, 30)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DST_Y_X_UNK30_SHIFT									30

/* Operation size, height in bits 31:16; a write starts the operation */
#define	W218X_DST_HEIGHT_WIDTH										0x203C
#define	W218X_DST_HEIGHT_WIDTH_DST_WIDTH_B0							GENMASK(7, 0)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_DST_HEIGHT_WIDTH_DST_WIDTH_B0_SHIFT					0
#define	W218X_DST_HEIGHT_WIDTH_DST_WIDTH_B1							GENMASK(13, 8)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_DST_HEIGHT_WIDTH_DST_WIDTH_B1_SHIFT					8
#define	W218X_DST_HEIGHT_WIDTH_UNK14								GENMASK(15, 14)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DST_HEIGHT_WIDTH_UNK14_SHIFT							14
#define	W218X_DST_HEIGHT_WIDTH_DST_HEIGHT							GENMASK(29, 16)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_DST_HEIGHT_WIDTH_DST_HEIGHT_SHIFT						16
#define	W218X_DST_HEIGHT_WIDTH_UNK30								GENMASK(31, 30)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DST_HEIGHT_WIDTH_UNK30_SHIFT							30

/* E2 source width */
#define	W218X_SRC_WIDTH												0x2040
#define	W218X_SRC_WIDTH_SRC_WIDTH									GENMASK(13, 0)			 // Marvin map; writable on the W2182
#define	W218X_SRC_WIDTH_SRC_WIDTH_SHIFT								0
#define	W218X_SRC_WIDTH_UNK14										GENMASK(31, 14)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_SRC_WIDTH_UNK14_SHIFT									14

/* E2 source height */
#define	W218X_SRC_HEIGHT											0x2044
#define	W218X_SRC_HEIGHT_SRC_HEIGHT									GENMASK(13, 0)			 // Marvin map; writable on the W2182
#define	W218X_SRC_HEIGHT_SRC_HEIGHT_SHIFT							0
#define	W218X_SRC_HEIGHT_UNK14										GENMASK(31, 14)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_SRC_HEIGHT_UNK14_SHIFT								14

/* E2 source increment */
#define	W218X_SRC_INC												0x2048
#define	W218X_SRC_INC_SRC_XINC										GENMASK(13, 0)			 // Horizontal step, 0x1000 = one pixel; 14 bits (ati-reg-probe)
#define	W218X_SRC_INC_SRC_XINC_SHIFT								0
#define	W218X_SRC_INC_UNK14											GENMASK(15, 14)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_SRC_INC_UNK14_SHIFT									14
#define	W218X_SRC_INC_SRC_YINC										GENMASK(29, 16)			 // Vertical step, 0x1000 = one row; 14 bits (ati-reg-probe)
#define	W218X_SRC_INC_SRC_YINC_SHIFT								16
#define	W218X_SRC_INC_UNK30											GENMASK(31, 30)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_SRC_INC_UNK30_SHIFT									30

/* Second source position; E2 scaling takes quarter pixels, start of the lower row of every pixel */
#define	W218X_SRC2_X_Y												0x2058
#define	W218X_SRC2_X_Y_SRC_Y										GENMASK(13, 0)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_SRC2_X_Y_SRC_Y_SHIFT									0
#define	W218X_SRC2_X_Y_UNK14										GENMASK(15, 14)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_SRC2_X_Y_UNK14_SHIFT									14
#define	W218X_SRC2_X_Y_SRC_X										GENMASK(29, 16)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_SRC2_X_Y_SRC_X_SHIFT									16
#define	W218X_SRC2_X_Y_UNK30										GENMASK(31, 30)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_SRC2_X_Y_UNK30_SHIFT									30

/* Second source chip address */
#define	W218X_SRC2_OFFSET											0x2060
#define	W218X_SRC2_OFFSET_SRC2_OFFSET								GENMASK(23, 0)			 // Bits 3:0 read 0
#define	W218X_SRC2_OFFSET_SRC2_OFFSET_SHIFT							0
#define	W218X_SRC2_OFFSET_UNK24										GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_SRC2_OFFSET_UNK24_SHIFT								24

/* Second source pitch in pixels */
#define	W218X_SRC2_PITCH											0x2064
#define	W218X_SRC2_PITCH_SRC2_PITCH									GENMASK(13, 0)			 // Bits 2:0 read 0
#define	W218X_SRC2_PITCH_SRC2_PITCH_SHIFT							0
#define	W218X_SRC2_PITCH_SRC2_PITCH_MUL								GENMASK(15, 14)			 // Marvin map; writable on the W2182
#define	W218X_SRC2_PITCH_SRC2_PITCH_MUL_SHIFT						14
#define	W218X_SRC2_PITCH_UNK16										GENMASK(31, 16)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_SRC2_PITCH_UNK16_SHIFT								16

/* 2D operation setup; a write also sets DST_X_DIR and DST_Y_DIR */
#define	W218X_DP_GUI_MASTER_CNTL									0x206C
#define	W218X_DP_GUI_MASTER_CNTL_GMC_SRC_PITCH_OFFSET_CNTL			BIT(0)					 // Take the source from SRC_OFFSET and SRC_PITCH
#define	W218X_DP_GUI_MASTER_CNTL_GMC_DST_PITCH_OFFSET_CNTL			BIT(1)					 // Take the destination from DST_OFFSET and DST_PITCH
#define	W218X_DP_GUI_MASTER_CNTL_GMC_SRC_CLIPPING					BIT(2)					 // Clip the source to SRC_SC_BOTTOM_RIGHT
#define	W218X_DP_GUI_MASTER_CNTL_GMC_DST_CLIPPING					BIT(3)					 // Clip the destination to the scissor
#define	W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE					GENMASK(7, 4)			 // Brush type
#define	W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE_SHIFT			4
#define	W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE_8x8MONOOPA		0x0
#define	W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE_8x8MONOTRA		0x10
#define	W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE_32x1MONOOPA		0x60
#define	W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE_32x1MONOTRA		0x70
#define	W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE_8x8COLOR		0xA0
#define	W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE_SOLIDCOLOR		0xD0
#define	W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE_NONE			0xF0
#define	W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE					GENMASK(11, 8)			 // Destination pixel format
#define	W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE_SHIFT				8
#define	W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE_8BPP				0x200
#define	W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE_16BPP_1555		0x300
#define	W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE_16BPP_565			0x400
#define	W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE_16BPP_444			0x500
#define	W218X_DP_GUI_MASTER_CNTL_GMC_SRC_DATATYPE					GENMASK(14, 12)			 // Source pixel format
#define	W218X_DP_GUI_MASTER_CNTL_GMC_SRC_DATATYPE_SHIFT				12
#define	W218X_DP_GUI_MASTER_CNTL_GMC_SRC_DATATYPE_1BPP_OPA			0x0
#define	W218X_DP_GUI_MASTER_CNTL_GMC_SRC_DATATYPE_1BPP_TRA			0x1000
#define	W218X_DP_GUI_MASTER_CNTL_GMC_SRC_DATATYPE_COLOR_SAME_AS_DST	0x3000
#define	W218X_DP_GUI_MASTER_CNTL_GMC_SRC_DATATYPE_SOLID_COLOR_BLT	0x4000
#define	W218X_DP_GUI_MASTER_CNTL_GMC_SRC_DATATYPE_4BPP				0x5000
#define	W218X_DP_GUI_MASTER_CNTL_GMC_BYTE_PIX_ORDER					BIT(15)					 // Mono pixels from the least significant bit
#define	W218X_DP_GUI_MASTER_CNTL_GMC_DEFAULT_SEL					BIT(16)					 // Marvin map; writable on the W2182
#define	W218X_DP_GUI_MASTER_CNTL_GMC_ROP3							GENMASK(24, 17)			 // Raster operation
#define	W218X_DP_GUI_MASTER_CNTL_GMC_ROP3_SHIFT						17
#define	W218X_DP_GUI_MASTER_CNTL_GMC_DP_SRC_SOURCE					GENMASK(27, 25)			 // Source location
#define	W218X_DP_GUI_MASTER_CNTL_GMC_DP_SRC_SOURCE_SHIFT			25
#define	W218X_DP_GUI_MASTER_CNTL_GMC_DP_SRC_SOURCE_MEM_LINEAR		0x2000000
#define	W218X_DP_GUI_MASTER_CNTL_GMC_DP_SRC_SOURCE_MEM_RECTANGULAR	0x4000000
#define	W218X_DP_GUI_MASTER_CNTL_GMC_DP_SRC_SOURCE_HOSTDATA_BIT		0x6000000
#define	W218X_DP_GUI_MASTER_CNTL_GMC_DP_SRC_SOURCE_HOSTDATA_BYTE	0x8000000
#define	W218X_DP_GUI_MASTER_CNTL_GMC_CLR_CMP_FCN_DIS				BIT(28)					 // Disable colour compare
#define	W218X_DP_GUI_MASTER_CNTL_UNK29								BIT(29)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DP_GUI_MASTER_CNTL_GMC_WR_MSK_DIS						BIT(30)					 // Disable DP_WRITE_MSK
#define	W218X_DP_GUI_MASTER_CNTL_GMC_DP_OP							BIT(31)					 // Route the operation through E2 arithmetic

/* Brush origin */
#define	W218X_BRUSH_Y_X												0x2074
#define	W218X_BRUSH_Y_X_BRUSH_X										GENMASK(4, 0)			 // Horizontal origin; start bit of a pen in lines
#define	W218X_BRUSH_Y_X_BRUSH_X_SHIFT								0
#define	W218X_BRUSH_Y_X_UNK5										BIT(5)					 // Writable, reset 0
#define	W218X_BRUSH_Y_X_UNK6										GENMASK(7, 6)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_BRUSH_Y_X_UNK6_SHIFT									6
#define	W218X_BRUSH_Y_X_BRUSH_Y										GENMASK(10, 8)			 // Vertical origin
#define	W218X_BRUSH_Y_X_BRUSH_Y_SHIFT								8
#define	W218X_BRUSH_Y_X_UNK11										GENMASK(13, 11)			 // Writable, reset 0x0
#define	W218X_BRUSH_Y_X_UNK11_SHIFT									11
#define	W218X_BRUSH_Y_X_UNK14										GENMASK(31, 14)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_BRUSH_Y_X_UNK14_SHIFT									14

/* Brush background colour */
#define	W218X_DP_BRUSH_BKGD_CLR										0x2078
#define	W218X_DP_BRUSH_BKGD_CLR_DP_BRUSH_BKGD_CLR					GENMASK(31, 0)			 // Marvin map; writable on the W2182
#define	W218X_DP_BRUSH_BKGD_CLR_DP_BRUSH_BKGD_CLR_SHIFT				0

/* Brush foreground colour */
#define	W218X_DP_BRUSH_FRGD_CLR										0x207C
#define	W218X_DP_BRUSH_FRGD_CLR_DP_BRUSH_FRGD_CLR					GENMASK(31, 0)			 // Marvin map; writable on the W2182
#define	W218X_DP_BRUSH_FRGD_CLR_DP_BRUSH_FRGD_CLR_SHIFT				0

/* Second source width */
#define	W218X_SRC2_WIDTH											0x2080
#define	W218X_SRC2_WIDTH_SRC2_WIDTH									GENMASK(13, 0)			 // Marvin map; writable on the W2182
#define	W218X_SRC2_WIDTH_SRC2_WIDTH_SHIFT							0
#define	W218X_SRC2_WIDTH_UNK14										GENMASK(31, 14)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_SRC2_WIDTH_UNK14_SHIFT								14

/* Second source height */
#define	W218X_SRC2_HEIGHT											0x2084
#define	W218X_SRC2_HEIGHT_SRC2_HEIGHT								GENMASK(13, 0)			 // Marvin map; writable on the W2182
#define	W218X_SRC2_HEIGHT_SRC2_HEIGHT_SHIFT							0
#define	W218X_SRC2_HEIGHT_UNK14										GENMASK(31, 14)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_SRC2_HEIGHT_UNK14_SHIFT								14

/* Second source increment */
#define	W218X_SRC2_INC												0x2088
#define	W218X_SRC2_INC_SRC2_XINC									GENMASK(13, 0)			 // Horizontal step, 0x1000 = one pixel (SRC_INC layout, ati-reg-probe)
#define	W218X_SRC2_INC_SRC2_XINC_SHIFT								0
#define	W218X_SRC2_INC_UNK14										GENMASK(15, 14)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_SRC2_INC_UNK14_SHIFT									14
#define	W218X_SRC2_INC_SRC2_YINC									GENMASK(29, 16)			 // Vertical step, 0x1000 = one row (SRC_INC layout, ati-reg-probe)
#define	W218X_SRC2_INC_SRC2_YINC_SHIFT								16
#define	W218X_SRC2_INC_UNK30										GENMASK(31, 30)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_SRC2_INC_UNK30_SHIFT									30

/* Brush pattern chip address */
#define	W218X_BRUSH_OFFSET											0x208C
#define	W218X_BRUSH_OFFSET_BRUSH_OFFSET								GENMASK(23, 0)			 // Bits 3:0 read 0; an 8x8 brush also ignores the bits below its size (ati-2d)
#define	W218X_BRUSH_OFFSET_BRUSH_OFFSET_SHIFT						0
#define	W218X_BRUSH_OFFSET_UNK24									GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_BRUSH_OFFSET_UNK24_SHIFT								24

/* Line start point, Y in bits 31:16 */
#define	W218X_DST_LINE_START										0x2090
#define	W218X_DST_LINE_START_DST_START_X							GENMASK(13, 0)			 // Marvin map; writable on the W2182
#define	W218X_DST_LINE_START_DST_START_X_SHIFT						0
#define	W218X_DST_LINE_START_UNK14									GENMASK(15, 14)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DST_LINE_START_UNK14_SHIFT							14
#define	W218X_DST_LINE_START_DST_START_Y							GENMASK(29, 16)			 // Marvin map; writable on the W2182
#define	W218X_DST_LINE_START_DST_START_Y_SHIFT						16
#define	W218X_DST_LINE_START_UNK30									GENMASK(31, 30)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DST_LINE_START_UNK30_SHIFT							30

/* Line end point, Y in bits 31:16; a write draws the line without the end point */
#define	W218X_DST_LINE_END											0x2094
#define	W218X_DST_LINE_END_DST_END_X								GENMASK(13, 0)			 // Marvin map; writable on the W2182
#define	W218X_DST_LINE_END_DST_END_X_SHIFT							0
#define	W218X_DST_LINE_END_UNK14									GENMASK(15, 14)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DST_LINE_END_UNK14_SHIFT								14
#define	W218X_DST_LINE_END_DST_END_Y_B0								GENMASK(23, 16)			 // Marvin map; writable on the W2182
#define	W218X_DST_LINE_END_DST_END_Y_B0_SHIFT						16
#define	W218X_DST_LINE_END_DST_END_Y_B1								GENMASK(29, 24)			 // Marvin map; writable on the W2182
#define	W218X_DST_LINE_END_DST_END_Y_B1_SHIFT						24
#define	W218X_DST_LINE_END_UNK30									GENMASK(31, 30)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DST_LINE_END_UNK30_SHIFT								30

/* Default scissor; 0 at reset clips everything */
#define	W218X_DEFAULT_SC_BOTTOM_RIGHT								0x20A8
#define	W218X_DEFAULT_SC_BOTTOM_RIGHT_DEFAULT_SC_RIGHT				GENMASK(13, 0)			 // Marvin map; writable on the W2182
#define	W218X_DEFAULT_SC_BOTTOM_RIGHT_DEFAULT_SC_RIGHT_SHIFT		0
#define	W218X_DEFAULT_SC_BOTTOM_RIGHT_UNK14							GENMASK(15, 14)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DEFAULT_SC_BOTTOM_RIGHT_UNK14_SHIFT					14
#define	W218X_DEFAULT_SC_BOTTOM_RIGHT_DEFAULT_SC_BOTTOM				GENMASK(29, 16)			 // Marvin map; writable on the W2182
#define	W218X_DEFAULT_SC_BOTTOM_RIGHT_DEFAULT_SC_BOTTOM_SHIFT		16
#define	W218X_DEFAULT_SC_BOTTOM_RIGHT_UNK30							GENMASK(31, 30)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DEFAULT_SC_BOTTOM_RIGHT_UNK30_SHIFT					30

/* Span width in bits 31:16 and X; a write fills the span at DST_HEIGHT_Y */
#define	W218X_DST_WIDTH_X											0x2188
#define	W218X_DST_WIDTH_X_DST_X										GENMASK(13, 0)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_DST_WIDTH_X_DST_X_SHIFT								0
#define	W218X_DST_WIDTH_X_UNK14										GENMASK(15, 14)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DST_WIDTH_X_UNK14_SHIFT								14
#define	W218X_DST_WIDTH_X_DST_WIDTH_B0								GENMASK(23, 16)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_DST_WIDTH_X_DST_WIDTH_B0_SHIFT						16
#define	W218X_DST_WIDTH_X_DST_WIDTH_B1								GENMASK(29, 24)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_DST_WIDTH_X_DST_WIDTH_B1_SHIFT						24
#define	W218X_DST_WIDTH_X_UNK30										GENMASK(31, 30)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DST_WIDTH_X_UNK30_SHIFT								30

/* Glyph height in bits 31:24, width in 23:16; a write starts the operation */
#define	W218X_DST_HEIGHT_WIDTH_8									0x218C
#define	W218X_DST_HEIGHT_WIDTH_8_UNK0								GENMASK(15, 0)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DST_HEIGHT_WIDTH_8_UNK0_SHIFT							0
#define	W218X_DST_HEIGHT_WIDTH_8_DST_WIDTH_B0						GENMASK(23, 16)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_DST_HEIGHT_WIDTH_8_DST_WIDTH_B0_SHIFT					16
#define	W218X_DST_HEIGHT_WIDTH_8_DST_HEIGHT							GENMASK(31, 24)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_DST_HEIGHT_WIDTH_8_DST_HEIGHT_SHIFT					24

/* Source position, X in bits 31:16; E2 scaling takes quarter pixels */
#define	W218X_SRC_X_Y												0x2190
#define	W218X_SRC_X_Y_SRC_Y											GENMASK(13, 0)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_SRC_X_Y_SRC_Y_SHIFT									0
#define	W218X_SRC_X_Y_UNK14											GENMASK(15, 14)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_SRC_X_Y_UNK14_SHIFT									14
#define	W218X_SRC_X_Y_SRC_X											GENMASK(29, 16)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_SRC_X_Y_SRC_X_SHIFT									16
#define	W218X_SRC_X_Y_UNK30											GENMASK(31, 30)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_SRC_X_Y_UNK30_SHIFT									30

/* Destination position, X in bits 31:16 */
#define	W218X_DST_X_Y												0x2194
#define	W218X_DST_X_Y_DST_Y											GENMASK(13, 0)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_DST_X_Y_DST_Y_SHIFT									0
#define	W218X_DST_X_Y_UNK14											GENMASK(15, 14)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DST_X_Y_UNK14_SHIFT									14
#define	W218X_DST_X_Y_DST_X											GENMASK(29, 16)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_DST_X_Y_DST_X_SHIFT									16
#define	W218X_DST_X_Y_UNK30											GENMASK(31, 30)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DST_X_Y_UNK30_SHIFT									30

/* Operation size, width in bits 31:16; a write starts the operation */
#define	W218X_DST_WIDTH_HEIGHT										0x2198
#define	W218X_DST_WIDTH_HEIGHT_DST_HEIGHT							GENMASK(13, 0)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_DST_WIDTH_HEIGHT_DST_HEIGHT_SHIFT						0
#define	W218X_DST_WIDTH_HEIGHT_UNK14								GENMASK(15, 14)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DST_WIDTH_HEIGHT_UNK14_SHIFT							14
#define	W218X_DST_WIDTH_HEIGHT_DST_WIDTH_B0							GENMASK(23, 16)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_DST_WIDTH_HEIGHT_DST_WIDTH_B0_SHIFT					16
#define	W218X_DST_WIDTH_HEIGHT_DST_WIDTH_B1							GENMASK(29, 24)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_DST_WIDTH_HEIGHT_DST_WIDTH_B1_SHIFT					24
#define	W218X_DST_WIDTH_HEIGHT_UNK30								GENMASK(31, 30)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DST_WIDTH_HEIGHT_UNK30_SHIFT							30

/* Span height in bits 31:16 and Y */
#define	W218X_DST_HEIGHT_Y											0x21A0
#define	W218X_DST_HEIGHT_Y_DST_Y									GENMASK(13, 0)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_DST_HEIGHT_Y_DST_Y_SHIFT								0
#define	W218X_DST_HEIGHT_Y_UNK14									GENMASK(15, 14)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DST_HEIGHT_Y_UNK14_SHIFT								14
#define	W218X_DST_HEIGHT_Y_DST_HEIGHT								GENMASK(29, 16)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_DST_HEIGHT_Y_DST_HEIGHT_SHIFT							16
#define	W218X_DST_HEIGHT_Y_UNK30									GENMASK(31, 30)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DST_HEIGHT_Y_UNK30_SHIFT								30

/* Source chip address */
#define	W218X_SRC_OFFSET											0x21AC
#define	W218X_SRC_OFFSET_SRC_OFFSET									GENMASK(23, 0)			 // Bits 3:0 read 0
#define	W218X_SRC_OFFSET_SRC_OFFSET_SHIFT							0
#define	W218X_SRC_OFFSET_UNK24										GENMASK(31, 24)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_SRC_OFFSET_UNK24_SHIFT								24

/* Source pitch in pixels */
#define	W218X_SRC_PITCH												0x21B0
#define	W218X_SRC_PITCH_SRC_PITCH									GENMASK(13, 0)			 // Bits 2:0 read 0
#define	W218X_SRC_PITCH_SRC_PITCH_SHIFT								0
#define	W218X_SRC_PITCH_SRC_PITCH_MUL								GENMASK(15, 14)			 // Marvin map; writable on the W2182
#define	W218X_SRC_PITCH_SRC_PITCH_MUL_SHIFT							14
#define	W218X_SRC_PITCH_UNK16										GENMASK(31, 16)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_SRC_PITCH_UNK16_SHIFT									16

/* Scissor top left, inclusive */
#define	W218X_SC_TOP_LEFT											0x21BC
#define	W218X_SC_TOP_LEFT_SC_LEFT									GENMASK(13, 0)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_SC_TOP_LEFT_SC_LEFT_SHIFT								0
#define	W218X_SC_TOP_LEFT_UNK14										GENMASK(15, 14)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_SC_TOP_LEFT_UNK14_SHIFT								14
#define	W218X_SC_TOP_LEFT_SC_TOP									GENMASK(29, 16)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_SC_TOP_LEFT_SC_TOP_SHIFT								16
#define	W218X_SC_TOP_LEFT_UNK30										GENMASK(31, 30)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_SC_TOP_LEFT_UNK30_SHIFT								30

/* Scissor bottom right, exclusive */
#define	W218X_SC_BOTTOM_RIGHT										0x21C0
#define	W218X_SC_BOTTOM_RIGHT_SC_RIGHT								GENMASK(13, 0)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_SC_BOTTOM_RIGHT_SC_RIGHT_SHIFT						0
#define	W218X_SC_BOTTOM_RIGHT_UNK14									GENMASK(15, 14)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_SC_BOTTOM_RIGHT_UNK14_SHIFT							14
#define	W218X_SC_BOTTOM_RIGHT_SC_BOTTOM								GENMASK(29, 16)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_SC_BOTTOM_RIGHT_SC_BOTTOM_SHIFT						16
#define	W218X_SC_BOTTOM_RIGHT_UNK30									GENMASK(31, 30)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_SC_BOTTOM_RIGHT_UNK30_SHIFT							30

/* Source clip bottom right, exclusive; reads 0 */
#define	W218X_SRC_SC_BOTTOM_RIGHT									0x21C4
#define	W218X_SRC_SC_BOTTOM_RIGHT_SC_RIGHT							GENMASK(13, 0)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_SRC_SC_BOTTOM_RIGHT_SC_RIGHT_SHIFT					0
#define	W218X_SRC_SC_BOTTOM_RIGHT_UNK14								GENMASK(15, 14)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_SRC_SC_BOTTOM_RIGHT_UNK14_SHIFT						14
#define	W218X_SRC_SC_BOTTOM_RIGHT_SC_BOTTOM							GENMASK(29, 16)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_SRC_SC_BOTTOM_RIGHT_SC_BOTTOM_SHIFT					16
#define	W218X_SRC_SC_BOTTOM_RIGHT_UNK30								GENMASK(31, 30)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_SRC_SC_BOTTOM_RIGHT_UNK30_SHIFT						30

/* Directions */
#define	W218X_DP_CNTL												0x21C8
#define	W218X_DP_CNTL_DST_X_DIR										BIT(0)					 // Destination left to right
#define	W218X_DP_CNTL_DST_Y_DIR										BIT(1)					 // Destination top to bottom
#define	W218X_DP_CNTL_SRC_X_DIR										BIT(2)					 // Source left to right
#define	W218X_DP_CNTL_SRC_Y_DIR										BIT(3)					 // Source top to bottom
#define	W218X_DP_CNTL_DST_MAJOR_X									BIT(4)					 // Destination walks rows first
#define	W218X_DP_CNTL_SRC_MAJOR_X									BIT(5)					 // Source walks rows first
#define	W218X_DP_CNTL_UNK6											GENMASK(31, 6)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DP_CNTL_UNK6_SHIFT									6

/* Destination directions of DP_CNTL */
#define	W218X_DP_CNTL_DST_DIR										0x21CC
#define	W218X_DP_CNTL_DST_DIR_UNK0									GENMASK(14, 0)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DP_CNTL_DST_DIR_UNK0_SHIFT							0
#define	W218X_DP_CNTL_DST_DIR_DST_Y_DIR								BIT(15)					 // Marvin map; writable on the W2182
#define	W218X_DP_CNTL_DST_DIR_UNK16									GENMASK(30, 16)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DP_CNTL_DST_DIR_UNK16_SHIFT							16
#define	W218X_DP_CNTL_DST_DIR_DST_X_DIR								BIT(31)					 // Marvin map; writable on the W2182

/* Motion compensation start */
#define	W218X_MVC_CNTL_START										0x21E0
#define	W218X_MVC_CNTL_START_MC_CNTL_SRC_1_INDEX					GENMASK(3, 0)			 // Marvin map; writable on the W2182
#define	W218X_MVC_CNTL_START_MC_CNTL_SRC_1_INDEX_SHIFT				0
#define	W218X_MVC_CNTL_START_MC_CNTL_DST_OFFSET						GENMASK(23, 4)			 // Marvin map; writable on the W2182
#define	W218X_MVC_CNTL_START_MC_CNTL_DST_OFFSET_SHIFT				4
#define	W218X_MVC_CNTL_START_MC_DST_PITCH_MUL						GENMASK(25, 24)			 // Marvin map; writable on the W2182
#define	W218X_MVC_CNTL_START_MC_DST_PITCH_MUL_SHIFT					24
#define	W218X_MVC_CNTL_START_MC_CNTL_SRC_2_INDEX					GENMASK(28, 26)			 // Marvin map; writable on the W2182
#define	W218X_MVC_CNTL_START_MC_CNTL_SRC_2_INDEX_SHIFT				26
#define	W218X_MVC_CNTL_START_MC_CNTL_WIDTH_HEIGHT_SEL				GENMASK(31, 29)			 // Marvin map; writable on the W2182
#define	W218X_MVC_CNTL_START_MC_CNTL_WIDTH_HEIGHT_SEL_SHIFT			29

/* E2 global alpha, bytes 0/1/2 for R/G/B */
#define	W218X_GLOBAL_ALPHA											0x2210
#define	W218X_GLOBAL_ALPHA_ALPHA_R									GENMASK(7, 0)			 // Marvin map; writable on the W2182
#define	W218X_GLOBAL_ALPHA_ALPHA_R_SHIFT							0
#define	W218X_GLOBAL_ALPHA_ALPHA_G									GENMASK(15, 8)			 // Marvin map; writable on the W2182
#define	W218X_GLOBAL_ALPHA_ALPHA_G_SHIFT							8
#define	W218X_GLOBAL_ALPHA_ALPHA_B									GENMASK(23, 16)			 // Marvin map; writable on the W2182
#define	W218X_GLOBAL_ALPHA_ALPHA_B_SHIFT							16
#define	W218X_GLOBAL_ALPHA_ALPHA_A									GENMASK(31, 24)			 // Marvin map; writable on the W2182
#define	W218X_GLOBAL_ALPHA_ALPHA_A_SHIFT							24

/* E2 arithmetic setup */
#define	W218X_E2_ARITHMETIC_CNTL									0x2220
#define	W218X_E2_ARITHMETIC_CNTL_OPCODE								GENMASK(4, 0)			 // Operation
#define	W218X_E2_ARITHMETIC_CNTL_OPCODE_SHIFT						0
#define	W218X_E2_ARITHMETIC_CNTL_OPCODE_GLBALP_ADD_SRC2				0x0
#define	W218X_E2_ARITHMETIC_CNTL_OPCODE_GLBALP_SUB_SRC2				0x1
#define	W218X_E2_ARITHMETIC_CNTL_OPCODE_SRC1_ADD_SRC2				0x2
#define	W218X_E2_ARITHMETIC_CNTL_OPCODE_SRC1_SUB_SRC2				0x3
#define	W218X_E2_ARITHMETIC_CNTL_OPCODE_DST_SADDBLEND_SRC2			0x4
#define	W218X_E2_ARITHMETIC_CNTL_OPCODE_DST_CADDBLEND_SRC2			0x5
#define	W218X_E2_ARITHMETIC_CNTL_OPCODE_DST_CSUBBLEND_SRC2			0x6
#define	W218X_E2_ARITHMETIC_CNTL_OPCODE_LF_SRC2						0x7
#define	W218X_E2_ARITHMETIC_CNTL_OPCODE_SCALE_SRC2					0x8
#define	W218X_E2_ARITHMETIC_CNTL_OPCODE_STRETCH_SRC2				0x9
#define	W218X_E2_ARITHMETIC_CNTL_OPCODE_SRC1_4BPPCPYWEXP			0xA
#define	W218X_E2_ARITHMETIC_CNTL_OPCODE_DELTA						0x10
#define	W218X_E2_ARITHMETIC_CNTL_SHIFTRIGHT							GENMASK(8, 5)			 // Marvin map; writable on the W2182
#define	W218X_E2_ARITHMETIC_CNTL_SHIFTRIGHT_SHIFT					5
#define	W218X_E2_ARITHMETIC_CNTL_CLAMP								BIT(9)					 // Saturate instead of wrapping
#define	W218X_E2_ARITHMETIC_CNTL_ROUNDING							GENMASK(11, 10)			 // Marvin map; writable on the W2182
#define	W218X_E2_ARITHMETIC_CNTL_ROUNDING_SHIFT						10
#define	W218X_E2_ARITHMETIC_CNTL_FILTER_N							GENMASK(14, 12)			 // Marvin map; writable on the W2182
#define	W218X_E2_ARITHMETIC_CNTL_FILTER_N_SHIFT						12
#define	W218X_E2_ARITHMETIC_CNTL_UNK15								BIT(15)					 // Writable, reset 0
#define	W218X_E2_ARITHMETIC_CNTL_SRCBLEND_INV						BIT(16)					 // Use 15 minus the source factor
#define	W218X_E2_ARITHMETIC_CNTL_SRCBLEND							GENMASK(20, 17)			 // Source factor
#define	W218X_E2_ARITHMETIC_CNTL_SRCBLEND_SHIFT						17
#define	W218X_E2_ARITHMETIC_CNTL_SRCBLEND_GLOBALALPHA				0x0
#define	W218X_E2_ARITHMETIC_CNTL_SRCBLEND_ZERO						0x20000
#define	W218X_E2_ARITHMETIC_CNTL_SRCBLEND_SRC2ALPHA					0x40000
#define	W218X_E2_ARITHMETIC_CNTL_SRCBLEND_DSTALPHA					0x60000
#define	W218X_E2_ARITHMETIC_CNTL_SRCBLEND_ALPHA1PLANE				0x80000
#define	W218X_E2_ARITHMETIC_CNTL_UNK21								GENMASK(23, 21)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_E2_ARITHMETIC_CNTL_UNK21_SHIFT						21
#define	W218X_E2_ARITHMETIC_CNTL_DSTBLEND_INV						BIT(24)					 // Use 15 minus the destination factor
#define	W218X_E2_ARITHMETIC_CNTL_DSTBLEND							GENMASK(28, 25)			 // Destination factor
#define	W218X_E2_ARITHMETIC_CNTL_DSTBLEND_SHIFT						25
#define	W218X_E2_ARITHMETIC_CNTL_DSTBLEND_GLOBALALPHA				0x0
#define	W218X_E2_ARITHMETIC_CNTL_DSTBLEND_ZERO						0x2000000
#define	W218X_E2_ARITHMETIC_CNTL_DST_SIGNED							BIT(29)					 // Marvin map; writable on the W2182
#define	W218X_E2_ARITHMETIC_CNTL_AUTOINC							BIT(30)					 // Marvin map; writable on the W2182
#define	W218X_E2_ARITHMETIC_CNTL_MC_BLEND_ROUND_DISABLE				BIT(31)					 // Marvin map; writable on the W2182

/* Colour compare control */
#define	W218X_CLR_CMP_CNTL											0x2230
#define	W218X_CLR_CMP_CNTL_CLR_CMP_FCN_SRC							GENMASK(2, 0)			 // Source compare function
#define	W218X_CLR_CMP_CNTL_CLR_CMP_FCN_SRC_SHIFT					0
#define	W218X_CLR_CMP_CNTL_CLR_CMP_FCN_SRC_FALSE					0x0
#define	W218X_CLR_CMP_CNTL_CLR_CMP_FCN_SRC_TRUE						0x1
#define	W218X_CLR_CMP_CNTL_CLR_CMP_FCN_SRC_DRAWONEQ					0x4
#define	W218X_CLR_CMP_CNTL_CLR_CMP_FCN_SRC_DRAWONNEQ				0x5
#define	W218X_CLR_CMP_CNTL_CLR_CMP_FCN_SRC_FLIPONEQ					0x7
#define	W218X_CLR_CMP_CNTL_UNK3										GENMASK(7, 3)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CLR_CMP_CNTL_UNK3_SHIFT								3
#define	W218X_CLR_CMP_CNTL_CLR_CMP_FCN_DST							GENMASK(10, 8)			 // Destination compare function
#define	W218X_CLR_CMP_CNTL_CLR_CMP_FCN_DST_SHIFT					8
#define	W218X_CLR_CMP_CNTL_CLR_CMP_FCN_DST_FALSE					0x0
#define	W218X_CLR_CMP_CNTL_CLR_CMP_FCN_DST_TRUE						0x100
#define	W218X_CLR_CMP_CNTL_CLR_CMP_FCN_DST_DRAWONEQ					0x400
#define	W218X_CLR_CMP_CNTL_CLR_CMP_FCN_DST_DRAWONNEQ				0x500
#define	W218X_CLR_CMP_CNTL_UNK11									GENMASK(23, 11)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CLR_CMP_CNTL_UNK11_SHIFT								11
#define	W218X_CLR_CMP_CNTL_CLR_CMP_SRC								GENMASK(25, 24)			 // Compared pixels
#define	W218X_CLR_CMP_CNTL_CLR_CMP_SRC_SHIFT						24
#define	W218X_CLR_CMP_CNTL_CLR_CMP_SRC_DST							0x0
#define	W218X_CLR_CMP_CNTL_CLR_CMP_SRC_SRC							0x1000000
#define	W218X_CLR_CMP_CNTL_CLR_CMP_SRC_SRCANDDST					0x2000000
#define	W218X_CLR_CMP_CNTL_CLR_CMP_SRC_HILITE						0x3000000
#define	W218X_CLR_CMP_CNTL_UNK26									GENMASK(31, 26)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_CLR_CMP_CNTL_UNK26_SHIFT								26

/* Source key colour */
#define	W218X_CLR_CMP_CLR_SRC										0x2234
#define	W218X_CLR_CMP_CLR_SRC_CLR_CMP_CLR_SRC						GENMASK(31, 0)			 // Marvin map; writable on the W2182
#define	W218X_CLR_CMP_CLR_SRC_CLR_CMP_CLR_SRC_SHIFT					0

/* Destination key colour */
#define	W218X_CLR_CMP_CLR_DST										0x2238
#define	W218X_CLR_CMP_CLR_DST_CLR_CMP_CLR_DST						GENMASK(31, 0)			 // Marvin map; writable on the W2182
#define	W218X_CLR_CMP_CLR_DST_CLR_CMP_CLR_DST_SHIFT					0

/* Compared colour bits */
#define	W218X_CLR_CMP_MSK											0x223C
#define	W218X_CLR_CMP_MSK_CLR_CMP_MSK								GENMASK(31, 0)			 // Marvin map; writable on the W2182
#define	W218X_CLR_CMP_MSK_CLR_CMP_MSK_SHIFT							0

/* Source foreground colour */
#define	W218X_DP_SRC_FRGD_CLR										0x2240
#define	W218X_DP_SRC_FRGD_CLR_DP_SRC_FRGD_CLR						GENMASK(31, 0)			 // Marvin map; writable on the W2182
#define	W218X_DP_SRC_FRGD_CLR_DP_SRC_FRGD_CLR_SHIFT					0

/* Source background colour */
#define	W218X_DP_SRC_BKGD_CLR										0x2244
#define	W218X_DP_SRC_BKGD_CLR_DP_SRC_BKGD_CLR						GENMASK(31, 0)			 // Marvin map; writable on the W2182
#define	W218X_DP_SRC_BKGD_CLR_DP_SRC_BKGD_CLR_SHIFT					0

/* Data types */
#define	W218X_DP_DATATYPE											0x22C4
#define	W218X_DP_DATATYPE_DP_DST_DATATYPE							GENMASK(3, 0)			 // Destination pixel format; E2 operations hang with 0
#define	W218X_DP_DATATYPE_DP_DST_DATATYPE_SHIFT						0
#define	W218X_DP_DATATYPE_DP_DST_DATATYPE_BPP16_565					0x4
#define	W218X_DP_DATATYPE_UNK4										GENMASK(7, 4)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DP_DATATYPE_UNK4_SHIFT								4
#define	W218X_DP_DATATYPE_DP_BRUSH_DATATYPE							GENMASK(11, 8)			 // Brush type
#define	W218X_DP_DATATYPE_DP_BRUSH_DATATYPE_SHIFT					8
#define	W218X_DP_DATATYPE_DP_BRUSH_DATATYPE_NONE					0xF00
#define	W218X_DP_DATATYPE_DP_SRC2_TYPE								BIT(12)					 // Second source
#define	W218X_DP_DATATYPE_DP_SRC2_TYPE_BRUSH						0x0
#define	W218X_DP_DATATYPE_DP_SRC2_TYPE_SRC							0x1000
#define	W218X_DP_DATATYPE_DP_SRC2_DATATYPE							GENMASK(15, 13)			 // Second source pixel format
#define	W218X_DP_DATATYPE_DP_SRC2_DATATYPE_SHIFT					13
#define	W218X_DP_DATATYPE_DP_SRC2_DATATYPE_COLOR_SAME_AS_DST		0x6000
#define	W218X_DP_DATATYPE_DP_SRC_DATATYPE							GENMASK(18, 16)			 // Source pixel format
#define	W218X_DP_DATATYPE_DP_SRC_DATATYPE_SHIFT						16
#define	W218X_DP_DATATYPE_DP_SRC_DATATYPE_1BPP_OPA					0x0
#define	W218X_DP_DATATYPE_DP_SRC_DATATYPE_1BPP_TRA					0x10000
#define	W218X_DP_DATATYPE_DP_SRC_DATATYPE_COLOR_SAME_AS_DST			0x30000
#define	W218X_DP_DATATYPE_DP_SRC_DATATYPE_SOLID_COLOR_BLT			0x40000
#define	W218X_DP_DATATYPE_DP_SRC_DATATYPE_4BPP						0x50000
#define	W218X_DP_DATATYPE_UNK19										GENMASK(23, 19)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DP_DATATYPE_UNK19_SHIFT								19
#define	W218X_DP_DATATYPE_UNK24										GENMASK(25, 24)			 // Writable, reset 0x0
#define	W218X_DP_DATATYPE_UNK24_SHIFT								24
#define	W218X_DP_DATATYPE_UNK26										GENMASK(29, 26)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DP_DATATYPE_UNK26_SHIFT								26
#define	W218X_DP_DATATYPE_DP_BYTE_PIX_ORDER							BIT(30)					 // Mono pixels from the least significant bit
#define	W218X_DP_DATATYPE_UNK31										BIT(31)					 // Writable, reset 0

/* Raster operation setup */
#define	W218X_DP_MIX												0x22C8
#define	W218X_DP_MIX_DP_ROP4_BKGD									GENMASK(7, 0)			 // Raster operation where the ROP4 mask is 0
#define	W218X_DP_MIX_DP_ROP4_BKGD_SHIFT								0
#define	W218X_DP_MIX_DP_SRC_SOURCE									GENMASK(10, 8)			 // Source location
#define	W218X_DP_MIX_DP_SRC_SOURCE_SHIFT							8
#define	W218X_DP_MIX_DP_SRC_SOURCE_MEM_LINEAR						0x100
#define	W218X_DP_MIX_DP_SRC_SOURCE_MEM_RECTANGULAR					0x200
#define	W218X_DP_MIX_DP_SRC_SOURCE_HOSTDATA_BIT						0x300
#define	W218X_DP_MIX_DP_SRC_SOURCE_HOSTDATA_BYTE					0x400
#define	W218X_DP_MIX_DP_SRC2_SOURCE									GENMASK(13, 11)			 // Second source location
#define	W218X_DP_MIX_DP_SRC2_SOURCE_SHIFT							11
#define	W218X_DP_MIX_DP_SRC2_SOURCE_MEM_LINEAR						0x800
#define	W218X_DP_MIX_DP_SRC2_SOURCE_MEM_RECTANGULAR					0x1000
#define	W218X_DP_MIX_DP_SRC2_SOURCE_HOSTDATA_BIT					0x1800
#define	W218X_DP_MIX_DP_SRC2_SOURCE_HOSTDATA_BYTE					0x2000
#define	W218X_DP_MIX_UNK14											GENMASK(15, 14)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DP_MIX_UNK14_SHIFT									14
#define	W218X_DP_MIX_DP_ROP3										GENMASK(23, 16)			 // Raster operation
#define	W218X_DP_MIX_DP_ROP3_SHIFT									16
#define	W218X_DP_MIX_DP_OP											BIT(24)					 // Route the operation through E2 arithmetic
#define	W218X_DP_MIX_DP_ROP_TYPE									BIT(25)					 // Use ROP4
#define	W218X_DP_MIX_DP_ROP4_MASK_SOURCE							GENMASK(28, 26)			 // ROP4 mask location
#define	W218X_DP_MIX_DP_ROP4_MASK_SOURCE_SHIFT						26
#define	W218X_DP_MIX_DP_ROP4_MASK_SOURCE_HOSTDATA_BIT				0xC000000
#define	W218X_DP_MIX_UNK29											BIT(29)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_DP_MIX_DIS_ROP_SRC_USES_DST_W_H						BIT(30)					 // Marvin map; writable on the W2182
#define	W218X_DP_MIX_DIS_SRC_USES_DST_DIRMAJ						BIT(31)					 // Walk the source in the destination direction and major

/* Written colour bits */
#define	W218X_DP_WRITE_MSK											0x22CC
#define	W218X_DP_WRITE_MSK_DP_WRITE_MSK								GENMASK(31, 0)			 // Marvin map; writable on the W2182
#define	W218X_DP_WRITE_MSK_DP_WRITE_MSK_SHIFT						0

/* Host data */
#define	W218X_HOST_DATA(n)											(0x23C0 + ((n) * 0x4))
#define	W218X_HOST_DATA_HOST_DATA									GENMASK(31, 0)
#define	W218X_HOST_DATA_HOST_DATA_SHIFT								0

/* Host data like HOST_DATA; an operation ends with its last pixel, not with this write */
#define	W218X_HOST_DATA_LAST										0x23E0
#define	W218X_HOST_DATA_LAST_HOST_DATA_LAST							GENMASK(31, 0)			 // Marvin map; reads 0 after writes on the W2182
#define	W218X_HOST_DATA_LAST_HOST_DATA_LAST_SHIFT					0

/* Written once at host interface init by ati_configure_display_interfaces */
#define	W218X_MMREG_23E8											0x23E8
#define	W218X_MMREG_23E8_UNK0										BIT(0)					 // Writable, reset 1
#define	W218X_MMREG_23E8_UNK1										BIT(1)					 // Cleared at host interface init
#define	W218X_MMREG_23E8_UNK2										GENMASK(3, 2)			 // Writable, reset 0x0
#define	W218X_MMREG_23E8_UNK2_SHIFT									2
#define	W218X_MMREG_23E8_UNK4										GENMASK(5, 4)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MMREG_23E8_UNK4_SHIFT									4
#define	W218X_MMREG_23E8_UNK6										GENMASK(7, 6)			 // Writable, reset 0x0
#define	W218X_MMREG_23E8_UNK6_SHIFT									6
#define	W218X_MMREG_23E8_UNK8										GENMASK(9, 8)			 // Cleared at host interface init
#define	W218X_MMREG_23E8_UNK8_SHIFT									8
#define	W218X_MMREG_23E8_UNK10										BIT(10)					 // Set at host interface init
#define	W218X_MMREG_23E8_UNK11										BIT(11)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MMREG_23E8_UNK12										GENMASK(13, 12)			 // Writable, reset 0x0
#define	W218X_MMREG_23E8_UNK12_SHIFT								12
#define	W218X_MMREG_23E8_UNK14										GENMASK(31, 14)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_MMREG_23E8_UNK14_SHIFT								14

/* Wait conditions of the command FIFO; the register writes behind it wait in the FIFO */
#define	W218X_WAIT_UNTIL											0x2400
#define	W218X_WAIT_UNTIL_UNK0										GENMASK(2, 0)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_WAIT_UNTIL_UNK0_SHIFT									0
#define	W218X_WAIT_UNTIL_WAIT_DB_BUF_UPDATE							BIT(3)					 // Stall while a GRAPHIC_DB_BUF_CNTL update is pending; released by the frame that applies it (ati-display)
#define	W218X_WAIT_UNTIL_WAIT_VSYNC									BIT(4)					 // Stall until the next frame ends (firmware ati_display_set_surface, AHI WAIT_UNTIL__WAIT_VSYNC)
#define	W218X_WAIT_UNTIL_UNK5										BIT(5)					 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_WAIT_UNTIL_WAIT_RTDMA_IDLE							BIT(6)					 // Marvin map; reads 1 after writes on the W2182
#define	W218X_WAIT_UNTIL_WAIT_RTDMA_VIP_WRITE_IDLE					BIT(7)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_WAIT_UNTIL_WAIT_RTDMA_VP_WRITE_IDLE					BIT(8)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_WAIT_UNTIL_WAIT_DMA_IDLE								BIT(9)					 // Marvin map; reads 1 after writes on the W2182
#define	W218X_WAIT_UNTIL_WAIT_CMDFIFO								BIT(10)					 // Marvin map; reads 0 after writes on the W2182
#define	W218X_WAIT_UNTIL_UNK11										GENMASK(13, 11)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_WAIT_UNTIL_UNK11_SHIFT								11
#define	W218X_WAIT_UNTIL_WAIT_2D_IDLE								BIT(14)					 // Stall until the 2D engine is idle
#define	W218X_WAIT_UNTIL_WAIT_3D_IDLECLEAN							BIT(15)					 // Marvin map; reads 1 after writes on the W2182
#define	W218X_WAIT_UNTIL_WAIT_2D_IDLECLEAN							BIT(16)					 // Stall until the 2D engine is idle
#define	W218X_WAIT_UNTIL_UNK17										BIT(17)					 // Reads 1 after writing ones or zeros
#define	W218X_WAIT_UNTIL_WAIT_BM_CLEAN								BIT(18)					 // Marvin map; reads 1 after writes on the W2182
#define	W218X_WAIT_UNTIL_UNK19										BIT(19)					 // Reads 1 after writing ones or zeros
#define	W218X_WAIT_UNTIL_CMDFIFO_ENTRIES							GENMASK(26, 20)			 // Marvin map; partly writable on the W2182
#define	W218X_WAIT_UNTIL_CMDFIFO_ENTRIES_SHIFT						20
#define	W218X_WAIT_UNTIL_UNK27										GENMASK(31, 27)			 // Reads 0 after writing ones or zeros (read only, write only or locked)
#define	W218X_WAIT_UNTIL_UNK27_SHIFT								27

/* Not referenced by host firmware */
#define	W218X_MMREG_240C											0x240C
#define	W218X_MMREG_240C_UNK0										GENMASK(31, 0)			 // Read only, reads 0x110
#define	W218X_MMREG_240C_UNK0_SHIFT									0
