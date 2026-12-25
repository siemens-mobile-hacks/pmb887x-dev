#include "ati/media/audio-kernel.h"

#include <pmb887x.h>

#include "ati/common/ati-board.h"
#include "ati/dsp/monitor.h"
#include "test.h"

#define IMAGE_BYTES 0x26100U
#define DATA_POINTER_OFFSET 0x15E8U
#define DATA_POINTER 0x600260F0U
#define MAILBOX_POINTER_OFFSET 0x1628U
#define MAILBOX_POINTER DSP_OWN_REGISTER(W218X_DSP0_MAILBOX(0))
#define WINDOW_BYTES 0x2C000U
#define VERIFY_STEP 16U
#define REPLY_TIMEOUT_US 200000U

bool audio_kernel_is_present(void) {
	return ATI_BOARD_AUDIO_KERNEL[DATA_POINTER_OFFSET / 4] == DATA_POINTER &&
		ATI_BOARD_AUDIO_KERNEL[MAILBOX_POINTER_OFFSET / 4] == MAILBOX_POINTER;
}

void audio_kernel_load(uint32_t core_mhz) {
	audio_kernel_stop();
	ati_mm_write(W218X_DSP0_PMB_CACHE_OFFSET0, AUDIO_KERNEL_CODE);
	ati_mm_write(W218X_DSP0_PMB_CACHE_SIZE0, WINDOW_BYTES);
	ati_mm_write(W218X_DSP0_PMB_NONCACHE_OFFSET0, 0);
	ati_mm_write(W218X_DSP0_PMB_NONCACHE_SIZE0, UINT32_MAX);
	ati_mm_write(W218X_DSP0_MAILBOX(0), AUDIO_KERNEL_BLOCK);
	for (uint32_t i = 0; i < IMAGE_BYTES / 4; i++) {
		ati_write32(AUDIO_KERNEL_CODE + i * 4, ATI_BOARD_AUDIO_KERNEL[i]);
		test_watchdog_serve();
	}
	for (uint32_t offset = 0; offset < AUDIO_KERNEL_BLOCK_BYTES; offset += 4)
		ati_write32(AUDIO_KERNEL_BLOCK + offset, 0);
	ati_write32(AUDIO_KERNEL_CORE_MHZ_HIGH, core_mhz);
	ati_write32(AUDIO_KERNEL_CORE_MHZ_NORMAL, core_mhz);
	ati_write32(AUDIO_KERNEL_CORE_MHZ_LOW, core_mhz);
	ati_write32(AUDIO_KERNEL_IDLE_US, AUDIO_KERNEL_DEFAULT_IDLE_US);
}

uint32_t audio_kernel_count_load_errors(void) {
	uint32_t errors = 0;
	for (uint32_t i = 0; i < IMAGE_BYTES / 4; i += VERIFY_STEP)
		errors += ati_read(AUDIO_KERNEL_CODE + i * 4) != ATI_BOARD_AUDIO_KERNEL[i];
	return errors;
}

bool audio_kernel_start(void) {
	ati_mm_write(W218X_DSP0_CTRL_RUN, W218X_DSP0_CTRL_RUN_RUN);
	ati_mm_update(W218X_RBBM_SOFT_RESET, W218X_RBBM_SOFT_RESET_DSP0, 0);
	return audio_kernel_wait_memory(AUDIO_KERNEL_STATE, UINT32_MAX, AUDIO_KERNEL_STATE_READY);
}

void audio_kernel_stop(void) {
	ati_mm_update(W218X_RBBM_SOFT_RESET, 0, W218X_RBBM_SOFT_RESET_DSP0);
}

bool audio_kernel_wait_memory(uint32_t address, uint32_t mask, uint32_t expected) {
	stopwatch_t started = stopwatch_get();
	while ((ati_read(address) & mask) != expected) {
		if (stopwatch_elapsed_us(started) > REPLY_TIMEOUT_US)
			return false;
		test_watchdog_serve();
	}
	return true;
}
