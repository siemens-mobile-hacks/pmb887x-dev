#include <pmb887x.h>
#include <i2c.h>
#include <stopwatch.h>
#include <gen/peripheral/pmic/D1094XX.h>

#include "pasic.h"

#define PASIC_AUDIO_SUPPLY_SETTLE_US	25000

enum pasic_family {
	PASIC_FAMILY_DIALOG_MODEL_4,
	PASIC_FAMILY_ST_MODEL_4,
	PASIC_FAMILY_DIALOG_MODEL_5,
	PASIC_FAMILY_ST_MODEL_5,
	PASIC_FAMILY_DIALOG_MODEL_6,
	PASIC_FAMILY_ST_MODEL_6,
};

static enum pasic_family pasic_family;
static uint8_t pasic_revision;

bool pasic_register_read(uint8_t reg, uint8_t *value) {
	return i2c_smbus_read_byte(D1094XX_I2C_ADDR, reg, value);
}

bool pasic_register_write(uint8_t reg, uint8_t value) {
	return i2c_smbus_write_byte(D1094XX_I2C_ADDR, reg, value);
}

static bool pasic_register_update(uint8_t reg, uint8_t value, uint8_t mask) {
	uint8_t current;

	if (!pasic_register_read(reg, &current))
		return false;
	return pasic_register_write(reg, (current & ~mask) | (value & mask));
}

bool pasic_init(void) {
	uint8_t identification;

	i2c_init();
	if (!pasic_register_read(D1094XX_IDENTIFICATION, &identification))
		return false;
	switch (identification & (D1094XX_IDENTIFICATION_VENDOR | D1094XX_IDENTIFICATION_MODEL)) {
		case (D1094XX_IDENTIFICATION_VENDOR_DIALOG | 4):
			pasic_family = PASIC_FAMILY_DIALOG_MODEL_4;
			break;
		case (D1094XX_IDENTIFICATION_VENDOR_ST | 4):
			pasic_family = PASIC_FAMILY_ST_MODEL_4;
			break;
		case (D1094XX_IDENTIFICATION_VENDOR_DIALOG | 5):
			pasic_family = PASIC_FAMILY_DIALOG_MODEL_5;
			break;
		case (D1094XX_IDENTIFICATION_VENDOR_ST | 5):
			pasic_family = PASIC_FAMILY_ST_MODEL_5;
			break;
		case (D1094XX_IDENTIFICATION_VENDOR_DIALOG | 6):
			pasic_family = PASIC_FAMILY_DIALOG_MODEL_6;
			break;
		case (D1094XX_IDENTIFICATION_VENDOR_ST | 6):
			pasic_family = PASIC_FAMILY_ST_MODEL_6;
			break;
		default:
			return false;
	}

	pasic_revision = (identification & D1094XX_IDENTIFICATION_REVISION) >> D1094XX_IDENTIFICATION_REVISION_SHIFT;
	return true;
}

bool pasic_audio_supply_enable(void) {
	const uint8_t LEVEL = D1094XX_SUPPLY_VOLTAGE_2_VSIMREGA_2900MV | D1094XX_SUPPLY_VOLTAGE_2_VSIMREGB_2900MV;
	const uint8_t ENABLE = D1094XX_SUPPLY_ENABLE_1_VSIMREGA_EN | D1094XX_SUPPLY_ENABLE_1_VSIMREGB_EN;
	uint8_t supply_voltage;
	uint8_t supply_enable;

	if (!pasic_register_read(D1094XX_SUPPLY_VOLTAGE_2, &supply_voltage))
		return false;
	if (!pasic_register_read(D1094XX_SUPPLY_ENABLE_1, &supply_enable))
		return false;
	if ((supply_voltage & LEVEL) == LEVEL && (supply_enable & ENABLE) == ENABLE)
		return true;

	if (!pasic_register_write(D1094XX_SUPPLY_VOLTAGE_2, supply_voltage | LEVEL))
		return false;
	if (!pasic_register_write(D1094XX_SUPPLY_ENABLE_1, supply_enable | ENABLE))
		return false;
	stopwatch_usleep_wd(PASIC_AUDIO_SUPPLY_SETTLE_US);
	return true;
}

