#include <pmb887x.h>
#include <camera/MT9M111.h>

#include "camera-bus.h"
#include "camera-sensor.h"

#define MT9M111_WIDTH 1280U
#define MT9M111_HEIGHT 1024U
#define MT9M111_REGISTER_PAGE_SHIFT 8U
#define MT9M111_RESET_SETTLE_US 100000U
#define MT9M111_BORDER_PIXELS 8U
#define MT9M111_CLKIN_DIVIDER 2U
#define MT9M111_FULL_FRAME_CONTEXT ( \
	MT9M111_GLOBAL_CONTEXT_CONTROL_HBLANK_SEL_B | \
	MT9M111_GLOBAL_CONTEXT_CONTROL_VBLANK_SEL_B | \
	MT9M111_GLOBAL_CONTEXT_CONTROL_READ_MODE_B | \
	MT9M111_GLOBAL_CONTEXT_CONTROL_GAMMA_B | \
	MT9M111_GLOBAL_CONTEXT_CONTROL_CTRL2_B | \
	MT9M111_GLOBAL_CONTEXT_CONTROL_RESIZE_B | \
	MT9M111_GLOBAL_CONTEXT_CONTROL_DEFECTCOR_B | \
	MT9M111_GLOBAL_CONTEXT_CONTROL_RESTART \
)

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

static bool mt9m111_update(uint16_t reg, uint16_t clear, uint16_t set) {
	uint16_t value;
	return mt9m111_read(reg, &value) && mt9m111_write(reg, (value & ~clear) | set);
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
	return reset && mt9m111_write(MT9M111_GLOBAL_CONTEXT_CONTROL, MT9M111_FULL_FRAME_CONTEXT);
}

static bool mt9m111_set_clock_divider(uint32_t divider) {
	return mt9m111_update(MT9M111_ROW_SPEED, MT9M111_ROW_SPEED_PIXEL_CLK_PERIOD, divider);
}

static bool mt9m111_get_timing(uint32_t xclk_hz, struct camera_sensor_timing *timing) {
	uint16_t context;
	if (!mt9m111_read(MT9M111_CONTEXT_CONTROL, &context))
		return false;

	bool is_hblank_b = context & MT9M111_CONTEXT_CONTROL_HBLANK_SEL_B;
	bool is_vblank_b = context & MT9M111_CONTEXT_CONTROL_VBLANK_SEL_B;
	bool is_read_mode_b = context & MT9M111_CONTEXT_CONTROL_READ_MODE_B;
	uint16_t columns;
	uint16_t blank_columns;
	uint16_t rows;
	uint16_t blank_rows;
	uint16_t read_mode;
	uint16_t row_speed;
	uint16_t shutter_rows;
	bool is_read = (
		mt9m111_read(MT9M111_WINDOW_WIDTH, &columns) &&
		mt9m111_read(is_hblank_b ? MT9M111_HORIZONTAL_BLANKING_B : MT9M111_HORIZONTAL_BLANKING_A, &blank_columns) &&
		mt9m111_read(MT9M111_WINDOW_HEIGHT, &rows) &&
		mt9m111_read(is_vblank_b ? MT9M111_VERTICAL_BLANKING_B : MT9M111_VERTICAL_BLANKING_A, &blank_rows) &&
		mt9m111_read(is_read_mode_b ? MT9M111_READ_MODE_B : MT9M111_READ_MODE_A, &read_mode) &&
		mt9m111_read(MT9M111_ROW_SPEED, &row_speed) &&
		mt9m111_read(MT9M111_SHUTTER_WIDTH, &shutter_rows)
	);
	if (!is_read)
		return false;

	/* Datasheet Table 14: the 4-pixel border is read on every side; low-power readout halves the pixel clock. */
	uint32_t column_step = (read_mode & MT9M111_READ_MODE_B_COL_SKIP_2X) ? 2 : 1;
	uint32_t row_step = (read_mode & MT9M111_READ_MODE_B_ROW_SKIP_2X) ? 2 : 1;
	uint32_t clocks_per_line = columns / column_step + MT9M111_BORDER_PIXELS + blank_columns;
	uint32_t readout_rows = rows / row_step + MT9M111_BORDER_PIXELS + blank_rows;
	uint32_t frame_rows = MAX(readout_rows, shutter_rows);
	uint32_t clock_divider = MAX(row_speed & MT9M111_ROW_SPEED_PIXEL_CLK_PERIOD, 1U) * MT9M111_CLKIN_DIVIDER;
	if (read_mode & MT9M111_READ_MODE_B_LOW_POWER_RD)
		clock_divider *= 2;

	uint64_t xclk_per_line = (uint64_t) clocks_per_line * clock_divider;
	timing->line_ns = xclk_per_line * NS_PER_S / xclk_hz;
	timing->frame_ns = xclk_per_line * frame_rows * NS_PER_S / xclk_hz;
	return true;
}

static bool mt9m111_set_test_pattern(bool enable) {
	return mt9m111_write(MT9M111_TPG_CTRL, enable ? MT9M111_TPG_CTRL_TPG_SEL_COLOR_BARS : MT9M111_TPG_CTRL_TPG_SEL_OFF);
}

static bool mt9m111_set_vertical_blanking(uint16_t rows) {
	return mt9m111_write(MT9M111_VERTICAL_BLANKING_A, rows) && mt9m111_write(MT9M111_VERTICAL_BLANKING_B, rows);
}

static bool mt9m111_set_fixed_exposure(uint16_t rows) {
	return mt9m111_update(MT9M111_OPER_MODE_CTRL, MT9M111_OPER_MODE_CTRL_AUTOEXPO_EN, 0) &&
		mt9m111_write(MT9M111_SHUTTER_WIDTH, rows);
}

const struct camera_sensor camera_sensor_mt9m111 = {
	.name = "MT9M111",
	.id = MT9M111_CHIP_VERSION_VERSION_MT9M111,
	.address = MT9M111_I2C_ADDR,
	.width = MT9M111_WIDTH,
	.height = MT9M111_HEIGHT,
	.probe = mt9m111_probe,
	.initialize = mt9m111_initialize,
	.set_clock_divider = mt9m111_set_clock_divider,
	.get_timing = mt9m111_get_timing,
	.set_test_pattern = mt9m111_set_test_pattern,
	.set_vertical_blanking = mt9m111_set_vertical_blanking,
	.set_fixed_exposure = mt9m111_set_fixed_exposure,
};
