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
#define CAMERA_WINDOW_WIDTH_RESET 0x0500U
#define CAMERA_VERTICAL_BLANKING_RESET 0x002AU
#define CAMERA_OPER_MODE_RESET 0x700EU
#define ABSENT_REGISTER 0x0AU
#define CAMERA_PRESCALE 0x0808U
#define CAMERA_VCLK \
	(W218X_VCLK_CNTL_VIPCLKO_EN | (3 << W218X_VCLK_CNTL_VCLK_POST_DIV_SHIFT) | W218X_VCLK_CNTL_VCLK_SRC_SEL_PLL2)
#define I2C_TIME_LIMIT 0x10U
#define GO_CLEAR_TIMEOUT_US 5000U
#define TRANSFER_TIMEOUT_US 50000U
#define CAMERA_TIMEOUT_US 20000U
#define SENSOR_RESET_US 100000U
#define SEQUENCER_TIMEOUT_US 1000000U

struct sequencer_case {
	const char *name;
	uint16_t parts;
	uint16_t context;
};

static const struct sequencer_case SEQUENCER_CASES[] = {
	{ "SWITCH_SENSOR selects blanking and readout of context B", MT9M111_SEQUENCER_10_SWITCH_SENSOR,
		MT9M111_GLOBAL_CONTEXT_CONTROL_HBLANK_SEL_B | MT9M111_GLOBAL_CONTEXT_CONTROL_VBLANK_SEL_B |
		MT9M111_GLOBAL_CONTEXT_CONTROL_READ_MODE_B },
	{ "SWITCH_GAMMA", MT9M111_SEQUENCER_10_SWITCH_GAMMA, MT9M111_GLOBAL_CONTEXT_CONTROL_GAMMA_B },
	{ "SWITCH_CTRL2", MT9M111_SEQUENCER_10_SWITCH_CTRL2, MT9M111_GLOBAL_CONTEXT_CONTROL_CTRL2_B },
	{ "SWITCH_RESIZE", MT9M111_SEQUENCER_10_SWITCH_RESIZE, MT9M111_GLOBAL_CONTEXT_CONTROL_RESIZE_B },
	{ "SWITCH_UNK11", MT9M111_SEQUENCER_10_SWITCH_UNK11, MT9M111_GLOBAL_CONTEXT_CONTROL_UNK11 },
	{ "SWITCH_DEFECTCOR", MT9M111_SEQUENCER_10_SWITCH_DEFECTCOR, MT9M111_GLOBAL_CONTEXT_CONTROL_DEFECTCOR_B },
	{ "UNK6 switches no context", MT9M111_SEQUENCER_10_UNK6, 0 },
	{ "SWITCH_UNK13", MT9M111_SEQUENCER_10_SWITCH_UNK13, MT9M111_GLOBAL_CONTEXT_CONTROL_UNK13 },
};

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

	uint32_t half_clock_us = 0;
	ati_mm_update(W218X_SCLK_CNTL, W218X_SCLK_CNTL_SCLK_POST_DIV_SLOW, 1 << W218X_SCLK_CNTL_SCLK_POST_DIV_SLOW_SHIFT);
	i2c_write_absent(0x1010, TRANSFER_TIMEOUT_US, &half_clock_us);
	ati_mm_update(W218X_SCLK_CNTL, W218X_SCLK_CNTL_SCLK_POST_DIV_SLOW, 0);
	printf("# prescale 0x1010 at half SCLK: %lu us\n", half_clock_us);
	test_check("the bus clock follows SCLK", test_u32_in_interval(half_clock_us, slow_us * 3 / 2, slow_us * 5 / 2));
}

static bool i2c_transfer(uint8_t address, const uint8_t *data, uint32_t count, bool receive) {
	uint32_t us = 0;
	ati_mm_write(W218X_I2C_DATA, address);
	for (uint32_t i = 0; !receive && i < count; i++)
		ati_mm_write(W218X_I2C_DATA, data[i]);
	uint32_t status = i2c_execute(CAMERA_PRESCALE, 1, count, receive, CAMERA_TIMEOUT_US, &us) & I2C_STATUS_MASK;
	bool idle = i2c_wait_go_clear();
	ati_mm_write(W218X_I2C_CNTL_0, i2c_control(CAMERA_PRESCALE) | I2C_STATUS_MASK);
	return idle && status == W218X_I2C_CNTL_0_I2C_DONE;
}

