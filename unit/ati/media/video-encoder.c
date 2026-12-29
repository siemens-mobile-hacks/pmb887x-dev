#include <pmb887x.h>

#include "ati/common/ati-board.h"
#include "ati/image-path/image-path.h"
#include "ati/media/video-kernel.h"
#include "test.h"

#define PLL2_START_US 2000U
#define ENCODE_TIMEOUT_US 400000U
#define NOTIFY_OUTPUT (ATI_SRAM_BASE + 0x8000U)
#define IMAGE_COUNT 8U
#define ENTRY_COUNT 15U
#define STREAM_WORDS_MAX 8192U
#define TIME_TOLERANCE_PERCENT 10U
#define TIMER_START 1000U
#define IMAGE_DURATION (VIDEO_KERNEL_DURATION_PER_SECOND / VIDEO_KERNEL_IMAGES_PER_SECOND)
#define NOISE_BITS 3U
#define RING_IMAGE_COUNT 10U
#define RING_PERIOD_US 300000U
/* Without INT0_ALWAYS_DRIVEN the released MM_INT0 stays high for longer than this (ati-irq). */
#define SLOW_FALL_US 20000U

struct expected_entry {
	uint32_t flags;
	uint32_t duration;
	uint32_t bytes;
};

/* The time of every image after the one before it. */
static const uint32_t IMAGE_TICKS[IMAGE_COUNT] = { 0, 1000, 1000, 2333, 1000, 1000, 2333, 1000 };
static const struct expected_entry EXPECTED_ENTRIES[ENTRY_COUNT] = {
	{ VIDEO_KERNEL_ENTRY_KEY_IMAGE, 0, 2808 },
	{ 0, IMAGE_DURATION, 1656 },
	{ 0, IMAGE_DURATION, VIDEO_KERNEL_EMPTY_IMAGE_BYTES },
	{ 0, IMAGE_DURATION, 1004 },
	{ 0, IMAGE_DURATION, VIDEO_KERNEL_EMPTY_IMAGE_BYTES },
	{ 0, IMAGE_DURATION, VIDEO_KERNEL_EMPTY_IMAGE_BYTES },
	{ 0, IMAGE_DURATION, 1788 },
	{ 0, IMAGE_DURATION, VIDEO_KERNEL_EMPTY_IMAGE_BYTES },
	{ 0, IMAGE_DURATION, 2760 },
	{ 0, IMAGE_DURATION, 2700 },
	{ 0, IMAGE_DURATION, VIDEO_KERNEL_EMPTY_IMAGE_BYTES },
	{ 0, IMAGE_DURATION, VIDEO_KERNEL_EMPTY_IMAGE_BYTES },
	{ 0, IMAGE_DURATION, VIDEO_KERNEL_EMPTY_IMAGE_BYTES },
	{ 0, IMAGE_DURATION, 1904 },
	{ 0, IMAGE_DURATION, 2548 },
};
static const uint32_t EXPECTED_ENCODE_US[IMAGE_COUNT] = {
	96700, 107800, 86500, 91500, 113000, 114700, 101500, 109500,
};
static const uint32_t EXPECTED_STREAM_HASH = 0xDA0AD822;

static uint32_t stream_words[STREAM_WORDS_MAX];
static uint32_t noise_state;

static uint32_t noise_get(void) {
	noise_state ^= noise_state << 13;
	noise_state ^= noise_state >> 17;
	noise_state ^= noise_state << 5;
	return noise_state >> (32 - NOISE_BITS);
}

/* A noisy slope that moves two pixels to the left with every image. */
static void write_picture(uint32_t buffer, uint32_t image) {
	uint32_t row[VIDEO_KERNEL_WIDTH / 4];
	uint8_t *pixels = (uint8_t *) row;
	for (uint32_t y = 0; y < VIDEO_KERNEL_LINES * 3 / 2; y++) {
		bool is_luma = y < VIDEO_KERNEL_LINES;
		for (uint32_t x = 0; x < VIDEO_KERNEL_WIDTH; x++)
			pixels[x] = is_luma ? 40 + ((x + image * 2) & 63) * 2 + y / 4 + noise_get() : 112 + ((x >> 1) & 1) * 32;
		ati_write_words(VIDEO_KERNEL_BUFFER(buffer) + y * VIDEO_KERNEL_PITCH, row, ARRAY_SIZE(row));
	}
	test_watchdog_serve();
}

