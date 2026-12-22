#include <stddef.h>

#include "lcd/lcd-transport.h"
#include "s1d13732.h"

static void transport_init(void) {
	s1d13732_init();
}

static void transport_reset_controller(void) {
	s1d13732_reset_display();
}

static bool transport_sync_parallel_interface(void) {
	return true;
}

static bool transport_write_command(uint8_t command) {
	s1d13732_select_display(true);
	s1d13732_write_display_command(command);
	return true;
}

static bool transport_write_data(const uint8_t *data, uint32_t size) {
	s1d13732_select_display(true);
	for (uint32_t i = 0; i < size; i++)
		s1d13732_write_display_data(data[i]);
	return true;
}

static bool transport_read_data(uint8_t *data, uint32_t size) {
	/* The serial host transport exposes no known read transaction for the parallel PCF8882 panel. */
	(void) data;
	return size == 0;
}

static bool transport_begin_data_stream(void) {
	s1d13732_select_display(true);
	s1d13732_begin_display_data_stream();
	return true;
}

static bool transport_write_data_word(uint16_t data) {
	s1d13732_write_display_word(data);
	return true;
}

static bool transport_end_data_stream(void) {
	s1d13732_end_display_data_stream();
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
