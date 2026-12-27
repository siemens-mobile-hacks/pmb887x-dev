#include <pmb887x.h>
#include <lcd/PCF8882.h>

#include "ati/common/ati.h"
#include "ati/common/panel-stream.h"
#include "dif-v2/lcd-transport-ati.h"

#define PAD_RESTORE_SETTLE_US 20000U
#define DISPLAY_CLOCKS ((1U << W218X_DISP_CLK_CNTL_CLK_EN_SHIFT) | W218X_DISP_CLK_CNTL_UNK2)
#define GRAPHIC_ENABLES (W218X_GRAPHIC_CNTL_EN_CRTC | W218X_GRAPHIC_CNTL_UNK1 | W218X_GRAPHIC_CNTL_EN_GRAPHIC)

static const uint32_t PAD_REGISTERS[] = {
	W218X_LCD_PAD_OUT, W218X_LCDD_CNTL1, W218X_LCDD_CNTL2, W218X_GENLCD_CNTL1, W218X_GENLCD_CNTL2, W218X_LCD_PAD_IE,
	W218X_CLIBYP, W218X_CLI_PAD_OWNER, W218X_CLI_ACCESS_CNTL,
};

static uint32_t saved_pads[ARRAY_SIZE(PAD_REGISTERS)];

/* The firmware CPU mode of the TFT-CLI port (ati_activate_cli_bypass): CLI1 transfers use the TFT-CLI port
 * settings and the CLI core drives the LCD pads. */
void ati_cli_cpu_mode_enter(uint32_t port_flags) {
	lcd_transport_ati_release_bus();
	for (uint32_t i = 0; i < ARRAY_SIZE(PAD_REGISTERS); i++)
		saved_pads[i] = ati_mm_read(PAD_REGISTERS[i]);
	ati_board_tft_cli_configure();
	ati_cli_register_access(true);
	ati_mm_update(W218X_TFT_CLI_CNTL, W218X_TFT_CLI_CNTL_STREAM_EN | W218X_TFT_CLI_CNTL_CLOCK_MODE, 0);
	ati_cli_register_access(false);
	ati_mm_update(W218X_CLI_ACCESS_CNTL, W218X_CLI_ACCESS_CNTL_TFT_PORT_OFF, W218X_CLI_ACCESS_CNTL_CLI1_ON_TFT_PORT);
	ati_mm_write(W218X_CLI_PORT_CNTL, ati_mm_read(W218X_TFT_CLI_PORT_CNTL) | port_flags);
	ati_mm_write(W218X_CLI_SIGNAL_ADJUST, ati_mm_read(W218X_TFT_CLI_SIGNAL_ADJUST));
	ati_mm_write(W218X_CLIBYP, 0);
	ati_mm_write(W218X_CLI_PAD_OWNER, 0);
	ati_mm_write(W218X_LCD_PAD_OUT, 0);
}

/* LCD_PAD_GPIO keeps chosen pads as GPIO at their LCD_PAD_OUT level, as ati_prepare_detected_display does with GCLK:
 * the core holds GCLK (the panel XRD) low, so data bytes reach the panel only while GCLK is held high. A later
 * CLI_PORT_CNTL write sets the CLI pad mux again and drops the hold. */
void ati_cli_hold_pads(uint32_t pads) {
	ati_mm_write(W218X_GENLCD_CNTL2, ati_mm_read(W218X_GENLCD_CNTL2) | W218X_GENLCD_CNTL2_GCLK_OE);
	ati_mm_write(W218X_LCD_PAD_OUT, pads);
	ati_mm_write(W218X_LCD_PAD_GPIO, pads);
}

void ati_cli_cpu_mode_leave(void) {
	ati_mm_write(W218X_LCD_PAD_GPIO, 0);
	for (uint32_t i = 0; i < ARRAY_SIZE(PAD_REGISTERS); i++)
		ati_mm_write(PAD_REGISTERS[i], saved_pads[i]);
	stopwatch_usleep_wd(PAD_RESTORE_SETTLE_US);
}

/* The firmware SENDCOMMAND property sets CLI_DATA_OFFSET to the command start plus the command count. */
bool ati_cli_transfer(uint32_t command_size, uint32_t data_size) {
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_CLI_ACTIVE_STAT);
	ati_mm_write(W218X_CLI_COMMAND_LENGTH, command_size);
	ati_mm_write(W218X_CLI_DATA_LENGTH, data_size);
	ati_mm_write(W218X_CLI_DATA_OFFSET,
		(ATI_CLI_BUFFER + command_size) << W218X_CLI_DATA_OFFSET_DATA_OFFSET_SHIFT);
	ati_mm_write(W218X_CLI_OFFSET,
		(ATI_CLI_BUFFER << W218X_CLI_OFFSET_CLI_OFFSET_SHIFT) | W218X_CLI_OFFSET_TRIGGER_CLI);
	return ati_cli_wait_complete(stopwatch_get());
}

