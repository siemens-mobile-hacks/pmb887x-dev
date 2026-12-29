#include "ati/media/video-kernel.h"

#include <pmb887x.h>
#include <stddef.h>

#include "ati/common/ati-board.h"
#include "ati/dsp/monitor.h"
#include "test.h"

#define IMAGE_BYTES 0x8240U
#define DONE_COUNT_POINTER_OFFSET 0x7C0U
#define CODE ATI_SDRAM_BASE
#define STATE (ATI_SDRAM_BASE + 0x20000U)
#define CONTROL (ATI_SDRAM_BASE + 0x30000U)
#define SYSTEM (ATI_SDRAM_BASE + 0x30600U)
#define POINTERS (ATI_SDRAM_BASE + 0x30700U)
#define RECONSTRUCTED(index) (ATI_SDRAM_BASE + 0x60000U + (index) * 0x10000U)
#define MEMORY_END (ATI_SDRAM_BASE + 0xA0000U)
#define WINDOW_BYTES 0x01000000U
#define CLEAR_WORDS 256U
#define BORDER 24U
/* The values of the phone firmware for a 176 x 144 recording at 128 kbit/s. */
#define OPTIONS 0x0103090FU
#define STREAM_SIZE_CODE 7U
#define BITS_PER_SECOND 128000U
#define STATUS_INITIALIZED 2U
#define REPLY_TIMEOUT_US 200000U

struct video_control {
	uint32_t request;
	uint32_t state;
	uint32_t status;
	uint32_t options;
	uint32_t stream;
	uint32_t stream_size_code;
	uint32_t stream_read;
	uint32_t stream_write;
	uint32_t width;
	uint32_t lines;
	uint32_t reconstructed_width;
	uint32_t reconstructed_lines;
	uint32_t reconstructed[2];
	uint32_t source[VIDEO_KERNEL_BUFFER_COUNT];
	uint32_t bits_per_second;
	uint32_t images_per_second;
	uint32_t unknown48;
	uint32_t unknown4c;
	uint32_t unknown50;
	struct video_kernel_entry entries[VIDEO_KERNEL_ENTRY_COUNT];
	uint32_t entry_read;
	uint32_t entry_write;
	uint32_t reserved0[19];
	uint32_t unknown4a8;
	uint32_t unknown4ac;
	uint32_t reserved1[5];
	uint32_t doorbell_enable;
	uint32_t unknown4c8;
	uint32_t blue_offset;
	uint32_t red_offset;
	uint32_t source_pitch;
};
_Static_assert(offsetof(struct video_control, entries) == 0x54 && offsetof(struct video_control, entry_read) == 0x454 &&
	offsetof(struct video_control, doorbell_enable) == 0x4C4 && offsetof(struct video_control, source_pitch) == 0x4D4,
	"video control layout");

struct video_system {
	uint32_t reserved;
	uint32_t ticks_per_second;
	uint32_t unknown8;
};

struct video_pointers {
	uint32_t reserved;
	uint32_t control;
	uint32_t system;
	uint32_t state;
};

static const struct video_control INITIAL_CONTROL = {
	.request = VIDEO_KERNEL_READY,
	.options = OPTIONS,
	.stream = VIDEO_KERNEL_STREAM,
	.stream_size_code = STREAM_SIZE_CODE,
	.width = VIDEO_KERNEL_WIDTH,
	.lines = VIDEO_KERNEL_LINES,
	.reconstructed_width = VIDEO_KERNEL_WIDTH + 2 * BORDER,
	.reconstructed_lines = VIDEO_KERNEL_LINES + 2 * BORDER,
	.reconstructed = { RECONSTRUCTED(0), RECONSTRUCTED(1) },
	.source = { VIDEO_KERNEL_BUFFER(0), VIDEO_KERNEL_BUFFER(1) },
	.bits_per_second = BITS_PER_SECOND,
	.images_per_second = VIDEO_KERNEL_IMAGES_PER_SECOND,
	.unknown48 = 0x80,
	.unknown4c = 0xFFFFFF,
	.unknown50 = 3000,
	.unknown4a8 = 2,
	.unknown4ac = 8,
	.doorbell_enable = VIDEO_KERNEL_DOORBELL_ENTRY | VIDEO_KERNEL_DOORBELL_READY,
	.blue_offset = VIDEO_KERNEL_LUMA_BYTES,
	.red_offset = VIDEO_KERNEL_LUMA_BYTES + 1,
	.source_pitch = VIDEO_KERNEL_PITCH,
};
static const struct video_system SYSTEM_VALUES = { .ticks_per_second = VIDEO_KERNEL_TICKS_PER_SECOND, .unknown8 = 1 };
static const struct video_pointers POINTER_VALUES = { .control = CONTROL, .system = SYSTEM, .state = STATE };

bool video_kernel_is_present(void) {
	return ATI_BOARD_VIDEO_KERNEL[DONE_COUNT_POINTER_OFFSET / 4] == DSP_MMREG_BASE + W218X_RTDMA_VP_WR_DONE_COUNT;
}

static void clear_memory(void) {
	static const uint32_t ZEROS[CLEAR_WORDS];
	for (uint32_t address = ATI_SDRAM_BASE; address < MEMORY_END; address += sizeof(ZEROS)) {
		ati_write_words(address, ZEROS, CLEAR_WORDS);
		test_watchdog_serve();
	}
}

