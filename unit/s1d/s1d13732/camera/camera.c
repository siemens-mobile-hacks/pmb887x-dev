#include <pmb887x.h>

#include "camera/camera-sensor.h"
#include "s1d/common/jpeg-file.h"
#include "s1d/common/s1d-camera.h"
#include "s1d/common/s1d.h"
#include "s1d/s1d13732/common/s1d13732-capture.h"
#include "s1d/s1d13732/common/s1d13732-host.h"
#include "s1d/s1d13732/common/s1d13732-jpeg.h"
#include "test.h"

#define FRAME_TIMEOUT_MS 1000U
#define SYSTEM_CLOCK_HZ 59965440U
#define SLOW_CLOCK_DIVIDER 6U
#define CLOCK_DIVIDER 4U
#define SENSOR_CLOCK_DIVIDER_MAX 8U
#define SENSOR_LINE_MIN_NS 100000U
#define EXPOSURE_ROWS 64U
#define UNSCALED_WIDTH 128U
#define UNSCALED_HEIGHT 64U
#define PERIOD_TOLERANCE_PERCENT 1U
#define OUTPUT_ADDRESS 0x2000U
#define GUARD_WORDS 1024U
/* Full luma with zero chroma, a colour that no camera pixel has. */
#define UNTOUCHED 0xFF00U
#define SNAPSHOT_SCALE 8U
#define SNAPSHOT_FIFO_SIZE 0x8000U
#define SEGMENT_HEADER_SIZE 4U
#define YRC_MODE (S1D13732_YRC_MODE_BYPASS_EN | S1D13732_YRC_MODE_OUTPUT_DATA_FORMAT)
#define RESIZE_SCALED (S1D13732_VIEW_RESIZE_CTRL_EN | S1D13732_VIEW_RESIZE_CTRL_INDEPENDENT_H_V_SCALING)

struct output_region {
	uint32_t written;
	uint32_t outside;
};

static uint16_t word_buffer[SNAPSHOT_FIFO_SIZE / sizeof(uint16_t)];

static bool wait_status(uint16_t mask, uint16_t value) {
	stopwatch_t start = stopwatch_get();
	while ((s1d13732_register_read(S1D13732_CAMERA_STATUS) & mask) != value) {
		if (stopwatch_elapsed_ms(start) >= FRAME_TIMEOUT_MS)
			return false;
		test_watchdog_serve();
	}
	return true;
}

static bool is_vsync_active(void) {
	return s1d13732_register_read(S1D13732_CAMERA_STATUS) & S1D13732_CAMERA_STATUS_VSYNC;
}

#ifdef GPIO_CIF_VSYNC
static bool is_vsync_pin_active(void) {
	return gpio_get(GPIO_CIF_VSYNC);
}
#endif

static bool wait_level(bool (*is_active)(void), bool level) {
	stopwatch_t start = stopwatch_get();
	while (is_active() != level) {
		if (stopwatch_elapsed_ms(start) >= FRAME_TIMEOUT_MS)
			return false;
	}
	return true;
}

static uint32_t measure_period_us(bool (*is_active)(void)) {
	if (!wait_level(is_active, false) || !wait_level(is_active, true))
		return 0;
	test_watchdog_reset();
	stopwatch_t start = stopwatch_get();
	if (!wait_level(is_active, false) || !wait_level(is_active, true))
		return 0;
	return stopwatch_elapsed_us(start);
}

static bool is_period_near(uint32_t period_us, uint32_t expected_us) {
	uint32_t tolerance_us = expected_us * PERIOD_TOLERANCE_PERCENT / 100;
	printf("# frame period: expected %lu us, actual %lu us\n", expected_us, period_us);
	return test_u32_in_interval(period_us, expected_us - tolerance_us, expected_us + tolerance_us);
}

static uint32_t measure_divided_period_us(uint32_t clock_divider) {
	s1d13732_register_write(S1D13732_CAMERA_1_CLK, clock_divider - 1);
	return measure_period_us(is_vsync_active);
}

