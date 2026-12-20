#include <pmb887x.h>
#include <string.h>

#include "cgu/clock.h"
#include "cif.h"
#include "test.h"

#define CIF_SCALE_FRACTION_BITS		22
#define CIF_FRAME_TIMEOUT_US		2000000
#define CIF_FRAME_FILL				0x5A
#define CIF_IMAGE_LINE_BYTES		64
#define MBL420_BLOCK_PIXELS			16

static uint8_t i420_image[CIF_FRAME_SIZE];

/* cif_enable (a0601974) requests "SG2-CAMIF-AHBPER" level 5, which selects fPLL / 2 (handler a0548754). */
void cif_clock_enable(void) {
	cgu_pll_enable();
	uint32_t mask = CGU_CON3_AHB_PER_CLKSEL | CGU_CON3_AHB_PER_CLKDIV;
	CGU_CON3 = (CGU_CON3 & ~mask) | CGU_CON3_AHB_PER_CLKSEL_PLL_DIV_2 | CGU_CON3_AHB_PER_CLKDIV_DIV1;
}

void cif_enable(void) {
	for (uint32_t gpio = GPIO_CIF_D0; gpio <= GPIO_CIF_D7; gpio++)
		GPIO_PIN(gpio) = GPIO_IS_ALT0 | GPIO_OS_ALT0;
	GPIO_PIN(GPIO_CIF_PCLK) = GPIO_IS_ALT0;
	GPIO_PIN(GPIO_CIF_HSYNC) = GPIO_IS_ALT0;
	GPIO_PIN(GPIO_CIF_VSYNC) = GPIO_IS_ALT0;

	CIF_CLC = 1 << MOD_CLC_RMC_SHIFT;
	/* The firmware value 0x511; UNK4 has no effect seen on the E71. */
	CIF_INPUT_CONFIG = (
		CIF_INPUT_CONFIG_EN |
		CIF_INPUT_CONFIG_HREF_POL_HIGH |
		CIF_INPUT_CONFIG_VSYNC_POL_LOW |
		CIF_INPUT_CONFIG_UNK4 |
		CIF_INPUT_CONFIG_ORDER_YCBYCR |
		CIF_INPUT_CONFIG_MODE_YUV |
		CIF_INPUT_CONFIG_SYNC_PCLK
	);
	CIF_ICR = CIF_ICR_ALL;
	/* INPUT_END is set at the end of every captured frame, so the firmware leaves it disabled. */
	CIF_ERRIRQSM = 0;
	CIF_ERRIRQSC = CIF_ERRIRQSC_ALL;
	CIF_ERRIRQSM = CIF_ERRIRQSM_OVERRUN | CIF_ERRIRQSM_UNK2;
	CIF_IMSC = CIF_IMSC_MBL | CIF_IMSC_FRAME | CIF_IMSC_ERR;
}

void cif_configure_output(const struct cif_window *window, const struct cif_output *output) {
	CIF_WIN_X = window->x;
	CIF_WIN_Y = window->y;
	CIF_WIN_W = window->width;
	CIF_WIN_H = window->height;
	CIF_HSCALE = (output->width << CIF_SCALE_FRACTION_BITS) / window->width;
	CIF_VSCALE = (output->height << CIF_SCALE_FRACTION_BITS) / window->height;
	CIF_OUT_WIDTH0 = output->width;
	CIF_OUT_WIDTH1 = output->width;
	CIF_CTRL = CIF_CTRL_WIN_EN | CIF_CTRL_SCALE_EN | output->ctrl;
}

void cif_set_buffers(uint32_t y, uint32_t cb, uint32_t cr, uint32_t size) {
	CIF_BUF_Y = y;
	CIF_BUF_CB = cb;
	CIF_BUF_CR = cr;
	CIF_BUF_SIZE = size;
}

void cif_set_frame_buffer(uint8_t *buffer) {
	uint32_t address = (uint32_t) buffer;
	uint32_t luma_size = CIF_FRAME_WIDTH * CIF_FRAME_HEIGHT;
	cif_set_buffers(address, address + luma_size, address + luma_size + luma_size / 4, CIF_FRAME_SIZE);
}

static void cif_set_mode(uint32_t mode) {
	CIF_CTRL = (CIF_CTRL & ~CIF_CTRL_MODE) | mode;
}

void cif_start(uint32_t mode) {
	CIF_ICR = CIF_ICR_ALL;
	cif_set_mode(mode);
}

bool cif_wait_raw_status(uint32_t status, uint32_t timeout_us) {
	stopwatch_t start = stopwatch_get();
	while ((CIF_RIS & status) == 0) {
		if (stopwatch_elapsed_us(start) >= timeout_us)
			return false;
		test_watchdog_serve();
	}
	return true;
}

bool cif_wait_frame_end(struct cif_frame_events *events) {
	stopwatch_t start = stopwatch_get();
	while ((events->ris & CIF_RIS_FRAME) == 0) {
		if (stopwatch_elapsed_us(start) >= CIF_FRAME_TIMEOUT_US)
			return false;
		test_watchdog_serve();
		uint32_t pending = CIF_RIS;
		CIF_ICR = pending;
		events->ris |= pending;
		events->mbl_count += (pending & CIF_RIS_MBL) != 0;
	}
	return true;
}