bool pasic_amplifier_gain_set(enum pasic_amplifier_path path, uint8_t gain) {
	switch (path) {
		case PASIC_AMPLIFIER_PATH_0:
			return pasic_register_write(D1094XX_AMPLIFIER_GAIN_0, gain);
		case PASIC_AMPLIFIER_PATH_1:
			return pasic_register_write(D1094XX_AMPLIFIER_GAIN_1, gain);
		case PASIC_AMPLIFIER_PATH_2:
			return pasic_register_update(D1094XX_AMPLIFIER_GAIN_2, gain, D1094XX_AMPLIFIER_GAIN_2_GAIN);
		case PASIC_AMPLIFIER_PATH_3:
			return pasic_register_write(D1094XX_AMPLIFIER_GAIN_3, gain);
		case PASIC_AMPLIFIER_PATH_4:
			return pasic_register_write(D1094XX_AMPLIFIER_GAIN_4_5, gain | D1094XX_AMPLIFIER_GAIN_4_5_PATH_4_SELECT);
		case PASIC_AMPLIFIER_PATH_5:
			return pasic_register_write(D1094XX_AMPLIFIER_GAIN_4_5, gain);
		case PASIC_AMPLIFIER_PATH_6:
			return pasic_register_write(D1094XX_AMPLIFIER_GAIN_6, gain) &&
				pasic_register_update(D1094XX_AMPLIFIER_GAIN_4_5, 0, D1094XX_AMPLIFIER_GAIN_4_5_PATH_4_SELECT);
		case PASIC_AMPLIFIER_PATH_7:
			return pasic_register_write(D1094XX_AMPLIFIER_GAIN_7_8, gain | D1094XX_AMPLIFIER_GAIN_7_8_PATH_7_SELECT);
		case PASIC_AMPLIFIER_PATH_8:
			return pasic_register_write(D1094XX_AMPLIFIER_GAIN_7_8, gain);
		case PASIC_AMPLIFIER_PATH_9:
			/* PASIC_SetAmplifierGain (a04fbe78) sets the undocumented bit 7 with every path 9 gain. */
			return pasic_register_write(D1094XX_AMPLIFIER_GAIN_9, gain | BIT(7)) &&
				pasic_register_update(D1094XX_AMPLIFIER_GAIN_7_8, 0, D1094XX_AMPLIFIER_GAIN_7_8_PATH_7_SELECT);
	}
	return false;
}

bool pasic_push_pull_set(enum pasic_push_pull_path path, bool enabled, uint8_t source) {
	if (source > 8)
		return false;

	switch (path) {
		case PASIC_PUSH_PULL_ROUTE_1:
			return pasic_register_write(D1094XX_PP_ROUTE_1, source);
		case PASIC_PUSH_PULL_ROUTE_2:
			return pasic_register_write(D1094XX_PP_ROUTE_2, source);
		default:
			break;
	}

	if (enabled && (source & 1) != 0)
		return false;

	uint8_t reg;
	uint8_t enable;
	uint8_t gain_mask;
	uint8_t gain_shift;
	switch (path) {
		case PASIC_PUSH_PULL_PATH_A:
			reg = D1094XX_PP_AMPLIFIER_1;
			enable = D1094XX_PP_AMPLIFIER_1_PATH_1_EN;
			gain_mask = D1094XX_PP_AMPLIFIER_1_PATH_1_GAIN;
			gain_shift = D1094XX_PP_AMPLIFIER_1_PATH_1_GAIN_SHIFT;
			break;
		case PASIC_PUSH_PULL_PATH_B:
			reg = D1094XX_PP_AMPLIFIER_1;
			enable = D1094XX_PP_AMPLIFIER_1_PATH_2_EN;
			gain_mask = D1094XX_PP_AMPLIFIER_1_PATH_2_GAIN;
			gain_shift = D1094XX_PP_AMPLIFIER_1_PATH_2_GAIN_SHIFT;
			break;
		case PASIC_PUSH_PULL_PATH_C:
			reg = D1094XX_PP_AMPLIFIER_2;
			enable = D1094XX_PP_AMPLIFIER_2_PATH_1_EN;
			gain_mask = D1094XX_PP_AMPLIFIER_2_PATH_1_GAIN;
			gain_shift = D1094XX_PP_AMPLIFIER_2_PATH_1_GAIN_SHIFT;
			break;
		case PASIC_PUSH_PULL_PATH_D:
			reg = D1094XX_PP_AMPLIFIER_2;
			enable = D1094XX_PP_AMPLIFIER_2_PATH_2_EN;
			gain_mask = D1094XX_PP_AMPLIFIER_2_PATH_2_GAIN;
			gain_shift = D1094XX_PP_AMPLIFIER_2_PATH_2_GAIN_SHIFT;
			break;
		default:
			return false;
	}

	if (!enabled)
		return pasic_register_update(reg, 0, enable);
	return pasic_register_update(reg, enable | ((source / 2) << gain_shift), enable | gain_mask);
}

