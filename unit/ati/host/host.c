#include <pmb887x.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "test.h"

#define RECTANGLE_BASE 0x100100U
#define RECTANGLE_AREA_WORDS 48U
#define WRAP_WINDOW_START 0x080000U
#define WRAP_WINDOW_END 0x0C0000U
#define SDRAM_BASE 0x800000U
#define SDRAM_SIZE 0x200000U
#define SDRAM_CONTROL 0x00600010U
#define SDRAM_MODE 0x01700031U

struct ati_reset_value {
	const char *name;
	uint16_t offset;
	uint32_t value;
};

static const struct ati_reset_value MM_RESET_VALUES[] = {
	{ "WRAP_BUF_A", W218X_WRAP_BUF_A, 0x01000000 },
	{ "WRAP_BUF_B", W218X_WRAP_BUF_B, 0x01000000 },
	{ "WRAP_TOP_DIR", W218X_WRAP_TOP_DIR, 0x00040000 },
	{ "WRAP_START_DIR", W218X_WRAP_START_DIR, 0x0005FFFF },
	{ "CIF_CNTL", W218X_CIF_CNTL, 0x31882900 },
	{ "CFGREG_BASE", W218X_CFGREG_BASE, 0x00000000 },
	{ "CIF_IO", W218X_CIF_IO, 0x80040930 },
	{ "CIF_READ_DBG", W218X_CIF_READ_DBG, 0x00038220 },
	{ "CIF_WRITE_DBG", W218X_CIF_WRITE_DBG, 0x00002380 },
	{ "QSPI_CONTROL_1", W218X_QSPI_CONTROL_1, 0x00000A01 },
	{ "QSPI_CONTROL_2", W218X_QSPI_CONTROL_2, 0x00000770 },
	{ "QSPI_STATUS", W218X_QSPI_STATUS, 0x00000A10 },
	{ "QSPI_DEBUG", W218X_QSPI_DEBUG, 0x00000130 },
	{ "CIF_CNTL_DBG", W218X_CIF_CNTL_DBG, 0x08000080 },
	{ "CIF_PF_CNTL", W218X_CIF_PF_CNTL, 0x00880000 },
	{ "MMREG_048", W218X_MMREG_048, 0x00006680 },
	{ "MMREG_04C", W218X_MMREG_04C, 0x00FFFFFC },
	{ "MMREG_050", W218X_MMREG_050, 0x00FFFFF0 },
	{ "HOST_IF_CNTL", W218X_HOST_IF_CNTL, 0x00000000 },
	{ "PLL_REF_FB_DIV", W218X_PLL_REF_FB_DIV, 0x00500000 },
	{ "PLL_CNTL", W218X_PLL_CNTL, 0x4B000403 },
	{ "SCLK_CNTL", W218X_SCLK_CNTL, 0x00000000 },
	{ "PCLK_SCLK_CNTL", W218X_PCLK_SCLK_CNTL, 0x00000200 },
	{ "PWRMGT_CNTL", W218X_PWRMGT_CNTL, 0x00000014 },
	{ "PWRMGT_CNTL_2", W218X_PWRMGT_CNTL_2, 0x00006028 },
	{ "CLK_TEST_STATUS", W218X_CLK_TEST_STATUS, 0x00000011 },
	{ "PLL_32_REF_FB_DIV", W218X_PLL_32_REF_FB_DIV, 0x11000000 },
	{ "PLL_32_CNTL", W218X_PLL_32_CNTL, 0x00004088 },
	{ "CCLK_CNTL", W218X_CCLK_CNTL, 0x00000000 },
	{ "VCLK_CNTL", W218X_VCLK_CNTL, 0x00000000 },
	{ "DYN_VOLT_CNTL", W218X_DYN_VOLT_CNTL, 0x02000000 },
	{ "PLL_32_I2S_REF_FB_DIV", W218X_PLL_32_I2S_REF_FB_DIV, 0x20000000 },
	{ "PLL_32_I2S_CNTL", W218X_PLL_32_I2S_CNTL, 0x0010408B },
	{ "AUDIO_CLK_CNTL", W218X_AUDIO_CLK_CNTL, 0x033183C8 },
	{ "RBBM_STATUS", W218X_RBBM_STATUS, 0x00000110 },
	{ "RBBM_CNTL", W218X_RBBM_CNTL, 0x00000003 },
	{ "RBBM_SOFT_RESET", W218X_RBBM_SOFT_RESET, 0x00000000 },
	{ "MMREG_154", W218X_MMREG_154, 0x00000800 },
	{ "MEM_CNTL", W218X_MEM_CNTL, 0x00000343 },
	{ "MEM_ARB", W218X_MEM_ARB, 0x000001F7 },
	{ "MC_FB_LOCATION", W218X_MC_FB_LOCATION, 0x11FF1000 },
	{ "MEM_EXT_CNTL", W218X_MEM_EXT_CNTL, 0x00040010 },
	{ "MC_EXT_MEM_LOCATION", W218X_MC_EXT_MEM_LOCATION, 0x9FFF8000 },
	{ "MEM_EXT_TIMING_CNTL", W218X_MEM_EXT_TIMING_CNTL, 0x00143F7F },
	{ "MEM_SDRAM_MODE_REG", W218X_MEM_SDRAM_MODE_REG, 0x00250000 },
	{ "MEM_IO_CNTL", W218X_MEM_IO_CNTL, 0x0FFF0000 },
	{ "MC_EXT_BLK_CNTL", W218X_MC_EXT_BLK_CNTL, 0x01080100 },
	{ "MC_BIST_CNTL", W218X_MC_BIST_CNTL, 0x0000A000 },
	{ "MC_STATUS", W218X_MC_STATUS, 0x00030000 },
	{ "MC_ENHIO_MEM_LOCATION", W218X_MC_ENHIO_MEM_LOCATION, 0x203F2000 },
	{ "MC_DEBUG", W218X_MC_DEBUG, 0x0000000F },
	{ "MMREG_1C8", W218X_MMREG_1C8, 0x00001080 },
	{ "MMREG_1CC", W218X_MMREG_1CC, 0x01000A1F },
	{ "MMREG_1F4", W218X_MMREG_1F4, 0x0001FA00 },
	{ "MMREG_1F8", W218X_MMREG_1F8, 0x0001FA00 },
	{ "GEN_INT_CNTL", W218X_GEN_INT_CNTL, 0x00000000 },
	{ "GEN_INT_STATUS", W218X_GEN_INT_STATUS, 0x10000000 },
	{ "CP_RB_CNTL", W218X_CP_RB_CNTL, 0x00000000 },
	{ "CP_RB_BASE", W218X_CP_RB_BASE, 0x00000000 },
	{ "CP_RB_RPTR", W218X_CP_RB_RPTR, 0x00000000 },
	{ "CP_RB_WPTR", W218X_CP_RB_WPTR, 0x00000000 },
	{ "CP_CSQ_CNTL", W218X_CP_CSQ_CNTL, 0x00000000 },
	{ "SCRATCH_REG0", W218X_SCRATCH_REG0, 0x00000000 },
	{ "DMA_STATUS", W218X_DMA_STATUS, 0x00000002 },
	{ "CP_CSQ_STAT", W218X_CP_CSQ_STAT, 0x00001010 },
	{ "CP_STAT", W218X_CP_STAT, 0x00000004 },
	{ "LCD_FORMAT", W218X_LCD_FORMAT, 0x00000000 },
	{ "LCDD_CNTL1", W218X_LCDD_CNTL1, 0x0000FFFF },
	{ "LCDD_CNTL2", W218X_LCDD_CNTL2, 0x00000000 },
	{ "GENLCD_CNTL1", W218X_GENLCD_CNTL1, 0x00AAA002 },
	{ "GENLCD_CNTL2", W218X_GENLCD_CNTL2, 0x00000002 },
	{ "GENLCD_CNTL3", W218X_GENLCD_CNTL3, 0x000002AA },
	{ "GPIO_DATA", W218X_GPIO_DATA, 0x00000000 },
	{ "GPIO_DATA2", W218X_GPIO_DATA2, 0x00000000 },
	{ "GPIO_CNTL1", W218X_GPIO_CNTL1, 0xFF00FF00 },
	{ "GPIO_CNTL3", W218X_GPIO_CNTL3, 0x00FF00FF },
	{ "GPIO_FUNC1", W218X_GPIO_FUNC1, 0x00000000 },
	{ "MMREG_478", W218X_MMREG_478, 0x03FFFFFF },
	{ "MMREG_480", W218X_MMREG_480, 0x000FFFFF },
	{ "MMREG_488", W218X_MMREG_488, 0x0003FFFF },
	{ "LCD_PAD_OUT", W218X_LCD_PAD_OUT, 0x00000000 },
	{ "GEN_STATUS", W218X_GEN_STATUS, 0x00002800 },
	{ "GRAPHIC_CNTL", W218X_GRAPHIC_CNTL, 0x00000000 },
	{ "GRAPHIC_OFFSET", W218X_GRAPHIC_OFFSET, 0x00000000 },
	{ "GRAPHIC_DB_BUF_CNTL", W218X_GRAPHIC_DB_BUF_CNTL, 0x00000000 },
	{ "DISP_CLK_CNTL", W218X_DISP_CLK_CNTL, 0x003000F0 },
	{ "MMREG_5C4", W218X_MMREG_5C4, 0x07E3FFFF },
	{ "MMREG_5C8", W218X_MMREG_5C8, 0x07E3FFFF },
	{ "CLI_OFFSET", W218X_CLI_OFFSET, 0x00000000 },
	{ "CLI_CNTL", W218X_CLI_CNTL, 0x00000004 },
	{ "CLI_IO_CNTL1", W218X_CLI_IO_CNTL1, 0x00000002 },
	{ "CLI_IO_CNTL2", W218X_CLI_IO_CNTL2, 0x000002AA },
	{ "MMREG_774", W218X_MMREG_774, 0x0001FFFF },
	{ "CLI_PORT_CNTL", W218X_CLI_PORT_CNTL, 0x0200000C },
	{ "CLI_SIGNAL_ADJUST", W218X_CLI_SIGNAL_ADJUST, 0x00001155 },
	{ "TFT_CLI_CNTL", W218X_TFT_CLI_CNTL, 0x00000880 },
	{ "TFT_CLI_PORT_CNTL", W218X_TFT_CLI_PORT_CNTL, 0x0200000C },
	{ "TFT_CLI_SIGNAL_ADJUST", W218X_TFT_CLI_SIGNAL_ADJUST, 0x00001055 },
	{ "MMREG_7B0", W218X_MMREG_7B0, 0x0001FFFF },
	{ "CLIBYP", W218X_CLIBYP, 0x00000000 },
	{ "CLI_ACCESS_CNTL", W218X_CLI_ACCESS_CNTL, 0x00080008 },
	{ "CLI_PAD_OWNER", W218X_CLI_PAD_OWNER, 0x00000000 },
	{ "VIP_H_WINDOW", W218X_VIP_H_WINDOW, 0x00080000 },
	{ "VIP_FIFO_CNTL", W218X_VIP_FIFO_CNTL, 0x00000008 },
	{ "MMREG_82C", W218X_MMREG_82C, 0x00000200 },
	{ "GPIOC_DATA", W218X_GPIOC_DATA, 0x00000000 },
	{ "CAMERA_CNTL", W218X_CAMERA_CNTL, 0x00000020 },
	{ "FLASH_CNTL", W218X_FLASH_CNTL, 0x80000000 },
	{ "SD_IO_CNTL", W218X_SD_IO_CNTL, 0x1685A168 },
	{ "SD_STATUS", W218X_SD_STATUS, 0x00008081 },
	{ "MMREG_914", W218X_MMREG_914, 0x000920F0 },
	{ "MMREG_C00", W218X_MMREG_C00, 0x00442000 },
	{ "MMREG_C08", W218X_MMREG_C08, 0x00442000 },
	{ "JM_CONTROL", W218X_JM_CONTROL, 0x00442000 },
	{ "MMREG_C18", W218X_MMREG_C18, 0x00442000 },
	{ "MMREG_C40", W218X_MMREG_C40, 0x00442000 },
	{ "MMREG_C48", W218X_MMREG_C48, 0x00442000 },
	{ "MMREG_C50", W218X_MMREG_C50, 0x00442000 },
	{ "MMREG_C58", W218X_MMREG_C58, 0x00442000 },
	{ "I2C_CNTL_0", W218X_I2C_CNTL_0, 0x00000000 },
	{ "I2C_CNTL_1", W218X_I2C_CNTL_1, 0x00000000 },
	{ "I2C_PAD", W218X_I2C_PAD, 0x00000583 },
	{ "DSP0_CTRL_UNK18", W218X_DSP0_CTRL_UNK18, 0x00010107 },
	{ "DSP0_CTRL_UNK1C", W218X_DSP0_CTRL_UNK1C, 0x0000FF0F },
	{ "DSP0_DEBUG_UNK00", W218X_DSP0_DEBUG_UNK00, 0x00000108 },
	{ "DSP0_DEBUG_PC_FETCH", W218X_DSP0_DEBUG_PC_FETCH, 0x60000180 },
	{ "DSP0_DEBUG_PC_EXECUTE", W218X_DSP0_DEBUG_PC_EXECUTE, 0x60000180 },
	{ "DSP0_DEBUG_UNK3C", W218X_DSP0_DEBUG_UNK3C, 0xFF000010 },
	{ "TIMER_CNTL", W218X_TIMER_CNTL, 0x00000001 },
	{ "DSP1_CTRL_UNK18", W218X_DSP1_CTRL_UNK18, 0x00010107 },
	{ "DSP1_CTRL_UNK1C", W218X_DSP1_CTRL_UNK1C, 0x0000FF0F },
	{ "DSP1_DEBUG_PC_FETCH", W218X_DSP1_DEBUG_PC_FETCH, 0x60000180 },
	{ "DSP1_DEBUG_PC_EXECUTE", W218X_DSP1_DEBUG_PC_EXECUTE, 0x60000180 },
	{ "DSP1_DEBUG_UNK3C", W218X_DSP1_DEBUG_UNK3C, 0xFF000010 },
	{ "RTDMA_VIP_WATERMARK", W218X_RTDMA_VIP_WATERMARK, 0x00000008 },
	{ "RTDMA_VIP_STA_ACK", W218X_RTDMA_VIP_STA_ACK, 0x00000100 },
	{ "RTDMA_VP_WR_WATERMARK", W218X_RTDMA_VP_WR_WATERMARK, 0x00000008 },
	{ "RTDMA_VP_WR_STA_ACK", W218X_RTDMA_VP_WR_STA_ACK, 0x00000100 },
	{ "RTDMA_VP_RD_BUF", W218X_RTDMA_VP_RD_BUF, 0x00080000 },
	{ "RTDMA_VP_RD_BLOCK_SIZE", W218X_RTDMA_VP_RD_BLOCK_SIZE, 0x000F000F },
	{ "RTDMA_VP_RD_WATERMARK", W218X_RTDMA_VP_RD_WATERMARK, 0x00000008 },
	{ "RTDMA_VP_RD_STA_ACK", W218X_RTDMA_VP_RD_STA_ACK, 0x00000100 },
	{ "MMREG_13F4", W218X_MMREG_13F4, 0x00000004 },
	{ "MMREG_1D0C", W218X_MMREG_1D0C, 0x00000044 },
	{ "I2S_FORMAT", W218X_I2S_FORMAT, 0x00010801 },
	{ "I2S_CLOCK", W218X_I2S_CLOCK, 0x00000180 },
	{ "PORT2_FORMAT", W218X_PORT2_FORMAT, 0x00010400 },
	{ "PORT2_CLOCK", W218X_PORT2_CLOCK, 0x00000080 },
	{ "SSI_CNTL", W218X_SSI_CNTL, 0x00004064 },
	{ "AUDIO_RX_BUF_SIZE", W218X_AUDIO_RX_BUF_SIZE, 0x000003FF },
	{ "AUDIO_TX_BUF_SIZE", W218X_AUDIO_TX_BUF_SIZE, 0x000003FF },
	{ "AUDIO_PORT1_ROUTE", W218X_AUDIO_PORT1_ROUTE, 0x00000021 },
	{ "AUDIO_PORT2_ROUTE", W218X_AUDIO_PORT2_ROUTE, 0x00000010 },
	{ "AUDIO_PATH0_CNTL", W218X_AUDIO_PATH0_CNTL, 0x07800183 },
	{ "AUDIO_PATH1_CNTL", W218X_AUDIO_PATH1_CNTL, 0x07000183 },
	{ "AUDIO_PATH2_CNTL", W218X_AUDIO_PATH2_CNTL, 0x00000004 },
	{ "AUDIO_PATH3_CNTL", W218X_AUDIO_PATH3_CNTL, 0x00444183 },
	{ "AUDIO_PATH4_CNTL", W218X_AUDIO_PATH4_CNTL, 0x00444183 },
	{ "AUDIO_PATH5_CNTL", W218X_AUDIO_PATH5_CNTL, 0x00004183 },
	{ "MMREG_23E8", W218X_MMREG_23E8, 0x00000003 },
	{ "WAIT_UNTIL", W218X_WAIT_UNTIL, 0x000FC240 },
	{ "MMREG_240C", W218X_MMREG_240C, 0x00000110 },
};

