#include <pmb887x.h>

#include "camera-board.h"
#include "camera.h"
#include "cif.h"
#include "test.h"

#define CIF_CAMERA_ASPECT_WIDTH		4
#define CIF_CAMERA_ASPECT_HEIGHT	3

const struct camera_sensor *cif_camera_open(void) {
	camera_board_power_on();

	uint32_t id = 0;
	const struct camera_sensor *sensor = camera_sensor_detect(&id);
	if (!test_check("a known sensor answers on the camera bus", sensor != NULL)) {
		printf("# sensor ID 0x%08lX\n", id);
		return NULL;
	}
	test_id_u32(sensor->name, sensor->id, id);
	if (!test_check("sensor accepts the firmware init tables", sensor->initialize()))
		return NULL;

	cif_clock_enable();
	cif_enable();
	uint32_t height = sensor->width * CIF_CAMERA_ASPECT_HEIGHT / CIF_CAMERA_ASPECT_WIDTH;
	struct cif_window window = {
		.x = 0,
		.y = (sensor->height - height) / 2,
		.width = sensor->width,
		.height = height,
	};
	cif_configure_mbl420(&window);
	return sensor;
}
