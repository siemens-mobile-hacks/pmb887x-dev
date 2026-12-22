#include <pmb887x.h>

#include "camera-bus.h"
#include "camera-sensor.h"

#define OV9650_I2C_ADDR			0x30
#define OV9650_ID				0x9652
#define OV9650_DELAY			0xFF
#define OV9650_DELAY_TICK_US	4615
#define OV9650_PLL_MULTIPLIER	4
#define OV9650_SXGA_WIDTH		1280
#define OV9650_SXGA_HEIGHT		1024
#define OV9650_SXGA_LINE_PIXELS	1520
#define OV9650_SXGA_FRAME_LINES	1050
#define OV9650_YUV_PCLK_PER_PIXEL	2

#define OV9650_CLKRC_DOUBLE_CLOCK	BIT(7)
#define OV9650_CLKRC_PRESCALER		GENMASK(5, 0)
#define OV9650_EXHCH_DUMMY_PIXELS	GENMASK(6, 4)
#define OV9650_EXHCH_DUMMY_PIXELS_SHIFT	4
#define OV9650_COM1_AEC_LSB			GENMASK(1, 0)
#define OV9650_COM8_AEC				BIT(0)
#define OV9650_COM8_AUTO_CONTROLS	(BIT(2) | BIT(1) | BIT(0))
#define OV9650_COM10_VSYNC_NEGATIVE	BIT(1)
#define OV9650_COM10_HREF_REVERSE	BIT(3)
#define OV9650_COM10_PCLK_GATED		BIT(5)
#define OV9650_COM10_HSYNC			BIT(6)
#define OV9650_COM23_COLOR_BAR		BIT(4)
#define OV9650_AECHM_AEC_MSB		GENMASK(5, 0)

enum ov9650_register {
	OV9650_GAIN = 0x00,
	OV9650_COM1 = 0x04,
	OV9650_PID = 0x0A,
	OV9650_VER = 0x0B,
	OV9650_AECH = 0x10,
	OV9650_CLKRC = 0x11,
	OV9650_COM8 = 0x13,
	OV9650_COM10 = 0x15,
	OV9650_EXHCH = 0x2A,
	OV9650_EXHCL = 0x2B,
	OV9650_ADVFL = 0x2D,
	OV9650_ADVFH = 0x2E,
	OV9650_COM23 = 0x8D,
	OV9650_AECHM = 0xA1,
};

struct ov9650_register_value {
	uint8_t reg;
	uint8_t value;
};