static bool mt9m111_read(uint8_t reg, uint16_t *value) {
	i2c_reset(CAMERA_PRESCALE);
	if (!i2c_transfer(CAMERA_WRITE_ADDRESS, &reg, 1, false))
		return false;
	i2c_reset(CAMERA_PRESCALE);
	bool is_done = i2c_transfer(CAMERA_READ_ADDRESS, NULL, 2, true);
	uint8_t high = ati_mm_read(W218X_I2C_DATA);
	uint8_t low = ati_mm_read(W218X_I2C_DATA);
	*value = (high << 8) | low;
	return is_done;
}

static bool mt9m111_write(uint8_t reg, uint16_t value) {
	uint8_t data[] = { reg, value >> 8, value };
	i2c_reset(CAMERA_PRESCALE);
	return i2c_transfer(CAMERA_WRITE_ADDRESS, data, sizeof(data), false);
}

static bool mt9m111_select_page(uint32_t page) {
	return mt9m111_write(MT9M111_PAGE_MAP, page);
}

static bool mt9m111_wait_clear(uint8_t reg, uint16_t mask) {
	stopwatch_t started = stopwatch_get();
	uint16_t value = 0;
	while (!mt9m111_read(reg, &value) || (value & mask) != 0) {
		if (stopwatch_elapsed_us(started) > SEQUENCER_TIMEOUT_US)
			return false;
		test_watchdog_serve();
	}
	return true;
}

static void test_fifo_after_transfer(void) {
	test_category("FIFO after a transfer");
	uint8_t reg = MT9M111_WINDOW_HEIGHT;
	i2c_reset(CAMERA_PRESCALE);
	bool is_done = i2c_transfer(CAMERA_WRITE_ADDRESS, &reg, 1, false) &&
		i2c_transfer(CAMERA_READ_ADDRESS, NULL, 2, true);
	test_check("transfers follow each other without a soft reset", is_done);
	test_eq_u32("a finished transfer resets the FIFO indexes: high byte", CAMERA_WINDOW_HEIGHT_RESET >> 8,
		ati_mm_read(W218X_I2C_DATA));

	is_done = i2c_transfer(ABSENT_ADDRESS, &reg, 1, false);
	test_check("an absent address fails", !is_done);
	reg = MT9M111_WINDOW_WIDTH;
	is_done = i2c_transfer(CAMERA_WRITE_ADDRESS, &reg, 1, false) && i2c_transfer(CAMERA_READ_ADDRESS, NULL, 2, true);
	test_check("transfers continue after a NACK without a soft reset", is_done);
	test_eq_u32("the FIFO starts from its first byte again", CAMERA_WINDOW_WIDTH_RESET >> 8,
		ati_mm_read(W218X_I2C_DATA));
}

