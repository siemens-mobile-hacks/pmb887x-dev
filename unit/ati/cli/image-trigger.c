#include <pmb887x.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "ati/common/panel-stream.h"
#include "ati/image-path/image-path.h"
#include "dif-v2/lcd-transport-ati.h"
#include "lcd/lcd-transport.h"
#include "test.h"

#define RTDMA_BUFFERS 4U
#define IMAGE_OUTPUT (ATI_SRAM_BASE + 0x18000U)
#define COMMANDS (ATI_SRAM_BASE + 0x1A000U)
#define COMMAND_BYTES 2U
#define DATA_BYTES 0x800U
#define EVEN_DATA (COMMANDS + 0x400U)
#define ODD_DATA (EVEN_DATA + DATA_BYTES)
#define EVEN_BYTE 0x22U
#define ODD_BYTE 0x44U
#define COMMAND_BYTE 0x11U
#define EVERY_BYTE(value) ((value) * 0x01010101U)
#define NO_TRANSFER_US 2000U
#define PORT_8_LINES ((2U << W218X_CLI_PORT_CNTL_LCD_BUS_WIDTH_SHIFT) | (1U << W218X_CLI_PORT_CNTL_RGB_FORMAT_SHIFT))
#define SLOW_STROBE ((1U << W218X_CLI_SIGNAL_ADJUST_PHASE_SETUP_SHIFT) | \
	(1U << W218X_CLI_SIGNAL_ADJUST_CS_HIGH_SHIFT) | (1U << W218X_CLI_SIGNAL_ADJUST_CS_SETUP_SHIFT) | \
	(1U << W218X_CLI_SIGNAL_ADJUST_CS_HOLD_SHIFT) | \
	W218X_CLI_SIGNAL_ADJUST_WRITE_LOW | W218X_CLI_SIGNAL_ADJUST_WRITE_HIGH)

const struct lcd_transport *lcd_transport = &lcd_transport_ati;

static bool is_transfer_done(void) {
	return (ati_mm_read(W218X_GEN_INT_STATUS) & W218X_GEN_INT_STATUS_CLI_ACTIVE_STAT) != 0;
}

static void check_image(uint32_t buffer) {
	printf("# image in the buffer %lu\n", buffer);
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_CLI_ACTIVE_STAT);
	bool is_finished = ati_image_finish_buffer(buffer, IMAGE_OUTPUT);
	uint32_t pads = ati_mm_read(W218X_LCD_PAD_IN);
	bool was_done = is_transfer_done();
	test_check("the transfer runs when the image is done", is_finished && !was_done &&
		ati_cli_wait_complete(stopwatch_get()));
	test_eq_u32("even buffers send CLI_DATA_OFFSET, odd ones CLI_VIP_OFFSET", (buffer & 1U) ? ODD_BYTE : EVEN_BYTE,
		(pads >> ATI_LCD_PAD_LCDD8) & 0xFFU);
}

static void check_no_transfer(void) {
	ati_mm_write(W218X_CLI_PORT_CNTL, PORT_8_LINES);
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_CLI_ACTIVE_STAT);
	bool is_finished = ati_image_finish_buffer(0, IMAGE_OUTPUT);
	stopwatch_usleep_wd(NO_TRANSFER_US);
	test_check("without VIP_TRIGGER an image starts no transfer", is_finished && !is_transfer_done());
}

int main(void) {
	test_start("ATI CLI transfers started by RTDMA images");
	lcd_transport->init();
	ati_cli_cpu_mode_enter(0);
	ati_mm_write(W218X_LCD_PAD_IE, W218X_LCD_PAD_IE_PADS);
	ati_image_fill(COMMANDS, COMMAND_BYTES * 2, EVERY_BYTE(COMMAND_BYTE));
	ati_image_fill(EVEN_DATA, DATA_BYTES, EVERY_BYTE(EVEN_BYTE));
	ati_image_fill(ODD_DATA, DATA_BYTES, EVERY_BYTE(ODD_BYTE));
	ati_mm_write(W218X_CLI_SIGNAL_ADJUST, SLOW_STROBE);
	ati_mm_write(W218X_CLI_COMMAND_LENGTH, COMMAND_BYTES);
	ati_mm_write(W218X_CLI_DATA_LENGTH, DATA_BYTES);
	ati_mm_write(W218X_CLI_OFFSET, COMMANDS);
	ati_mm_write(W218X_CLI_DATA_OFFSET, EVEN_DATA);
	ati_mm_write(W218X_CLI_VIP_OFFSET, ODD_DATA);

	test_category("VIP_TRIGGER");
	ati_image_path_reset();
	check_no_transfer();
	ati_mm_write(W218X_CLI_PORT_CNTL, PORT_8_LINES | W218X_CLI_PORT_CNTL_VIP_TRIGGER);
	for (uint32_t buffer = 0; buffer < RTDMA_BUFFERS; buffer++)
		check_image(buffer);
	check_image(0);

	ati_mm_write(W218X_CLI_PORT_CNTL, PORT_8_LINES);
	ati_cli_cpu_mode_leave();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
