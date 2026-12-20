#include <pmb887x.h>

#include "camera-board.h"
#include "camera.h"
#include "test.h"

#define CIF_CAMERA_ASPECT_WIDTH		4
#define CIF_CAMERA_ASPECT_HEIGHT	3

void cif_camera_get_window(const struct camera_sensor *sensor, struct cif_window *window) {
	uint32_t height = sensor->width * CIF_CAMERA_ASPECT_HEIGHT / CIF_CAMERA_ASPECT_WIDTH;
	*window = (struct cif_window) {
		.x = 0,
		.y = (sensor->height - height) / 2,
		.width = sensor->width,
		.height = height,
	};
}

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
	struct cif_window window;
	cif_camera_get_window(sensor, &window);
	struct cif_output output = {
		.width = CIF_FRAME_WIDTH,
		.height = CIF_FRAME_HEIGHT,
		.ctrl = CIF_CTRL_FORMAT_MBL420 | CIF_CTRL_PLANES_ONE,
	};
	cif_configure_output(&window, &output);
	return sensor;
}