bool pasic_switch_mux_set(enum pasic_switch_mux_path path, uint8_t value) {
	switch (path) {
		case PASIC_SWITCH_MUX_PATH_1:
			return pasic_register_write(D1094XX_SWITCH_MUX_1, value);
		case PASIC_SWITCH_MUX_PATH_2:
			return pasic_register_update(D1094XX_SWITCH_MUX_2, value, (uint8_t) ~D1094XX_SWITCH_MUX_2_MICBIAS_EN);
		case PASIC_SWITCH_MUX_PATH_3:
			return pasic_register_write(D1094XX_SWITCH_MUX_3, value);
		case PASIC_SWITCH_MUX_PATH_4:
			return pasic_register_write(D1094XX_SWITCH_MUX_4, value);
		case PASIC_SWITCH_MUX_PATH_5: {
			bool is_model_4 = pasic_family == PASIC_FAMILY_DIALOG_MODEL_4 || pasic_family == PASIC_FAMILY_ST_MODEL_4;
			return pasic_register_write(D1094XX_SWITCH_MUX_5, is_model_4 ? (value & ~BIT(6)) : value);
		}
	}
	return false;
}

bool pasic_adc_sample_rate_set(uint8_t code) {
	if (code > 8)
		return false;
	return pasic_register_update(D1094XX_SAMPLE_RATE, code << D1094XX_SAMPLE_RATE_ADC_SHIFT, D1094XX_SAMPLE_RATE_ADC);
}

bool pasic_dac_sample_rate_set(uint8_t code) {
	if (code > 8)
		return false;
	return pasic_register_update(D1094XX_SAMPLE_RATE, code << D1094XX_SAMPLE_RATE_DAC_SHIFT, D1094XX_SAMPLE_RATE_DAC);
}

bool pasic_click_configure(uint8_t level, uint8_t modulation, uint8_t duration) {
	if (level > 3 || modulation > 3 || duration > 31)
		return false;

	uint8_t tone_level = level << D1094XX_AMPLIFIER_GAIN_2_TONE_LEVEL_SHIFT;
	uint8_t tone_control = (modulation << D1094XX_TONE_CONTROL_MODULATION_SHIFT) |
		(duration << D1094XX_TONE_CONTROL_DURATION_SHIFT);
	return pasic_register_update(D1094XX_AMPLIFIER_GAIN_2, tone_level, D1094XX_AMPLIFIER_GAIN_2_TONE_LEVEL) &&
		pasic_register_write(D1094XX_TONE_CONTROL, tone_control);
}

static bool pasic_has_legacy_micbias(void) {
	switch (pasic_family) {
		case PASIC_FAMILY_DIALOG_MODEL_4:
			return pasic_revision == 9 || pasic_revision == 15;
		case PASIC_FAMILY_ST_MODEL_4:
			return pasic_revision < 3;
		default:
			return false;
	}
}

bool pasic_micbias_set(bool enabled) {
	uint8_t reg = D1094XX_SWITCH_MUX_2;
	uint8_t enable = D1094XX_SWITCH_MUX_2_MICBIAS_EN;
	if (pasic_has_legacy_micbias()) {
		reg = D1094XX_SUPPLY_ENABLE_2;
		enable = D1094XX_SUPPLY_ENABLE_2_MICBIAS_EN;
	}
	return pasic_register_update(reg, enabled ? enable : 0, enable);
}