static const struct ov9650_register_value OV9650_RESET_TABLE[] = {
	{ 0x12, 0x80 }, { OV9650_DELAY, 4 }, { 0x12, 0x80 }, { OV9650_DELAY, 4 }, { 0x39, 0x43 }, { 0x38, 0x12 },
	{ 0x37, 0x00 }, { 0x0E, 0xA0 }, { 0x1E, 0x34 }, { 0x13, 0xE0 }, { 0x01, 0x80 }, { 0x02, 0x80 },
	{ 0x00, 0x00 }, { 0x04, 0x00 }, { 0x10, 0x00 }, { 0xA1, 0x00 }, { 0x0C, 0x00 }, { 0x0D, 0x00 },
	{ 0x11, 0x80 }, { 0x12, 0x00 }, { 0x14, 0x2E }, { 0x15, 0x02 }, { 0x18, 0xBD }, { 0x17, 0x1D },
	{ 0x32, 0xAD }, { 0x03, 0x12 }, { 0x1A, 0x81 }, { 0x19, 0x01 }, { 0x3F, 0xA6 }, { 0x8C, 0x03 },
	{ 0x41, 0x02 }, { 0x42, 0x08 }, { 0x2D, 0x00 }, { 0x2E, 0x00 }, { 0x2A, 0x10 }, { 0x2B, 0x40 },
	{ 0x1B, 0x00 }, { 0x16, 0x06 }, { 0x33, 0xE2 }, { 0x34, 0xBF }, { 0xA8, 0x80 }, { 0x96, 0x04 },
	{ 0x3A, 0x00 }, { 0x8E, 0x00 }, { 0x3C, 0x77 }, { 0x8B, 0x06 }, { 0x35, 0x91 }, { 0x94, 0x88 },
	{ 0x95, 0x88 }, { 0x40, 0xC1 }, { 0x29, 0x3F }, { 0x0F, 0x42 }, { 0x13, 0xE5 }, { 0x3D, 0x92 },
	{ 0x69, 0x40 }, { 0x5C, 0x96 }, { 0x5D, 0x96 }, { 0x5E, 0x10 }, { 0x59, 0xEB }, { 0x5A, 0x9C },
	{ 0x5B, 0x55 }, { 0x43, 0xF0 }, { 0x44, 0x10 }, { 0x45, 0x55 }, { 0x46, 0x86 }, { 0x47, 0x64 },
	{ 0x48, 0x86 }, { 0x5F, 0xE0 }, { 0x60, 0x8C }, { 0x61, 0x20 }, { 0xA5, 0xD9 }, { 0xA4, 0x74 },
	{ 0x8D, 0x02 }, { 0x13, 0xE7 }, { 0x4F, 0x4C }, { 0x50, 0x48 }, { 0x51, 0x04 }, { 0x52, 0x16 },
	{ 0x53, 0x30 }, { 0x54, 0x46 }, { 0x55, 0x40 }, { 0x56, 0x40 }, { 0x57, 0x40 }, { 0x58, 0x0F },
	{ 0x8C, 0x43 }, { 0x3E, 0x02 }, { 0xA9, 0xB8 }, { 0xAA, 0x92 }, { 0xAB, 0x0A }, { 0x8F, 0xDF },
	{ 0x90, 0x00 }, { 0x91, 0x00 }, { 0x9F, 0x00 }, { 0x3A, 0x0D }, { 0x24, 0x7A }, { 0x25, 0x6A },
	{ 0x26, 0xC4 }, { 0x3B, 0x01 }, { 0x6C, 0x40 }, { 0x6D, 0xE0 }, { 0x6E, 0xA0 }, { 0x6F, 0x80 },
	{ 0x70, 0x70 }, { 0x71, 0x80 }, { 0x72, 0x60 }, { 0x73, 0x60 }, { 0x74, 0x50 }, { 0x75, 0x40 },
	{ 0x76, 0x38 }, { 0x77, 0x3C }, { 0x78, 0x32 }, { 0x79, 0x1A }, { 0x7A, 0x28 }, { 0x7B, 0x24 },
	{ 0x7C, 0x04 }, { 0x7D, 0x12 }, { 0x7E, 0x26 }, { 0x7F, 0x46 }, { 0x80, 0x54 }, { 0x81, 0x64 },
	{ 0x82, 0x70 }, { 0x83, 0x7C }, { 0x84, 0x86 }, { 0x85, 0x8E }, { 0x86, 0x9C }, { 0x87, 0xAB },
	{ 0x88, 0xC4 }, { 0x89, 0xD1 }, { 0x8A, 0xE5 }, { 0x62, 0xC0 }, { 0x63, 0xE0 }, { 0x64, 0x05 },
	{ 0x65, 0x00 }, { 0x66, 0x01 }, { 0x6A, 0x3E }, { 0x6B, 0x4A }, { 0x35, 0x91 }, { 0x38, 0x12 },
	{ 0x39, 0x43 }, { OV9650_DELAY, 32 },
};

static const struct ov9650_register_value OV9650_DUMMY_PIXELS_TABLE[] = {
	{ 0x2A, 0x10 }, { 0x2B, 0x40 },
};

static const struct ov9650_register_value OV9650_BRIGHTNESS_TABLE[] = {
	{ 0x24, 0x7A }, { 0x25, 0x6A }, { 0x26, 0xC4 },
};

static const struct ov9650_register_value OV9650_COLOR_TABLE[] = {
	{ 0x13, 0xE5 }, { 0x01, 0x80 }, { 0x02, 0x80 }, { 0x13, 0xE7 }, { 0x69, 0x40 },
};