static void test_frame_period(const struct camera_sensor *sensor) {
	struct camera_sensor_timing timing;

	test_category("Frame synchronization");
	uint32_t slow_period_us = measure_divided_period_us(SLOW_CLOCK_DIVIDER);
	uint32_t period_us = measure_divided_period_us(CLOCK_DIVIDER);
	uint32_t expected_slow_us = period_us * SLOW_CLOCK_DIVIDER / CLOCK_DIVIDER;
	test_check("sensor clock follows the divider", period_us != 0 && is_period_near(slow_period_us, expected_slow_us));
	bool known = sensor->get_timing(SYSTEM_CLOCK_HZ / CLOCK_DIVIDER, &timing);
	bool valid = known && is_period_near(period_us, timing.frame_ns / 1000);
	test_check("sensor clock is the divided system clock", valid);
#ifdef GPIO_CIF_VSYNC
	gpio_init_input(GPIO_CIF_VSYNC, GPIO_IS_NONE, GPIO_PS_MANUAL, GPIO_PDPU_NONE, GPIO_ENAQ_OFF);
	test_check("CPU input follows VSYNC", is_period_near(measure_period_us(is_vsync_pin_active), period_us));
#endif
}

static bool capture_stop(void) {
	s1d13732_register_write(S1D13732_CAMERA_CTRL, S1D13732_CAMERA_CTRL_FRAME_CAPTURE_STOP);
	return wait_status(S1D13732_CAMERA_STATUS_FRAME_CAPTURE_BUSY_STATUS, 0);
}

static bool frame_configure(uint16_t mode) {
	bool stopped = capture_stop();
	s1d13732_register_update(S1D13732_CAMERA_MODE, S1D13732_CAMERA_MODE_CLK_MODULE_EN, 0);
	s1d13732_register_write(S1D13732_CAMERA_FRAME, mode);
	s1d13732_register_update(S1D13732_CAMERA_MODE, 0, S1D13732_CAMERA_MODE_CLK_MODULE_EN);
	s1d13732_register_write(S1D13732_CAMERA_CTRL, S1D13732_CAMERA_CTRL_FRAME_INT_STATUS_CLEAR);
	return stopped && capture_stop();
}

static void test_capture_status(void) {
	uint16_t started = S1D13732_CAMERA_STATUS_FRAME_CAPTURE_START_STOP_FLAG;
	uint16_t busy = S1D13732_CAMERA_STATUS_FRAME_CAPTURE_BUSY_STATUS;

	test_category("Capture control");
	test_check("continuous mode", frame_configure(0));
	s1d13732_register_write(S1D13732_CAMERA_CTRL, S1D13732_CAMERA_CTRL_FRAME_CAPTURE_START);
	test_check("start is flagged", wait_status(started | busy, started));
	test_check("capture begins with a frame", wait_status(started | busy, started | busy));
	test_check("frame ends", wait_level(is_vsync_active, false) && wait_level(is_vsync_active, true));
	test_eq_u32("capture goes on", started | busy, s1d13732_register_read(S1D13732_CAMERA_STATUS) & (started | busy));
	test_check("stop ends the capture", capture_stop());

	test_check("single frame mode", frame_configure(S1D13732_CAMERA_FRAME_SINGLE_FRAME_CAPTURE_EN));
	s1d13732_register_write(S1D13732_CAMERA_CTRL, S1D13732_CAMERA_CTRL_FRAME_CAPTURE_START);
	test_check("single capture begins", wait_status(started | busy, started | busy));
	test_check("single capture ends by itself", wait_status(started | busy, 0));
}

