#include "pasic.h"

#include <pmb887x.h>
#include <pmic/D1094XX.h>

#include "board.h"

#define PASIC_SIGNATURE_MASK		0x87
#define PASIC_REVISION_SHIFT		3
#define PASIC_REVISION_MASK			0x0F
#define PASIC_SUPPLY_1_DEFAULT		0x0D
#define PASIC_SUPPLY_1_HWID_2D_OFF	BIT(3)
#define PASIC_BOOST_SETTLE_MS		10
#define PASIC_PWM_MAX				80

struct pasic_signature {
	uint8_t signature;
	enum pasic_family family;
};

static const struct pasic_signature PASIC_SIGNATURES[] = {
	{ 0x84, PASIC_FAMILY_DIALOG_4 },
	{ 0x04, PASIC_FAMILY_ST_4 },
	{ 0x85, PASIC_FAMILY_DIALOG_5 },
	{ 0x05, PASIC_FAMILY_ST_5 },
	{ 0x86, PASIC_FAMILY_DIALOG_6 },
	{ 0x06, PASIC_FAMILY_ST_6 },
};

static void pasic_write(uint8_t reg, uint8_t value) {
	i2c_smbus_write_byte(D1094XX_I2C_ADDR, reg, value);
}

static uint8_t pasic_read(uint8_t reg) {
	uint8_t value = 0;
	i2c_smbus_read_byte(D1094XX_I2C_ADDR, reg, &value);
	return value;
}

static const uint8_t PASIC_SAVED_REGISTERS[] = {
	D1094XX_SUPPLY_ENABLE_1, D1094XX_SUPPLY_ENABLE_2, D1094XX_SUPPLY_CONTROL_1, D1094XX_RF_ENABLE,
	D1094XX_RF_VOLTAGE, D1094XX_LIGHT_ENABLE, D1094XX_LIGHT_CONTROL, D1094XX_LIGHT_PWM1,
};
static uint8_t pasic_saved_values[sizeof(PASIC_SAVED_REGISTERS)];

static void pasic_init_registers(const pasic_t *pasic) {
	uint8_t supply_1 = PASIC_SUPPLY_1_DEFAULT;

	if (pasic->family < PASIC_FAMILY_DIALOG_5) {
		if (pasic->hwid == BOARD_HWID_E71)
			supply_1 &= ~PASIC_SUPPLY_1_HWID_2D_OFF;
		pasic_write(D1094XX_SUPPLY_ENABLE_2, 0x01);
		pasic_write(D1094XX_SUPPLY_ENABLE_1, supply_1);
		pasic_write(D1094XX_RF_ENABLE, 0x00);
		pasic_write(D1094XX_SUPPLY_CONTROL_1, 0xB7);
		pasic_write(D1094XX_LIGHT_CONTROL, 0x01);
		return;
	}

	bool is_model_6 = pasic->family >= PASIC_FAMILY_DIALOG_6;
	if (is_model_6 && pasic->hwid == BOARD_HWID_E71)
		supply_1 &= ~PASIC_SUPPLY_1_HWID_2D_OFF;
	pasic_write(D1094XX_SUPPLY_ENABLE_1, supply_1);
	pasic_write(D1094XX_RF_VOLTAGE, 0x12);
	pasic_write(D1094XX_LIGHT_ENABLE, 0x07);
	pasic_write(D1094XX_LIGHT_CONTROL, is_model_6 ? 0xBA : 0x3A);
	if (pasic->family == PASIC_FAMILY_DIALOG_6) {
		static const uint8_t LED_PATTERNS_OFF[5] = { 0 };
		i2c_smbus_write(D1094XX_I2C_ADDR, D1094XX_LED_PATTERN_1, sizeof(LED_PATTERNS_OFF), LED_PATTERNS_OFF);
	}
}

bool pasic_init(pasic_t *pasic, uint8_t hwid) {
	i2c_init();

	uint8_t id;
	if (!i2c_smbus_read_byte(D1094XX_I2C_ADDR, D1094XX_IDENTIFICATION, &id))
		return false;

	pasic->hwid = hwid;
	pasic->family = PASIC_FAMILY_UNKNOWN;
	pasic->revision = (id >> PASIC_REVISION_SHIFT) & PASIC_REVISION_MASK;
	for (uint32_t i = 0; i < ARRAY_SIZE(PASIC_SIGNATURES); i++) {
		if (PASIC_SIGNATURES[i].signature == (id & PASIC_SIGNATURE_MASK))
			pasic->family = PASIC_SIGNATURES[i].family;
	}
	if (pasic->family == PASIC_FAMILY_UNKNOWN)
		return false;

	for (uint32_t i = 0; i < sizeof(PASIC_SAVED_REGISTERS); i++)
		pasic_saved_values[i] = pasic_read(PASIC_SAVED_REGISTERS[i]);
	pasic_init_registers(pasic);
	return true;
}

static void pasic_enable_boost(const pasic_t *pasic) {
	uint8_t light_enable = pasic_read(D1094XX_LIGHT_ENABLE);
	pasic_write(D1094XX_LIGHT_ENABLE, light_enable | D1094XX_LIGHT_ENABLE_LED2_EN);

	if (pasic->hwid != BOARD_HWID_E71) {
		uint8_t light_control = pasic_read(D1094XX_LIGHT_CONTROL);
		pasic_write(D1094XX_LIGHT_CONTROL, light_control | D1094XX_LIGHT_CONTROL_LED2_EN);
	} else {
		uint8_t supply_2 = pasic_read(D1094XX_SUPPLY_ENABLE_2);
		pasic_write(D1094XX_SUPPLY_ENABLE_2, supply_2 | D1094XX_SUPPLY_ENABLE_2_VBOOST_EN);
	}
	stopwatch_msleep_wd(PASIC_BOOST_SETTLE_MS);

	pasic_write(D1094XX_LIGHT_ENABLE, light_enable & ~D1094XX_LIGHT_ENABLE_LED2_EN);
}

void pasic_set_backlight(const pasic_t *pasic, uint8_t percent) {
	uint8_t level = percent * PASIC_PWM_MAX / 100;

	if (pasic->hwid == BOARD_HWID_E71) {
		pasic_enable_boost(pasic);
		stopwatch_msleep_wd(PASIC_BOOST_SETTLE_MS);
		pasic_write(D1094XX_LIGHT_PWM1, level);
	} else {
		pasic_write(D1094XX_LIGHT_PWM1, level);
		pasic_enable_boost(pasic);
	}
}

void pasic_restore_registers(void) {
	for (uint32_t i = 0; i < sizeof(PASIC_SAVED_REGISTERS); i++)
		pasic_write(PASIC_SAVED_REGISTERS[i], pasic_saved_values[i]);
}

void pasic_extend_watchdog_timeout(void) {
	pasic_write(D1094XX_POWER, (pasic_read(D1094XX_POWER) & ~D1094XX_POWER_WDT_TIME) | D1094XX_POWER_WDT_TIME_12S);
}

void pasic_power_off(void) {
	pasic_write(D1094XX_POWER, pasic_read(D1094XX_POWER) | D1094XX_POWER_POWEROFF);
}
