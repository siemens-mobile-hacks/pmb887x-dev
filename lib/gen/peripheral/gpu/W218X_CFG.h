#pragma once

#include <bitops.h> // IWYU pragma: export

// W218X_CFG
// ATI Imageon W218x configuration registers, selected by index through the host window
/* Channel A indirect address bits 7:0 */
#define	W218X_CFG_IND_ADDR_A_0							0x00
#define	W218X_CFG_IND_ADDR_A_0_IND_ADDR_A				GENMASK(7, 0)	 // Address bits 7:0
#define	W218X_CFG_IND_ADDR_A_0_IND_ADDR_A_SHIFT			0

/* Channel A indirect address bits 15:8 */
#define	W218X_CFG_IND_ADDR_A_1							0x01
#define	W218X_CFG_IND_ADDR_A_1_IND_ADDR_A				GENMASK(7, 0)	 // Address bits 15:8
#define	W218X_CFG_IND_ADDR_A_1_IND_ADDR_A_SHIFT			0

/* Channel A indirect address bits 23:16 */
#define	W218X_CFG_IND_ADDR_A_2							0x02
#define	W218X_CFG_IND_ADDR_A_2_IND_ADDR_A				GENMASK(7, 0)	 // Address bits 23:16
#define	W218X_CFG_IND_ADDR_A_2_IND_ADDR_A_SHIFT			0

/* Channel A access to registers and frame buffer at IND_ADDR_A */
#define	W218X_CFG_IND_DATA_A_0							0x03
#define	W218X_CFG_IND_DATA_A_0_IND_DATA_A				GENMASK(7, 0)	 // Data byte; in indirect mode bit 3 is RD_DATA_RDY_A when AD[0] = 1 (W2250 TRM Table 3-19)
#define	W218X_CFG_IND_DATA_A_0_IND_DATA_A_SHIFT			0

/* Start of the MM register space in 64 KiB units */
#define	W218X_CFG_REG_BASE								0x04
#define	W218X_CFG_REG_BASE_REG_BASE						GENMASK(7, 0)	 // MM base in 64 KiB units, reset 1
#define	W218X_CFG_REG_BASE_REG_BASE_SHIFT				0

/* Indirect interface control */
#define	W218X_CFG_INTF_CNTL								0x05
#define	W218X_CFG_INTF_CNTL_AD_INC_A					BIT(0)			 // Increment IND_ADDR_A after each access
#define	W218X_CFG_INTF_CNTL_RING_BUF_A					BIT(1)			 // Wrap channel A frame buffer accesses inside WRAP_BUF_A
#define	W218X_CFG_INTF_CNTL_RD_FETCH_TRIGGER_A			BIT(2)			 // Fetches nothing on the W2182, only polling the status port does (ati-bus-modes); W2250 TRM Table 3-20: write 1 to fetch the dword at IND_ADDR_A
#define	W218X_CFG_INTF_CNTL_RD_DATA_RDY_A				BIT(3)			 // A dword fetched at IND_ADDR_A is waiting; polling this bit fetches nothing, and no new fetch starts until the dword is read (ati-bus-modes)
#define	W218X_CFG_INTF_CNTL_AD_INC_B					BIT(4)			 // Increment IND_ADDR_B after each access
#define	W218X_CFG_INTF_CNTL_RING_BUF_B					BIT(5)			 // Wrap channel B frame buffer accesses inside WRAP_BUF_B
#define	W218X_CFG_INTF_CNTL_RD_FETCH_TRIGGER_B			BIT(6)			 // Fetches nothing on the W2182, only polling the status port does (ati-bus-modes); W2250 TRM Table 3-20: write 1 to fetch the dword at IND_ADDR_B
#define	W218X_CFG_INTF_CNTL_RD_DATA_RDY_B				BIT(7)			 // A dword fetched at IND_ADDR_B is waiting; polling this bit fetches nothing, and no new fetch starts until the dword is read (ati-bus-modes)