static void test_capture_interrupt(void) {
	uint16_t flag = S1D13732_CAMERA_STATUS_FRAME_CAPTURE_INT_STATUS;

	test_category("Capture interrupt");
	bool stopped = frame_configure(
		S1D13732_CAMERA_FRAME_SINGLE_FRAME_CAPTURE_EN | S1D13732_CAMERA_FRAME_CAPTURE_INT_STATUS_ALWAYS_ACTIVE |
			S1D13732_CAMERA_FRAME_CAPTURE_INT_EN
	);
	test_check("single frame mode with the interrupt", stopped);
	gpio_init_input(GPIO_CIF_INT, GPIO_IS_NONE, GPIO_PS_MANUAL, GPIO_PDPU_NONE, GPIO_ENAQ_OFF);
	s1d13732_register_write(S1D13732_INT_CTRL_0, S1D13732_INT_CTRL_0_CAMERA_INT_EN);
	test_eq_u32("flag is clear before the capture", 0, s1d13732_register_read(S1D13732_CAMERA_STATUS) & flag);
	test_check("line is idle", !gpio_get(GPIO_CIF_INT));
	s1d13732_register_write(S1D13732_CAMERA_CTRL, S1D13732_CAMERA_CTRL_FRAME_CAPTURE_START);
	test_check("captured frame sets the flag", wait_status(flag, flag));
	test_eq_u32("interrupt source", S1D13732_INT_STATUS_CAMERA_INT_STATUS, s1d13732_register_read(S1D13732_INT_STATUS));
	test_check("line is active", gpio_get(GPIO_CIF_INT));
	test_check("capture ends", wait_status(S1D13732_CAMERA_STATUS_FRAME_CAPTURE_BUSY_STATUS, 0));
	s1d13732_register_write(S1D13732_CAMERA_CTRL, S1D13732_CAMERA_CTRL_FRAME_INT_STATUS_CLEAR);
	test_eq_u32("flag is cleared", 0, s1d13732_register_read(S1D13732_CAMERA_STATUS) & flag);
	test_check("line is released", !gpio_get(GPIO_CIF_INT));
	s1d13732_register_write(S1D13732_INT_CTRL_0, 0);
}

static void memory_clear(uint32_t address, uint32_t words) {
	for (uint32_t i = 0; i < GUARD_WORDS; i++)
		word_buffer[i] = UNTOUCHED;
	for (uint32_t offset = 0; offset < words; offset += GUARD_WORDS) {
		s1d_memory_write(address + offset * sizeof(uint16_t), word_buffer, GUARD_WORDS * sizeof(uint16_t));
		test_watchdog_serve();
	}
}

static struct output_region output_scan(uint32_t words, uint32_t first, uint32_t count) {
	struct output_region region = { 0 };
	for (uint32_t offset = 0; offset < words; offset += GUARD_WORDS) {
		s1d_memory_read(offset * sizeof(uint16_t), word_buffer, GUARD_WORDS * sizeof(uint16_t));
		for (uint32_t i = 0; i < GUARD_WORDS; i++) {
			if (word_buffer[i] == UNTOUCHED)
				continue;
			if (offset + i >= first && offset + i < first + count) {
				region.written++;
			} else {
				region.outside++;
			}
		}
		test_watchdog_serve();
	}
	return region;
}

static void view_configure(struct s1d13732_capture_window window, uint32_t scale) {
	bool is_scaled = scale > 1;
	uint16_t mode = is_scaled ? S1D13732_VIEW_RESIZE_OP_1_VALUE_REDUCTION : S1D13732_VIEW_RESIZE_OP_1_VALUE_NONE;
	s1d13732_register_write(S1D13732_YRC_MODE, YRC_MODE | S1D13732_YRC_MODE_RESET);
	s1d13732_register_write(S1D13732_VIEW_RESIZE_CTRL, RESIZE_SCALED);
	s1d13732_register_write(S1D13732_VIEW_RESIZE_START_X_POS, window.x);
	s1d13732_register_write(S1D13732_VIEW_RESIZE_START_Y_POS, window.y);
	s1d13732_register_write(S1D13732_VIEW_RESIZE_END_X_POS, window.x + window.width - 1);
	s1d13732_register_write(S1D13732_VIEW_RESIZE_END_Y_POS, window.y + window.height - 1);
	s1d13732_register_write(
		S1D13732_VIEW_RESIZE_OP_0,
		(scale << S1D13732_VIEW_RESIZE_OP_0_H_SCALING_RATE_SHIFT) |
			(scale << S1D13732_VIEW_RESIZE_OP_0_V_SCALING_RATE_SHIFT)
	);
	s1d13732_register_write(S1D13732_VIEW_RESIZE_OP_1, mode);
	s1d13732_register_write(S1D13732_YRC_WRITE_START_ADDR_0_0, OUTPUT_ADDRESS);
	s1d13732_register_write(S1D13732_YRC_WRITE_START_ADDR_0_1, 0);
	s1d13732_register_write(S1D13732_YRC_MODE, YRC_MODE);
	s1d13732_register_write(S1D13732_VIEW_RESIZE_CTRL, RESIZE_SCALED | S1D13732_VIEW_RESIZE_CTRL_SW_RESET);
}

