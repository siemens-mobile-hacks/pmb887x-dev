#include <pmb887x.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "ati/common/camera.h"
#include "test.h"

#define VCLK_KHZ (ATI_BOARD_REFERENCE_KHZ * 4U)
#define TICK_US 1000U
#define TOLERANCE_US 1500U
#define WIDTH_TOLERANCE_US 600U
#define PULSES_MAX 12U
#define FRAMES_MAX 12U
#define RUN_US 300000U
#define LONG_RUN_US 600000U
#define TRIGGER_STEP_US 100000U
#define TRIGGER_EDGES 4U
#define PLANE_WIDTH 64U
#define PLANE_LINES 16U
#define PLANE_PITCH 128U
#define PLANE 0x111000U
#define PIN_FLASH_LOW 3U
#define PIN_FLASH_A 17U
#define PIN_FLASH_B 18U
#define PIN_TRIGGER 19U
#define TICKS_BY_DEFAULT { .main_width = 10, .main_delay = 3, .main_pulses = 1 }

struct flash {
	uint32_t control;
	uint32_t main_width;
	uint32_t main_pause;
	uint32_t main_delay;
	uint32_t main_pulses;
	uint32_t pre_width;
	uint32_t pre_pause;
	uint32_t pre_delay;
	uint32_t pre_pulses;
	uint32_t pin;
	bool is_active_low;
	bool is_one_frame;
};

struct pulse {
	uint32_t start_us;
	uint32_t width_us;
};

struct flash_log {
	struct pulse pulses[PULSES_MAX];
	uint32_t pulse_count;
	uint32_t frames_us[FRAMES_MAX];
	uint32_t frame_count;
	uint32_t pin;
	bool is_active_low;
	bool is_on;
	uint32_t last_frame;
	stopwatch_t started;
};

static uint32_t frame_period_us;

static uint32_t get_pin_mask(uint32_t pin) {
	return BIT(pin - 16);
}

static bool is_pin_high(uint32_t pin) {
	if (pin == PIN_FLASH_LOW)
		return (ati_mm_read(W218X_GPIO_CNTL2) & BIT(PIN_FLASH_LOW)) != 0;
	return ((ati_mm_read(W218X_GPIO_CNTL4) & W218X_GPIO_CNTL4_GIO2_IN) & get_pin_mask(pin)) != 0;
}

static void set_trigger_pin(bool is_high) {
	uint32_t outputs = get_pin_mask(PIN_FLASH_A) | get_pin_mask(PIN_FLASH_B) | get_pin_mask(PIN_TRIGGER);
	ati_mm_write(W218X_GPIO_DATA2, (outputs << W218X_GPIO_DATA2_GIO2_OE_SHIFT) |
		((is_high ? get_pin_mask(PIN_TRIGGER) : 0) << W218X_GPIO_DATA2_GIO2_OUT_SHIFT));
	ati_mm_write(W218X_GPIO_CNTL3, outputs << W218X_GPIO_CNTL3_GIO2_SCHMEN_SHIFT);
}

static uint32_t get_frame(void) {
	return ati_mm_read(W218X_RTDMA_VIP_STA_ACK) & W218X_RTDMA_VIP_STA_ACK_FRAME_COUNT;
}

static void start_capture(bool is_one_frame) {
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, 0);
	ati_mm_update(W218X_RBBM_SOFT_RESET, 0, W218X_RBBM_SOFT_RESET_VIP);
	ati_mm_update(W218X_RBBM_SOFT_RESET, W218X_RBBM_SOFT_RESET_VIP, 0);
	ati_mm_write(W218X_VIP_H_WINDOW, (PLANE_WIDTH * 2) << W218X_VIP_H_WINDOW_WIDTH_SHIFT);
	ati_mm_write(W218X_VIP_V_WINDOW, (PLANE_LINES - 1) << W218X_VIP_V_WINDOW_END_SHIFT);
	ati_mm_write(W218X_VIP_CAPTURE_CONF, is_one_frame ? W218X_VIP_CAPTURE_CONF_ONE_FRAME : 0);
	ati_mm_write(W218X_VIP_PORT_CONF, W218X_VIP_PORT_CONF_INPUT_EN);
	ati_mm_write(W218X_RTDMA_VIP_BUF, 0);
	ati_mm_write(W218X_RTDMA_VIP_BUF0_Y_PNTR, PLANE);
	ati_mm_write(W218X_RTDMA_VIP_BUF_PITCH, PLANE_PITCH);
	ati_mm_write(W218X_RTDMA_VIP_PLANE_SIZE, ((PLANE_WIDTH - 1) << W218X_RTDMA_VIP_PLANE_SIZE_PLANE_HSIZE_SHIFT) |
		((PLANE_LINES - 1) << W218X_RTDMA_VIP_PLANE_SIZE_PLANE_VSIZE_SHIFT));
	ati_mm_write(W218X_RTDMA_VIP_BLOCK_SIZE, (PLANE_LINES - 1) << W218X_RTDMA_VIP_BLOCK_SIZE_BLOCK_HSIZE_SHIFT);
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, W218X_VIP_CAPTURE_CNTL_START);
}

