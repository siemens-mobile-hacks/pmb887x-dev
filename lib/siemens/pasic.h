#pragma once

#include <stdbool.h>
#include <stdint.h>

enum pasic_amplifier_path {
	PASIC_AMPLIFIER_PATH_0,
	PASIC_AMPLIFIER_PATH_1,
	PASIC_AMPLIFIER_PATH_2,
	PASIC_AMPLIFIER_PATH_3,
	PASIC_AMPLIFIER_PATH_4,
	PASIC_AMPLIFIER_PATH_5,
	PASIC_AMPLIFIER_PATH_6,
	PASIC_AMPLIFIER_PATH_7,
	PASIC_AMPLIFIER_PATH_8,
	PASIC_AMPLIFIER_PATH_9,
};

enum pasic_push_pull_path {
	PASIC_PUSH_PULL_PATH_A = 10,
	PASIC_PUSH_PULL_PATH_B,
	PASIC_PUSH_PULL_PATH_C,
	PASIC_PUSH_PULL_PATH_D,
	PASIC_PUSH_PULL_ROUTE_1,
	PASIC_PUSH_PULL_ROUTE_2,
};

enum pasic_switch_mux_path {
	PASIC_SWITCH_MUX_PATH_1 = 1,
	PASIC_SWITCH_MUX_PATH_2,
	PASIC_SWITCH_MUX_PATH_3,
	PASIC_SWITCH_MUX_PATH_4,
	PASIC_SWITCH_MUX_PATH_5,
};

bool pasic_init(void);
bool pasic_register_read(uint8_t reg, uint8_t *value);
bool pasic_register_write(uint8_t reg, uint8_t value);
bool pasic_audio_supply_enable(void);
bool pasic_amplifier_gain_set(enum pasic_amplifier_path path, uint8_t gain);
bool pasic_push_pull_set(enum pasic_push_pull_path path, bool enabled, uint8_t source);
bool pasic_switch_mux_set(enum pasic_switch_mux_path path, uint8_t value);
bool pasic_adc_sample_rate_set(uint8_t code);
bool pasic_dac_sample_rate_set(uint8_t code);
bool pasic_click_configure(uint8_t level, uint8_t modulation, uint8_t duration);
bool pasic_micbias_set(bool enabled);
