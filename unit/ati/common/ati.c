#include <pmb887x.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "test.h"

#define ATI_READ_TIMEOUT_US 10000U
#define ATI_START_TIMEOUT_US 1000000U
#define ATI_SOFT_RESET_US 10000U
#define SDRAM_CONTROL 0x00600010U
#define SDRAM_MODE 0x01700031U
#define PLL2_REF_DIV 1U
#define PLL2_FB_DIV_INT 15U
#define PLL2_LOCK_TIME 18U
#define CLI_TIMEOUT_US 20000U
#define CLI_DATA_ADDRESS 0x10U
#define CRTC_WIDTH 240U
#define CRTC_HEIGHT 320U
#define CRTC_H_START 15U
#define CRTC_V_START 6U
#define CRTC_BYTES_PER_PIXEL 2U
#define INT0_SETTLE_US 100U

uint32_t ati_read_timeouts;

static bool ati_wait_chip_id(void) {
	uint32_t timeouts = ati_read_timeouts;
	stopwatch_t started = stopwatch_get();

	while (ati_mm_read(W218X_CHIP_ID) != ATI_CHIP_ID) {
		if (stopwatch_elapsed_us(started) > ATI_START_TIMEOUT_US)
			return false;
		test_watchdog_serve();
	}
	printf("# ATI answers %lu us after the reset release\n", stopwatch_elapsed_us(started));
	ati_read_timeouts = timeouts;
	return true;
}

bool ati_power_on(void) {
	ati_board_power_up();
	return ati_wait_chip_id();
}

void ati_select(uint32_t index, uint32_t bam) {
	uint32_t index_high = (index & BIT(4)) != 0 ? W218X_HOST_INDEX_INDEX4_RD_DATA_RDY : 0;
	MMIO16(ati_board_index_window) = ((index << W218X_HOST_INDEX_INDEX_SHIFT) & W218X_HOST_INDEX_INDEX) | index_high | bam;
}

uint32_t ati_status_read(void) {
	return MMIO16(ati_board_index_window);
}

uint8_t ati_cfg_read(uint32_t index) {
	ati_select(index, W218X_HOST_INDEX_BAM_DWORD);
	return MMIO8(ati_board_data_window);
}

void ati_cfg_write(uint32_t index, uint8_t value) {
	ati_select(index, W218X_HOST_INDEX_BAM_DWORD);
	MMIO8(ati_board_data_window) = value;
}

bool ati_wait_read_ready(void) {
	stopwatch_t started = stopwatch_get();
	while ((ati_status_read() & W218X_HOST_INDEX_INDEX4_RD_DATA_RDY) == 0) {
		if (stopwatch_elapsed_us(started) >= ATI_READ_TIMEOUT_US) {
			ati_read_timeouts++;
			return false;
		}
	}
	return true;
}

void ati_address_write(uint32_t bam, uint32_t address) {
	ati_select(W218X_CFG_IND_ADDR_A_0, bam);
	MMIO32(ati_board_data_window) = address;
}

bool ati_read32(uint32_t address, uint32_t *value) {
	ati_address_write(W218X_HOST_INDEX_BAM_DWORD, address);
	if (!ati_wait_read_ready())
		return false;
	*value = MMIO32(ati_board_data_window);
	return true;
}

void ati_write32(uint32_t address, uint32_t value) {
	ati_address_write(W218X_HOST_INDEX_BAM_DWORD, address);
	MMIO32(ati_board_data_window) = value;
}

uint32_t ati_read(uint32_t address) {
	uint32_t value = 0;
	ati_read32(address, &value);
	return value;
}

void ati_write_words(uint32_t address, const uint32_t *words, size_t count) {
	ati_address_write(W218X_HOST_INDEX_BAM_DWORD, address);
	for (size_t i = 0; i < count; i++)
		MMIO32(ati_board_data_window) = words[i];
}

void ati_read_words(uint32_t address, uint32_t *words, size_t count) {
	ati_address_write(W218X_HOST_INDEX_BAM_DWORD, address);
	for (size_t i = 0; i < count; i++)
		words[i] = ati_wait_read_ready() ? MMIO32(ati_board_data_window) : 0;
}

uint32_t ati_mm_read(uint32_t offset) {
	return ati_read(ATI_MM_BASE + offset);
}