static const struct ov9650_register_value OV9650_SXGA_YUV_TABLE[] = {
	{ 0x0C, 0x00 }, { 0x0D, 0x00 }, { 0x11, 0x80 }, { 0x12, 0x00 }, { 0x14, 0x2E }, { 0x15, 0x02 },
	{ 0x18, 0xBD }, { 0x17, 0x1D }, { 0x32, 0xAD }, { 0x03, 0x12 }, { 0x1A, 0x81 }, { 0x19, 0x01 },
	{ 0x3F, 0xA6 }, { 0x8C, 0x43 }, { 0x35, 0x81 }, { 0x38, 0x93 }, { 0x39, 0x50 }, { 0x69, 0x40 },
};

static bool ov9650_write(uint8_t reg, uint8_t value) {
	uint8_t data[] = { reg, value };
	return camera_bus_write(OV9650_I2C_ADDR, data, sizeof(data));
}

static bool ov9650_read(uint8_t reg, uint8_t *value) {
	return camera_bus_read(OV9650_I2C_ADDR, reg, value, 1);
}

static bool ov9650_write_table(const struct ov9650_register_value *table, uint32_t count) {
	for (uint32_t i = 0; i < count; i++) {
		if (table[i].reg == OV9650_DELAY) {
			stopwatch_usleep_wd(table[i].value * OV9650_DELAY_TICK_US);
		} else if (!ov9650_write(table[i].reg, table[i].value)) {
			return false;
		}
	}
	return true;
}

static bool ov9650_probe(uint32_t *id) {
	uint8_t pid;
	uint8_t ver;
	if (!ov9650_read(OV9650_PID, &pid) || !ov9650_read(OV9650_VER, &ver))
		return false;
	*id = (pid << 8) | ver;
	return true;
}

/* The order of ov9650_init (a06dcc08): reset table, dummy pixels 0, brightness 7, colour 0, SXGA YUV. */
static bool ov9650_initialize(void) {
	return ov9650_write_table(OV9650_RESET_TABLE, ARRAY_SIZE(OV9650_RESET_TABLE)) &&
		ov9650_write_table(OV9650_DUMMY_PIXELS_TABLE, ARRAY_SIZE(OV9650_DUMMY_PIXELS_TABLE)) &&
		ov9650_write_table(OV9650_BRIGHTNESS_TABLE, ARRAY_SIZE(OV9650_BRIGHTNESS_TABLE)) &&
		ov9650_write_table(OV9650_COLOR_TABLE, ARRAY_SIZE(OV9650_COLOR_TABLE)) &&
		ov9650_write_table(OV9650_SXGA_YUV_TABLE, ARRAY_SIZE(OV9650_SXGA_YUV_TABLE));
}

static bool ov9650_set_clock_divider(uint32_t divider) {
	return ov9650_write(OV9650_CLKRC, OV9650_CLKRC_DOUBLE_CLOCK | (divider - 1));
}

static bool ov9650_update(uint8_t reg, uint8_t clear, uint8_t set) {
	uint8_t value;
	return ov9650_read(reg, &value) && ov9650_write(reg, (value & ~clear) | set);
}

static bool ov9650_set_sync(const struct camera_sensor_sync *sync) {
	uint8_t com10 = 0;
	if (!sync->is_vsync_high)
		com10 |= OV9650_COM10_VSYNC_NEGATIVE;
	if (sync->is_href_low)
		com10 |= OV9650_COM10_HREF_REVERSE;
	if (sync->is_hsync)
		com10 |= OV9650_COM10_HSYNC;
	if (sync->is_pclk_gated)
		com10 |= OV9650_COM10_PCLK_GATED;
	return ov9650_write(OV9650_COM10, com10);
}

