#pragma once

#include <pmb887x.h>

#include "camera/camera-bus.h"

/* Powers and clocks the camera sensor; the chip driver also implements camera-bus.h on its camera I2C. */
void s1d_camera_start(void);
void s1d_camera_stop(void);
