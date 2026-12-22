#include <pmb887x.h>

#include "camera/camera-sensor.h"
#include "s1d/common/s1d-camera.h"
#include "s1d/common/s1d.h"
#include "test.h"

#define ABSENT_ADDRESS 0x01U
#define REFERENCE_CLOCK_HZ 15000000U

static void test_absent_slave(void) {
	uint8_t data = 0;

	test_category("Absent slave");
	test_check("write fails", !camera_bus_write(ABSENT_ADDRESS, &data, sizeof(data)));
	test_check("read fails", !camera_bus_read(ABSENT_ADDRESS, 0, &data, sizeof(data)));
}

static uint32_t get_frame_time_ns(const struct camera_sensor *sensor, uint32_t clock_divider) {
	struct camera_sensor_timing timing;
	if (!sensor->set_clock_divider(clock_divider) || !sensor->get_timing(REFERENCE_CLOCK_HZ, &timing))
		return 0;
	return timing.frame_ns;
}

static void test_sensor(void) {
	uint32_t id = 0;

	test_category("Camera sensor");
	const struct camera_sensor *sensor = camera_sensor_detect(&id);
	if (!test_check("a known sensor answers after the failures", sensor != NULL)) {
		printf("# sensor ID 0x%08lX\n", id);
		return;
	}
	test_id_u32(sensor->name, sensor->id, id);
	test_check("sensor accepts its register table", sensor->initialize());
	uint32_t frame_ns = get_frame_time_ns(sensor, 1);
	test_check("written divider reads back", frame_ns != 0 && get_frame_time_ns(sensor, 4) / 4 == frame_ns);
}

int main(void) {
	test_start("S1D camera I2C");
	s1d_init();
	s1d_start();
	s1d_camera_start();

	test_absent_slave();
	test_sensor();
	s1d_camera_stop();
	return test_finish();
}