struct swap_mode {
	const char *name;
	uint32_t pattern;
};

static const struct swap_mode SWAP_MODES[] = {
	{ "mode 0 keeps the byte order", 0xA1B2C3D4 },
	{ "mode 1 reverses all four bytes", 0xD4C3B2A1 },
	{ "mode 2 exchanges the halfwords", 0xC3D4A1B2 },
	{ "mode 3 swaps the bytes in each halfword", 0xB2A1D4C3 },
};

struct sel_be_case {
	const char *name;
	uint32_t address;
	uint32_t expected;
};

static const struct sel_be_case SEL_BE_CASES[] = {
	{ "SEL_BE: halfword at an odd address writes only DQ15:8 to that byte", 0x100401, 0x1122AA44 },
	{ "SEL_BE: halfword at an even address writes only DQ7:0 to that byte", 0x100400, 0x112233BB },
};

struct rectangle {
	uint32_t pitch_bytes;
	uint32_t length_halfwords;
	uint32_t rows;
};

static const struct rectangle RECTANGLES[] = {
	{ 32, 4, 3 },
	{ 16, 2, 4 },
	{ 64, 6, 2 },
};

static void test_reset_values(void) {
	test_category("Reset values");
	ati_soft_reset();
	test_id_u32("CHIP_ID", ATI_CHIP_ID, ati_mm_read(W218X_CHIP_ID));
	test_eq_u32("REVISION_ID", 0x10, ati_mm_read(W218X_REVISION_ID));
	test_eq_u32("REG_BASE", 0x01, ati_cfg_read(W218X_CFG_REG_BASE));
	test_eq_u32("INTF_CNTL", 0x11, ati_cfg_read(W218X_CFG_INTF_CNTL));
	test_eq_u32("STATUS: FIFO empty, write pipe empty, Normal mode", 0x17, ati_cfg_read(W218X_CFG_STATUS));
	test_eq_u32("CPU_DEFAULTS", 0x06, ati_cfg_read(W218X_CFG_CPU_DEFAULTS));
	test_eq_u32("BUS_CNTL", 0x81, ati_cfg_read(W218X_CFG_BUS_CNTL));

	uint32_t mismatches = 0;
	for (uint32_t i = 0; i < ARRAY_SIZE(MM_RESET_VALUES); i++) {
		uint32_t actual = ati_mm_read(MM_RESET_VALUES[i].offset);
		if (actual != MM_RESET_VALUES[i].value) {
			printf("# %s (%04X): expected %08lX, actual %08lX\n", MM_RESET_VALUES[i].name,
				MM_RESET_VALUES[i].offset, MM_RESET_VALUES[i].value, actual);
			mismatches++;
		}
	}
	test_eq_u32("MM register reset values", 0, mismatches);
	test_eq_u32("CLK_TEST_CNTL apart from TEST_COUNT",
		0x00004000, ati_mm_read(W218X_CLK_TEST_CNTL) & ~W218X_CLK_TEST_CNTL_TEST_COUNT);
}