void ati_mm_write(uint32_t offset, uint32_t value) {
	ati_write32(ATI_MM_BASE + offset, value);
}

void ati_mm_update(uint32_t offset, uint32_t clear, uint32_t set) {
	ati_mm_write(offset, (ati_mm_read(offset) & ~clear) | set);
}

void ati_soft_reset(void) {
	ati_cfg_write(W218X_CFG_STATUS, W218X_CFG_STATUS_SOFT_RESET);
	stopwatch_usleep_wd(ATI_SOFT_RESET_US);
	ati_cfg_write(W218X_CFG_STATUS, 0);
	stopwatch_usleep_wd(ATI_SOFT_RESET_US);
}

#ifdef BOARD_GPU_TYPE_W218X
bool ati_int0_is_low(void) {
	stopwatch_usleep_wd(INT0_SETTLE_US);
	return !gpio_get(GPIO_MM_INT0);
}

bool ati_int0_is_masked_by(uint32_t mask) {
	ati_mm_write(W218X_DSP_INT_MASK, mask);
	bool is_hidden = !ati_int0_is_low();
	ati_mm_write(W218X_DSP_INT_MASK, ~mask);
	bool is_visible = ati_int0_is_low();
	ati_mm_write(W218X_DSP_INT_MASK, 0);
	return is_hidden && is_visible && ati_int0_is_low();
}
#endif

void ati_pll2_start(void) {
	ati_mm_update(W218X_PLL_REF_FB_DIV,
		W218X_PLL_REF_FB_DIV_PLL_REF_DIV | W218X_PLL_REF_FB_DIV_PLL_FB_DIV_INT | W218X_PLL_REF_FB_DIV_PLL_FB_DIV_FRAC |
			W218X_PLL_REF_FB_DIV_PLL_RESET_TIME | W218X_PLL_REF_FB_DIV_PLL_LOCK_TIME,
		(PLL2_REF_DIV << W218X_PLL_REF_FB_DIV_PLL_REF_DIV_SHIFT) |
			(PLL2_FB_DIV_INT << W218X_PLL_REF_FB_DIV_PLL_FB_DIV_INT_SHIFT) |
			(PLL2_LOCK_TIME << W218X_PLL_REF_FB_DIV_PLL_LOCK_TIME_SHIFT));
	uint32_t control = ati_mm_read(W218X_PLL_CNTL) & ~(W218X_PLL_CNTL_PLL_PM_EN | W218X_PLL_CNTL_PLL_PCP |
		W218X_PLL_CNTL_PLL_MBCTRL);
	control |= (1 << W218X_PLL_CNTL_PLL_PCP_SHIFT) | (1 << W218X_PLL_CNTL_PLL_MBCTRL_SHIFT);
	ati_mm_write(W218X_PLL_CNTL, control);
	ati_mm_write(W218X_PLL_CNTL, control & ~W218X_PLL_CNTL_PLL_PWDN);
	ati_mm_write(W218X_PLL_CNTL, control & ~(W218X_PLL_CNTL_PLL_PWDN | W218X_PLL_CNTL_PLL_RESET));
}

void ati_sdram_control(uint32_t control) {
	ati_mm_write(W218X_MEM_EXT_CNTL, SDRAM_CONTROL | control);
	stopwatch_usleep_wd(1000);
}

void ati_sdram_start(void) {
	ati_sdram_control(W218X_MEM_EXT_CNTL_MEM_EXT_ENABLE);
	ati_mm_write(W218X_MEM_SDRAM_MODE_REG, SDRAM_MODE | W218X_MEM_SDRAM_MODE_REG_MEM_SDRAM_RESET);
	stopwatch_usleep_wd(100);
	ati_mm_write(W218X_MEM_SDRAM_MODE_REG, SDRAM_MODE);
	stopwatch_usleep_wd(100);
}

bool ati_engine_wait_idle(stopwatch_t started, uint32_t timeout_us) {
	while ((ati_mm_read(W218X_RBBM_STATUS) & W218X_RBBM_STATUS_GUI_ACTIVE) != 0) {
		if (stopwatch_elapsed_us(started) > timeout_us)
			return false;
		test_watchdog_serve();
	}
	return true;
}

