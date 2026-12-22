#pragma once

#include <pmb887x.h>

#include <gen/peripheral/gpu/S1D13732.h>

enum s1d13732_i2c_condition {
	S1D13732_I2C_NO_CONDITION = 0,
	S1D13732_I2C_STOP_AFTER_BYTE = S1D13732_I2C_CONDITION_EN | S1D13732_I2C_CONDITION_TYPE_STOP,
	S1D13732_I2C_START_BEFORE_BYTE = S1D13732_I2C_CONDITION_EN | S1D13732_I2C_CONDITION_TYPE_START,
};

enum s1d13732_i2c_result {
	S1D13732_I2C_RESULT_ACK,
	S1D13732_I2C_RESULT_NACK,
	S1D13732_I2C_RESULT_TIMEOUT,
};

void s1d13732_i2c_configure(uint32_t speed);
enum s1d13732_i2c_result s1d13732_i2c_send(enum s1d13732_i2c_condition condition, uint8_t data);
bool s1d13732_i2c_receive(uint8_t *data, bool is_last);
bool s1d13732_i2c_stop(void);
