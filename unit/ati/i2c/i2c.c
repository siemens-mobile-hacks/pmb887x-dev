#include <pmb887x.h>
#include <camera/MT9M111.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "test.h"

#define I2C_STATUS_MASK (W218X_I2C_CNTL_0_I2C_DONE | W218X_I2C_CNTL_0_I2C_NACK | W218X_I2C_CNTL_0_I2C_HALT)
#define ABSENT_ADDRESS 0x42U
#define CAMERA_WRITE_ADDRESS (MT9M111_I2C_ADDR << 1)
#define CAMERA_READ_ADDRESS (CAMERA_WRITE_ADDRESS | 1)
#define CAMERA_WINDOW_HEIGHT_RESET 0x0400U
#define ABSENT_REGISTER 0x0AU
#define CAMERA_PRESCALE 0x0808U
#define CAMERA_VCLK \
	(W218X_VCLK_CNTL_VIPCLKO_EN | (3 << W218X_VCLK_CNTL_VCLK_POST_DIV_SHIFT) | W218X_VCLK_CNTL_VCLK_SRC_SEL_PLL2)
#define I2C_TIME_LIMIT 0x10U
#define GO_CLEAR_TIMEOUT_US 5000U
#define TRANSFER_TIMEOUT_US 50000U
#define CAMERA_TIMEOUT_US 20000U

static uint32_t i2c_control(uint32_t prescale) {
	return W218X_I2C_CNTL_0_I2C_DRIVE_EN | W218X_I2C_CNTL_0_I2C_DRIVE_SEL |
		(prescale << W218X_I2C_CNTL_0_I2C_PRESCALE_SHIFT);
}

static void i2c_reset(uint32_t prescale) {
	ati_mm_write(W218X_I2C_CNTL_0, i2c_control(prescale) | W218X_I2C_CNTL_0_I2C_SOFT_RST | I2C_STATUS_MASK);
	ati_mm_write(W218X_I2C_CNTL_0, i2c_control(prescale) | I2C_STATUS_MASK);
}

static bool i2c_wait_go_clear(void) {
	stopwatch_t started = stopwatch_get();
	while ((ati_mm_read(W218X_I2C_CNTL_0) & W218X_I2C_CNTL_0_I2C_GO) != 0) {
		if (stopwatch_elapsed_us(started) > GO_CLEAR_TIMEOUT_US)
			return false;
	}
	return true;
}

static uint32_t i2c_execute(
	uint32_t prescale,
	uint32_t addr_count,
	uint32_t data_count,
	bool receive,
	uint32_t timeout_us,
	uint32_t *elapsed_us
) {
	ati_mm_write(W218X_I2C_CNTL_1, data_count | (addr_count << W218X_I2C_CNTL_1_I2C_ADDR_COUNT_SHIFT) |
		(I2C_TIME_LIMIT << W218X_I2C_CNTL_1_I2C_TIME_LIMIT_SHIFT));
	uint32_t control = i2c_control(prescale) | W218X_I2C_CNTL_0_I2C_START | W218X_I2C_CNTL_0_I2C_STOP |
		W218X_I2C_CNTL_0_I2C_GO;
	stopwatch_t started = stopwatch_get();
	ati_mm_write(W218X_I2C_CNTL_0, control | (receive ? W218X_I2C_CNTL_0_I2C_RECEIVE : 0));
	uint32_t status;
	while (((status = ati_mm_read(W218X_I2C_CNTL_0)) & I2C_STATUS_MASK) == 0) {
		if (stopwatch_elapsed_us(started) > timeout_us)
			return 0;
		test_watchdog_serve();
	}
	*elapsed_us = stopwatch_elapsed_us(started);
	return status;
}

static uint32_t i2c_write_absent(uint32_t prescale, uint32_t timeout_us, uint32_t *elapsed_us) {
	i2c_reset(prescale);
	ati_mm_write(W218X_I2C_DATA, ABSENT_ADDRESS);
	ati_mm_write(W218X_I2C_DATA, ABSENT_REGISTER);
	return i2c_execute(prescale, 1, 1, false, timeout_us, elapsed_us);
}

static void test_bus_held_low(void) {
	test_category("Bus held low");
	uint32_t us = 0;
	test_eq_u32("with the camera supply off the pull-ups hold the bus low and the transfer never ends", 0,
		i2c_write_absent(0x0404, TRANSFER_TIMEOUT_US, &us));
}

