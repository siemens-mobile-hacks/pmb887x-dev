#include <pmb887x.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "ati/dsp/monitor.h"
#include "test.h"

#define KERNEL_IMAGE_BYTES 0x26100U
#define KERNEL_DATA_POINTER_OFFSET 0x15E8U
#define KERNEL_DATA_POINTER 0x600260F0U
#define KERNEL_MAILBOX_POINTER_OFFSET 0x1628U
#define KERNEL_MAILBOX_POINTER DSP_OWN_REGISTER(W218X_DSP0_MAILBOX(0))
#define KERNEL_WINDOW_BYTES 0x2C000U
#define KERNEL_VERIFY_STEP 16U
#define KERNEL_CODE ATI_SDRAM_BASE
#define KERNEL_BLOCK (ATI_SDRAM_BASE + 0x40000U)
#define KERNEL_BLOCK_BYTES 0x380U
#define KERNEL_STATE (KERNEL_BLOCK + 0x18)
#define KERNEL_NS_PER_CYCLE_HIGH (KERNEL_BLOCK + 0x2E4)
#define KERNEL_NS_PER_CYCLE_NORMAL (KERNEL_BLOCK + 0x2E8)
#define KERNEL_NS_PER_CYCLE_LOW (KERNEL_BLOCK + 0x2EC)
#define KERNEL_IDLE_US (KERNEL_BLOCK + 0x2F0)
#define KERNEL_WRITES_READ (KERNEL_BLOCK + 0x2F4)
#define KERNEL_WRITES_WRITE (KERNEL_BLOCK + 0x2F8)
#define KERNEL_WRITES (KERNEL_BLOCK + 0x2FC)
#define KERNEL_WRITES_COUNT 16U
#define NS_PER_CYCLE 100U
#define IDLE_US 5000U
#define TARGET (ATI_SRAM_BASE + 0x1000U)
#define TARGET_WORDS 24U
#define TARGET_FILL 0xA5A5A5A5U
#define REPLY_TIMEOUT_US 200000U

enum kernel_state {
	KERNEL_STATE_PAUSE_REQUEST = 1U << 0,
	KERNEL_STATE_PAUSED = 1U << 1,
	KERNEL_STATE_READY = 1U << 2,
};

static bool memory_wait(uint32_t address, uint32_t mask, uint32_t expected) {
	stopwatch_t started = stopwatch_get();
	while ((ati_read(address) & mask) != expected) {
		if (stopwatch_elapsed_us(started) > REPLY_TIMEOUT_US)
			return false;
		test_watchdog_serve();
	}
	return true;
}

static bool kernel_image_is_present(void) {
	return ATI_BOARD_AUDIO_KERNEL[KERNEL_DATA_POINTER_OFFSET / 4] == KERNEL_DATA_POINTER &&
		ATI_BOARD_AUDIO_KERNEL[KERNEL_MAILBOX_POINTER_OFFSET / 4] == KERNEL_MAILBOX_POINTER;
}

static void kernel_load(void) {
	ati_mm_update(W218X_RBBM_SOFT_RESET, 0, W218X_RBBM_SOFT_RESET_DSP0);
	ati_mm_write(W218X_DSP0_PMB_CACHE_OFFSET0, KERNEL_CODE);
	ati_mm_write(W218X_DSP0_PMB_CACHE_SIZE0, KERNEL_WINDOW_BYTES);
	ati_mm_write(W218X_DSP0_PMB_NONCACHE_OFFSET0, 0);
	ati_mm_write(W218X_DSP0_PMB_NONCACHE_SIZE0, UINT32_MAX);
	ati_mm_write(W218X_DSP0_MAILBOX(0), KERNEL_BLOCK);
	for (uint32_t i = 0; i < KERNEL_IMAGE_BYTES / 4; i++) {
		ati_write32(KERNEL_CODE + i * 4, ATI_BOARD_AUDIO_KERNEL[i]);
		test_watchdog_serve();
	}
	for (uint32_t offset = 0; offset < KERNEL_BLOCK_BYTES; offset += 4)
		ati_write32(KERNEL_BLOCK + offset, 0);
	ati_write32(KERNEL_NS_PER_CYCLE_HIGH, NS_PER_CYCLE);
	ati_write32(KERNEL_NS_PER_CYCLE_NORMAL, NS_PER_CYCLE);
	ati_write32(KERNEL_NS_PER_CYCLE_LOW, NS_PER_CYCLE);
	ati_write32(KERNEL_IDLE_US, IDLE_US);
}

static uint32_t kernel_count_load_errors(void) {
	uint32_t errors = 0;
	for (uint32_t i = 0; i < KERNEL_IMAGE_BYTES / 4; i += KERNEL_VERIFY_STEP)
		errors += ati_read(KERNEL_CODE + i * 4) != ATI_BOARD_AUDIO_KERNEL[i];
	return errors;
}

static void kernel_queue_write(uint32_t dsp_address, uint32_t value) {
	uint32_t index = ati_read(KERNEL_WRITES_WRITE);
	ati_write32(KERNEL_WRITES + index * 8, dsp_address);
	ati_write32(KERNEL_WRITES + index * 8 + 4, value);
	ati_write32(KERNEL_WRITES_WRITE, (index + 1) % KERNEL_WRITES_COUNT);
}

static bool kernel_wait_writes(void) {
	return memory_wait(KERNEL_WRITES_READ, UINT32_MAX, ati_read(KERNEL_WRITES_WRITE));
}

static bool test_boot(void) {
	test_category("Audio kernel boot from SDRAM");
	stopwatch_t started = stopwatch_get();
	kernel_load();
	printf("# kernel copied in %lu us\n", stopwatch_elapsed_us(started));
	test_eq_u32("the held core reports nothing", 0, ati_read(KERNEL_STATE));
	test_eq_u32("the SDRAM holds the kernel image", 0, kernel_count_load_errors());
	ati_mm_write(W218X_DSP0_CTRL_RUN, W218X_DSP0_CTRL_RUN_RUN);
	started = stopwatch_get();
	ati_mm_update(W218X_RBBM_SOFT_RESET, W218X_RBBM_SOFT_RESET_DSP0, 0);
	bool ready = memory_wait(KERNEL_STATE, UINT32_MAX, KERNEL_STATE_READY);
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
	ati_write32(KERNEL_STATE, KERNEL_STATE_READY | KERNEL_STATE_PAUSE_REQUEST);
	test_check("the kernel confirms the pause", memory_wait(KERNEL_STATE, KERNEL_STATE_PAUSED, KERNEL_STATE_PAUSED));
	ati_write32(TARGET, TARGET_FILL);
	kernel_queue_write(DSP_NCW1_BASE + TARGET, 1);
	stopwatch_usleep_wd(IDLE_US * 4);
	test_eq_u32("a paused kernel leaves the queue alone", TARGET_FILL, ati_read(TARGET));
	ati_write32(KERNEL_STATE, KERNEL_STATE_READY);
	test_check("the kernel continues", kernel_wait_writes());
	test_eq_u32("the queued write is done after the pause", 1, ati_read(TARGET));
}

int main(void) {
	test_start("ATI media DSP 0 audio kernel");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	if (!kernel_image_is_present()) {
		test_skip("media DSP 0 audio kernel", "the board firmware has no audio kernel at the known address");
		return test_finish();
	}
	ati_sdram_start();
	if (test_boot()) {
		test_windows();
		test_queued_writes();
		test_pause();
	}
	ati_mm_update(W218X_RBBM_SOFT_RESET, 0, W218X_RBBM_SOFT_RESET_DSP0);
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
