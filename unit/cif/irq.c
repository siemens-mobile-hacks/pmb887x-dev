#include <pmb887x.h>

#include "camera.h"
#include "cif.h"
#include "test.h"

#define MBL_LINES				16
#define WAIT_US					400000
#define EARLY_LINE_FIRST		10
#define EARLY_LINE_LAST			500
#define LINE_SAMPLE_LINES		100
#define LINE_PERIOD_TOLERANCE_PERCENT	3

static const struct cif_irq_line {
	const char *name;
	uint32_t source;
	uint32_t vic_irq;
} IRQ_LINES[] = {
	{ "MBL raises IRQ 138", CIF_IMSC_MBL, VIC_CIF_MBL_IRQ },
	{ "FRAME raises IRQ 139", CIF_IMSC_FRAME, VIC_CIF_FRAME_IRQ },
	{ "ERR raises IRQ 140", CIF_IMSC_ERR, VIC_CIF_ERR_IRQ },
};

static const uint32_t OUTPUT_HEIGHTS[] = { 240, 120, 32 };

static uint8_t frame[CIF_FRAME_SIZE] __attribute__((aligned(32)));

static uint32_t wait_vic_irq(void) {
	stopwatch_t start = stopwatch_get();
	while (stopwatch_elapsed_us(start) < WAIT_US) {
		test_watchdog_serve();
		uint32_t irq = VIC_IRQ_CON & VIC_IRQ_CON_NUM;
		if (irq != 0)
			return irq;
	}
	return 0;
}

static void test_irq_lines(void) {
	test_category("Interrupt lines");
	bool irq_was_disabled = cpu_enable_irq(false);
	for (uint32_t i = 0; i < ARRAY_SIZE(IRQ_LINES); i++)
		VIC_CON(IRQ_LINES[i].vic_irq) = 1;
	CIF_ERRIRQSM = CIF_ERRIRQSM_INPUT_END;
	cif_set_frame_buffer(frame);
	for (uint32_t i = 0; i < ARRAY_SIZE(IRQ_LINES); i++) {
		CIF_ERRIRQSC = CIF_ERRIRQSC_ALL;
		CIF_IMSC = IRQ_LINES[i].source;
		cif_start(CIF_CTRL_MODE_SINGLE);
		test_eq_u32(IRQ_LINES[i].name, IRQ_LINES[i].vic_irq, wait_vic_irq());
		CIF_IMSC = 0;
		cif_stop();
	}
	for (uint32_t i = 0; i < ARRAY_SIZE(IRQ_LINES); i++)
		VIC_CON(IRQ_LINES[i].vic_irq) = 0;
	CIF_ICR = CIF_ICR_ALL;
	CIF_ERRIRQSM = CIF_ERRIRQSM_OVERRUN | CIF_ERRIRQSM_UNK2;
	cpu_enable_irq(!irq_was_disabled);
}

static void test_mbl(const struct cif_window *window) {
	test_category("Macroblock lines");
	for (uint32_t i = 0; i < ARRAY_SIZE(OUTPUT_HEIGHTS); i++) {
		struct cif_output output = {
			.width = CIF_FRAME_WIDTH,
			.height = OUTPUT_HEIGHTS[i],
			.ctrl = CIF_CTRL_FORMAT_MBL420 | CIF_CTRL_PLANES_ONE,
		};
		cif_configure_output(window, &output);
		cif_set_frame_buffer(frame);
		struct cif_frame_events events;
		if (!test_check("single capture completes a frame", cif_run_frame(CIF_CTRL_MODE_SINGLE, &events)))
			return;
		printf("# output height %lu: %lu MBL interrupts\n", OUTPUT_HEIGHTS[i], events.mbl_count);
		test_eq_u32("one MBL per 16 output lines", OUTPUT_HEIGHTS[i] / MBL_LINES, events.mbl_count);
	}
	struct cif_output output = {
		.width = CIF_FRAME_WIDTH,
		.height = CIF_FRAME_HEIGHT,
		.ctrl = CIF_CTRL_FORMAT_MBL420 | CIF_CTRL_PLANES_ONE,
	};
	cif_configure_output(window, &output);
}