static bool boot_encoder(void) {
	video_kernel_load();
	ati_image_path_reset();
	while (ati_mm_read(W218X_RTDMA_VP_WR_DONE_COUNT) != 0)
		ati_mm_read(W218X_RTDMA_VP_WR_DONE_FIFO);
	return video_kernel_start();
}

static bool finish_image(uint32_t image) {
	return ati_image_finish_buffer(image % VIDEO_KERNEL_BUFFER_COUNT, NOTIFY_OUTPUT);
}

static void test_states(void) {
	test_category("States");
	if (!test_check("the encoder starts", boot_encoder()))
		return;
	test_check("an image ends", finish_image(0));
	test_check("the encoder reports ready with the image", video_kernel_wait_state(VIDEO_KERNEL_READY));
	test_eq_u32("and rings", VIDEO_KERNEL_DOORBELL_READY, ati_mm_read(W218X_DSP1_CTRL_DOORBELL));
	video_kernel_request(VIDEO_KERNEL_STOPPED);
	test_check("an image ends", finish_image(1));
	test_check("the encoder stops with the image", video_kernel_wait_state(VIDEO_KERNEL_STOPPED));
	test_eq_u32("neither image gives an entry", 0, video_kernel_get_entry_index());
}

/* Waits for the entry of the image. The encoder writes the empty images before it. */
static bool wait_image(uint32_t *entry_index, uint32_t *elapsed_us) {
	stopwatch_t started = stopwatch_get();
	while (stopwatch_elapsed_us(started) < ENCODE_TIMEOUT_US) {
		test_watchdog_serve();
		if (*entry_index == video_kernel_get_entry_index())
			continue;
		*elapsed_us = stopwatch_elapsed_us(started);
		if (video_kernel_get_entry((*entry_index)++).bytes != VIDEO_KERNEL_EMPTY_IMAGE_BYTES)
			return true;
	}
	return false;
}

static void check_stream(uint32_t entry_count) {
	uint32_t position = 0;
	for (uint32_t i = 0; i < MIN(entry_count, ENTRY_COUNT); i++) {
		struct video_kernel_entry entry = video_kernel_get_entry(i);
		printf("# entry %lu: flags %lu, duration %lu, %lu bytes\n", i, entry.flags, entry.duration, entry.bytes);
		test_eq_u32("flags", EXPECTED_ENTRIES[i].flags, entry.flags);
		test_eq_u32("duration", EXPECTED_ENTRIES[i].duration, entry.duration);
		test_eq_u32("bytes", EXPECTED_ENTRIES[i].bytes, entry.bytes);
		test_eq_u32("the entry starts at the next word after the last one", position, entry.position);
		position = (entry.position + entry.bytes + 3) & ~3U;
	}
	uint32_t words = MIN(position / 4, STREAM_WORDS_MAX);
	ati_read_words(VIDEO_KERNEL_STREAM, stream_words, words);
	test_eq_u32("hash of the stream", EXPECTED_STREAM_HASH, ati_image_get_hash(stream_words, words));
}