void video_kernel_load(void) {
	video_kernel_stop();
	clear_memory();
	for (uint32_t i = 0; i < IMAGE_BYTES / 4; i++)
		ati_write32(CODE + i * 4, ATI_BOARD_VIDEO_KERNEL[i]);
	ati_write_words(CONTROL, (const uint32_t *) &INITIAL_CONTROL, sizeof(INITIAL_CONTROL) / 4);
	ati_write_words(SYSTEM, (const uint32_t *) &SYSTEM_VALUES, sizeof(SYSTEM_VALUES) / 4);
	ati_write_words(POINTERS, (const uint32_t *) &POINTER_VALUES, sizeof(POINTER_VALUES) / 4);
	const struct dsp_core *core = &DSP_CORES[0];
	for (enum dsp_window window = DSP_WINDOW_CW1; window <= DSP_WINDOW_NCW2; window++) {
		dsp_window_set(core, window, window == DSP_WINDOW_CW1 ? CODE : 0);
		dsp_window_size_set(core, window, WINDOW_BYTES);
	}
	ati_mm_write(W218X_DSP1_MAILBOX(0), POINTERS);
	ati_mm_write(W218X_DSP1_CTRL_DOORBELL, 0);
	ati_mm_write(W218X_DSP1_CTRL_INT_STATUS, W218X_DSP1_CTRL_INT_STATUS_DOORBELL);
	ati_mm_write(W218X_DSP1_CTRL_INT_ENABLE, W218X_DSP1_CTRL_INT_ENABLE_DOORBELL);
}

static bool wait_control(uint32_t offset, uint32_t expected) {
	stopwatch_t started = stopwatch_get();
	while (ati_read(CONTROL + offset) != expected) {
		if (stopwatch_elapsed_us(started) > REPLY_TIMEOUT_US)
			return false;
		test_watchdog_serve();
	}
	return true;
}

bool video_kernel_start(void) {
	ati_mm_write(W218X_DSP1_CTRL_RUN, W218X_DSP1_CTRL_RUN_RUN);
	ati_mm_update(W218X_RBBM_SOFT_RESET, W218X_RBBM_SOFT_RESET_DSP1, 0);
	return wait_control(offsetof(struct video_control, status), STATUS_INITIALIZED);
}

void video_kernel_stop(void) {
	ati_mm_update(W218X_RBBM_SOFT_RESET, 0, W218X_RBBM_SOFT_RESET_DSP1);
	ati_mm_write(W218X_DSP1_CTRL_RUN, 0);
}

void video_kernel_request(enum video_kernel_state state) {
	ati_write32(CONTROL + offsetof(struct video_control, request), state);
}

bool video_kernel_wait_state(enum video_kernel_state state) {
	return wait_control(offsetof(struct video_control, state), state);
}

uint32_t video_kernel_get_entry_index(void) {
	return ati_read(CONTROL + offsetof(struct video_control, entry_write));
}

struct video_kernel_entry video_kernel_get_entry(uint32_t index) {
	struct video_kernel_entry entry;
	uint32_t address = CONTROL + offsetof(struct video_control, entries) + index * sizeof(entry);
	ati_read_words(address, (uint32_t *) &entry, sizeof(entry) / 4);
	return entry;
}

void video_kernel_release_entry(const struct video_kernel_entry *entry) {
	uint32_t index = ati_read(CONTROL + offsetof(struct video_control, entry_read));
	ati_write32(CONTROL + offsetof(struct video_control, stream_read), entry->position + entry->bytes);
	ati_write32(CONTROL + offsetof(struct video_control, entry_read), (index + 1) % VIDEO_KERNEL_ENTRY_COUNT);
}

static void interrupt_acknowledge(void) {
	ati_mm_write(W218X_GEN_INT_CNTL, 0);
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_DSP1_INT_STAT);
	ati_mm_write(W218X_DSP1_CTRL_DOORBELL, 0);
	ati_mm_write(W218X_DSP1_CTRL_INT_STATUS, W218X_DSP1_CTRL_INT_STATUS_DOORBELL);
	ati_mm_write(W218X_GEN_INT_CNTL, W218X_GEN_INT_CNTL_DSP1_INT_EN);
}

void video_kernel_interrupts_enable(void) {
	GPIO_PIN(GPIO_MM_INT0) = GPIO_IS_ALT1 | GPIO_PS_ALT;
	CAPCOM_CLC(CAPCOM1) = 1 << MOD_CLC_RMC_SHIFT;
	CAPCOM_PISEL(CAPCOM1) = 0;
	CAPCOM_CCM0(CAPCOM1) = CAPCOM_CCM0_MOD3_RISING_EDGE;
	ati_mm_update(W218X_DSP_INT_MASK, W218X_DSP_INT_MASK_DSP1_INT_MASK, 0);
	ati_mm_update(W218X_CIF_WRITE_DBG, 0, W218X_CIF_WRITE_DBG_INT0_ALWAYS_DRIVEN);
	ati_mm_update(W218X_CIF_CNTL, 0, W218X_CIF_CNTL_INTERRUPT_ACTIVE_HIGH | W218X_CIF_CNTL_INTB_OE);
	interrupt_acknowledge();
	CAPCOM_CC3_SRC(CAPCOM1) = MOD_SRC_CLRR;
}

bool video_kernel_interrupt_take(void) {
	if ((CAPCOM_CC3_SRC(CAPCOM1) & MOD_SRC_SRR) == 0)
		return false;
	CAPCOM_CC3_SRC(CAPCOM1) = MOD_SRC_CLRR;
	interrupt_acknowledge();
	return true;
}

void video_kernel_interrupts_disable(void) {
	ati_mm_write(W218X_GEN_INT_CNTL, 0);
	CAPCOM_CCM0(CAPCOM1) = 0;
	CAPCOM_CC3_SRC(CAPCOM1) = MOD_SRC_CLRR;
}
