#include <pmb887x.h>

#include "camera/camera-sensor.h"
#include "s1d/common/s1d-camera.h"
#include "s1d/common/s1d.h"
#include "s1d/s1d13732/common/s1d13732-host.h"
#include "s1d/s1d13732/common/s1d13732-i2c.h"
#include "test.h"

#define ABSENT_ADDRESS 0x01U
#define LINES (S1D13732_I2C_CTRL_SCL_STATUS | S1D13732_I2C_CTRL_SDA_STATUS)
#define BUSY (S1D13732_I2C_CTRL_BUSY | S1D13732_I2C_CTRL_BUSY0)
#define SYSTEM_CLK_FAST_DIVIDER 2U
#define SYSTEM_CLK_SLOW_DIVIDER 4U
#define DEFAULT_SPEED 7U
#define TRANSFER_TIME_MAX_US 1000U
#define TIME_TOLERANCE_US 15U

static uint16_t read_status(uint16_t mask) {
	return s1d13732_register_read(S1D13732_I2C_CTRL) & mask;
}

static void test_addressing(uint8_t sensor_address) {
	test_category("Addressing");
	test_eq_u32("lines of the powered bus are high", LINES, read_status(LINES));
	test_eq_u32(
		"absent slave",
		S1D13732_I2C_RESULT_NACK,
		s1d13732_i2c_send(S1D13732_I2C_START_BEFORE_BYTE, ABSENT_ADDRESS << 1)
	);
	test_eq_u32("bus is held after the address", S1D13732_I2C_CTRL_BUS_BUSY, read_status(S1D13732_I2C_CTRL_BUS_BUSY));
	test_check("stop condition completes", s1d13732_i2c_stop());
	test_eq_u32("bus is released", LINES, read_status(LINES | S1D13732_I2C_CTRL_BUS_BUSY));
	test_eq_u32(
		"present slave",
		S1D13732_I2C_RESULT_ACK,
		s1d13732_i2c_send(S1D13732_I2C_START_BEFORE_BYTE, sensor_address << 1)
	);
	s1d13732_i2c_stop();
}

static void test_transfer_enable(uint8_t sensor_address) {
	test_category("Transfer enable");
	s1d13732_register_update(S1D13732_I2C_CTRL, S1D13732_I2C_CTRL_TRANSFER_EN, 0);
	test_eq_u32(
		"transfer waits",
		S1D13732_I2C_RESULT_TIMEOUT,
		s1d13732_i2c_send(S1D13732_I2C_START_BEFORE_BYTE, sensor_address << 1)
	);
	test_check("start request stays set", s1d13732_register_read(S1D13732_I2C_START) & S1D13732_I2C_START_TRANSFER);
	s1d13732_register_update(S1D13732_I2C_CTRL, 0, S1D13732_I2C_CTRL_TRANSFER_EN);
	stopwatch_usleep_wd(TRANSFER_TIME_MAX_US);
	test_eq_u32("transfer runs", 0, read_status(BUSY));
	test_check("start request is cleared", !(s1d13732_register_read(S1D13732_I2C_START) & S1D13732_I2C_START_TRANSFER));
	s1d13732_i2c_stop();
}

static bool is_busy_after(uint32_t delay_us, uint32_t *sampled_us) {
	s1d13732_register_write(S1D13732_I2C_CONDITION, S1D13732_I2C_START_BEFORE_BYTE);
	s1d13732_register_write(S1D13732_I2C_TX_DATA, ABSENT_ADDRESS << 1);
	s1d13732_register_write(S1D13732_I2C_START, S1D13732_I2C_START_TRANSFER);
	stopwatch_t start = stopwatch_get();
	stopwatch_t sample_at = start + delay_us * NS_PER_US;
	while (stopwatch_get() < sample_at);
	bool busy = read_status(BUSY) != 0;
	*sampled_us = stopwatch_elapsed_us(start);
	stopwatch_usleep_wd(TRANSFER_TIME_MAX_US);
	s1d13732_i2c_stop();
	return busy;
}

static uint32_t measure_transfer_us(uint32_t system_clk_divider) {
	s1d13732_register_write(S1D13732_SYSTEM_CLK, system_clk_divider - 1);
	uint32_t transfer_us = 0;
	uint32_t first = 0;
	uint32_t last = TRANSFER_TIME_MAX_US;
	while (first < last) {
		uint32_t delay_us = (first + last) / 2;
		uint32_t sampled_us;
		if (is_busy_after(delay_us, &sampled_us)) {
			first = delay_us + 1;
		} else {
			last = delay_us;
			transfer_us = sampled_us;
		}
	}
	return transfer_us;
}

/* Doubling the divider adds the transfer time at the fast clock; the status read latency cancels out. */
static void test_speed(void) {
	static const struct {
		const char *name;
		uint8_t speed;
		uint16_t added_time_us;
	} CASES[] = {
		{ "speed 7", 7, 200 },
		{ "speed 6", 6, 133 },
		{ "speed 5", 5, 89 },
		{ "speed 4", 4, 64 },
	};

	test_category("Time added to START and a byte by doubling the system clock divider");
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		s1d13732_i2c_configure(CASES[i].speed);
		uint32_t fast_us = measure_transfer_us(SYSTEM_CLK_FAST_DIVIDER);
		uint32_t slow_us = measure_transfer_us(SYSTEM_CLK_SLOW_DIVIDER);
		uint32_t added_us = slow_us - fast_us;
		uint32_t expected_us = CASES[i].added_time_us;
		printf("# %s: expected %lu us, actual %lu us\n", CASES[i].name, expected_us, added_us);
		bool valid = test_u32_in_interval(added_us, expected_us - TIME_TOLERANCE_US, expected_us + TIME_TOLERANCE_US);
		test_check(CASES[i].name, valid);
	}
	s1d13732_register_write(S1D13732_SYSTEM_CLK, 0);
	s1d13732_i2c_configure(DEFAULT_SPEED);
}

int main(void) {
	test_start("S1D13732 camera I2C");
	s1d_init();
	s1d_start();
	s1d_camera_start();

	uint32_t sensor_id = 0;
	const struct camera_sensor *sensor = camera_sensor_detect(&sensor_id);
	if (test_check("a known sensor answers on the camera bus", sensor != NULL)) {
		test_addressing(sensor->address);
		test_transfer_enable(sensor->address);
	}
	test_speed();
	s1d_camera_stop();
	return test_finish();
}
