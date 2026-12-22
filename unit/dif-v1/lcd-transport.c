#include <stddef.h>

#include "lcd/lcd-transport.h"
#include "s1d/common/s1d.h"
#include "s1d/s1d13732/common/s1d13732-board.h"
#include "s1d/s1d13732/common/s1d13732-host.h"

static void transport_init(void) {
	s1d_init();
}

static void transport_reset_controller(void) {
	s1d13732_board_panel_reset();
}

static bool transport_sync_parallel_interface(void) {
	return true;
}

static bool transport_write_command(uint8_t command) {
	s1d13732_board_panel_select(true);
	s1d13732_bypass_write_command(command);
	return true;
}

static bool transport_write_data(const uint8_t *data, uint32_t size) {
	s1d13732_board_panel_select(true);
	for (uint32_t i = 0; i < size; i++)
		s1d13732_bypass_write_data(data[i]);
	return true;
}

static bool transport_read_data(uint8_t *data, uint32_t size) {
	/* The serial host transport exposes no known read transaction for the parallel PCF8882 panel. */
	(void) data;
	return size == 0;
}

static bool transport_begin_data_stream(void) {
	s1d13732_board_panel_select(true);
	s1d13732_bypass_stream_start();
	return true;
}

static bool transport_write_data_word(uint16_t data) {
	s1d13732_host_send_word(data);
	return true;
}

static bool transport_end_data_stream(void) {
	s1d13732_bypass_stream_stop();
	s1d13732_board_panel_select(false);
	return true;
}

static bool transport_read_command(uint8_t command, uint8_t *data, uint32_t size) {
	return transport_write_command(command) && transport_read_data(data, size);
}

const struct lcd_transport lcd_transport_s1d13732 = {
	.init = transport_init,
	.reset_controller = transport_reset_controller,
	.sync_parallel_interface = transport_sync_parallel_interface,
	.write_command = transport_write_command,
	.write_data = transport_write_data,
	.read_data = transport_read_data,
	.read_command = transport_read_command,
	.begin_data_stream = transport_begin_data_stream,
	.write_data_word = transport_write_data_word,
	.end_data_stream = transport_end_data_stream,
};
