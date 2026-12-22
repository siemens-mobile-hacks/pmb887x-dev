#include <pmb887x.h>

#ifdef BOARD_GIMMICK_TYPE_S1D13732

#include "s1d/common/s1d-camera.h"
#include "s1d13732-host.h"
#include "s1d13732-i2c.h"

#define SENSOR_CLK_DIVIDER 4U
#define SENSOR_POWER_ON_MS 100U
#define I2C_SPEED 7U

void s1d_camera_start(void) {
	s1d13732_register_write(S1D13732_GPIO_STATUS_0, S1D13732_GPIO_STATUS_0_GPIO0_STATUS);
	s1d13732_register_write(S1D13732_GPIO_CFG_0, S1D13732_GPIO_CFG_0_GPIO0_CFG);
	s1d13732_register_write(S1D13732_CAMERA_1_CLK, SENSOR_CLK_DIVIDER - 1);
	s1d13732_register_write(
		S1D13732_CAMERA_MODE,
		S1D13732_CAMERA_MODE_CLK_MODULE_EN | S1D13732_CAMERA_MODE_FAST_SAMPLING_MODE_EN
	);
	stopwatch_msleep_wd(SENSOR_POWER_ON_MS);
	s1d13732_i2c_configure(I2C_SPEED);
}

void s1d_camera_stop(void) {
	s1d13732_register_write(S1D13732_CAMERA_MODE, 0);
	s1d13732_register_write(S1D13732_GPIO_STATUS_0, 0);
}

static bool send_message(uint8_t address, const uint8_t *data, uint32_t size) {
	if (s1d13732_i2c_send(S1D13732_I2C_START_BEFORE_BYTE, address << 1) != S1D13732_I2C_RESULT_ACK)
		return false;
	for (uint32_t i = 0; i < size; i++) {
		bool is_last = i + 1 == size;
		enum s1d13732_i2c_condition condition = is_last ? S1D13732_I2C_STOP_AFTER_BYTE : S1D13732_I2C_NO_CONDITION;
		if (s1d13732_i2c_send(condition, data[i]) != S1D13732_I2C_RESULT_ACK)
			return false;
	}
	return true;
}

static bool receive_message(uint8_t address, uint8_t *data, uint32_t size) {
	if (s1d13732_i2c_send(S1D13732_I2C_START_BEFORE_BYTE, (address << 1) | 1) != S1D13732_I2C_RESULT_ACK)
		return false;
	for (uint32_t i = 0; i < size; i++) {
		if (!s1d13732_i2c_receive(&data[i], i + 1 == size))
			return false;
	}
	return true;
}

bool camera_bus_write(uint8_t address, const uint8_t *data, uint32_t size) {
	bool complete = send_message(address, data, size);
	if (!complete)
		s1d13732_i2c_stop();
	return complete;
}

bool camera_bus_read(uint8_t address, uint8_t reg, uint8_t *data, uint32_t size) {
	bool complete = send_message(address, &reg, sizeof(reg)) && receive_message(address, data, size);
	if (!complete)
		s1d13732_i2c_stop();
	return complete;
}

#endif