void ati_cli_start(uint32_t commands, uint32_t data) {
	ati_mm_write(W218X_CLI_COMMAND_LENGTH, commands << W218X_CLI_COMMAND_LENGTH_COMMAND_LENGTH_SHIFT);
	ati_mm_write(W218X_CLI_DATA_LENGTH, data << W218X_CLI_DATA_LENGTH_DATA_LENGTH_SHIFT);
	ati_mm_write(W218X_CLI_DATA_OFFSET, CLI_DATA_ADDRESS << W218X_CLI_DATA_OFFSET_DATA_OFFSET_SHIFT);
	ati_mm_write(W218X_CLI_OFFSET, W218X_CLI_OFFSET_TRIGGER_CLI);
}

bool ati_cli_wait_complete(stopwatch_t started) {
	while ((ati_mm_read(W218X_GEN_INT_STATUS) & W218X_GEN_INT_STATUS_CLI_ACTIVE_STAT) == 0) {
		if (stopwatch_elapsed_us(started) > CLI_TIMEOUT_US)
			return false;
		test_watchdog_serve();
	}
	return true;
}

bool ati_cli_execute(uint32_t commands, uint32_t data, uint32_t *elapsed_us) {
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_CLI_ACTIVE_STAT);
	stopwatch_t started = stopwatch_get();
	ati_cli_start(commands, data);
	if (!ati_cli_wait_complete(started))
		return false;
	*elapsed_us = stopwatch_elapsed_us(started);
	return true;
}

void ati_crtc_start(uint32_t enables) {
	uint32_t h_end = CRTC_H_START + CRTC_WIDTH;
	uint32_t v_end = CRTC_V_START + CRTC_HEIGHT;
	uint32_t line_bytes = CRTC_WIDTH * CRTC_BYTES_PER_PIXEL;
	ati_mm_write(W218X_CRTC_TOTAL, ((ATI_CRTC_H_TOTAL - 1) << W218X_CRTC_TOTAL_CRTC_H_TOTAL_SHIFT) |
		((ATI_CRTC_V_TOTAL - 1) << W218X_CRTC_TOTAL_CRTC_V_TOTAL_SHIFT));
	ati_mm_write(W218X_ACTIVE_H_DISP, (CRTC_H_START << W218X_ACTIVE_H_DISP_ACTIVE_H_START_SHIFT) |
		(h_end << W218X_ACTIVE_H_DISP_ACTIVE_H_END_SHIFT));
	ati_mm_write(W218X_ACTIVE_V_DISP, (CRTC_V_START << W218X_ACTIVE_V_DISP_ACTIVE_V_START_SHIFT) |
		(v_end << W218X_ACTIVE_V_DISP_ACTIVE_V_END_SHIFT));
	ati_mm_write(W218X_GRAPHIC_H_DISP, (CRTC_H_START << W218X_GRAPHIC_H_DISP_GRAPHIC_H_START_SHIFT) |
		(h_end << W218X_GRAPHIC_H_DISP_GRAPHIC_H_END_SHIFT));
	ati_mm_write(W218X_GRAPHIC_V_DISP, (CRTC_V_START << W218X_GRAPHIC_V_DISP_GRAPHIC_V_START_SHIFT) |
		(v_end << W218X_GRAPHIC_V_DISP_GRAPHIC_V_END_SHIFT));
	ati_mm_write(W218X_GRAPHIC_OFFSET, ATI_SRAM_BASE);
	ati_mm_write(W218X_GRAPHIC_PITCH, line_bytes << W218X_GRAPHIC_PITCH_GRAPHIC_PITCH_SHIFT);
	ati_mm_write(W218X_GRAPHIC_CNTL, enables | W218X_GRAPHIC_CNTL_FORMAT_RGB565 |
		((line_bytes / 4) << W218X_GRAPHIC_CNTL_LINE_WORDS_SHIFT));
}

void ati_cli_register_access(bool enabled) {
	uint32_t unlock = W218X_CLI_ACCESS_CNTL_REG_ACCESS | W218X_CLI_ACCESS_CNTL_REG_ACCESS4;
	ati_mm_update(W218X_CLI_ACCESS_CNTL, unlock, enabled ? unlock : 0);
}
