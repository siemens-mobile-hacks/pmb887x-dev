#include <pmb887x.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "ati/common/camera.h"
#include "camera/camera-bus.h"
#include "test.h"

#define I2C_STATUS_MASK (W218X_I2C_CNTL_0_I2C_DONE | W218X_I2C_CNTL_0_I2C_NACK | W218X_I2C_CNTL_0_I2C_HALT)
#define I2C_PRESCALE 0x0808U
#define I2C_TIME_LIMIT 0x10U
#define I2C_TIMEOUT_US 20000U
#define I2C_READ_BIT 1U
#define CAMERA_VCLK \
	(W218X_VCLK_CNTL_VIPCLKO_EN | (1U << W218X_VCLK_CNTL_VCLK_POST_DIV_SHIFT) | W218X_VCLK_CNTL_VCLK_SRC_SEL_PLL2)
#define CAMERA_POWER_SETTLE_US 100000U
#define CAMERA_CLOCK_SETTLE_US 50000U
#define SHUTTER_ROWS 64U

static uint32_t i2c_control(void) {
	return W218X_I2C_CNTL_0_I2C_DRIVE_EN | W218X_I2C_CNTL_0_I2C_DRIVE_SEL |
		(I2C_PRESCALE << W218X_I2C_CNTL_0_I2C_PRESCALE_SHIFT);
}

static void i2c_reset(void) {
	ati_mm_write(W218X_I2C_CNTL_0, i2c_control() | W218X_I2C_CNTL_0_I2C_SOFT_RST | I2C_STATUS_MASK);
	ati_mm_write(W218X_I2C_CNTL_0, i2c_control() | I2C_STATUS_MASK);
}

static bool i2c_execute(uint32_t data_count, bool receive) {
	ati_mm_write(W218X_I2C_CNTL_1, (data_count << W218X_I2C_CNTL_1_I2C_DATA_COUNT_SHIFT) |
		(1U << W218X_I2C_CNTL_1_I2C_ADDR_COUNT_SHIFT) | (I2C_TIME_LIMIT << W218X_I2C_CNTL_1_I2C_TIME_LIMIT_SHIFT));
	ati_mm_write(W218X_I2C_CNTL_0, i2c_control() | W218X_I2C_CNTL_0_I2C_START | W218X_I2C_CNTL_0_I2C_STOP |
		W218X_I2C_CNTL_0_I2C_GO | (receive ? W218X_I2C_CNTL_0_I2C_RECEIVE : 0));
	stopwatch_t started = stopwatch_get();
	uint32_t status;
	while (((status = ati_mm_read(W218X_I2C_CNTL_0)) & I2C_STATUS_MASK) == 0) {
		if (stopwatch_elapsed_us(started) > I2C_TIMEOUT_US)
			return false;
	}
	while ((ati_mm_read(W218X_I2C_CNTL_0) & W218X_I2C_CNTL_0_I2C_GO) != 0) {
		if (stopwatch_elapsed_us(started) > I2C_TIMEOUT_US)
			return false;
	}
	return (status & I2C_STATUS_MASK) == W218X_I2C_CNTL_0_I2C_DONE;
}

bool camera_bus_write(uint8_t address, const uint8_t *data, uint32_t size) {
	i2c_reset();
	ati_mm_write(W218X_I2C_DATA, address << 1);
	for (uint32_t i = 0; i < size; i++)
		ati_mm_write(W218X_I2C_DATA, data[i]);
	return i2c_execute(size, false);
}

bool camera_bus_read(uint8_t address, uint8_t reg, uint8_t *data, uint32_t size) {
	if (!camera_bus_write(address, &reg, 1))
		return false;
	i2c_reset();
	ati_mm_write(W218X_I2C_DATA, (address << 1) | I2C_READ_BIT);
	bool done = i2c_execute(size, true);
	for (uint32_t i = 0; i < size; i++)
		data[i] = ati_mm_read(W218X_I2C_DATA);
	return done;
}

void ati_camera_start(void) {
	ati_board_camera_power_set(true);
	stopwatch_usleep_wd(CAMERA_POWER_SETTLE_US);
	ati_pll2_start();
	ati_mm_write(W218X_VCLK_CNTL, CAMERA_VCLK);
	ati_mm_update(W218X_CAMERA_CNTL, W218X_CAMERA_CNTL_UNK16, W218X_CAMERA_CNTL_VIPCLKO_OE);
	stopwatch_usleep_wd(CAMERA_CLOCK_SETTLE_US);
}

const struct camera_sensor *ati_camera_start_sensor(void) {
	uint32_t id = 0;
	ati_camera_start();
	const struct camera_sensor *sensor = camera_sensor_detect(&id);
	if (sensor == NULL || sensor->set_fixed_exposure == NULL)
		return NULL;
	return sensor->initialize() && sensor->set_fixed_exposure(SHUTTER_ROWS) ? sensor : NULL;
}

void ati_camera_stop(void) {
	ati_board_camera_power_set(false);
}
