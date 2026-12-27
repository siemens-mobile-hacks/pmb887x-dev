#pragma once

#include <pmb887x.h>

#include "ati/common/ati-board.h"

#define ATI_STREAM_PIXELS (ATI_BOARD_PANEL_WIDTH * ATI_BOARD_PANEL_HEIGHT)
#define ATI_STREAM_FRAME_US \
	(ATI_BOARD_PANEL_H_TOTAL * ATI_BOARD_PANEL_V_TOTAL * ATI_BOARD_PANEL_PCLK_DIVIDER * 1000U / ATI_BOARD_REFERENCE_KHZ)

enum ati_cli_phase {
	ATI_CLI_PHASE_COMMAND,
	ATI_CLI_PHASE_DATA,
};

void ati_cli_cpu_mode_enter(uint32_t port_flags);
void ati_cli_hold_pads(uint32_t pads);
void ati_cli_cpu_mode_leave(void);
bool ati_cli_transfer(uint32_t command_size, uint32_t data_size);
bool ati_cli_send(enum ati_cli_phase phase, const uint8_t *bytes, uint32_t size);
void ati_stream_enable_display(void);
void ati_stream_disable_display(void);
void ati_stream_port_enable(void);
void ati_stream_port_disable(void);
bool ati_stream_enter(uint16_t (*get_pixel)(uint32_t index));
void ati_stream_set_clock_mode(uint32_t mode);
void ati_stream_leave(void);
void ati_stream_request_frame(void);
void ati_stream_send_frame(void);