bool ati_cli_send(enum ati_cli_phase phase, const uint8_t *bytes, uint32_t size) {
	uint32_t word = 0;
	for (uint32_t i = 0; i < size; i++)
		word |= (uint32_t) bytes[i] << (i * 8);
	ati_write32(ATI_CLI_BUFFER, word);
	uint32_t commands = phase == ATI_CLI_PHASE_COMMAND ? size : 0;
	return ati_cli_transfer(commands, size - commands);
}

void ati_stream_enable_display(void) {
	ati_mm_write(W218X_GRAPHIC_DB_BUF_CNTL, ATI_GRAPHIC_LATCH_UPDATE);
	ati_mm_update(W218X_DISP_CLK_CNTL, 0, DISPLAY_CLOCKS);
	ati_mm_update(W218X_GRAPHIC_CNTL, 0, GRAPHIC_ENABLES);
	ati_mm_write(W218X_GRAPHIC_DB_BUF_CNTL, ATI_GRAPHIC_LATCH_UPDATE);
}

void ati_stream_disable_display(void) {
	ati_mm_write(W218X_GRAPHIC_DB_BUF_CNTL, W218X_GRAPHIC_DB_BUF_CNTL_EN_DB_BUF);
	ati_mm_update(W218X_GRAPHIC_CNTL, GRAPHIC_ENABLES, 0);
	ati_mm_update(W218X_DISP_CLK_CNTL, DISPLAY_CLOCKS, 0);
}

void ati_stream_port_enable(void) {
	ati_cli_register_access(true);
	ati_mm_update(W218X_TFT_CLI_CNTL, 0, W218X_TFT_CLI_CNTL_STREAM_EN);
	ati_cli_register_access(false);
}

void ati_stream_port_disable(void) {
	ati_cli_register_access(true);
	ati_mm_update(W218X_TFT_CLI_CNTL, W218X_TFT_CLI_CNTL_STREAM_EN, 0);
	ati_cli_register_access(false);
}

/* The firmware order (ati_set_cli_bypass_mode): RAMWR goes out through CLI1, then the display engine takes the port
 * without a return to bypass, which would strobe the panel. */
bool ati_stream_enter(uint16_t (*get_pixel)(uint32_t index)) {
	ati_cli_cpu_mode_enter(0);
	ati_stream_disable_display();
	for (uint32_t i = 0; i < ATI_STREAM_PIXELS; i += 2)
		ati_write32(ATI_SRAM_BASE + i * 2, get_pixel(i) | ((uint32_t) get_pixel(i + 1) << 16));
	ati_cli_hold_pads(BIT(ATI_LCD_PAD_GCLK) | BIT(ATI_LCD_PAD_LCDD16));
	static const uint8_t COMMANDS[] = { PCF8882_RAMWR, PCF8882_RAMWR };
	bool sent = ati_cli_send(ATI_CLI_PHASE_COMMAND, COMMANDS, sizeof(COMMANDS));

	ati_mm_update(W218X_CLI_ACCESS_CNTL, W218X_CLI_ACCESS_CNTL_CLI1_ON_TFT_PORT, 0);
	ati_stream_port_enable();
	return sent;
}

void ati_stream_set_clock_mode(uint32_t mode) {
	ati_cli_register_access(true);
	ati_mm_update(W218X_TFT_CLI_CNTL, W218X_TFT_CLI_CNTL_CLOCK_MODE, mode << W218X_TFT_CLI_CNTL_CLOCK_MODE_SHIFT);
	ati_cli_register_access(false);
}

void ati_stream_leave(void) {
	ati_stream_set_clock_mode(0);
	stopwatch_usleep_wd(ATI_STREAM_FRAME_US * 2);
	ati_stream_disable_display();
	ati_stream_port_disable();
	ati_cli_cpu_mode_leave();
}

void ati_stream_request_frame(void) {
	stopwatch_usleep_wd(ATI_STREAM_FRAME_US * 2);
	ati_mm_write(W218X_TFT_CLI_FRAME_START, W218X_TFT_CLI_FRAME_START_START);
	stopwatch_usleep_wd(ATI_STREAM_FRAME_US);
}

void ati_stream_send_frame(void) {
	ati_stream_request_frame();
	ati_stream_leave();
}
