#pragma once

#include <stdbool.h>
#include <stdint.h>

struct camera_sensor_sync {
	bool is_vsync_high;
	bool is_href_low;
	bool is_hsync;
	bool is_pclk_gated;
};

struct camera_sensor_timing {
	uint32_t line_ns;
	uint32_t frame_ns;
};

struct camera_sensor {
	const char *name;
	uint32_t id;
	uint8_t address;
	uint16_t width;
	uint16_t height;
	bool (*probe)(uint32_t *id);
	bool (*initialize)(void);
	bool (*set_clock_divider)(uint32_t divider);
	bool (*get_timing)(uint32_t xclk_hz, struct camera_sensor_timing *timing);
	bool (*set_sync)(const struct camera_sensor_sync *sync);
	bool (*set_test_pattern)(bool enable);
	bool (*set_vertical_blanking)(uint16_t rows);
	bool (*set_fixed_exposure)(uint16_t rows);
};

extern const struct camera_sensor camera_sensor_ov9650;
extern const struct camera_sensor camera_sensor_mt9m111;

const struct camera_sensor *camera_sensor_detect(uint32_t *detected_id);
