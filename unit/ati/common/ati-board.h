#pragma once

#include <pmb887x.h>

#include "ati/common/ati.h"

struct lcd_controller;

#ifdef BOARD_GPU_TYPE_W218X
#define ATI_BOARD_REFERENCE_KHZ 10280U
#define ATI_BOARD_PANEL_WIDTH 132U
#define ATI_BOARD_PANEL_HEIGHT 176U
#define ATI_BOARD_PANEL_H_TOTAL 142U
#define ATI_BOARD_PANEL_V_TOTAL 202U
/* Measured: the 8-bit panel bus takes about 1.44 us per pixel, a faster pixel clock loses pixels of a frame. */
#define ATI_BOARD_PANEL_PCLK_DIVIDER 16U
#endif

#if defined(BOARD_SIEMENS_C81)
/* Images in the C81 sw51 firmware: CP microcode, media DSP 0 kernel, modules and libraries, media DSP 1 JPEG codec. */
#define ATI_BOARD_CP_MICROCODE ((const volatile uint32_t *) 0xA044FC44U)
#define ATI_BOARD_AUDIO_KERNEL ((const volatile uint32_t *) 0xA045475CU)
#define ATI_BOARD_AAC_MODULE ((const volatile uint32_t *) 0xA04A22D0U)
#define ATI_BOARD_AAC_LIBRARY ((const volatile uint32_t *) 0xA0486C10U)
#define ATI_BOARD_MP3_MODULE ((const volatile uint32_t *) 0xA04A1DD0U)
#define ATI_BOARD_MP3_LIBRARY ((const volatile uint32_t *) 0xA047D510U)
#define ATI_BOARD_HOST_RENDER_MODULE ((const volatile uint32_t *) 0xA04A3050U)
#define ATI_BOARD_MEDIA_CODEC ((const volatile uint32_t *) 0xA04A38F0U)
#endif

enum ati_board_panel {
	ATI_BOARD_PANEL_TYPE_0,
	ATI_BOARD_PANEL_TYPE_1,
	ATI_BOARD_PANEL_TYPE_2,
	ATI_BOARD_PANEL_INVALID,
};

extern const uint32_t ati_board_data_window;
extern const uint32_t ati_board_index_window;
extern const uint32_t ati_board_lcd_bypass_route;
extern const enum ati_lcd_pad ati_board_panel_select_pad;

void ati_board_power_up(void);
void ati_board_host_pins_select(void);
enum ati_board_panel ati_board_panel_detect(void);
void ati_board_tft_cli_configure(void);
void ati_board_camera_power_set(bool enabled);
void ati_board_lcd_bypass_set(bool enabled);
const struct lcd_controller *ati_board_lcd_controller(enum ati_board_panel panel);