/* Chip status and control */
#define	W218X_CFG_STATUS								0x06
#define	W218X_CFG_STATUS_WR_FIFO_AVAILABLE_SPACE		GENMASK(1, 0)	 // Write FIFO space: 0 full, 1 two, 2 four, 3 eight entries (W2250 TRM Table 3-21)
#define	W218X_CFG_STATUS_WR_FIFO_AVAILABLE_SPACE_SHIFT	0
#define	W218X_CFG_STATUS_FBUF_WR_PIPE_EMP				BIT(2)			 // Frame buffer write path is empty (W2250 TRM Table 3-21)
#define	W218X_CFG_STATUS_SOFT_RESET						BIT(3)			 // Hold the whole chip in reset
#define	W218X_CFG_STATUS_SYSTEM_PWM_MODE				GENMASK(5, 4)	 // Current power-management mode
#define	W218X_CFG_STATUS_SYSTEM_PWM_MODE_SHIFT			4
#define	W218X_CFG_STATUS_SYSTEM_PWM_MODE_FAST			0x0
#define	W218X_CFG_STATUS_SYSTEM_PWM_MODE_NORMAL			0x10
#define	W218X_CFG_STATUS_SYSTEM_PWM_MODE_TURBO			0x20
#define	W218X_CFG_STATUS_SYSTEM_PWM_MODE_SUSPEND		0x30
#define	W218X_CFG_STATUS_MEM_ACCESS_DIS					BIT(6)			 // Has no effect on the W2182 (measured with a probe); W2250 TRM Table 3-21: block every register and frame buffer access
#define	W218X_CFG_STATUS_EN_PRE_FETCH					BIT(7)			 // Read prefetch enable (W2250 TRM Table 3-21)

/* Host interface defaults */
#define	W218X_CFG_CPU_DEFAULTS							0x07
#define	W218X_CFG_CPU_DEFAULTS_UNPACK_RD_DATA			BIT(0)			 // Drive read data most significant byte first
#define	W218X_CFG_CPU_DEFAULTS_ACCESS_IND_ADDR_A		BIT(1)			 // Advance the index past IND_ADDR_A_0 on address writes
#define	W218X_CFG_CPU_DEFAULTS_ACCESS_IND_ADDR_B		BIT(2)			 // Advance the index past IND_ADDR_B_0 on address writes
#define	W218X_CFG_CPU_DEFAULTS_ACCESS_SCRATCH_REG		BIT(3)			 // Read the whole SCRATCH_REG0 dword through SCRATCH
#define	W218X_CFG_CPU_DEFAULTS_PACK_WR_DATA				BIT(4)			 // Expect write data most significant byte first
#define	W218X_CFG_CPU_DEFAULTS_TRANSITION_SIZE			BIT(5)			 // IND_DATA writes in non-dword mode (W2250 TRM Table 3-22)
#define	W218X_CFG_CPU_DEFAULTS_UPDATE_RECTANGLE_PARAM	BIT(6)			 // Take the next two written bytes as rectangle pitch and length
#define	W218X_CFG_CPU_DEFAULTS_RD_FETCH_SCRATCH			BIT(7)			 // Reads 0 on the W2182, SCRATCH always follows SCRATCH_REG0 (ati-host); W2250 TRM Table 3-22: write 1 to copy

/* Channel B indirect address bits 7:0 */
#define	W218X_CFG_IND_ADDR_B_0							0x08
#define	W218X_CFG_IND_ADDR_B_0_IND_ADDR_B				GENMASK(7, 0)	 // Address bits 7:0
#define	W218X_CFG_IND_ADDR_B_0_IND_ADDR_B_SHIFT			0

/* Channel B indirect address bits 15:8 */
#define	W218X_CFG_IND_ADDR_B_1							0x09
#define	W218X_CFG_IND_ADDR_B_1_IND_ADDR_B				GENMASK(7, 0)	 // Address bits 15:8
#define	W218X_CFG_IND_ADDR_B_1_IND_ADDR_B_SHIFT			0

