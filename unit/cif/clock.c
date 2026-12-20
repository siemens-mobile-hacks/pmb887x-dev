#include <pmb887x.h>

#include "camera.h"
#include "cgu/clock.h"
#include "cif.h"
#include "test.h"

#define SETTLE_FRAMES		2
#define MIN_WRITTEN_PERCENT	98

static uint8_t frame[CIF_FRAME_SIZE + CIF_FRAME_GUARD] __attribute__((aligned(32)));

static uint32_t capture_written_percent(void) {
	uint32_t status;
	for (uint32_t i = 0; i < SETTLE_FRAMES; i++)
		cif_capture_single(frame, &status);
	if (!test_check("single capture completes a frame", cif_capture_single(frame, &status)))
		return 0;

	uint32_t written = cif_frame_count_written(frame);
	printf("# AHB_PER %lu Hz: written %lu of %u bytes\n", cpu_get_ahb_per_freq(), written, CIF_FRAME_SIZE);
	return written * 100 / CIF_FRAME_SIZE;
}

int main(void) {
	test_start("CIF clock test");
	test_category("Sensor");
	const struct camera_sensor *sensor = cif_camera_open();
	if (sensor == NULL)
		return test_finish();

	test_category("AHB_PER clock");
	test_check("sensor runs at the firmware pixel clock", sensor->set_clock_divider(1));
	uint32_t pll_written_percent = capture_written_percent();
	test_check("AHB_PER at fPLL / 2 keeps up with the pixel clock", pll_written_percent >= MIN_WRITTEN_PERCENT);

	cgu_pll_output_bypass();
	stopwatch_update();
	uint32_t bypass_written_percent = capture_written_percent();
	test_check(
		"AHB_PER at the bypassed fPLL / 2 loses part of the frame",
		bypass_written_percent > 0 && bypass_written_percent < MIN_WRITTEN_PERCENT
	);
	return test_finish();
}
