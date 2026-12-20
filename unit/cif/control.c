#include <pmb887x.h>
#include <string.h>

#include "camera.h"
#include "cif.h"
#include "test.h"

#define FILL					0x5A
#define IDLE_WAIT_US			250000
#define PREPARE_FRAMES			2
#define PIN_SAMPLES				4096
#define PIN_SAMPLE_DELAY_STEPS	7
#define END_ADDR_MASK			0xFFFF
#define END_OUT_WIDTH			64
#define END_OUT_HEIGHT			32
#define END_BASE_STEP			0x40
#define END_CHROMA_OFFSET		0x4000
#define END_ADDR_BYTES_PER_PIXEL		2
#define END_ADDR_YCBCR444_BYTES_PER_PIXEL	4

static uint8_t frames[2][CIF_FRAME_SIZE] __attribute__((aligned(32)));

static uint32_t count_written(const uint8_t *buffer) {
	uint32_t written = 0;
	for (uint32_t i = 0; i < CIF_FRAME_SIZE; i++)
		written += buffer[i] != FILL;
	return written;
}

static void test_stop(void) {
	test_category("Stop");
	cif_set_frame_buffer(frames[0]);
	struct cif_frame_events events;
	cif_run_frame(CIF_CTRL_MODE_CONTINUOUS, &events);
	CIF_ICR = CIF_ICR_ALL;
	test_check("the next frame starts", cif_wait_raw_status(CIF_RIS_MBL, IDLE_WAIT_US));
	CIF_CTRL = (CIF_CTRL & ~CIF_CTRL_MODE) | CIF_CTRL_MODE_STOP;
	test_check("STOP lets the frame in progress complete", cif_wait_raw_status(CIF_RIS_FRAME, IDLE_WAIT_US));
	test_check("STOP ends the capture after that frame", cif_stop());
	CIF_ICR = CIF_ICR_ALL;
	test_check("no frame follows STOP", !cif_wait_raw_status(CIF_RIS_FRAME, IDLE_WAIT_US));
}

static void test_continuous(void) {
	test_category("Continuous capture");
	memset(frames, FILL, sizeof(frames));
	cif_set_frame_buffer(frames[0]);
	struct cif_frame_events events;
	test_check("continuous capture delivers a frame", cif_run_frame(CIF_CTRL_MODE_CONTINUOUS, &events));
	cif_set_frame_buffer(frames[1]);
	events = (struct cif_frame_events) { 0, 0 };
	test_check("continuous capture delivers the next frame", cif_wait_frame_end(&events));
	test_eq_u32("MODE stays CONTINUOUS", CIF_CTRL_MODE_CONTINUOUS, CIF_CTRL & CIF_CTRL_MODE);
	cif_stop();
	test_check("the first frame goes to the first buffer", count_written(frames[0]) > CIF_FRAME_SIZE / 2);
	test_check("a buffer set after FRAME takes the next frame", count_written(frames[1]) > CIF_FRAME_SIZE / 2);
}

static void test_prepare_mode(void) {
	test_category("Prepare");
	memset(frames[0], FILL, sizeof(frames[0]));
	cif_set_frame_buffer(frames[0]);
	CIF_ERRIRQSC = CIF_ERRIRQSC_ALL;
	struct cif_frame_events events;
	bool is_running = cif_run_frame(CIF_CTRL_MODE_PREPARE, &events);
	for (uint32_t i = 1; is_running && i < PREPARE_FRAMES; i++) {
		events = (struct cif_frame_events) { 0, 0 };
		is_running = cif_wait_frame_end(&events);
	}
	cif_stop();
	test_check("PREPARE raises FRAME every frame", is_running);
	test_eq_u32("PREPARE writes nothing", 0, count_written(frames[0]));
	test_eq_u32("PREPARE latches no INPUT_END", 0, CIF_ERRIRQSS & CIF_ERRIRQSS_INPUT_END);
}