/* The colour bar is added to the scene (COM23[4]), so the pattern stops AEC/AGC/AWB at zero exposure and gain. */
static bool ov9650_set_test_pattern(bool enable) {
	if (!enable) {
		return ov9650_update(OV9650_COM23, OV9650_COM23_COLOR_BAR, 0) &&
			ov9650_update(OV9650_COM8, 0, OV9650_COM8_AUTO_CONTROLS);
	}
	return (
		ov9650_update(OV9650_COM8, OV9650_COM8_AUTO_CONTROLS, 0) &&
		ov9650_write(OV9650_GAIN, 0) &&
		ov9650_write(OV9650_AECH, 0) &&
		ov9650_update(OV9650_AECHM, OV9650_AECHM_AEC_MSB, 0) &&
		ov9650_update(OV9650_COM1, OV9650_COM1_AEC_LSB, 0) &&
		ov9650_update(OV9650_COM23, 0, OV9650_COM23_COLOR_BAR)
	);
}

/* The exposure is split into AECHM[5:0], AECH[7:0] and COM1[1:0], from the top bits down. */
static bool ov9650_set_fixed_exposure(uint16_t rows) {
	return (
		ov9650_update(OV9650_COM8, OV9650_COM8_AEC, 0) &&
		ov9650_update(OV9650_AECHM, OV9650_AECHM_AEC_MSB, rows >> 10) &&
		ov9650_write(OV9650_AECH, (uint8_t) (rows >> 2)) &&
		ov9650_update(OV9650_COM1, OV9650_COM1_AEC_LSB, rows & OV9650_COM1_AEC_LSB)
	);
}

static bool ov9650_get_timing(uint32_t xclk_hz, struct camera_sensor_timing *timing) {
	uint8_t clkrc;
	uint8_t exhch;
	uint8_t exhcl;
	uint8_t advfl;
	uint8_t advfh;
	bool is_read = (
		ov9650_read(OV9650_CLKRC, &clkrc) &&
		ov9650_read(OV9650_EXHCH, &exhch) &&
		ov9650_read(OV9650_EXHCL, &exhcl) &&
		ov9650_read(OV9650_ADVFL, &advfl) &&
		ov9650_read(OV9650_ADVFH, &advfh)
	);
	if (!is_read)
		return false;

	uint32_t dummy_pixels = (((exhch & OV9650_EXHCH_DUMMY_PIXELS) >> OV9650_EXHCH_DUMMY_PIXELS_SHIFT) << 8) | exhcl;
	uint32_t dummy_lines = (advfh << 8) | advfl;
	uint64_t pclk_per_line = (uint64_t) OV9650_YUV_PCLK_PER_PIXEL * (OV9650_SXGA_LINE_PIXELS + dummy_pixels);
	/* Guide 3.3.1: the input clock is halved unless CLKRC[7] doubles it back, then divided by CLKRC[5:0] + 1. */
	uint32_t clock_halving = (clkrc & OV9650_CLKRC_DOUBLE_CLOCK) ? 1 : 2;
	uint64_t divider = (uint64_t) ((clkrc & OV9650_CLKRC_PRESCALER) + 1) * clock_halving;
	uint64_t pclk_hz = (uint64_t) xclk_hz * OV9650_PLL_MULTIPLIER;
	timing->line_ns = pclk_per_line * divider * NS_PER_S / pclk_hz;
	timing->frame_ns = pclk_per_line * (OV9650_SXGA_FRAME_LINES + dummy_lines) * divider * NS_PER_S / pclk_hz;
	return true;
}

const struct camera_sensor camera_sensor_ov9650 = {
	.name = "OV9650",
	.id = OV9650_ID,
	.address = OV9650_I2C_ADDR,
	.width = OV9650_SXGA_WIDTH,
	.height = OV9650_SXGA_HEIGHT,
	.probe = ov9650_probe,
	.initialize = ov9650_initialize,
	.set_clock_divider = ov9650_set_clock_divider,
	.get_timing = ov9650_get_timing,
	.set_sync = ov9650_set_sync,
	.set_test_pattern = ov9650_set_test_pattern,
	.set_fixed_exposure = ov9650_set_fixed_exposure,
};
