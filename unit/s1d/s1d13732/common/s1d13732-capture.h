#pragma once

#include <pmb887x.h>

struct s1d13732_capture_window {
	uint16_t x;
	uint16_t y;
	uint16_t width;
	uint16_t height;
};

/* Reads the displayed frame back as YUV 4:2:2 through the RGB/YUV converter, the capture resizer and the JPEG FIFO. */
void s1d13732_capture_init(void);
void s1d13732_capture_configure(uint32_t frame_width, uint32_t frame_height, struct s1d13732_capture_window window);
void s1d13732_capture_set_output_size(uint32_t width, uint32_t height);
void s1d13732_capture_set_scaling(uint32_t horizontal, uint32_t vertical, uint16_t mode);
bool s1d13732_capture_run(uint16_t *data, uint32_t count);