bool cif_run_frame(uint32_t mode, struct cif_frame_events *events) {
	*events = (struct cif_frame_events) { 0, 0 };
	cif_start(mode);
	return cif_wait_frame_end(events);
}

bool cif_stop(void) {
	cif_set_mode(CIF_CTRL_MODE_STOP);
	stopwatch_t start = stopwatch_get();
	while (CIF_STAT & CIF_STAT_BUSY) {
		if (stopwatch_elapsed_us(start) >= CIF_FRAME_TIMEOUT_US)
			return false;
		test_watchdog_serve();
	}
	return true;
}

static void cif_frame_fill(uint8_t *buffer) {
	memset(buffer, CIF_FRAME_FILL, CIF_FRAME_SIZE + CIF_FRAME_GUARD);
}

bool cif_capture_single(uint8_t *buffer, uint32_t *status) {
	cif_frame_fill(buffer);
	cif_set_frame_buffer(buffer);
	struct cif_frame_events events;
	bool is_captured = cif_run_frame(CIF_CTRL_MODE_SINGLE, &events);
	*status = events.ris;
	return is_captured;
}

bool cif_measure_frame_interval(uint8_t *buffer, uint32_t frames, uint32_t *shortest_us, uint32_t *longest_us) {
	cif_set_frame_buffer(buffer);
	struct cif_frame_events events;
	bool is_running = cif_run_frame(CIF_CTRL_MODE_CONTINUOUS, &events);
	stopwatch_t previous = stopwatch_get();
	*shortest_us = UINT32_MAX;
	*longest_us = 0;
	for (uint32_t i = 0; is_running && i < frames; i++) {
		events = (struct cif_frame_events) { 0, 0 };
		is_running = cif_wait_frame_end(&events);
		stopwatch_t now = stopwatch_get();
		uint32_t interval_us = (now - previous) / NS_PER_US;
		previous = now;
		*shortest_us = MIN(*shortest_us, interval_us);
		*longest_us = MAX(*longest_us, interval_us);
	}
	return cif_stop() && is_running;
}

uint32_t cif_frame_count_written(const uint8_t *buffer) {
	uint32_t written = 0;
	for (uint32_t i = 0; i < CIF_FRAME_SIZE; i++)
		written += buffer[i] != CIF_FRAME_FILL;
	return written;
}

bool cif_frame_guard_is_intact(const uint8_t *buffer) {
	for (uint32_t i = CIF_FRAME_SIZE; i < CIF_FRAME_SIZE + CIF_FRAME_GUARD; i++) {
		if (buffer[i] != CIF_FRAME_FILL)
			return false;
	}
	return true;
}

/*
 * MBL420: every pair of lines holds the even luma line, then per 16 pixels
 * 16 bytes of odd-line luma, 8 bytes of Cb and 8 bytes of Cr.
 */
static void mbl420_to_i420(const uint8_t *frame, uint8_t *planar) {
	uint32_t chroma_width = CIF_FRAME_WIDTH / 2;
	uint32_t chroma_block = MBL420_BLOCK_PIXELS / 2;
	uint8_t *cb = &planar[CIF_FRAME_WIDTH * CIF_FRAME_HEIGHT];
	uint8_t *cr = &cb[chroma_width * CIF_FRAME_HEIGHT / 2];
	for (uint32_t pair = 0; pair < CIF_FRAME_HEIGHT / 2; pair++) {
		const uint8_t *source = &frame[pair * CIF_FRAME_WIDTH * 3];
		uint8_t *even = &planar[pair * 2 * CIF_FRAME_WIDTH];
		memcpy(even, source, CIF_FRAME_WIDTH);
		for (uint32_t block = 0; block < CIF_FRAME_WIDTH / MBL420_BLOCK_PIXELS; block++) {
			const uint8_t *odd_luma = &source[CIF_FRAME_WIDTH + block * MBL420_BLOCK_PIXELS * 2];
			const uint8_t *block_cb = &odd_luma[MBL420_BLOCK_PIXELS];
			const uint8_t *block_cr = &block_cb[chroma_block];
			uint32_t chroma_offset = pair * chroma_width + block * chroma_block;
			memcpy(&even[CIF_FRAME_WIDTH + block * MBL420_BLOCK_PIXELS], odd_luma, MBL420_BLOCK_PIXELS);
			memcpy(&cb[chroma_offset], block_cb, chroma_block);
			memcpy(&cr[chroma_offset], block_cr, chroma_block);
		}
	}
}

void cif_frame_upload(const char *name, const uint8_t *buffer) {
	mbl420_to_i420(buffer, i420_image);
	printf("# HOST-CMD: BEGIN\n# HOST-CMD: IMAGE_I420 %s %u %u\n# HOST-CMD: END\n", name, CIF_FRAME_WIDTH,
		CIF_FRAME_HEIGHT);
	for (uint32_t offset = 0; offset < sizeof(i420_image); offset += CIF_IMAGE_LINE_BYTES) {
		test_watchdog_reset();
		printf("# IMAGE-DATA: ");
		for (uint32_t i = offset; i < offset + CIF_IMAGE_LINE_BYTES; i++)
			printf("%02X", i420_image[i]);
		printf("\n");
	}
}
