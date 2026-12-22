#include <pmb887x.h>
#include <camera/MT9M111.h>

#include "camera-bus.h"
#include "camera-sensor.h"

#define MT9M111_WIDTH 1280U
#define MT9M111_HEIGHT 1024U
#define MT9M111_REGISTER_PAGE_SHIFT 8U
#define MT9M111_RESET_SETTLE_US 100000U

static bool mt9m111_select_page(uint16_t reg) {
	uint8_t data[] = { MT9M111_PAGE_MAP, 0, reg >> MT9M111_REGISTER_PAGE_SHIFT };
	return camera_bus_write(MT9M111_I2C_ADDR, data, sizeof(data));
}

static bool mt9m111_write(uint16_t reg, uint16_t value) {
	uint8_t data[] = { (uint8_t) reg, value >> 8, (uint8_t) value };
	return mt9m111_select_page(reg) && camera_bus_write(MT9M111_I2C_ADDR, data, sizeof(data));
}

static bool mt9m111_read(uint16_t reg, uint16_t *value) {
	uint8_t data[2];
	if (!mt9m111_select_page(reg) || !camera_bus_read(MT9M111_I2C_ADDR, (uint8_t) reg, data, sizeof(data)))
		return false;
	*value = (data[0] << 8) | data[1];
	return true;
}

static bool mt9m111_probe(uint32_t *id) {
	uint16_t version = 0;
	if (!mt9m111_read(MT9M111_CHIP_VERSION, &version))
		return false;
	*id = version;
	return true;
}

static bool mt9m111_initialize(void) {
	bool reset = mt9m111_write(MT9M111_RESET,
		MT9M111_RESET_RESET_MODE | MT9M111_RESET_CHIP_ENABLE | MT9M111_RESET_RESET_SOC) &&
		mt9m111_write(MT9M111_RESET, MT9M111_RESET_CHIP_ENABLE);
	stopwatch_usleep_wd(MT9M111_RESET_SETTLE_US);
	return reset;
}

static bool mt9m111_set_vertical_blanking(uint16_t rows) {
	return mt9m111_write(MT9M111_VERTICAL_BLANKING_A, rows) && mt9m111_write(MT9M111_VERTICAL_BLANKING_B, rows);
}

static bool mt9m111_set_fixed_exposure(uint16_t rows) {
	uint16_t mode = 0;
	return mt9m111_read(MT9M111_OPER_MODE_CTRL, &mode) &&
		mt9m111_write(MT9M111_OPER_MODE_CTRL, mode & ~MT9M111_OPER_MODE_CTRL_AUTOEXPO_EN) &&
		mt9m111_write(MT9M111_SHUTTER_WIDTH, rows);
}

const struct camera_sensor camera_sensor_mt9m111 = {
	.name = "MT9M111",
	.id = MT9M111_CHIP_VERSION_VERSION_MT9M111,
	.width = MT9M111_WIDTH,
	.height = MT9M111_HEIGHT,
	.probe = mt9m111_probe,
	.initialize = mt9m111_initialize,
	.set_vertical_blanking = mt9m111_set_vertical_blanking,
	.set_fixed_exposure = mt9m111_set_fixed_exposure,
};