static void test_raw_status(void) {
	test_category("Raw status");
	CIF_IMSC = 0;
	cif_set_frame_buffer(frame);
	cif_start(CIF_CTRL_MODE_SINGLE);
	test_check("RIS reports the frame with every source masked", cif_wait_raw_status(CIF_RIS_FRAME, WAIT_US));
	test_eq_u32("RIS keeps MBL and FRAME", CIF_RIS_MBL | CIF_RIS_FRAME, CIF_RIS & (CIF_RIS_MBL | CIF_RIS_FRAME));
	test_eq_u32("MIS stays clear while masked", 0, CIF_MIS);
	CIF_ICR = CIF_ICR_ALL;
	CIF_IMSC = CIF_IMSC_MBL | CIF_IMSC_FRAME | CIF_IMSC_ERR;
}

static bool wait_line(uint32_t first, uint32_t last, uint32_t *line) {
	stopwatch_t start = stopwatch_get();
	while (stopwatch_elapsed_us(start) < WAIT_US) {
		test_watchdog_serve();
		*line = CIF_STAT & CIF_STAT_LINE;
		if (*line >= first && *line <= last)
			return true;
	}
	return false;
}

static void test_line_counter(const struct camera_sensor *sensor) {
	test_category("Input line counter");
	struct camera_sensor_timing timing;
	if (!test_check("sensor reports its timing", sensor->get_timing(cpu_get_clkout2_freq(), &timing)))
		return;
	cif_set_frame_buffer(frame);
	cif_start(CIF_CTRL_MODE_SINGLE);

	uint32_t first_line;
	uint32_t last_line;
	bool is_counting = wait_line(EARLY_LINE_FIRST, EARLY_LINE_LAST, &first_line);
	stopwatch_t start = stopwatch_get();
	is_counting = is_counting && wait_line(first_line + LINE_SAMPLE_LINES, UINT16_MAX, &last_line);
	uint32_t sample_ns = stopwatch_elapsed_ns(start);
	if (!test_check("LINE advances during the frame", is_counting))
		return;
	struct cif_frame_events events = { 0, 0 };
	test_check("the frame completes", cif_wait_frame_end(&events));

	uint32_t line_ns = sample_ns / (last_line - first_line);
	uint32_t tolerance_ns = timing.line_ns * LINE_PERIOD_TOLERANCE_PERCENT / 100;
	printf("# input line %lu ns, sensor line %lu ns\n", line_ns, timing.line_ns);
	test_check(
		"LINE counts sensor lines",
		test_u32_in_interval(line_ns, timing.line_ns - tolerance_ns, timing.line_ns + tolerance_ns)
	);
	test_eq_u32("LINE holds the sensor height after the frame", sensor->height, CIF_STAT & CIF_STAT_LINE);
}

static void test_input_end(void) {
	test_category("Error sources");
	cif_set_frame_buffer(frame);
	CIF_ERRIRQSM = 0;
	CIF_ERRIRQSC = CIF_ERRIRQSC_ALL;
	struct cif_frame_events events;
	cif_run_frame(CIF_CTRL_MODE_SINGLE, &events);
	test_eq_u32("INPUT_END is latched without its mask", CIF_ERRIRQSS_INPUT_END, CIF_ERRIRQSS);
	test_eq_u32("a masked source raises no ERR", 0, events.ris & CIF_RIS_ERR);
	CIF_ERRIRQSC = CIF_ERRIRQSC_INPUT_END;
	test_eq_u32("ERRIRQSC clears the source", 0, CIF_ERRIRQSS);

	CIF_ERRIRQSM = CIF_ERRIRQSM_INPUT_END;
	cif_run_frame(CIF_CTRL_MODE_SINGLE, &events);
	test_eq_u32("an unmasked source raises ERR", CIF_RIS_ERR, events.ris & CIF_RIS_ERR);
	CIF_ERRIRQSM = CIF_ERRIRQSM_OVERRUN | CIF_ERRIRQSM_UNK2;
	CIF_ERRIRQSC = CIF_ERRIRQSC_ALL;
	CIF_ICR = CIF_ICR_ALL;
}

int main(void) {
	test_start("CIF interrupt test");
	test_category("Sensor");
	const struct camera_sensor *sensor = cif_camera_open();
	if (sensor == NULL)
		return test_finish();

	struct cif_window window;
	cif_camera_get_window(sensor, &window);
	test_irq_lines();
	test_mbl(&window);
	test_raw_status();
	test_line_counter(sensor);
	test_input_end();
	return test_finish();
}
