#include <pmb887x.h>

#include "camera-sensor.h"

static const struct camera_sensor * const CAMERA_SENSORS[] = {
	&camera_sensor_ov9650,
	&camera_sensor_mt9m111,
};

const struct camera_sensor *camera_sensor_detect(uint32_t *detected_id) {
	for (uint32_t i = 0; i < ARRAY_SIZE(CAMERA_SENSORS); i++) {
		if (CAMERA_SENSORS[i]->probe(detected_id) && *detected_id == CAMERA_SENSORS[i]->id)
			return CAMERA_SENSORS[i];
	}
	return NULL;
}
