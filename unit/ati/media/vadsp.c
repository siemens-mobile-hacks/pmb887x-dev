#include <pmb887x.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "ati/dsp/monitor.h"
#include "ati/media/audio-kernel.h"
#include "test.h"

#define KERNEL_WRITES_COUNT 16U
#define TARGET (ATI_SRAM_BASE + 0x1000U)
#define TARGET_WORDS 24U
#define TARGET_FILL 0xA5A5A5A5U

static void kernel_queue_write(uint32_t dsp_address, uint32_t value) {
	uint32_t index = ati_read(AUDIO_KERNEL_WRITES_WRITE);
	ati_write32(AUDIO_KERNEL_WRITES + index * 8, dsp_address);
	ati_write32(AUDIO_KERNEL_WRITES + index * 8 + 4, value);
	ati_write32(AUDIO_KERNEL_WRITES_WRITE, (index + 1) % KERNEL_WRITES_COUNT);
}

static bool kernel_wait_writes(void) {
	return audio_kernel_wait_memory(AUDIO_KERNEL_WRITES_READ, UINT32_MAX, ati_read(AUDIO_KERNEL_WRITES_WRITE));
}

static bool test_boot(void) {
	test_category("Audio kernel boot from SDRAM");
	stopwatch_t started = stopwatch_get();
	audio_kernel_load(ATI_BOARD_REFERENCE_KHZ / 1000);
	printf("# kernel copied in %lu us\n", stopwatch_elapsed_us(started));
	test_eq_u32("the held core reports nothing", 0, ati_read(AUDIO_KERNEL_STATE));
	test_eq_u32("the SDRAM holds the kernel image", 0, audio_kernel_count_load_errors());
	started = stopwatch_get();
	bool ready = audio_kernel_start();
	printf("# kernel ready after %lu us\n", stopwatch_elapsed_us(started));
	return test_check("the kernel reports that it is ready", ready);
}

static void test_windows(void) {
	test_category("Audio kernel address windows");
	test_eq_u32("the kernel opens cache window 3", 0, ati_mm_read(W218X_DSP0_PMB_CACHE_OFFSET2));
	test_eq_u32("the kernel opens cache window 4", 0, ati_mm_read(W218X_DSP0_PMB_CACHE_OFFSET3));
	test_eq_u32("the kernel opens noncache window 2", 0, ati_mm_read(W218X_DSP0_PMB_NONCACHE_OFFSET1));
	uint32_t open_size = ati_mm_read(W218X_DSP0_PMB_NONCACHE_SIZE0);
	test_eq_u32("size of cache window 3", open_size, ati_mm_read(W218X_DSP0_PMB_CACHE_SIZE2));
	test_eq_u32("size of cache window 4", open_size, ati_mm_read(W218X_DSP0_PMB_CACHE_SIZE3));
	test_eq_u32("size of noncache window 2", open_size, ati_mm_read(W218X_DSP0_PMB_NONCACHE_SIZE1));
}

static void test_queued_writes(void) {
	test_category("Writes queued for the audio kernel");
	for (uint32_t i = 0; i < TARGET_WORDS; i++)
		ati_write32(TARGET + i * 4, TARGET_FILL);
	bool consumed = true;
	for (uint32_t i = 0; i < TARGET_WORDS && consumed; i++) {
		kernel_queue_write(DSP_NCW1_BASE + TARGET + i * 4, i);
		if (i % 8 == 7)
			consumed = kernel_wait_writes();
	}
	test_check("the sleeping kernel wakes up and empties the queue", consumed);
	uint32_t errors = 0;
	for (uint32_t i = 0; i < TARGET_WORDS; i++)
		errors += ati_read(TARGET + i * 4) != i;
	test_eq_u32("every write reached the memory", 0, errors);

	ati_mm_write(W218X_DSP0_CTRL_INT_STATUS, W218X_DSP0_CTRL_INT_STATUS_DOORBELL);
	ati_mm_update(W218X_DSP0_CTRL_INT_ENABLE, 0, W218X_DSP0_CTRL_INT_ENABLE_DOORBELL);
	kernel_queue_write(DSP_OWN_REGISTER(W218X_DSP0_CTRL_DOORBELL), 1);
	test_check("the kernel handles a register write", kernel_wait_writes());
	test_eq_u32("the register write rings the doorbell", W218X_DSP0_CTRL_INT_STATUS_DOORBELL,
		ati_mm_read(W218X_DSP0_CTRL_INT_STATUS) & W218X_DSP0_CTRL_INT_STATUS_DOORBELL);
}

static void test_pause(void) {
	test_category("Audio kernel pause");
	ati_write32(AUDIO_KERNEL_STATE, AUDIO_KERNEL_STATE_READY | AUDIO_KERNEL_STATE_PAUSE_REQUEST);
	test_check(
		"the kernel confirms the pause",
		audio_kernel_wait_memory(AUDIO_KERNEL_STATE, AUDIO_KERNEL_STATE_PAUSED, AUDIO_KERNEL_STATE_PAUSED)
	);
	ati_write32(TARGET, TARGET_FILL);
	kernel_queue_write(DSP_NCW1_BASE + TARGET, 1);
	stopwatch_usleep_wd(AUDIO_KERNEL_DEFAULT_IDLE_US * 4);
	test_eq_u32("a paused kernel leaves the queue alone", TARGET_FILL, ati_read(TARGET));
	ati_write32(AUDIO_KERNEL_STATE, AUDIO_KERNEL_STATE_READY);
	test_check("the kernel continues", kernel_wait_writes());
	test_eq_u32("the queued write is done after the pause", 1, ati_read(TARGET));
}

int main(void) {
	test_start("ATI media DSP 0 audio kernel");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	if (!audio_kernel_is_present()) {
		test_skip("media DSP 0 audio kernel", "the board firmware has no audio kernel at the known address");
		return test_finish();
	}
	ati_sdram_start();
	if (test_boot()) {
		test_windows();
		test_queued_writes();
		test_pause();
	}
	audio_kernel_stop();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