static void start_flash(const struct flash *flash, struct flash_log *log) {
	ati_mm_write(W218X_FLASH_CNTL, W218X_FLASH_CNTL_FLASH_RESET);
	start_capture(flash->is_one_frame);
	ati_mm_write(W218X_FLASH_TICK, VCLK_KHZ * TICK_US / 1000);
	ati_mm_write(W218X_PREFLASH_PULSE, (flash->pre_width << W218X_PREFLASH_PULSE_PULSE_WIDTH_SHIFT) |
		(flash->pre_pause << W218X_PREFLASH_PULSE_PULSE_PAUSE_SHIFT));
	ati_mm_write(W218X_FLASH_PULSE, (flash->main_width << W218X_FLASH_PULSE_PULSE_WIDTH_SHIFT) |
		(flash->main_pause << W218X_FLASH_PULSE_PULSE_PAUSE_SHIFT));
	ati_mm_write(W218X_FLASH_DELAY, (flash->main_delay << W218X_FLASH_DELAY_FLASH_DELAY_SHIFT) |
		(flash->pre_delay << W218X_FLASH_DELAY_PREFLASH_DELAY_SHIFT));
	ati_mm_write(W218X_FLASH_PULSE_COUNT, (flash->main_pulses << W218X_FLASH_PULSE_COUNT_FLASH_PULSES_SHIFT) |
		(flash->pre_pulses << W218X_FLASH_PULSE_COUNT_PREFLASH_PULSES_SHIFT));
	ati_mm_write(W218X_FLASH_CNTL, W218X_FLASH_CNTL_FLASH_OUT_GPIO18_EN | flash->control);
	*log = (struct flash_log) {
		.pin = flash->pin ? flash->pin : PIN_FLASH_B,
		.is_active_low = flash->is_active_low,
		.last_frame = get_frame(),
		.started = stopwatch_get(),
	};
	ati_mm_write(W218X_FLASH_START, W218X_FLASH_START_START);
}

static void sample_flash(struct flash_log *log) {
	bool is_on = is_pin_high(log->pin) != log->is_active_low;
	uint32_t now_us = stopwatch_elapsed_us(log->started);
	if (is_on && !log->is_on && log->pulse_count < PULSES_MAX)
		log->pulses[log->pulse_count++].start_us = now_us;
	if (!is_on && log->is_on)
		log->pulses[log->pulse_count - 1].width_us = now_us - log->pulses[log->pulse_count - 1].start_us;
	log->is_on = is_on;

	uint32_t frame = get_frame();
	if (frame != log->last_frame && log->frame_count < FRAMES_MAX)
		log->frames_us[log->frame_count++] = now_us;
	log->last_frame = frame;
	test_watchdog_serve();
}

static void sample_flash_until(struct flash_log *log, uint32_t end_us) {
	while (stopwatch_elapsed_us(log->started) < end_us)
		sample_flash(log);
}

static void stop_flash(const struct flash_log *log) {
	ati_mm_write(W218X_FLASH_CNTL, W218X_FLASH_CNTL_FLASH_RESET);
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, 0);
	printf("#");
	for (uint32_t i = 0; i < log->pulse_count; i++)
		printf(" %lu+%lu", log->pulses[i].start_us, log->pulses[i].width_us);
	printf(" us, %lu frames\n", log->frame_count);
	test_watchdog_reset();
}

static void run_flash(const struct flash *flash, uint32_t run_us, struct flash_log *log) {
	start_flash(flash, log);
	sample_flash_until(log, run_us);
	stop_flash(log);
}

static bool is_near(uint32_t expected_us, uint32_t actual_us) {
	uint32_t tolerance_us = TOLERANCE_US + expected_us / 50;
	return actual_us + tolerance_us >= expected_us && actual_us <= expected_us + tolerance_us;
}