/* The encoder reads the time of an image from TIMER_COUNT, so a stopped timer makes its stream repeatable. */
static void test_stream(void) {
	test_category("Stream of eight images");
	ati_mm_write(W218X_TIMER_CNTL, 0);
	uint32_t ticks = TIMER_START;
	ati_mm_write(W218X_TIMER_COUNT, ticks);
	if (!test_check("the encoder starts", boot_encoder()))
		return;
	video_kernel_request(VIDEO_KERNEL_RUNNING);
	noise_state = 1;
	uint32_t entry_index = 0;
	for (uint32_t i = 0; i < IMAGE_COUNT; i++) {
		uint32_t elapsed_us = 0;
		ticks += IMAGE_TICKS[i];
		ati_mm_write(W218X_TIMER_COUNT, ticks);
		write_picture(i % VIDEO_KERNEL_BUFFER_COUNT, i);
		test_check_invariant("the image is handed over", finish_image(i));
		if (!test_check("the image is encoded", wait_image(&entry_index, &elapsed_us)))
			return;
		uint32_t tolerance_us = EXPECTED_ENCODE_US[i] * TIME_TOLERANCE_PERCENT / 100;
		printf("# image %lu: %lu us, expected %lu\n", i, elapsed_us, EXPECTED_ENCODE_US[i]);
		test_check("in the time of the chip", test_u32_in_interval(elapsed_us, EXPECTED_ENCODE_US[i] - tolerance_us,
			EXPECTED_ENCODE_US[i] + tolerance_us));
	}
	test_eq_u32("entries", ENTRY_COUNT, entry_index);
	check_stream(entry_index);
	video_kernel_request(VIDEO_KERNEL_STOPPED);
	test_check("the running encoder stops without an image", video_kernel_wait_state(VIDEO_KERNEL_STOPPED));
}

/* Several image periods pass between two images, so the empty images ring one right after the other. */
static void test_rings(void) {
	test_category("Rings on MM_INT0");
	ati_mm_write(W218X_TIMER_PERIOD, ATI_BOARD_REFERENCE_KHZ * 1000 / VIDEO_KERNEL_TICKS_PER_SECOND - 1);
	ati_mm_write(W218X_TIMER_CNTL, W218X_TIMER_CNTL_TIMER_EN);
	if (!test_check("the encoder starts", boot_encoder()))
		return;
	for (uint32_t i = 0; i < VIDEO_KERNEL_BUFFER_COUNT; i++)
		write_picture(i, i);
	video_kernel_interrupts_enable();
	video_kernel_request(VIDEO_KERNEL_RUNNING);
	uint32_t entries_seen = 0;
	uint32_t rings = 0;
	uint32_t shortest_us = UINT32_MAX;
	stopwatch_t ring_time = stopwatch_get();
	for (uint32_t i = 0; i < RING_IMAGE_COUNT; i++) {
		stopwatch_t started = stopwatch_get();
		finish_image(i);
		while (stopwatch_elapsed_us(started) < RING_PERIOD_US) {
			test_watchdog_serve();
			if (!video_kernel_interrupt_take())
				continue;
			if (rings++ != 0)
				shortest_us = MIN(shortest_us, stopwatch_elapsed_us(ring_time));
			ring_time = stopwatch_get();
			entries_seen = video_kernel_get_entry_index();
		}
	}
	printf("# %lu rings, the closest two %lu us apart\n", rings, shortest_us);
	test_check("two rings are closer than the slow fall of a released pin", shortest_us < SLOW_FALL_US);
	uint32_t images = 0;
	for (uint32_t i = 0; i < entries_seen; i++)
		images += video_kernel_get_entry(i).bytes != VIDEO_KERNEL_EMPTY_IMAGE_BYTES;
	test_eq_u32("every image has an entry", RING_IMAGE_COUNT, images);
	test_eq_u32("the rings announce every entry", video_kernel_get_entry_index(), entries_seen);
	video_kernel_interrupts_disable();
}

int main(void) {
	test_start("ATI video encoder");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	if (!video_kernel_is_present()) {
		test_skip("ATI video encoder", "the board firmware has no video encoder at the known address");
		return test_finish();
	}
	ati_pll2_start();
	stopwatch_usleep_wd(PLL2_START_US);
	ati_mm_update(W218X_SCLK_CNTL, W218X_SCLK_CNTL_SCLK_SRC_SEL | W218X_SCLK_CNTL_SCLK_POST_DIV_FAST,
		W218X_SCLK_CNTL_SCLK_SRC_SEL_PLL2 | (1 << W218X_SCLK_CNTL_SCLK_POST_DIV_FAST_SHIFT));
	ati_sdram_start();
	test_states();
	test_stream();
	test_rings();
	video_kernel_stop();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