static void channel_b_burst(uint32_t address, uint32_t first, uint32_t count) {
	ati_select(W218X_CFG_IND_ADDR_B_0, W218X_HOST_INDEX_BAM_DWORD);
	MMIO32(ati_board_data_window) = address;
	for (uint32_t i = 0; i < count; i++)
		MMIO32(ati_board_data_window) = first + i;
}

static void test_status_port(void) {
	test_category("Status port");
	ati_select(W218X_CFG_INTF_CNTL, W218X_HOST_INDEX_BAM_DWORD);
	test_eq_u32("returns the selected index", W218X_CFG_INTF_CNTL, ati_status_read() & W218X_HOST_INDEX_INDEX);
	ati_select(W218X_CFG_REG_BASE, W218X_HOST_INDEX_BAM_DWORD);
	test_eq_u32("follows a new index", W218X_CFG_REG_BASE, ati_status_read() & W218X_HOST_INDEX_INDEX);

	ati_write32(0x100000, 0x13572468);
	ati_address_write(W218X_HOST_INDEX_BAM_DWORD, 0x100000);
	test_eq_u32("address write advances the index to IND_DATA_A", W218X_CFG_IND_DATA_A_0,
		ati_status_read() & W218X_HOST_INDEX_INDEX);
	test_check("RD_DATA_RDY is set when the read data is available", ati_wait_read_ready());
	test_eq_u32("data read returns the addressed dword", 0x13572468, MMIO32(ati_board_data_window));
	test_eq_u32("data read clears RD_DATA_RDY", 0, ati_status_read() & W218X_HOST_INDEX_INDEX4_RD_DATA_RDY);
	ati_address_write(W218X_HOST_INDEX_BAM_PREFETCH, 0x100000);
	test_eq_u32("BAM is reported in bits 6:4", W218X_HOST_INDEX_BAM_PREFETCH, ati_status_read() & W218X_HOST_INDEX_BAM);
	ati_wait_read_ready();
	test_eq_u32("BAM 2 read returns the addressed dword", 0x13572468, MMIO32(ati_board_data_window));

	uint8_t cpu_defaults = ati_cfg_read(W218X_CFG_CPU_DEFAULTS);
	ati_cfg_write(W218X_CFG_CPU_DEFAULTS, cpu_defaults & ~W218X_CFG_CPU_DEFAULTS_ACCESS_IND_ADDR_A);
	ati_address_write(W218X_HOST_INDEX_BAM_DWORD, 0x100000);
	uint32_t index = ati_status_read() & W218X_HOST_INDEX_INDEX;
	ati_cfg_write(W218X_CFG_CPU_DEFAULTS, cpu_defaults);
	test_eq_u32("ACCESS_IND_ADDR_A = 0: the index stays at IND_ADDR_A_0 after the address write",
		W218X_CFG_IND_ADDR_A_0, index);

	static const uint32_t CHANNEL_B_PATTERN[] = { 0xCAFE1234, 0x5678ABCD, 0x0BADBEEF };
	for (uint32_t i = 0; i < ARRAY_SIZE(CHANNEL_B_PATTERN); i++)
		ati_write32(0x100090 + i * 4, CHANNEL_B_PATTERN[i]);
	channel_b_burst(0x100090, 0, 0);
	uint32_t channel_b_read[ARRAY_SIZE(CHANNEL_B_PATTERN)];
	for (uint32_t i = 0; i < ARRAY_SIZE(channel_b_read); i++) {
		ati_select(W218X_CFG_IND_DATA_B_0, W218X_HOST_INDEX_BAM_DWORD);
		ati_wait_read_ready();
		channel_b_read[i] = MMIO32(ati_board_data_window);
	}
	test_eq_memory("channel B reads wait for RD_DATA_RDY before each dword, the address advances",
		CHANNEL_B_PATTERN, channel_b_read, sizeof(channel_b_read));

	channel_b_burst(0x100000, 0, 0);
	test_eq_u32("a channel B address write advances the index to IND_DATA_B", W218X_CFG_IND_DATA_B_0,
		ati_status_read() & W218X_HOST_INDEX_INDEX);
	ati_cfg_write(W218X_CFG_CPU_DEFAULTS, cpu_defaults & ~W218X_CFG_CPU_DEFAULTS_ACCESS_IND_ADDR_B);
	channel_b_burst(0x100000, 0, 0);
	index = ati_status_read() & W218X_HOST_INDEX_INDEX;
	ati_cfg_write(W218X_CFG_CPU_DEFAULTS, cpu_defaults);
	test_eq_u32("ACCESS_IND_ADDR_B = 0: the index stays at IND_ADDR_B_0", W218X_CFG_IND_ADDR_B_0, index);
	/* A channel B address write without data leaves a pending fetch that corrupts later channel A transfers. */
	ati_soft_reset();
}