static void test_end_address(const struct cif_window *window) {
	test_category("End address");
	static const struct cif_end_case {
		const char *name;
		uint32_t ctrl;
		uint32_t bytes_per_pixel;
	} CASES[] = {
		{ "END_ADDR after MBL420", CIF_CTRL_FORMAT_MBL420 | CIF_CTRL_PLANES_ONE, END_ADDR_BYTES_PER_PIXEL },
		{
			"END_ADDR after YCBCR444",
			CIF_CTRL_FORMAT_YCBCR444 | CIF_CTRL_PLANES_ONE,
			END_ADDR_YCBCR444_BYTES_PER_PIXEL
		},
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		struct cif_output output = { .width = END_OUT_WIDTH, .height = END_OUT_HEIGHT, .ctrl = CASES[i].ctrl };
		cif_configure_output(window, &output);
		uint32_t offset = i * END_BASE_STEP;
		uint32_t base = (uint32_t) frames[0] + offset;
		cif_set_buffers(base, base + END_CHROMA_OFFSET, base + END_CHROMA_OFFSET, sizeof(frames[0]) - offset);
		struct cif_frame_events events;
		cif_run_frame(CIF_CTRL_MODE_SINGLE, &events);
		uint32_t frame_bytes = END_OUT_WIDTH * END_OUT_HEIGHT * CASES[i].bytes_per_pixel;
		uint32_t expected = (base + frame_bytes - 1) & END_ADDR_MASK;
		test_eq_u32(CASES[i].name, expected, CIF_END_ADDR & END_ADDR_MASK);
	}
	struct cif_output output = {
		.width = CIF_FRAME_WIDTH,
		.height = CIF_FRAME_HEIGHT,
		.ctrl = CIF_CTRL_FORMAT_MBL420 | CIF_CTRL_PLANES_ONE,
	};
	cif_configure_output(window, &output);
}

static void test_input_gates(void) {
	test_category("Input gates");
	cif_set_frame_buffer(frames[0]);
	uint32_t input = CIF_INPUT_CONFIG;
	CIF_INPUT_CONFIG = input & ~CIF_INPUT_CONFIG_EN;
	cif_start(CIF_CTRL_MODE_SINGLE);
	test_check("EN = 0 stops the capture", !cif_wait_raw_status(CIF_RIS_FRAME, IDLE_WAIT_US));
	CIF_INPUT_CONFIG = input;
	test_check("EN = 1 resumes it", cif_wait_raw_status(CIF_RIS_FRAME, IDLE_WAIT_US));

	CIF_UNK10 = CIF_UNK10_INPUT_OFF;
	test_eq_u32("INPUT_OFF clears INPUT_PINS", 0, CIF_INPUT_PINS);
	cif_start(CIF_CTRL_MODE_SINGLE);
	test_check("INPUT_OFF stops the capture", !cif_wait_raw_status(CIF_RIS_FRAME, IDLE_WAIT_US));
	CIF_UNK10 = 0;
	test_check("clearing INPUT_OFF resumes it", cif_wait_raw_status(CIF_RIS_FRAME, IDLE_WAIT_US));
	cif_stop();
	CIF_ICR = CIF_ICR_ALL;
}

static void test_input_pins(void) {
	test_category("Input pins");
	uint32_t pclk_high = 0;
	uint32_t data_or = 0;
	uint32_t data_and = CIF_INPUT_PINS_D;
	/* A varying delay keeps the samples from locking to the PCLK phase. */
	for (uint32_t i = 0; i < PIN_SAMPLES; i++) {
		test_spin(i % PIN_SAMPLE_DELAY_STEPS);
		uint32_t pins = CIF_INPUT_PINS;
		pclk_high += (pins & CIF_INPUT_PINS_PCLK) != 0;
		data_or |= pins & CIF_INPUT_PINS_D;
		data_and &= pins & CIF_INPUT_PINS_D;
	}
	printf("# PCLK high in %lu of %u samples\n", pclk_high, PIN_SAMPLES);
	test_check("INPUT_PINS follows the running PCLK", pclk_high > 0 && pclk_high < PIN_SAMPLES);
	test_check("INPUT_PINS follows the data pins", data_or != data_and);
}

int main(void) {
	test_start("CIF control test");
	test_category("Sensor");
	const struct camera_sensor *sensor = cif_camera_open();
	if (sensor == NULL)
		return test_finish();

	struct cif_window window;
	cif_camera_get_window(sensor, &window);
	test_stop();
	test_continuous();
	test_prepare_mode();
	test_end_address(&window);
	test_input_gates();
	test_input_pins();
	return test_finish();
}
