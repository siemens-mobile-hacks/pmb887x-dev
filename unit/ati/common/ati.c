#include <pmb887x.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "test.h"

#define ATI_READ_TIMEOUT_US 10000U
#define ATI_START_TIMEOUT_US 1000000U
#define ATI_SOFT_RESET_US 10000U
#define PLL2_REF_DIV 1U
#define PLL2_FB_DIV_INT 15U
#define PLL2_LOCK_TIME 18U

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
	MMIO16(ATI_BOARD_INDEX_WINDOW) = ((index << W218X_HOST_INDEX_INDEX_SHIFT) & W218X_HOST_INDEX_INDEX) | index_high | bam;
}

uint32_t ati_status_read(void) {
	return MMIO16(ATI_BOARD_INDEX_WINDOW);
}

uint8_t ati_cfg_read(uint32_t index) {
	ati_select(index, W218X_HOST_INDEX_BAM_DWORD);
	return MMIO8(ATI_BOARD_DATA_WINDOW);
}

void ati_cfg_write(uint32_t index, uint8_t value) {
	ati_select(index, W218X_HOST_INDEX_BAM_DWORD);
	MMIO8(ATI_BOARD_DATA_WINDOW) = value;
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
	MMIO32(ATI_BOARD_DATA_WINDOW) = address;
}

bool ati_read32(uint32_t address, uint32_t *value) {
	ati_address_write(W218X_HOST_INDEX_BAM_DWORD, address);
	if (!ati_wait_read_ready())
		return false;
	*value = MMIO32(ATI_BOARD_DATA_WINDOW);
	return true;
}

void ati_write32(uint32_t address, uint32_t value) {
	ati_address_write(W218X_HOST_INDEX_BAM_DWORD, address);
	MMIO32(ATI_BOARD_DATA_WINDOW) = value;
}

uint32_t ati_read(uint32_t address) {
	uint32_t value = 0;
	ati_read32(address, &value);
	return value;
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

bool ati_engine_wait_idle(stopwatch_t started, uint32_t timeout_us) {
	while ((ati_mm_read(W218X_RBBM_STATUS) & W218X_RBBM_STATUS_GUI_ACTIVE) != 0) {
		if (stopwatch_elapsed_us(started) > timeout_us)
			return false;
		test_watchdog_serve();
	}
	return true;
}