static void test_auto_increment(void) {
	test_category("Indirect address auto-increment");
	static const uint32_t PATTERN[] = { 0xA0A0A0A0, 0xA1A1A1A1, 0xA2A2A2A2, 0xA3A3A3A3 };
	ati_write32(0x100110, 0x5A5A5A5A);
	ati_address_write(W218X_HOST_INDEX_BAM_DWORD, 0x100100);
	for (uint32_t i = 0; i < ARRAY_SIZE(PATTERN); i++)
		MMIO32(ati_board_data_window) = PATTERN[i];
	uint32_t written[5];
	for (uint32_t i = 0; i < ARRAY_SIZE(written); i++)
		written[i] = ati_read(0x100100 + i * 4);
	test_eq_memory("dword writes advance the address by 4", PATTERN, written, sizeof(PATTERN));
	test_eq_u32("the dword after the burst is untouched", 0x5A5A5A5A, written[4]);

	uint32_t read[4];
	ati_address_write(W218X_HOST_INDEX_BAM_DWORD, 0x100100);
	for (uint32_t i = 0; i < ARRAY_SIZE(read); i++) {
		ati_wait_read_ready();
		read[i] = MMIO32(ati_board_data_window);
	}
	test_eq_memory("polled dword reads advance the address by 4", PATTERN, read, sizeof(PATTERN));

	ati_address_write(W218X_HOST_INDEX_BAM_PREFETCH, 0x100100);
	ati_wait_read_ready();
	for (uint32_t i = 0; i < ARRAY_SIZE(read); i++)
		read[i] = MMIO32(ati_board_data_window);
	test_eq_memory("BAM 2 pre-fetch reads a burst after one RD_DATA_RDY", PATTERN, read, sizeof(PATTERN));

	ati_address_write(W218X_HOST_INDEX_BAM_DWORD, ATI_MM_BASE);
	uint32_t ids[3];
	for (uint32_t i = 0; i < ARRAY_SIZE(ids); i++) {
		ati_wait_read_ready();
		ids[i] = MMIO32(ati_board_data_window);
	}
	static const uint32_t EXPECTED_IDS[] = { ATI_CHIP_ID, 0x00000010, 0x01000000 };
	test_eq_memory("MM register reads auto-increment", EXPECTED_IDS, ids, sizeof(ids));
}

static void test_bus_access_modes(void) {
	test_category("Bus access modes");
	ati_write32(0x100200, 0x11223344);
	ati_write32(0x100204, 0x55667788);
	ati_address_write(W218X_HOST_INDEX_BAM_BYTE, 0x100201);
	MMIO8(ati_board_data_window + 1) = 0xAA;
	MMIO8(ati_board_data_window + 0) = 0xBB;
	MMIO8(ati_board_data_window + 1) = 0xCC;
	MMIO8(ati_board_data_window + 0) = 0xDD;
	test_eq_u32("BAM 1: one byte per cycle, address +1 (low dword)", 0xCCBBAA44, ati_read(0x100200));
	test_eq_u32("BAM 1: one byte per cycle, address +1 (high dword)", 0x556677DD, ati_read(0x100204));

	ati_write32(0x100210, 0x11223344);
	ati_address_write(W218X_HOST_INDEX_BAM_BYTE, 0x100211);
	MMIO8(ati_board_data_window + 0) = 0x55;
	test_eq_u32("BAM 1: an odd address takes the byte from DQ15:8", 0x11220044, ati_read(0x100210));

	ati_write32(0x100230, 0x11223344);
	ati_address_write(W218X_HOST_INDEX_BAM_BYTE, 0x100230);
	MMIO32(ati_board_data_window) = 0xAABBCCDD;
	test_eq_u32("BAM 1: a 32-bit store writes two bytes", 0x1122AADD, ati_read(0x100230));

	ati_write32(0x100300, 0);
	ati_write32(0x100304, 0);
	ati_write32(0x100308, 0);
	ati_address_write(W218X_HOST_INDEX_BAM_WORD, 0x100302);
	MMIO16(ati_board_data_window) = 0x1111;
	MMIO16(ati_board_data_window) = 0x2222;
	MMIO32(ati_board_data_window) = 0x44443333;
	static const uint32_t WORDS[] = { 0x11110000, 0x33332222, 0x00004444 };
	uint32_t actual[3] = { ati_read(0x100300), ati_read(0x100304), ati_read(0x100308) };
	test_eq_memory("BAM 7: one halfword per cycle, address +2", WORDS, actual, sizeof(WORDS));

	ati_write32(0x100320, 0x11223344);
	ati_address_write(W218X_HOST_INDEX_BAM_DWORD, 0x100320);
	MMIO16(ati_board_data_window) = 0xABCD;
	test_eq_u32("BAM 0: SRAM takes each halfword cycle on its own", 0x1122ABCD, ati_read(0x100320));

	ati_write32(0x100240, 0x11111111);
	ati_write32(0x100244, 0x22222222);
	ati_write32(0x100242, 0xCAFEBABE);
	test_eq_u32("unaligned dword write: low halfword at A", 0xBABE1111, ati_read(0x100240));
	test_eq_u32("unaligned dword write: high halfword at A + 2", 0x2222CAFE, ati_read(0x100244));

	ati_write32(0x100200, 0x11223344);
	ati_write32(0x100204, 0x55667788);
	uint8_t bytes[3];
	ati_address_write(W218X_HOST_INDEX_BAM_BYTE, 0x100201);
	for (uint32_t i = 0; i < ARRAY_SIZE(bytes); i++) {
		ati_wait_read_ready();
		bytes[i] = MMIO8(ati_board_data_window + ((1 + i) & 1));
	}
	static const uint8_t EXPECTED_BYTES[] = { 0x33, 0x22, 0x11 };
	test_eq_memory("BAM 1 reads: byte lane follows the address", EXPECTED_BYTES, bytes, sizeof(bytes));
	ati_address_write(W218X_HOST_INDEX_BAM_BYTE, 0x100200);
	ati_wait_read_ready();
	test_eq_u32("BAM 1 reads return the whole halfword on each cycle", 0x33443344, MMIO32(ati_board_data_window));

	uint16_t halfwords[3];
	ati_address_write(W218X_HOST_INDEX_BAM_WORD, 0x100202);
	for (uint32_t i = 0; i < ARRAY_SIZE(halfwords); i++) {
		ati_wait_read_ready();
		halfwords[i] = MMIO16(ati_board_data_window);
	}
	static const uint16_t EXPECTED_HALFWORDS[] = { 0x1122, 0x7788, 0x5566 };
	test_eq_memory("BAM 7 reads: one halfword per cycle", EXPECTED_HALFWORDS, halfwords, sizeof(halfwords));
}

