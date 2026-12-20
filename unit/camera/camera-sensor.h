#pragma once

#include <stdbool.h>
#include <stdint.h>

struct camera_sensor {
	const char *name;
	uint32_t id;
	uint16_t width;
	uint16_t height;
	bool (*probe)(uint32_t *id);
	bool (*initialize)(void);
	bool (*set_clock_divider)(uint32_t divider);
	bool (*get_frame_period_ns)(uint32_t xclk_hz, uint32_t *period_ns);
};

extern const struct camera_sensor camera_sensor_ov9650;

const struct camera_sensor *camera_sensor_detect(uint32_t *detected_id);