static bool is_pulse_width(const struct flash_log *log, uint32_t index, uint32_t ticks) {
	uint32_t width_us = ticks * TICK_US;
	return test_u32_in_interval(log->pulses[index].width_us, width_us - WIDTH_TOLERANCE_US,
		width_us + WIDTH_TOLERANCE_US);
}

/* Measured: a preflash pulse is up to one tick shorter than its setting. */
static bool is_preflash_width(const struct flash_log *log, uint32_t index, uint32_t ticks) {
	uint32_t width_us = ticks * TICK_US;
	return test_u32_in_interval(log->pulses[index].width_us, width_us - TICK_US - WIDTH_TOLERANCE_US,
		width_us + WIDTH_TOLERANCE_US);
}

static bool is_pulse_distance(const struct flash_log *log, uint32_t from, uint32_t to, uint32_t expected_us) {
	return is_near(expected_us, log->pulses[to].start_us - log->pulses[from].start_us);
}

/* Time from the last frame of the picture before the pulse; frames follow the VSYNC at a fixed distance. */
static uint32_t get_frame_phase_us(const struct flash_log *log) {
	uint32_t whole_periods_us = LONG_RUN_US / frame_period_us * frame_period_us;
	return (log->pulses[0].start_us + whole_periods_us - log->frames_us[0]) % frame_period_us;
}

static bool measure_frame_period(void) {
	struct flash flash = TICKS_BY_DEFAULT;
	struct flash_log log;
	run_flash(&flash, LONG_RUN_US, &log);
	if (!test_check("the camera sends frames", log.frame_count >= 3))
		return false;
	frame_period_us = (log.frames_us[log.frame_count - 1] - log.frames_us[0]) / (log.frame_count - 1);
	printf("# frame period %lu us\n", frame_period_us);
	return true;
}

static void test_main_pulse(void) {
	test_category("Main flash");
	struct flash_log log;
	struct flash flash = TICKS_BY_DEFAULT;
	flash.control = W218X_FLASH_CNTL_SINGLE;
	run_flash(&flash, RUN_US, &log);
	test_check("one pulse of 10 ticks", log.pulse_count == 1 && is_pulse_width(&log, 0, 10));
	uint32_t phase_us = get_frame_phase_us(&log);

	flash.main_delay = 23;
	run_flash(&flash, RUN_US, &log);
	uint32_t shift_us = (get_frame_phase_us(&log) + frame_period_us - phase_us) % frame_period_us;
	test_check("20 more ticks of delay from the VSYNC", log.pulse_count == 1 && is_near(20 * TICK_US, shift_us));

	flash.main_delay = 3;
	flash.main_width = 30;
	run_flash(&flash, RUN_US, &log);
	test_check("one pulse of 30 ticks", log.pulse_count == 1 && is_pulse_width(&log, 0, 30));

	flash.main_width = 10;
	flash.main_pulses = 3;
	flash.main_pause = 5;
	run_flash(&flash, RUN_US, &log);
	test_check("three pulses with a pause of 5 ticks", log.pulse_count == 3 && is_pulse_width(&log, 2, 10) &&
		is_pulse_distance(&log, 0, 1, 15 * TICK_US) && is_pulse_distance(&log, 1, 2, 15 * TICK_US));

	flash.main_pause = 0;
	run_flash(&flash, RUN_US, &log);
	test_check("three pulses without a pause join", log.pulse_count == 1 && is_pulse_width(&log, 0, 30));

	flash.main_pulses = 0;
	run_flash(&flash, RUN_US, &log);
	test_check("no pulses with a count of 0", log.pulse_count == 0 && !log.is_on);
}