static void test_mm_halfword_writes(void) {
	test_category("MM register halfword writes");
	ati_mm_write(W218X_SCRATCH_REG0, 0);
	ati_address_write(W218X_HOST_INDEX_BAM_DWORD, ATI_MM_BASE + W218X_SCRATCH_REG0);
	MMIO16(ati_board_data_window) = 0x1234;
	test_eq_u32("the low halfword cycle already writes the register", 0x00001234, ati_mm_read(W218X_SCRATCH_REG0));
	ati_mm_write(W218X_SCRATCH_REG0, 0x9ABC5678);
	ati_address_write(W218X_HOST_INDEX_BAM_WORD, ATI_MM_BASE + W218X_SCRATCH_REG0 + 2);
	MMIO16(ati_board_data_window) = 0x4444;
	test_eq_u32("a lone high halfword zeroes the low half", 0x44440000, ati_mm_read(W218X_SCRATCH_REG0));
	ati_address_write(W218X_HOST_INDEX_BAM_BYTE, ATI_MM_BASE + W218X_SCRATCH_REG0 + 1);
	MMIO8(ati_board_data_window + 1) = 0x77;
	test_eq_u32("a byte write zeroes the other bytes", 0x00007700, ati_mm_read(W218X_SCRATCH_REG0));
	ati_address_write(W218X_HOST_INDEX_BAM_DWORD, ATI_MM_BASE + W218X_SCRATCH_REG0 + 2);
	MMIO32(ati_board_data_window) = 0xAAAABBBB;
	test_eq_u32("unaligned dword write: first register", 0xBBBB0000, ati_mm_read(W218X_SCRATCH_REG0));
	test_eq_u32("unaligned dword write: second register", 0x0000AAAA, ati_mm_read(W218X_SCRATCH_REG1));
}

static void test_soft_reset(void) {
	test_category("Soft reset");
	ati_mm_write(W218X_SCRATCH_REG0, 0x12345678);
	ati_mm_update(W218X_PLL_CNTL, 0, W218X_PLL_CNTL_UNK16);
	ati_write32(0x100500, 0xFEEDF00D);
	uint32_t cpu_defaults = ati_cfg_read(W218X_CFG_CPU_DEFAULTS);
	ati_cfg_write(W218X_CFG_CPU_DEFAULTS, cpu_defaults | W218X_CFG_CPU_DEFAULTS_ACCESS_SCRATCH_REG);

	ati_cfg_write(W218X_CFG_STATUS, ati_cfg_read(W218X_CFG_STATUS) | W218X_CFG_STATUS_SOFT_RESET);
	uint32_t status = ati_cfg_read(W218X_CFG_STATUS);
	test_eq_u32("SOFT_RESET reads back set", W218X_CFG_STATUS_SOFT_RESET, status & W218X_CFG_STATUS_SOFT_RESET);
	stopwatch_usleep_wd(10000);
	ati_cfg_write(W218X_CFG_STATUS, ati_cfg_read(W218X_CFG_STATUS) & ~W218X_CFG_STATUS_SOFT_RESET);
	stopwatch_usleep_wd(10000);
	test_eq_u32("SOFT_RESET reads back clear", 0, ati_cfg_read(W218X_CFG_STATUS) & W218X_CFG_STATUS_SOFT_RESET);
	test_id_u32("CHIP_ID after reset", ATI_CHIP_ID, ati_mm_read(W218X_CHIP_ID));
	test_eq_u32("scratch register returns to 0", 0, ati_mm_read(W218X_SCRATCH_REG0));
	test_eq_u32("PLL_CNTL returns to its reset value", 0x4B000403, ati_mm_read(W218X_PLL_CNTL));
	test_eq_u32("SRAM keeps its content", 0xFEEDF00D, ati_read(0x100500));
}

static void test_byte_swap(void) {
	test_category("CIF_CNTL byte swapping");
	uint32_t cif_cntl = ati_mm_read(W218X_CIF_CNTL);
	for (uint32_t mode = 0; mode < ARRAY_SIZE(SWAP_MODES); mode++) {
		ati_mm_write(W218X_SCRATCH_REG0, 0xA1B2C3D4);
		ati_mm_write(W218X_CIF_CNTL, (cif_cntl & ~W218X_CIF_CNTL_SWAP_REG) | mode);
		printf("# SWAP_REG %lu\n", mode);
		test_eq_u32(SWAP_MODES[mode].name, SWAP_MODES[mode].pattern, ati_mm_read(W218X_SCRATCH_REG0));
		ati_soft_reset();
	}
	test_eq_u32("soft reset restores CIF_CNTL and the register byte order", cif_cntl, ati_mm_read(W218X_CIF_CNTL));

	ati_write32(ATI_SRAM_BASE, 0xA1B2C3D4);
	for (uint32_t mode = 0; mode < ARRAY_SIZE(SWAP_MODES); mode++) {
		uint32_t swapped = (cif_cntl & ~W218X_CIF_CNTL_SWAP_FBUF_1) | (mode << W218X_CIF_CNTL_SWAP_FBUF_1_SHIFT);
		ati_mm_write(W218X_CIF_CNTL, swapped);
		printf("# SWAP_FBUF_1 %lu\n", mode);
		test_eq_u32(SWAP_MODES[mode].name, SWAP_MODES[mode].pattern, ati_read(ATI_SRAM_BASE));
	}
	ati_write32(ATI_SRAM_BASE + 4, 0xA1B2C3D4);
	ati_mm_write(W218X_CIF_CNTL, cif_cntl);
	test_eq_u32("SWAP_FBUF_1 also swaps SRAM writes", 0xB2A1D4C3, ati_read(ATI_SRAM_BASE + 4));
	ati_mm_write(W218X_CIF_CNTL,
		cif_cntl | (1U << W218X_CIF_CNTL_SWAP_FBUF_2_SHIFT) | (1U << W218X_CIF_CNTL_SWAP_FBUF_3_SHIFT));
	test_eq_u32("SWAP_FBUF_2 and SWAP_FBUF_3 do not apply to the SRAM", 0xA1B2C3D4, ati_read(ATI_SRAM_BASE));
	ati_mm_write(W218X_CIF_CNTL, cif_cntl);
}

static void sram_fill(uint32_t address, uint32_t words) {
	for (uint32_t i = 0; i < words; i++)
		ati_write32(address + i * 4, 0xEEEE0000 | i);
}

static void dword_burst(uint32_t address, uint32_t first, uint32_t count) {
	ati_address_write(W218X_HOST_INDEX_BAM_DWORD, address);
	for (uint32_t i = 0; i < count; i++)
		MMIO32(ati_board_data_window) = first + i;
}

