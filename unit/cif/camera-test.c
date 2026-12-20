#include <pmb887x.h>

#include "camera.h"
#include "cif.h"
#include "test.h"

#define MIN_WRITTEN_PERCENT				98
#define FRAME_PERIOD_TOLERANCE_PERCENT	1
#define SETTLE_FRAMES					2
#define MEASURED_FRAMES					4
#define EXPOSURE_SETTLE_FRAMES			16

static const uint32_t CLOCK_DIVIDERS[] = { 1, 4 };

static uint8_t frame[CIF_FRAME_SIZE + CIF_FRAME_GUARD] __attribute__((aligned(32)));

static void settle(uint32_t frames) {
	uint32_t status;
	for (uint32_t i = 0; i < frames; i++)
		cif_capture_single(frame, &status);
}

static void test_photo(void) {
	test_category("Photo");
	settle(EXPOSURE_SETTLE_FRAMES);
	uint32_t status;
	if (!test_check("single capture completes a frame", cif_capture_single(frame, &status)))
		return;
	test_eq_u32("single capture returns to STOP", CIF_CTRL_MODE_STOP, CIF_CTRL & CIF_CTRL_MODE);
	test_eq_u32("capture is no longer busy", 0, CIF_STAT & CIF_STAT_BUSY);
	test_eq_u32("no error during the frame", 0, status & CIF_MIS_ERROR);

	uint32_t written = cif_frame_count_written(frame);
	printf("# written %lu of %u bytes\n", written, CIF_FRAME_SIZE);
	test_check("frame fills the buffer", written * 100 >= CIF_FRAME_SIZE * MIN_WRITTEN_PERCENT);
	test_check("CIF stops writing at the buffer size", cif_frame_guard_is_intact(frame));
	cif_frame_upload("cif-camera-photo", frame);
}

static void test_frame_period(const struct camera_sensor *sensor) {
	test_category("Frame period");
	for (uint32_t i = 0; i < ARRAY_SIZE(CLOCK_DIVIDERS); i++) {
		uint32_t divider = CLOCK_DIVIDERS[i];
		uint32_t expected_ns;
		bool is_set = sensor->set_clock_divider(divider) &&
			sensor->get_frame_period_ns(cpu_get_clkout2_freq(), &expected_ns);
		if (!test_check("sensor accepts the clock divider", is_set))
			return;
		settle(SETTLE_FRAMES);

		uint32_t shortest_us;
		uint32_t longest_us;
		bool is_measured = cif_measure_frame_interval(frame, MEASURED_FRAMES, &shortest_us, &longest_us);
		uint32_t expected_us = expected_ns / NS_PER_US;
		uint32_t tolerance_us = expected_us * FRAME_PERIOD_TOLERANCE_PERCENT / 100;
		printf("# pixel clock divider %lu: expected %lu us, measured %lu..%lu us\n", divider, expected_us,
			shortest_us, longest_us);
		test_check("continuous capture delivers every frame", is_measured);
		test_check(
			"frame period follows the sensor clock",
			test_u32_in_interval(shortest_us, expected_us - tolerance_us, expected_us + tolerance_us) &&
				test_u32_in_interval(longest_us, expected_us - tolerance_us, expected_us + tolerance_us)
		);
	}
}

int main(void) {
	test_start("CIF camera test");
	test_category("Sensor");
	const struct camera_sensor *sensor = cif_camera_open();
	if (sensor == NULL)
		return test_finish();

	test_photo();
	test_frame_period(sensor);
	return test_finish();
}