/* Channel B indirect address bits 23:16 */
#define	W218X_CFG_IND_ADDR_B_2							0x0A
#define	W218X_CFG_IND_ADDR_B_2_IND_ADDR_B				GENMASK(7, 0)	 // Address bits 23:16
#define	W218X_CFG_IND_ADDR_B_2_IND_ADDR_B_SHIFT			0

/* Channel B access to registers and frame buffer at IND_ADDR_B */
#define	W218X_CFG_IND_DATA_B_0							0x0B
#define	W218X_CFG_IND_DATA_B_0_IND_DATA_B				GENMASK(7, 0)	 // Data byte; in indirect mode bit 3 is RD_DATA_RDY_B when AD[0] = 1 (W2250 TRM Table 3-19)
#define	W218X_CFG_IND_DATA_B_0_IND_DATA_B_SHIFT			0

/* Command processor ring read pointer bits 7:0 */
#define	W218X_CFG_PM4_RPTR								0x0C
#define	W218X_CFG_PM4_RPTR_PM4_RPTR						GENMASK(7, 0)	 // Read only
#define	W218X_CFG_PM4_RPTR_PM4_RPTR_SHIFT				0

/* Bus protocol configuration */
#define	W218X_CFG_BUS_CNTL								0x0D
#define	W218X_CFG_BUS_CNTL_DIS_WAITB					BIT(0)			 // Disable the WAITb output (W2250 TRM Table 3-23)
#define	W218X_CFG_BUS_CNTL_SEL_BE						BIT(1)			 // Take the byte enable from IND_ADDR bit 0
#define	W218X_CFG_BUS_CNTL_UPDATE_RECTANGLE_PARAM_W		BIT(2)			 // 1 takes the next halfword as rectangle parameters; reads CPU_DEFAULTS bit 6
#define	W218X_CFG_BUS_CNTL_RECTANGLE_ACCESS				BIT(3)			 // Increment IND_ADDR_A along a rectangle
#define	W218X_CFG_BUS_CNTL_EN_SUSTAIN_DWORD_ADDR_A		BIT(4)			 // Keep IND_ADDR_A inside one dword
#define	W218X_CFG_BUS_CNTL_EN_SUSTAIN_DWORD_ADDR_B		BIT(5)			 // Keep IND_ADDR_B inside one dword
#define	W218X_CFG_BUS_CNTL_EN_4BIT_ADDR					BIT(6)			 // 4-bit addressing mode instead of 1-bit (W2250 TRM Table 3-23, printed as bit 0)
#define	W218X_CFG_BUS_CNTL_PACK_QSPI					BIT(7)			 // QSPI bit order: 1 MSB first (W2250 TRM Table 3-23)

/* Command processor ring write pointer bits 7:0 (W2250 TRM Table 3-19) */
#define	W218X_CFG_PM4_WRPTR_0							0x0E
#define	W218X_CFG_PM4_WRPTR_0_PM4_WRPTR					GENMASK(7, 0)	 // Write pointer bits 7:0
#define	W218X_CFG_PM4_WRPTR_0_PM4_WRPTR_SHIFT			0

/* Command processor ring write pointer bits 13:8 (W2250 TRM Table 3-19) */
#define	W218X_CFG_PM4_WRPTR_1							0x0F
#define	W218X_CFG_PM4_WRPTR_1_PM4_WRPTR					GENMASK(7, 0)	 // Write pointer bits 13:8 in bits 5:0
#define	W218X_CFG_PM4_WRPTR_1_PM4_WRPTR_SHIFT			0

/* Copy of SCRATCH_REG0 */
#define	W218X_CFG_SCRATCH								0x10
#define	W218X_CFG_SCRATCH_SCRATCH						GENMASK(7, 0)
#define	W218X_CFG_SCRATCH_SCRATCH_SHIFT					0