static void test_channel_modes(void) {
	test_category("Indirect channels");
	uint8_t intf_cntl = ati_cfg_read(W218X_CFG_INTF_CNTL);
	sram_fill(0x100080, 2);
	ati_cfg_write(W218X_CFG_INTF_CNTL, intf_cntl & ~W218X_CFG_INTF_CNTL_AD_INC_A);
	dword_burst(0x100080, 0xB0B0A0A0, 3);
	ati_cfg_write(W218X_CFG_INTF_CNTL, intf_cntl);
	test_eq_u32("AD_INC_A = 0: every halfword cycle writes the addressed halfword, the last one stays", 0xEEEEB0B0,
		ati_read(0x100080));
	test_eq_u32("AD_INC_A = 0: the next dword is untouched", 0xEEEE0001, ati_read(0x100084));

	sram_fill(0x1000C0, 2);
	uint8_t bus_cntl = ati_cfg_read(W218X_CFG_BUS_CNTL);
	ati_cfg_write(W218X_CFG_BUS_CNTL, bus_cntl | W218X_CFG_BUS_CNTL_EN_SUSTAIN_DWORD_ADDR_A);
	dword_burst(0x1000C0, 0xD0D0C0C0, 2);
	test_eq_u32("EN_SUSTAIN_DWORD_ADDR_A stays set after the first address write",
		W218X_CFG_BUS_CNTL_EN_SUSTAIN_DWORD_ADDR_A,
		ati_cfg_read(W218X_CFG_BUS_CNTL) & W218X_CFG_BUS_CNTL_EN_SUSTAIN_DWORD_ADDR_A);
	test_eq_u32("EN_SUSTAIN_DWORD_ADDR_A: the address does not advance, the last halfword stays", 0xEEEED0D0,
		ati_read(0x1000C0));
	test_eq_u32("EN_SUSTAIN_DWORD_ADDR_A: the next dword is untouched", 0xEEEE0001, ati_read(0x1000C4));
	test_eq_u32("the second address write clears EN_SUSTAIN_DWORD_ADDR_A", 0,
		ati_cfg_read(W218X_CFG_BUS_CNTL) & W218X_CFG_BUS_CNTL_EN_SUSTAIN_DWORD_ADDR_A);

	for (uint32_t code = 0; code < 3; code++) {
		uint32_t block_bytes = 0x1000U << code;
		ati_mm_write(W218X_WRAP_BUF_A, ATI_SRAM_BASE | (code << W218X_WRAP_BUF_A_BLOCK_SIZE_A_SHIFT));
		sram_fill(ATI_SRAM_BASE, 2);
		ati_cfg_write(W218X_CFG_INTF_CNTL, intf_cntl | W218X_CFG_INTF_CNTL_RING_BUF_A);
		dword_burst(ATI_SRAM_BASE + block_bytes - 4, 0xD0000000, 3);
		ati_cfg_write(W218X_CFG_INTF_CNTL, intf_cntl);
		uint32_t wrapped[] = { ati_read(ATI_SRAM_BASE + block_bytes - 4), ati_read(ATI_SRAM_BASE),
			ati_read(ATI_SRAM_BASE + 4) };
		static const uint32_t EXPECTED[] = { 0xD0000000, 0xD0000001, 0xD0000002 };
		printf("# BLOCK_SIZE_A %lu: %lu KiB\n", code, block_bytes / 1024);
		test_eq_memory("RING_BUF_A wraps a burst to OFFSET_ADDR_A after BLOCK_SIZE_A", EXPECTED, wrapped,
			sizeof(wrapped));
	}
	ati_mm_write(W218X_WRAP_BUF_A, 1U << W218X_WRAP_BUF_A_BLOCK_SIZE_A_SHIFT);

	sram_fill(0x100060, 4);
	channel_b_burst(0x100064, 0xB0000000, 3);
	uint32_t channel_b[] = { ati_read(0x100060), ati_read(0x100064), ati_read(0x100068), ati_read(0x10006C) };
	static const uint32_t EXPECTED_B[] = { 0xEEEE0000, 0xB0000000, 0xB0000001, 0xB0000002 };
	test_eq_memory("channel B: address write, then an auto-incrementing dword burst", EXPECTED_B, channel_b,
		sizeof(channel_b));

	ati_write32(0x100080, 0x11112222);
	ati_address_write(W218X_HOST_INDEX_BAM_DWORD, 0x100080);
	channel_b_burst(0x100070, 0xBBBB0000, 1);
	ati_select(W218X_CFG_IND_DATA_A_0, W218X_HOST_INDEX_BAM_DWORD);
	ati_wait_read_ready();
	test_eq_u32("channel A keeps its own address while channel B writes", 0x11112222, MMIO32(ati_board_data_window));
	test_eq_u32("the channel B write lands at its address", 0xBBBB0000, ati_read(0x100070));

	ati_write32(0x100200, 0x11223344);
	uint8_t cpu_defaults = ati_cfg_read(W218X_CFG_CPU_DEFAULTS);
	ati_cfg_write(W218X_CFG_CPU_DEFAULTS, cpu_defaults | W218X_CFG_CPU_DEFAULTS_UNPACK_RD_DATA);
	uint32_t unpacked = ati_read(0x100200);
	ati_cfg_write(W218X_CFG_CPU_DEFAULTS, cpu_defaults);
	test_eq_u32("UNPACK_RD_DATA drives the high halfword first", 0x33441122, unpacked);

	sram_fill(0x100200, 2);
	ati_cfg_write(W218X_CFG_CPU_DEFAULTS, cpu_defaults | W218X_CFG_CPU_DEFAULTS_PACK_WR_DATA);
	ati_address_write(W218X_HOST_INDEX_BAM_DWORD, (0x100200U << 16) | (0x100200U >> 16));
	MMIO32(ati_board_data_window) = 0x11223344;
	ati_cfg_write(W218X_CFG_CPU_DEFAULTS, cpu_defaults);
	test_eq_u32("PACK_WR_DATA takes the high halfword first, for the address too", 0x33441122,
		ati_read(0x100200));
	test_eq_u32("PACK_WR_DATA: the next dword is untouched", 0xEEEE0001, ati_read(0x100204));
}

static void test_rectangle_access(void) {
	test_category("RECTANGLE_ACCESS");
	uint8_t bus_cntl = ati_cfg_read(W218X_CFG_BUS_CNTL);
	for (uint32_t i = 0; i < ARRAY_SIZE(RECTANGLES); i++) {
		const struct rectangle *r = &RECTANGLES[i];
		uint32_t row_words = r->length_halfwords / 2;
		uint32_t total_words = row_words * r->rows;
		sram_fill(RECTANGLE_BASE, RECTANGLE_AREA_WORDS);
		uint8_t cpu_defaults = ati_cfg_read(W218X_CFG_CPU_DEFAULTS);
		ati_cfg_write(W218X_CFG_CPU_DEFAULTS, cpu_defaults | W218X_CFG_CPU_DEFAULTS_UPDATE_RECTANGLE_PARAM);
		test_eq_u32("UPDATE_RECTANGLE_PARAM reads back in BUS_CNTL.UPDATE_RECTANGLE_PARAM_W",
			W218X_CFG_BUS_CNTL_UPDATE_RECTANGLE_PARAM_W,
			ati_cfg_read(W218X_CFG_BUS_CNTL) & W218X_CFG_BUS_CNTL_UPDATE_RECTANGLE_PARAM_W);
		ati_cfg_write(W218X_CFG_BUS_CNTL, ati_cfg_read(W218X_CFG_BUS_CNTL) | W218X_CFG_BUS_CNTL_RECTANGLE_ACCESS);
		ati_address_write(W218X_HOST_INDEX_BAM_DWORD, RECTANGLE_BASE);
		MMIO16(ati_board_data_window) = (r->length_halfwords << 8) | (r->pitch_bytes >> 2);
		for (uint32_t word = 0; word < total_words; word++)
			MMIO32(ati_board_data_window) = 0xF0000000 | word;
		test_eq_u32("RECTANGLE_ACCESS stays set during the transfer", W218X_CFG_BUS_CNTL_RECTANGLE_ACCESS,
			ati_cfg_read(W218X_CFG_BUS_CNTL) & W218X_CFG_BUS_CNTL_RECTANGLE_ACCESS);
		uint32_t errors = 0;
		for (uint32_t word = 0; word < RECTANGLE_AREA_WORDS; word++) {
			uint32_t row = word * 4 / r->pitch_bytes;
			uint32_t column = word - row * r->pitch_bytes / 4;
			bool inside = row < r->rows && column < row_words;
			uint32_t expected = inside ? (0xF0000000 | (row * row_words + column)) : (0xEEEE0000 | word);
			if (ati_read(RECTANGLE_BASE + word * 4) != expected)
				errors++;
		}
		printf("# PITCH %lu bytes, LENGTH %lu halfwords, %lu rows\n", r->pitch_bytes, r->length_halfwords, r->rows);
		test_eq_u32("the first halfword sets LENGTH (halfwords) and PITCH[9:2]; rows of LENGTH at PITCH", 0, errors);
		ati_address_write(W218X_HOST_INDEX_BAM_DWORD, 0x100300);
		test_eq_u32("the second address write clears RECTANGLE_ACCESS", 0,
			ati_cfg_read(W218X_CFG_BUS_CNTL) & W218X_CFG_BUS_CNTL_RECTANGLE_ACCESS);
	}
	ati_cfg_write(W218X_CFG_BUS_CNTL, bus_cntl);
}

static uint32_t cfg_read_dword(uint32_t index) {
	ati_select(index, W218X_HOST_INDEX_BAM_DWORD);
	return MMIO32(ati_board_data_window);
}

