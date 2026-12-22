#pragma once

#include <stdbool.h>
#include <stdint.h>

struct lcd_transport {
	void (*init)(void);
	void (*reset_controller)(void);
	bool (*sync_parallel_interface)(void);
	bool (*write_command)(uint8_t command);
	bool (*write_data)(const uint8_t *data, uint32_t size);
	bool (*read_data)(uint8_t *data, uint32_t size);
	bool (*read_command)(uint8_t command, uint8_t *data, uint32_t size);
	bool (*begin_data_stream)(void);
	bool (*write_data_word)(uint16_t data);
	bool (*end_data_stream)(void);
};

extern const struct lcd_transport *lcd_transport;
extern const struct lcd_transport lcd_transport_dif;
extern const struct lcd_transport lcd_transport_ati;
extern const struct lcd_transport lcd_transport_s1d13732;