static void test_view(const struct camera_sensor *sensor) {
	uint16_t width = sensor->width;
	uint16_t height = sensor->height;
	const struct {
		const char *name;
		struct s1d13732_capture_window window;
		uint32_t scale;
	} cases[] = {
		{ "full frame scaled by 1/8", { 0, 0, width, height }, 8 },
		{ "window scaled by 1/4", { width / 4, height / 4, width / 2, height / 2 }, 4 },
		{
			"window without scaling",
			{ (width - UNSCALED_WIDTH) / 2, (height - UNSCALED_HEIGHT) / 2, UNSCALED_WIDTH, UNSCALED_HEIGHT },
			1,
		},
	};

	test_category("Frame in the display memory");
	for (uint32_t i = 0; i < ARRAY_SIZE(cases); i++) {
		uint32_t count = (cases[i].window.width / cases[i].scale) * (cases[i].window.height / cases[i].scale);
		uint32_t words = OUTPUT_ADDRESS / 2 + count + GUARD_WORDS;
		bool stopped = frame_configure(S1D13732_CAMERA_FRAME_SINGLE_FRAME_CAPTURE_EN);
		memory_clear(0, words);
		view_configure(cases[i].window, cases[i].scale);
		s1d13732_register_write(S1D13732_CAMERA_CTRL, S1D13732_CAMERA_CTRL_FRAME_CAPTURE_START);
		bool complete = stopped && wait_status(S1D13732_CAMERA_STATUS_FRAME_CAPTURE_START_STOP_FLAG, 0) &&
			wait_status(S1D13732_CAMERA_STATUS_FRAME_CAPTURE_BUSY_STATUS, 0);
		struct output_region region = output_scan(words, OUTPUT_ADDRESS / 2, count);
		test_eq_u32(cases[i].name, count, complete ? region.written : 0);
		test_eq_u32("memory around the frame is untouched", 0, region.outside);
	}
	s1d13732_register_write(S1D13732_VIEW_RESIZE_CTRL, 0);
}

static uint8_t stream_byte(uint32_t offset) {
	return word_buffer[offset / 2] >> (offset % 2 * 8);
}

static uint16_t stream_word(uint32_t offset) {
	return (stream_byte(offset) << 8) | stream_byte(offset + 1);
}

static uint32_t find_segment(uint16_t marker, uint32_t size) {
	uint32_t offset = 2;
	while (offset + SEGMENT_HEADER_SIZE <= size && stream_word(offset) != marker) {
		if (stream_byte(offset) != 0xFF || stream_word(offset) == JPEG_MARKER_SOS)
			return 0;
		offset += stream_word(offset + 2) + 2;
	}
	return offset + SEGMENT_HEADER_SIZE <= size ? offset : 0;
}