static void test_scratch_field(void) {
	test_category("SCRATCH configuration field");
	uint8_t cpu_defaults = ati_cfg_read(W218X_CFG_CPU_DEFAULTS);
	ati_mm_write(W218X_SCRATCH_REG0, 0x12345678);
	test_eq_u32("SCRATCH reads the low byte of SCRATCH_REG0", 0x78, ati_cfg_read(W218X_CFG_SCRATCH));
	test_eq_u32("a dword read returns that byte in each halfword", 0x00780078, cfg_read_dword(W218X_CFG_SCRATCH));
	ati_mm_write(W218X_SCRATCH_REG0, 0xCAFEF00D);
	test_eq_u32("SCRATCH follows SCRATCH_REG0 without RD_FETCH_SCRATCH", 0x0D, ati_cfg_read(W218X_CFG_SCRATCH));
	ati_cfg_write(W218X_CFG_CPU_DEFAULTS, cpu_defaults | W218X_CFG_CPU_DEFAULTS_ACCESS_SCRATCH_REG);
	test_eq_u32("ACCESS_SCRATCH_REG: a dword read of SCRATCH returns the whole SCRATCH_REG0", 0xCAFEF00D,
		cfg_read_dword(W218X_CFG_SCRATCH));
	ati_cfg_write(W218X_CFG_CPU_DEFAULTS, cpu_defaults);
}

static void test_sel_be(void) {
	test_category("BUS_CNTL.SEL_BE byte writes");
	uint8_t bus_cntl = ati_cfg_read(W218X_CFG_BUS_CNTL);
	ati_write32(0x100400, 0x11223344);
	ati_address_write(W218X_HOST_INDEX_BAM_DWORD, 0x100401);
	MMIO16(ati_board_data_window) = 0xAABB;
	test_eq_u32("without SEL_BE address bit 0 is ignored and the halfword is written", 0x1122AABB,
		ati_read(0x100400));
	for (uint32_t i = 0; i < ARRAY_SIZE(SEL_BE_CASES); i++) {
		ati_write32(0x100400, 0x11223344);
		ati_cfg_write(W218X_CFG_BUS_CNTL, bus_cntl | W218X_CFG_BUS_CNTL_SEL_BE);
		ati_address_write(W218X_HOST_INDEX_BAM_DWORD, SEL_BE_CASES[i].address);
		MMIO16(ati_board_data_window) = 0xAABB;
		ati_cfg_write(W218X_CFG_BUS_CNTL, bus_cntl);
		test_eq_u32(SEL_BE_CASES[i].name, SEL_BE_CASES[i].expected, ati_read(0x100400));
	}
	ati_write32(0x100400, 0x11223344);
	ati_cfg_write(W218X_CFG_BUS_CNTL, bus_cntl | W218X_CFG_BUS_CNTL_SEL_BE);
	ati_address_write(W218X_HOST_INDEX_BAM_DWORD, 0x100400);
	MMIO16(ati_board_data_window) = 0xAABB;
	MMIO32(ati_board_data_window) = 0xCCDDEEFF;
	ati_cfg_write(W218X_CFG_BUS_CNTL, bus_cntl);
	test_eq_u32("SEL_BE: one byte per cycle, the address advances by 1, the lane follows address bit 0", 0x11DDEEBB,
		ati_read(0x100400));
}

static void test_swallowed_halfword(void) {
	test_category("BUS_CNTL.UPDATE_RECTANGLE_PARAM_W");
	uint8_t bus_cntl = ati_cfg_read(W218X_CFG_BUS_CNTL);
	sram_fill(0x100400, 2);
	ati_cfg_write(W218X_CFG_BUS_CNTL, bus_cntl | W218X_CFG_BUS_CNTL_UPDATE_RECTANGLE_PARAM_W);
	dword_burst(0x100400, 0xA1B2C3D4, 2);
	ati_cfg_write(W218X_CFG_BUS_CNTL, bus_cntl);
	uint32_t shifted[] = { ati_read(0x100400), ati_read(0x100404) };
	static const uint32_t EXPECTED[] = { 0xC3D5A1B2, 0xEEEEA1B2 };
	test_eq_memory("the first halfword after the address write is not stored, the rest follows contiguously", EXPECTED,
		shifted, sizeof(shifted));
}

static void test_channel_b_modes(void) {
	test_category("Indirect channel B modes");
	uint8_t intf_cntl = ati_cfg_read(W218X_CFG_INTF_CNTL);
	sram_fill(0x100080, 2);
	ati_cfg_write(W218X_CFG_INTF_CNTL, intf_cntl & ~W218X_CFG_INTF_CNTL_AD_INC_B);
	channel_b_burst(0x100080, 0xB0B0A0A0, 3);
	ati_cfg_write(W218X_CFG_INTF_CNTL, intf_cntl);
	test_eq_u32("AD_INC_B = 0: the address does not advance, the last halfword stays", 0xEEEEB0B0,
		ati_read(0x100080));
	test_eq_u32("AD_INC_B = 0: the next dword is untouched", 0xEEEE0001, ati_read(0x100084));

	sram_fill(0x1000C0, 2);
	uint8_t bus_cntl = ati_cfg_read(W218X_CFG_BUS_CNTL);
	ati_cfg_write(W218X_CFG_BUS_CNTL, bus_cntl | W218X_CFG_BUS_CNTL_EN_SUSTAIN_DWORD_ADDR_B);
	channel_b_burst(0x1000C0, 0xD0D0C0C0, 2);
	test_eq_u32("EN_SUSTAIN_DWORD_ADDR_B: the address does not advance, the last halfword stays", 0xEEEED0D0,
		ati_read(0x1000C0));
	channel_b_burst(0x1000C0, 0x12345678, 1);
	test_eq_u32("the second channel B address write clears EN_SUSTAIN_DWORD_ADDR_B", 0,
		ati_cfg_read(W218X_CFG_BUS_CNTL) & W218X_CFG_BUS_CNTL_EN_SUSTAIN_DWORD_ADDR_B);
	ati_cfg_write(W218X_CFG_BUS_CNTL, bus_cntl);

	ati_mm_write(W218X_WRAP_BUF_B, ATI_SRAM_BASE | (0U << W218X_WRAP_BUF_B_BLOCK_SIZE_B_SHIFT));
	sram_fill(ATI_SRAM_BASE, 2);
	ati_cfg_write(W218X_CFG_INTF_CNTL, intf_cntl | W218X_CFG_INTF_CNTL_RING_BUF_B);
	channel_b_burst(ATI_SRAM_BASE + 0x1000 - 4, 0xD0000000, 3);
	ati_cfg_write(W218X_CFG_INTF_CNTL, intf_cntl);
	uint32_t wrapped[] = { ati_read(ATI_SRAM_BASE + 0x1000 - 4), ati_read(ATI_SRAM_BASE),
		ati_read(ATI_SRAM_BASE + 4) };
	static const uint32_t EXPECTED[] = { 0xD0000000, 0xD0000001, 0xD0000002 };
	test_eq_memory("RING_BUF_B wraps a channel B burst to OFFSET_ADDR_B after BLOCK_SIZE_B", EXPECTED, wrapped,
		sizeof(wrapped));
	ati_mm_write(W218X_WRAP_BUF_B, 1U << W218X_WRAP_BUF_B_BLOCK_SIZE_B_SHIFT);
}

