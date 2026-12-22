#include <pmb887x.h>

#ifdef BOARD_GIMMICK_TYPE_S1D13732

#include "s1d13732-host.h"
#include "s1d13732-i2c.h"

#define TIMEOUT_MS 10U

void s1d13732_i2c_configure(uint32_t speed) {
	s1d13732_register_write(
		S1D13732_I2C_CTRL,
		S1D13732_I2C_CTRL_UNK11 | S1D13732_I2C_CTRL_TRANSFER_EN | (speed << S1D13732_I2C_CTRL_SPEED_SHIFT)
	);
}

static bool transfer_execute(uint16_t start) {
	s1d13732_register_write(S1D13732_I2C_START, start);
	stopwatch_t started = stopwatch_get();
	while (s1d13732_register_read(S1D13732_I2C_CTRL) & (S1D13732_I2C_CTRL_BUSY | S1D13732_I2C_CTRL_BUSY0)) {
		if (stopwatch_elapsed_ms(started) >= TIMEOUT_MS)
			return false;
	}
	return true;
}

enum s1d13732_i2c_result s1d13732_i2c_send(enum s1d13732_i2c_condition condition, uint8_t data) {
	s1d13732_register_write(S1D13732_I2C_CONDITION, condition);
	s1d13732_register_write(S1D13732_I2C_TX_DATA, data);
	if (!transfer_execute(S1D13732_I2C_START_TRANSFER))
		return S1D13732_I2C_RESULT_TIMEOUT;
	if (s1d13732_register_read(S1D13732_I2C_CTRL) & S1D13732_I2C_CTRL_NACK)
		return S1D13732_I2C_RESULT_NACK;
	return S1D13732_I2C_RESULT_ACK;
}

bool s1d13732_i2c_receive(uint8_t *data, bool is_last) {
	uint16_t start = S1D13732_I2C_START_TRANSFER | S1D13732_I2C_START_RECEIVE;
	if (is_last) {
		start |= S1D13732_I2C_START_LAST;
		s1d13732_register_update(S1D13732_I2C_CTRL, 0, S1D13732_I2C_CTRL_RX_NACK);
	}
	s1d13732_register_write(
		S1D13732_I2C_CONDITION,
		is_last ? S1D13732_I2C_STOP_AFTER_BYTE : S1D13732_I2C_NO_CONDITION
	);
	bool complete = transfer_execute(start);
	s1d13732_register_update(S1D13732_I2C_CTRL, S1D13732_I2C_CTRL_RX_NACK, 0);
	*data = s1d13732_register_read(S1D13732_I2C_RX_DATA);
	return complete;
}

bool s1d13732_i2c_stop(void) {
	s1d13732_register_write(
		S1D13732_I2C_CONDITION,
		S1D13732_I2C_STOP_AFTER_BYTE | S1D13732_I2C_CONDITION_WITHOUT_BYTE
	);
	return transfer_execute(S1D13732_I2C_START_TRANSFER);
}

#endif