static void test_snapshot(const struct camera_sensor *sensor) {
	struct s1d13732_capture_window full_frame = { 0, 0, sensor->width, sensor->height };
	struct s1d13732_jpeg_frame frame = {
		.mode = S1D13732_JPEG_CODEC_OP_MODE_YUV_FORMAT_YUV422,
		.width = sensor->width / SNAPSHOT_SCALE,
		.height = sensor->height / SNAPSHOT_SCALE,
	};
	uint16_t output_flag = S1D13732_JPEG_RAW_STATUS_FLAG_CODEC_FILE_OUT_STATUS;

	test_category("JPEG snapshot");
	bool stopped = frame_configure(S1D13732_CAMERA_FRAME_SINGLE_FRAME_CAPTURE_EN);
	memory_clear(S1D13732_JPEG_FIFO_ADDRESS, SNAPSHOT_FIFO_SIZE / sizeof(uint16_t));
	s1d13732_capture_init();
	s1d13732_register_write(S1D13732_GLOBAL_RESIZE_CTRL, 0);
	s1d13732_capture_configure(sensor->width, sensor->height, full_frame);
	s1d13732_capture_set_scaling(SNAPSHOT_SCALE, SNAPSHOT_SCALE, S1D13732_CAPTURE_RESIZE_OP_1_VALUE_REDUCTION);
	s1d13732_jpeg_encoder_configure(&frame);
	s1d13732_jpeg_encoder_load_quant(JPEG_QUANT[0], JPEG_QUANT[1]);
	bool started = stopped && s1d13732_jpeg_encoder_start(SNAPSHOT_FIFO_SIZE, 0);
	s1d13732_register_write(S1D13732_JPEG_CODE_START_STOP_CTRL, S1D13732_JPEG_CODE_START_STOP_CTRL_START);
	s1d13732_register_write(S1D13732_CAMERA_CTRL, S1D13732_CAMERA_CTRL_FRAME_CAPTURE_START);
	bool complete = started && wait_status(S1D13732_CAMERA_STATUS_FRAME_CAPTURE_START_STOP_FLAG, 0) &&
		wait_status(S1D13732_CAMERA_STATUS_FRAME_CAPTURE_BUSY_STATUS, 0) &&
		s1d13732_jpeg_wait_register(S1D13732_JPEG_CODEC_OP_STATUS, S1D13732_JPEG_CODEC_OP_STATUS_BUSY, 0) &&
		s1d13732_jpeg_wait_register(S1D13732_JPEG_RAW_STATUS_FLAG, output_flag, 0);
	s1d13732_register_write(S1D13732_JPEG_CODE_START_STOP_CTRL, 0);
	uint32_t size = s1d13732_jpeg_encoder_get_size();
	printf("# snapshot size %lu bytes\n", size);
	if (!test_check("frame is encoded", complete && size >= SEGMENT_HEADER_SIZE && size <= SNAPSHOT_FIFO_SIZE))
		return;

	s1d_memory_read(S1D13732_JPEG_FIFO_ADDRESS, word_buffer, SNAPSHOT_FIFO_SIZE);
	test_eq_u32("start of image", JPEG_MARKER_SOI, stream_word(0));
	uint32_t frame_header = find_segment(JPEG_MARKER_SOF0, size);
	test_eq_u32("height", frame.height, frame_header ? stream_word(frame_header + 5) : 0);
	test_eq_u32("width", frame.width, frame_header ? stream_word(frame_header + 7) : 0);
	test_check("scan follows the headers", find_segment(JPEG_MARKER_SOS, size) != 0);
	test_eq_u32("end of image", JPEG_MARKER_EOI, stream_word(size - 2));
}

/* The S1D13732 loses pixels when a 1280-pixel line takes 61 us; 123 us is enough. */
static bool sensor_configure_clock(const struct camera_sensor *sensor) {
	struct camera_sensor_timing timing;
	for (uint32_t divider = 1; divider <= SENSOR_CLOCK_DIVIDER_MAX; divider++) {
		if (!sensor->set_clock_divider(divider) || !sensor->get_timing(SYSTEM_CLOCK_HZ / CLOCK_DIVIDER, &timing))
			return false;
		if (timing.line_ns >= SENSOR_LINE_MIN_NS)
			return true;
	}
	return false;
}

static const struct camera_sensor *sensor_open(void) {
	uint32_t id = 0;

	test_category("Camera sensor");
	const struct camera_sensor *sensor = camera_sensor_detect(&id);
	if (!test_check("a known sensor answers on the camera bus", sensor != NULL)) {
		printf("# sensor ID 0x%08lX\n", id);
		return NULL;
	}
	test_id_u32(sensor->name, sensor->id, id);
	bool ready = sensor->initialize() && sensor->set_fixed_exposure(EXPOSURE_ROWS) && sensor_configure_clock(sensor);
	return test_check("sensor is configured", ready) ? sensor : NULL;
}

int main(void) {
	test_start("S1D13732 camera");
	s1d_init();
	s1d_start();
	s1d13732_register_write(S1D13732_CAMERA_1_SIGNAL, S1D13732_CAMERA_1_SIGNAL_YUV_DATA_FORMAT_YUYV);
	s1d_camera_start();

	const struct camera_sensor *sensor = sensor_open();
	if (sensor != NULL) {
		test_frame_period(sensor);
		test_capture_status();
		test_capture_interrupt();
		test_view(sensor);
		test_snapshot(sensor);
	}
	s1d_camera_stop();
	return test_finish();
}
