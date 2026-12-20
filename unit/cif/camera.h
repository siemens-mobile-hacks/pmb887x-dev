#pragma once

#include "camera/camera-sensor.h"

#include "cif.h"

const struct camera_sensor *cif_camera_open(void);
void cif_camera_get_window(const struct camera_sensor *sensor, struct cif_window *window);