static void test_outputs(void) {
	test_category("Outputs");
	static const struct {
		const char *name;
		uint32_t control;
		uint32_t pin;
		bool is_active_low;
	} CASES[] = {
		{ "GPIO17", W218X_FLASH_CNTL_FLASH_OUT_GPIO17_EN, PIN_FLASH_A, false },
		{ "GPIO17 active low", W218X_FLASH_CNTL_FLASH_OUT_GPIO17_EN | W218X_FLASH_CNTL_FLASH_OUT_GPIO17_POL,
			PIN_FLASH_A, true },
		{ "GPIO18 active low", W218X_FLASH_CNTL_FLASH_OUT_GPIO18_POL, PIN_FLASH_B, true },
		{ "GPIO3", W218X_FLASH_CNTL_FLASH_OUT_GPIO3_EN, PIN_FLASH_LOW, false },
		{ "GPIO3 active low", W218X_FLASH_CNTL_FLASH_OUT_GPIO3_EN | W218X_FLASH_CNTL_FLASH_OUT_GPIO3_POL,
			PIN_FLASH_LOW, true },
	};
	const uint32_t low_output = BIT(PIN_FLASH_LOW) << W218X_GPIO_DATA_GIO_OE_SHIFT;
	const uint32_t low_input = BIT(PIN_FLASH_LOW) << W218X_GPIO_CNTL1_GIO_SCHMEN_SHIFT;
	ati_mm_update(W218X_GPIO_DATA, 0, low_output);
	ati_mm_update(W218X_GPIO_CNTL1, 0, low_input);
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		struct flash_log log;
		struct flash flash = TICKS_BY_DEFAULT;
		flash.control = W218X_FLASH_CNTL_SINGLE | CASES[i].control;
		flash.pin = CASES[i].pin;
		flash.is_active_low = CASES[i].is_active_low;
		run_flash(&flash, RUN_US, &log);
		test_check(CASES[i].name, log.pulse_count == 1 && is_pulse_width(&log, 0, 10));
	}
	ati_mm_update(W218X_GPIO_CNTL1, low_input, 0);
	ati_mm_update(W218X_GPIO_DATA, low_output, 0);
}

static void test_preflash(void) {
	test_category("Preflash");
	struct flash flash = {
		.main_width = 10, .main_delay = 3, .main_pulses = 1, .pre_width = 5, .pre_pause = 8, .pre_pulses = 2,
	};
	for (uint32_t frames = 0; frames < 3; frames++) {
		struct flash_log log;
		flash.control = W218X_FLASH_CNTL_SINGLE | W218X_FLASH_CNTL_PREFLASH_EN |
			(frames << W218X_FLASH_CNTL_FRAMES_PREFLASH_TO_MAINFLASH_SHIFT);
		run_flash(&flash, LONG_RUN_US, &log);
		char name[80];
		snprintf(name, sizeof(name), "two preflash pulses, the main flash %lu frames later", frames + 1);
		test_check(name, log.pulse_count == 3 && is_preflash_width(&log, 0, 5) &&
			is_preflash_width(&log, 1, 5) && is_pulse_width(&log, 2, 10) &&
			is_pulse_distance(&log, 0, 1, 13 * TICK_US) &&
			is_pulse_distance(&log, 0, 2, (frames + 1) * frame_period_us + flash.main_delay * TICK_US));
	}

	struct flash_log log;
	flash.control = W218X_FLASH_CNTL_SINGLE | W218X_FLASH_CNTL_PREFLASH_EN;
	flash.pre_delay = 20;
	run_flash(&flash, LONG_RUN_US, &log);
	test_check("PREFLASH_DELAY moves only the preflash", log.pulse_count == 3 &&
		is_pulse_distance(&log, 0, 2, frame_period_us + 3 * TICK_US - 20 * TICK_US));
}

static void test_repeat(void) {
	test_category("Repeated flash");
	struct flash flash = TICKS_BY_DEFAULT;
	struct flash_log log;
	run_flash(&flash, LONG_RUN_US, &log);
	test_check("the main flash repeats every 2 frames", log.pulse_count >= 2 &&
		is_pulse_distance(&log, 0, 1, 2 * frame_period_us));

	flash.pre_width = 5;
	flash.pre_pulses = 1;
	for (uint32_t frames = 0; frames < 2; frames++) {
		flash.control = W218X_FLASH_CNTL_PREFLASH_EN | (frames << W218X_FLASH_CNTL_FRAMES_PREFLASH_TO_MAINFLASH_SHIFT);
		run_flash(&flash, LONG_RUN_US, &log);
		char name[80];
		snprintf(name, sizeof(name), "the sequence with a preflash repeats every %lu frames", frames + 3);
		test_check(name, log.pulse_count >= 3 && is_pulse_distance(&log, 0, 2, (frames + 3) * frame_period_us));
	}
}

