#pragma once

#include <pmb887x.h>

#include "ati/common/ati.h"

struct lcd_controller;

#ifdef BOARD_GPU_TYPE_W218X
#define ATI_BOARD_CRYSTAL_HZ 32768U
#define ATI_BOARD_PLL32_RESET_MULTIPLIER 317U
#define ATI_BOARD_REFERENCE_KHZ (ATI_BOARD_PLL32_RESET_MULTIPLIER * ATI_BOARD_CRYSTAL_HZ / 1000U)
#define ATI_BOARD_PANEL_WIDTH 132U
#define ATI_BOARD_PANEL_HEIGHT 176U
#define ATI_BOARD_PANEL_H_TOTAL 142U
#define ATI_BOARD_PANEL_V_TOTAL 202U
/* Measured: the 8-bit panel bus takes about 1.44 us per pixel, a faster pixel clock loses pixels of a frame. */
#define ATI_BOARD_PANEL_PCLK_DIVIDER 16U
#endif

#if defined(BOARD_SIEMENS_C81)
/* Images in the C81 sw51 firmware: CP microcode, media DSP 0 kernel, modules and libraries, media DSP 1 JPEG codec
 * and video encoder. */
#define ATI_BOARD_CP_MICROCODE ((const volatile uint32_t *) 0xA044FC44U)
#define ATI_BOARD_AUDIO_KERNEL ((const volatile uint32_t *) 0xA045475CU)
#define ATI_BOARD_AAC_MODULE ((const volatile uint32_t *) 0xA04A22D0U)
#define ATI_BOARD_AAC_LIBRARY ((const volatile uint32_t *) 0xA0486C10U)
#define ATI_BOARD_MP3_MODULE ((const volatile uint32_t *) 0xA04A1DD0U)
#define ATI_BOARD_MP3_LIBRARY ((const volatile uint32_t *) 0xA047D510U)
#define ATI_BOARD_HOST_RENDER_MODULE ((const volatile uint32_t *) 0xA04A3050U)
#define ATI_BOARD_MEDIA_CODEC ((const volatile uint32_t *) 0xA04A38F0U)
#define ATI_BOARD_VIDEO_KERNEL ((const volatile uint32_t *) 0xA04CC1ACU)
/* Unconnected pins of GPIO0-15, GPIO16-31 and GPIOC, and the CPU pin that GPIO18 reaches. */
#define ATI_BOARD_FREE_PINS_A 0x00F7U
#define ATI_BOARD_FREE_PINS_B 0x0008U
#define ATI_BOARD_FREE_PINS_C 0x0001U
/* GPIO20-35 and GPIO36-37 are not on the schematic. */
#define ATI_BOARD_FREE_PINS_D 0xFFFFU
#define ATI_BOARD_FREE_PINS_E 0x0003U
#define ATI_BOARD_GPIO18_CPU_PIN GPIO_DIF_VD
/* The board pulls these LCD pads itself, so the pulls of the ATI cannot be seen on them. */
#define ATI_BOARD_PULLED_LOW_PADS BIT(ATI_LCD_PAD_GOE)
#define ATI_BOARD_PULLED_HIGH_PADS BIT(ATI_LCD_PAD_LCDD8)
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
