#pragma once

#include "camera/camera-sensor.h"

void ati_camera_start(void);
/* Returns NULL when no sensor starts. The fixed exposure keeps the frame period constant. */
const struct camera_sensor *ati_camera_start_sensor(void);
void ati_camera_stop(void);
