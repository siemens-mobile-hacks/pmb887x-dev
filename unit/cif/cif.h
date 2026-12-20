#pragma once

#include <stdbool.h>
#include <stdint.h>

#define CIF_FRAME_WIDTH		320
#define CIF_FRAME_HEIGHT	240
#define CIF_FRAME_SIZE		(CIF_FRAME_WIDTH * CIF_FRAME_HEIGHT * 3 / 2)
#define CIF_FRAME_GUARD		64
#define CIF_ICR_ALL			(CIF_ICR_MBL | CIF_ICR_FRAME | CIF_ICR_ERR)
#define CIF_ERRIRQSC_ALL	(CIF_ERRIRQSC_INPUT_END | CIF_ERRIRQSC_OVERRUN | CIF_ERRIRQSC_UNK2)

struct cif_window {
	uint32_t x;
	uint32_t y;
	uint32_t width;
	uint32_t height;
};

struct cif_output {
	uint32_t width;
	uint32_t height;
	uint32_t ctrl;
};

struct cif_frame_events {
	uint32_t ris;
	uint32_t mbl_count;
};

void cif_clock_enable(void);
void cif_enable(void);
void cif_configure_output(const struct cif_window *window, const struct cif_output *output);
void cif_set_buffers(uint32_t y, uint32_t cb, uint32_t cr, uint32_t size);
void cif_set_frame_buffer(uint8_t *buffer);
void cif_start(uint32_t mode);
bool cif_wait_raw_status(uint32_t status, uint32_t timeout_us);
bool cif_run_frame(uint32_t mode, struct cif_frame_events *events);
bool cif_wait_frame_end(struct cif_frame_events *events);
bool cif_stop(void);
bool cif_capture_single(uint8_t *buffer, uint32_t *status);
bool cif_measure_frame_interval(uint8_t *buffer, uint32_t frames, uint32_t *shortest_us, uint32_t *longest_us);

uint32_t cif_frame_count_written(const uint8_t *buffer);
bool cif_frame_guard_is_intact(const uint8_t *buffer);
void cif_frame_upload(const char *name, const uint8_t *buffer);
