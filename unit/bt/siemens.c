#include <gpio.h>
#include <pmic/D1094XX.h>

#include "bt.h"
#include "h4.h"
#include "test.h"

bool bt_board_set_reset(bool asserted) {
	uint8_t outport;
	if (!i2c_smbus_read_byte(D1094XX_I2C_ADDR, D1094XX_OUTPORT_CONTROL, &outport))
		return false;
	outport &= ~(D1094XX_OUTPORT_CONTROL_MODE | D1094XX_OUTPORT_CONTROL_LEVEL);
	outport |= D1094XX_OUTPORT_CONTROL_MODE_OUTPUT;
	if (!asserted)
		outport |= D1094XX_OUTPORT_CONTROL_LEVEL;
	return i2c_smbus_write_byte(D1094XX_I2C_ADDR, D1094XX_OUTPORT_CONTROL, outport);
}

bool bt_board_disable_vrf3(void) {
	uint8_t enable;
	if (!i2c_smbus_read_byte(D1094XX_I2C_ADDR, D1094XX_SUPPLY_ENABLE_3, &enable))
		return false;
	if (!(enable & D1094XX_SUPPLY_ENABLE_3_VRF3_EN))
		return false;
	enable &= ~D1094XX_SUPPLY_ENABLE_3_VRF3_EN;
	if (!i2c_smbus_write_byte(D1094XX_I2C_ADDR, D1094XX_SUPPLY_ENABLE_3, enable))
		return false;
	stopwatch_msleep_wd(220);
	if (!i2c_smbus_read_byte(D1094XX_I2C_ADDR, D1094XX_SUPPLY_ENABLE_3, &enable))
		return false;
	return !(enable & D1094XX_SUPPLY_ENABLE_3_VRF3_EN);
}

/* S-GOLD drives the PCM clock and frame sync; the Bluetooth controller is the PCM slave. */
void bt_board_configure_pcm_pins(void) {
	gpio_init_output(GPIO_BT_PCM_CLK, GPIO_OS_ALT0, GPIO_PS_ALT, false,
		GPIO_PPEN_PUSHPULL, GPIO_PDPU_NONE, GPIO_ENAQ_OUTPUT_ENABLED);
	gpio_init_input(GPIO_BT_PCM_OUT, GPIO_IS_ALT0, GPIO_PS_ALT, GPIO_PDPU_NONE, GPIO_ENAQ_OFF);
	gpio_init_output(GPIO_BT_PCM_IN, GPIO_OS_ALT0, GPIO_PS_ALT, false,
		GPIO_PPEN_PUSHPULL, GPIO_PDPU_NONE, GPIO_ENAQ_OUTPUT_ENABLED);
	gpio_init_output(GPIO_BT_PCM_SYNC, GPIO_OS_ALT0, GPIO_PS_ALT, false,
		GPIO_PPEN_PUSHPULL, GPIO_PDPU_NONE, GPIO_ENAQ_OUTPUT_ENABLED);
}

bool bt_board_power_on(void) {
	i2c_init();
	if (!bt_board_set_reset(true))
		return false;

	uint8_t level;
	uint8_t enable;
	if (!i2c_smbus_read_byte(D1094XX_I2C_ADDR, D1094XX_SUPPLY_VOLTAGE_3, &level))
		return false;
	if (!i2c_smbus_read_byte(D1094XX_I2C_ADDR, D1094XX_SUPPLY_ENABLE_3, &enable))
		return false;
	level = (level & ~D1094XX_SUPPLY_VOLTAGE_3_VRF3) | D1094XX_SUPPLY_VOLTAGE_3_VRF3_2700MV;
	if (!i2c_smbus_write_byte(D1094XX_I2C_ADDR, D1094XX_SUPPLY_VOLTAGE_3, level))
		return false;
	if (!i2c_smbus_write_byte(D1094XX_I2C_ADDR, D1094XX_SUPPLY_ENABLE_3, enable | D1094XX_SUPPLY_ENABLE_3_VRF3_EN))
		return false;

	SCU_RTCIF = 0xAA;
	RTC_CLC = 1 << MOD_CLC_RMC_SHIFT;
	RTC_CTRL |= RTC_CTRL_PU32K | RTC_CTRL_CLK32KEN;
	CGU_CON2 |= CGU_CON2_CLK32K_EN;
	GPIO_PIN(GPIO_CLK32) = GPIO_OS_ALT1 | GPIO_PS_ALT;
	GPIO_PIN(GPIO_BT_RX) = GPIO_IS_ALT0 | GPIO_PS_ALT;
	GPIO_PIN(GPIO_BT_TX) = GPIO_OS_ALT2 | GPIO_PS_ALT;
	GPIO_PIN(GPIO_BT_RTS) = GPIO_OS_ALT0 | GPIO_PS_ALT;
	GPIO_PIN(GPIO_BT_CTS) = GPIO_IS_ALT0 | GPIO_PS_ALT;

	h4_init(115200);
	stopwatch_msleep_wd(10);
	return true;
}