static void test_nack(void) {
	test_category("Address not acknowledged");
	ati_board_camera_power_set(true);
	stopwatch_usleep_wd(100000);

	uint32_t fast_us = 0;
	uint32_t slow_us = 0;
	uint32_t status = i2c_write_absent(0x0808, TRANSFER_TIMEOUT_US, &fast_us);
	test_eq_u32("an absent address ends the transfer with NACK only", W218X_I2C_CNTL_0_I2C_NACK,
		status & I2C_STATUS_MASK);
	test_check("GO clears after the status bit", i2c_wait_go_clear());
	ati_mm_write(W218X_I2C_CNTL_0, status | I2C_STATUS_MASK);
	test_eq_u32("writing 1 clears the status bits", 0, ati_mm_read(W218X_I2C_CNTL_0) & I2C_STATUS_MASK);

	status = i2c_write_absent(0x1010, TRANSFER_TIMEOUT_US, &slow_us);
	test_eq_u32("the same transfer with a 4x larger prescale ends with NACK", W218X_I2C_CNTL_0_I2C_NACK,
		status & I2C_STATUS_MASK);
	test_check("GO clears after the NACK", i2c_wait_go_clear());
	printf("# prescale 0x0808: %lu us, prescale 0x1010: %lu us\n", fast_us, slow_us);
	test_check("the prescale product slows the bus clock", slow_us > fast_us * 2);
}

static bool mt9m111_read(uint8_t reg, uint16_t *value) {
	i2c_reset(CAMERA_PRESCALE);
	ati_mm_write(W218X_I2C_DATA, CAMERA_WRITE_ADDRESS);
	ati_mm_write(W218X_I2C_DATA, reg);
	uint32_t us = 0;
	uint32_t status = i2c_execute(CAMERA_PRESCALE, 1, 1, false, CAMERA_TIMEOUT_US, &us) & I2C_STATUS_MASK;
	bool idle = i2c_wait_go_clear();
	if (status != W218X_I2C_CNTL_0_I2C_DONE || !idle)
		return false;
	i2c_reset(CAMERA_PRESCALE);
	ati_mm_write(W218X_I2C_DATA, CAMERA_READ_ADDRESS);
	status = i2c_execute(CAMERA_PRESCALE, 1, 2, true, CAMERA_TIMEOUT_US, &us) & I2C_STATUS_MASK;
	idle = i2c_wait_go_clear();
	uint8_t high = ati_mm_read(W218X_I2C_DATA);
	uint8_t low = ati_mm_read(W218X_I2C_DATA);
	*value = (high << 8) | low;
	return status == W218X_I2C_CNTL_0_I2C_DONE && idle;
}

static void test_camera_sensor(void) {
	test_category("Camera sensor read");
	ati_pll2_start();
	ati_mm_write(W218X_VCLK_CNTL, CAMERA_VCLK);
	ati_mm_update(W218X_CAMERA_CNTL,
		W218X_CAMERA_CNTL_CAMERA_PD | W218X_CAMERA_CNTL_CAMERA_SRP | W218X_CAMERA_CNTL_CAMERA_SRN |
			W218X_CAMERA_CNTL_CAMERA_SP | W218X_CAMERA_CNTL_CAMERA_SN,
		W218X_CAMERA_CNTL_VIPCLKO_OE | W218X_CAMERA_CNTL_UNK16);
	stopwatch_usleep_wd(50000);
	uint16_t value = 0;
	if (!mt9m111_read(MT9M111_CHIP_VERSION, &value)) {
		test_skip("MT9M111 chip version", "this phone has another camera module");
		return;
	}
	test_id_u32("MT9M111 chip version through the ATI I2C master", MT9M111_CHIP_VERSION_VERSION_MT9M111, value);
	test_check("WINDOW_HEIGHT read completes", mt9m111_read(MT9M111_WINDOW_HEIGHT, &value));
	test_eq_u32("two data bytes arrive MSB first: window height 0x0400", CAMERA_WINDOW_HEIGHT_RESET, value);

	ati_mm_write(W218X_VCLK_CNTL, CAMERA_VCLK & ~W218X_VCLK_CNTL_VIPCLKO_EN);
	stopwatch_usleep_wd(10000);
	test_check("VCLK_CNTL.VIPCLKO_EN clear: no VIPCLKO, the sensor does not answer",
		!mt9m111_read(MT9M111_CHIP_VERSION, &value));
	ati_mm_write(W218X_VCLK_CNTL, CAMERA_VCLK);
	ati_mm_update(W218X_CAMERA_CNTL, W218X_CAMERA_CNTL_VIPCLKO_OE, 0);
	stopwatch_usleep_wd(10000);
	test_check("CAMERA_CNTL.VIPCLKO_OE clear: no VIPCLKO, the sensor does not answer",
		!mt9m111_read(MT9M111_CHIP_VERSION, &value));
	ati_mm_update(W218X_CAMERA_CNTL, W218X_CAMERA_CNTL_UNK16, W218X_CAMERA_CNTL_VIPCLKO_OE);
	stopwatch_usleep_wd(10000);
	test_check("VCLK_CNTL.VIPCLKO_EN and CAMERA_CNTL.VIPCLKO_OE drive VIPCLKO; CAMERA_CNTL.UNK16 is not needed",
		mt9m111_read(MT9M111_CHIP_VERSION, &value) && value == MT9M111_CHIP_VERSION_VERSION_MT9M111);
}

int main(void) {
	test_start("ATI I2C");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	test_bus_held_low();
	test_nack();
	test_camera_sensor();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