static void test_sensor_registers(void) {
	test_category("Camera sensor registers");
	uint16_t value = 0;
	test_check("VERTICAL_BLANKING_B written", mt9m111_write(MT9M111_VERTICAL_BLANKING_B, 0x0011));
	uint8_t high[] = { MT9M111_VERTICAL_BLANKING_B, 0x01 };
	uint8_t low[] = { MT9M111_BYTE_WISE_ADDR, 0x78 };
	i2c_reset(CAMERA_PRESCALE);
	i2c_transfer(CAMERA_WRITE_ADDRESS, high, sizeof(high), false);
	mt9m111_read(MT9M111_VERTICAL_BLANKING_B, &value);
	test_eq_u32("one byte does not change a register", 0x0011, value);
	i2c_reset(CAMERA_PRESCALE);
	i2c_transfer(CAMERA_WRITE_ADDRESS, high, sizeof(high), false);
	i2c_transfer(CAMERA_WRITE_ADDRESS, low, sizeof(low), false);
	mt9m111_read(MT9M111_VERTICAL_BLANKING_B, &value);
	test_eq_u32("BYTE_WISE_ADDR completes the register with its low byte", 0x0178, value);

	mt9m111_write(MT9M111_RESET, MT9M111_RESET_RESET_MODE | MT9M111_RESET_CHIP_ENABLE | MT9M111_RESET_RESET_SOC);
	mt9m111_read(MT9M111_VERTICAL_BLANKING_B, &value);
	test_eq_u32("a sensor reset restores VERTICAL_BLANKING_B", CAMERA_VERTICAL_BLANKING_RESET, value);
	mt9m111_select_page(MT9M111_PAGE_MAP_PAGE_COLORPIPE);
	mt9m111_read((uint8_t) MT9M111_OPER_MODE_CTRL, &value);
	test_eq_u32("the image processor registers read 0 while it is in reset", 0, value);
	mt9m111_select_page(MT9M111_PAGE_MAP_PAGE_SENSOR);
	mt9m111_write(MT9M111_RESET, MT9M111_RESET_CHIP_ENABLE);
	mt9m111_select_page(MT9M111_PAGE_MAP_PAGE_COLORPIPE);
	mt9m111_read((uint8_t) MT9M111_OPER_MODE_CTRL, &value);
	test_eq_u32("they have their defaults after it", CAMERA_OPER_MODE_RESET, value);

	mt9m111_select_page(MT9M111_PAGE_MAP_PAGE_CAMERA_CONTROL);
	mt9m111_write((uint8_t) MT9M111_GLOBAL_CONTEXT_CONTROL,
		MT9M111_GLOBAL_CONTEXT_CONTROL_HBLANK_SEL_B | MT9M111_GLOBAL_CONTEXT_CONTROL_GAMMA_B);
	mt9m111_select_page(MT9M111_PAGE_MAP_PAGE_SENSOR);
	mt9m111_read(MT9M111_CONTEXT_CONTROL, &value);
	test_eq_u32("the sensor page shows its bits of GLOBAL_CONTEXT_CONTROL",
		MT9M111_CONTEXT_CONTROL_HBLANK_SEL_B, value);
}

static bool sequencer_switch(uint16_t parts, uint16_t *context) {
	mt9m111_select_page(MT9M111_PAGE_MAP_PAGE_SENSOR);
	mt9m111_write(MT9M111_RESET, MT9M111_RESET_RESET_MODE | MT9M111_RESET_CHIP_ENABLE | MT9M111_RESET_RESET_SOC);
	mt9m111_write(MT9M111_RESET, MT9M111_RESET_CHIP_ENABLE);
	stopwatch_usleep_wd(SENSOR_RESET_US);
	mt9m111_select_page(MT9M111_PAGE_MAP_PAGE_CAMERA_CONTROL);
	mt9m111_write((uint8_t) MT9M111_SEQUENCER_10, parts);
	mt9m111_write((uint8_t) MT9M111_SEQUENCER_4, MT9M111_SEQUENCER_4_PROGRAM_FULL_FRAME);
	mt9m111_write((uint8_t) MT9M111_SEQUENCER_3, MT9M111_SEQUENCER_3_START);
	return mt9m111_wait_clear((uint8_t) MT9M111_SEQUENCER_3, MT9M111_SEQUENCER_3_START) &&
		mt9m111_wait_clear((uint8_t) MT9M111_GLOBAL_CONTEXT_CONTROL, MT9M111_GLOBAL_CONTEXT_CONTROL_RESTART) &&
		mt9m111_read((uint8_t) MT9M111_GLOBAL_CONTEXT_CONTROL, context);
}

static void test_sensor_sequencer(void) {
	test_category("Camera sensor sequencer: context bits set by program 4");
	bool is_finished = true;
	for (uint32_t i = 0; i < ARRAY_SIZE(SEQUENCER_CASES); i++) {
		uint16_t context = 0;
		is_finished &= sequencer_switch(SEQUENCER_CASES[i].parts, &context);
		test_eq_u32(SEQUENCER_CASES[i].name, SEQUENCER_CASES[i].context, context);
	}
	test_check("the program clears START when it ends", is_finished);
	mt9m111_select_page(MT9M111_PAGE_MAP_PAGE_SENSOR);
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
	test_fifo_after_transfer();
	test_sensor_registers();
	test_sensor_sequencer();

	test_category("Camera clock");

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