static void test_capture(void) {
	test_category("Capture after the flash");
	for (uint32_t frames = 0; frames < 3; frames++) {
		struct flash_log log;
		struct flash flash = TICKS_BY_DEFAULT;
		flash.control = W218X_FLASH_CNTL_SINGLE | (frames << W218X_FLASH_CNTL_FRAMES_FLASH_TO_CAPTURE_SHIFT);
		flash.is_one_frame = true;
		run_flash(&flash, LONG_RUN_US, &log);
		char name[80];
		snprintf(name, sizeof(name), "one-frame capture %lu frames after the flash", frames + 1);
		uint32_t distance_us = log.frames_us[0] - log.pulses[0].start_us;
		test_check(name, log.pulse_count == 1 && log.frame_count == 1 &&
			(distance_us + frame_period_us / 2) / frame_period_us == frames + 1);
	}
}

static void run_trigger(uint32_t control, bool is_first_edge_rising, struct flash_log *log) {
	struct flash flash = {
		.control = W218X_FLASH_CNTL_SINGLE | W218X_FLASH_CNTL_FLASH_IN_TRIGGER | control,
		.main_width = 10, .main_delay = 3, .main_pulses = 1, .pre_width = 5, .pre_delay = 20, .pre_pulses = 1,
	};
	bool is_high = !is_first_edge_rising;
	set_trigger_pin(is_high);
	start_flash(&flash, log);
	for (uint32_t i = 1; i <= TRIGGER_EDGES; i++) {
		sample_flash_until(log, i * TRIGGER_STEP_US);
		is_high = !is_high;
		set_trigger_pin(is_high);
	}
	sample_flash_until(log, (TRIGGER_EDGES + 1) * TRIGGER_STEP_US);
	stop_flash(log);
	set_trigger_pin(false);
}

static void test_trigger_input(void) {
	test_category("FLASH_IN");
	static const struct {
		const char *name;
		uint32_t control;
		bool is_first_edge_rising;
		uint32_t main_edge;
	} CASES[] = {
		{ "the main flash comes at the second rising edge", 0, true, 3 },
		{ "edges are counted from the start", 0, false, 4 },
		{ "FLASH_IN_FALLING takes the second falling edge", W218X_FLASH_CNTL_FLASH_IN_FALLING, false, 3 },
	};
	struct flash_log log;
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		run_trigger(CASES[i].control, CASES[i].is_first_edge_rising, &log);
		test_check(CASES[i].name, log.pulse_count == 1 &&
			is_near(CASES[i].main_edge * TRIGGER_STEP_US + 3 * TICK_US, log.pulses[0].start_us));
	}
	run_trigger(W218X_FLASH_CNTL_PREFLASH_EN, true, &log);
	test_check("the preflash comes at the first edge", log.pulse_count == 2 &&
		is_near(TRIGGER_STEP_US + 20 * TICK_US, log.pulses[0].start_us) &&
		is_near(3 * TRIGGER_STEP_US + 3 * TICK_US, log.pulses[1].start_us));
}

static void test_stop(void) {
	test_category("Stop");
	struct flash flash = TICKS_BY_DEFAULT;
	struct flash_log log;
	flash.control = W218X_FLASH_CNTL_SINGLE;
	flash.main_width = 60;
	start_flash(&flash, &log);
	while (!log.is_on && stopwatch_elapsed_us(log.started) < RUN_US)
		sample_flash(&log);
	ati_mm_write(W218X_FLASH_START, 0);
	sample_flash_until(&log, RUN_US);
	stop_flash(&log);
	test_check("writing 0 to START keeps the pulse and cancels SINGLE", log.pulse_count == 2 &&
		is_pulse_width(&log, 0, 60) && is_pulse_distance(&log, 0, 1, 2 * frame_period_us));

	start_flash(&flash, &log);
	while (!log.is_on && stopwatch_elapsed_us(log.started) < RUN_US)
		sample_flash(&log);
	ati_mm_update(W218X_FLASH_CNTL, 0, W218X_FLASH_CNTL_FLASH_RESET);
	sample_flash_until(&log, RUN_US);
	stop_flash(&log);
	test_check("FLASH_RESET ends the pulse at once", log.pulse_count == 1 && !log.is_on &&
		log.pulses[0].width_us < TOLERANCE_US);
}

int main(void) {
	test_start("ATI W218x camera flash");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	if (!test_check("the camera sensor runs", ati_camera_start_sensor() != NULL))
		return test_finish();
	set_trigger_pin(false);
	if (measure_frame_period()) {
		test_main_pulse();
		test_outputs();
		test_preflash();
		test_repeat();
		test_capture();
		test_trigger_input();
		test_stop();
	}
	ati_camera_stop();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
