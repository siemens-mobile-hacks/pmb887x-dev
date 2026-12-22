#pragma once

#include <pmb887x.h>

/* Sends a YUV 4:2:2 frame through the JPEG line buffer, the view resizer and the YUV/RGB converter into SRAM. */
void s1d13732_yuv_configure(uint32_t width, uint32_t height, uint32_t address);
void s1d13732_yuv_set_window(uint32_t x, uint32_t y, uint32_t width, uint32_t height);
void s1d13732_yuv_set_scaling(uint32_t horizontal, uint32_t vertical, uint16_t mode);
void s1d13732_yuv_start(uint16_t yrc_mode);
bool s1d13732_yuv_send(const uint16_t *data, uint32_t count);