static void test_wrap_window(void) {
	test_category("Wrap window of the ring buffer");
	uint32_t wrap_buf_a = ati_mm_read(W218X_WRAP_BUF_A);
	uint32_t wrap_buf_b = ati_mm_read(W218X_WRAP_BUF_B);
	uint32_t wrap_top = ati_mm_read(W218X_WRAP_TOP_DIR);
	uint32_t wrap_start = ati_mm_read(W218X_WRAP_START_DIR);
	ati_mm_write(W218X_WRAP_BUF_A, 0x105000U | (2U << W218X_WRAP_BUF_A_BLOCK_SIZE_A_SHIFT));
	ati_mm_write(W218X_WRAP_BUF_B, 0x110000U | (1U << W218X_WRAP_BUF_B_BLOCK_SIZE_B_SHIFT));
	ati_mm_write(W218X_WRAP_START_DIR, (WRAP_WINDOW_START >> 1) << W218X_WRAP_START_DIR_START_ADDR_SHIFT);
	ati_mm_write(W218X_WRAP_TOP_DIR, (WRAP_WINDOW_END >> 1) << W218X_WRAP_TOP_DIR_TOP_ADDR_SHIFT);

	dword_burst(WRAP_WINDOW_START + 0x7FFC, 0xD0000000, 3);
	uint32_t channel_a[] = { ati_read(0x108FFC), ati_read(0x105000), ati_read(0x105004) };
	static const uint32_t EXPECTED_A[] = { 0xD0000000, 0xD0000001, 0xD0000002 };
	test_eq_memory("channel A writes to OFFSET_ADDR_A + address modulo BLOCK_SIZE_A", EXPECTED_A, channel_a,
		sizeof(channel_a));

	channel_b_burst(WRAP_WINDOW_START + 0x5FFC, 0xB0000000, 3);
	uint32_t channel_b[] = { ati_read(0x111FFC), ati_read(0x110000), ati_read(0x110004) };
	static const uint32_t EXPECTED_B[] = { 0xB0000000, 0xB0000001, 0xB0000002 };
	test_eq_memory("channel B writes to OFFSET_ADDR_B + address modulo BLOCK_SIZE_B", EXPECTED_B, channel_b,
		sizeof(channel_b));
	test_eq_u32("a read goes through the window", 0xD0000001, ati_read(WRAP_WINDOW_START + 0x4000));

	sram_fill(0x105000, 2);
	sram_fill(0x108FF8, 2);
	dword_burst(WRAP_WINDOW_START - 4, 0xC0000000, 2);
	test_eq_u32("the window starts at START_ADDR", 0xC0000001, ati_read(0x105000));
	dword_burst(WRAP_WINDOW_END - 4, 0xE0000000, 2);
	test_eq_u32("the last dword before TOP_ADDR is inside the window", 0xE0000000, ati_read(0x108FFC));
	test_eq_u32("TOP_ADDR is outside the window", 0xC0000001, ati_read(0x105000));

	ati_mm_write(W218X_WRAP_START_DIR, wrap_start);
	ati_mm_write(W218X_WRAP_TOP_DIR, wrap_top);
	ati_mm_write(W218X_WRAP_BUF_A, wrap_buf_a);
	ati_mm_write(W218X_WRAP_BUF_B, wrap_buf_b);
}

static void test_memory_map(void) {
	test_category("Memory map");
	uint32_t errors = 0;
	for (uint32_t offset = 0; offset < ATI_SRAM_SIZE; offset += 4)
		ati_write32(ATI_SRAM_BASE + offset, offset * 0x9E3779B1U);
	for (uint32_t offset = 0; offset < ATI_SRAM_SIZE; offset += 4) {
		if (ati_read(ATI_SRAM_BASE + offset) != offset * 0x9E3779B1U)
			errors++;
		if ((offset & 0x3FFF) == 0)
			test_watchdog_serve();
	}
	test_eq_u32("128 KiB SRAM holds a unique pattern", 0, errors);

	ati_write32(0x120010, 0xDEADBEEF);
	ati_write32(0x900010, 0xDEADBEEF);
	test_eq_u32("writes above the SRAM are ignored", 0x10 * 0x9E3779B1U, ati_read(0x100010));
	static const uint32_t UNMAPPED[] = { 0x000ABC, 0x020ABC, 0x120ABC, 0x13FFF0, 0x200ABC, 0x800ABC, 0xA0FFF0 };
	for (uint32_t i = 0; i < ARRAY_SIZE(UNMAPPED); i++) {
		uint32_t alias = ATI_SRAM_BASE + (UNMAPPED[i] & 0xFFFF);
		printf("# chip address %06lX\n", UNMAPPED[i]);
		test_eq_u32("unmapped read returns SRAM at address[15:0]", ati_read(alias), ati_read(UNMAPPED[i]));
	}
}

static void sdram_control(uint32_t control) {
	ati_mm_write(W218X_MEM_EXT_CNTL, SDRAM_CONTROL | control);
	stopwatch_usleep_wd(1000);
}

static void sdram_start(void) {
	sdram_control(W218X_MEM_EXT_CNTL_MEM_EXT_ENABLE);
	ati_mm_write(W218X_MEM_SDRAM_MODE_REG, SDRAM_MODE | W218X_MEM_SDRAM_MODE_REG_MEM_SDRAM_RESET);
	stopwatch_usleep_wd(100);
	ati_mm_write(W218X_MEM_SDRAM_MODE_REG, SDRAM_MODE);
	stopwatch_usleep_wd(100);
}

static void test_sdram_state(const char *name, uint32_t value, uint32_t status) {
	const uint32_t status_mask = W218X_MC_STATUS_MEM_POWER_UP_STAT | W218X_MC_STATUS_MEM_POWER_DOWN_STAT;

	printf("# SDRAM %s\n", name);
	test_eq_u32("SDRAM window", value, ati_read(SDRAM_BASE + 0x40));
	test_eq_u32("MC_STATUS power bits", status, ati_mm_read(W218X_MC_STATUS) & status_mask);
}

static void test_sdram(void) {
	test_category("In-package SDRAM");
	const uint32_t closed = 0x5AA5C33C;
	const uint32_t up = W218X_MC_STATUS_MEM_POWER_UP_STAT;
	const uint32_t down = W218X_MC_STATUS_MEM_POWER_DOWN_STAT;

	ati_soft_reset();
	ati_write32(ATI_SRAM_BASE + 0x40, closed);
	test_sdram_state("after reset", closed, 0);
	sdram_control(W218X_MEM_EXT_CNTL_MEM_EXT_ENABLE);
	test_sdram_state("enabled without MEM_SDRAM_RESET", closed, 0);

	sdram_start();
	ati_write32(SDRAM_BASE, 0xC0000000);
	for (uint32_t offset = 4; offset < SDRAM_SIZE; offset <<= 1)
		ati_write32(SDRAM_BASE + offset, 0xC0000000 | offset);
	uint32_t errors = ati_read(SDRAM_BASE) != 0xC0000000;
	for (uint32_t offset = 4; offset < SDRAM_SIZE; offset <<= 1)
		errors += ati_read(SDRAM_BASE + offset) != (0xC0000000 | offset);
	test_eq_u32("2 MiB SDRAM decodes every address line", 0, errors);
	test_eq_u32("SDRAM writes do not reach the SRAM", closed, ati_read(ATI_SRAM_BASE + 0x40));
	test_sdram_state("started", 0xC0000040, up);

	sdram_control(W218X_MEM_EXT_CNTL_MEM_EXT_ENABLE | W218X_MEM_EXT_CNTL_MEM_POWER_DOWN);
	test_sdram_state("powered down", closed, up | down);
	sdram_control(W218X_MEM_EXT_CNTL_MEM_EXT_ENABLE);
	test_sdram_state("powered up", 0xC0000040, up);

	sdram_control(0);
	test_sdram_state("disabled", closed, 0);
	sdram_control(W218X_MEM_EXT_CNTL_MEM_EXT_ENABLE);
	test_sdram_state("enabled again without MEM_SDRAM_RESET", closed, 0);
	sdram_start();
	test_sdram_state("restarted", 0xC0000040, up);

	ati_soft_reset();
	test_sdram_state("after a soft reset", closed, 0);
	sdram_start();
	test_sdram_state("restarted after the soft reset", 0xC0000040, up);
	ati_soft_reset();
}

int main(void) {
	test_start("ATI host interface");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	test_reset_values();
	test_status_port();
	test_auto_increment();
	test_bus_access_modes();
	test_mm_halfword_writes();
	test_soft_reset();
	test_byte_swap();
	test_channel_modes();
	test_channel_b_modes();
	/* A RECTANGLE_ACCESS sequence leaves state that breaks later SEL_BE writes until a power cycle. */
	test_sel_be();
	test_swallowed_halfword();
	test_rectangle_access();
	test_scratch_field();
	test_wrap_window();
	test_memory_map();
	test_sdram();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
