#pragma once

#include "ati/common/ati.h"

#define VIDEO_KERNEL_WIDTH 176U
#define VIDEO_KERNEL_LINES 144U
#define VIDEO_KERNEL_PITCH 192U
#define VIDEO_KERNEL_LUMA_BYTES (VIDEO_KERNEL_PITCH * VIDEO_KERNEL_LINES)
#define VIDEO_KERNEL_BUFFER_COUNT 2U
#define VIDEO_KERNEL_BUFFER(index) (ATI_SDRAM_BASE + 0x80000U + (index) * 0x10000U)
#define VIDEO_KERNEL_STREAM (ATI_SDRAM_BASE + 0x40000U)
#define VIDEO_KERNEL_ENTRY_COUNT 64U
#define VIDEO_KERNEL_TICKS_PER_SECOND 10000U
#define VIDEO_KERNEL_IMAGES_PER_SECOND 15U
/* The unit of the entry durations. */
#define VIDEO_KERNEL_DURATION_PER_SECOND 30000U
/* An image without changes, which the encoder adds when the last one is older than one image period. */
#define VIDEO_KERNEL_EMPTY_IMAGE_BYTES 20U
#define VIDEO_KERNEL_ENTRY_KEY_IMAGE 1U

/* Bits of the request word; the state word reports the same bits. */
enum video_kernel_state {
	VIDEO_KERNEL_READY = 1U << 1,
	VIDEO_KERNEL_RUNNING = 1U << 2,
	VIDEO_KERNEL_STOPPED = 1U << 3,
};

enum video_kernel_doorbell {
	VIDEO_KERNEL_DOORBELL_ENTRY = 1,
	VIDEO_KERNEL_DOORBELL_READY = 2,
};

struct video_kernel_entry {
	uint32_t flags;
	uint32_t duration;
	uint32_t position;
	uint32_t bytes;
};

bool video_kernel_is_present(void);
/* Loads the encoder into the held DSP 1 and clears its memory. */
void video_kernel_load(void);
/* Returns when the encoder waits for its first image. */
bool video_kernel_start(void);
void video_kernel_stop(void);
/* The encoder reads the request with the next image. Only a running encoder stops without one. */
void video_kernel_request(enum video_kernel_state state);
bool video_kernel_wait_state(enum video_kernel_state state);
uint32_t video_kernel_get_entry_index(void);
struct video_kernel_entry video_kernel_get_entry(uint32_t index);
/* Gives the place of the oldest entry and of its stream bytes back to the encoder. */
void video_kernel_release_entry(const struct video_kernel_entry *entry);
/* Rings of DSP 1 reach CAPCOM1 CC3 as rising edges of MM_INT0, which the ATI drives all the time. */
void video_kernel_interrupts_enable(void);
/* Answers a captured ring. Returns false when no edge came since the last call. */
bool video_kernel_interrupt_take(void);
void video_kernel_interrupts_disable(void);
