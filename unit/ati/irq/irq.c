#include <pmb887x.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "ati/common/camera.h"
#include "ati/common/cp.h"
#include "camera/camera-bus.h"
#include "camera/camera-sensor.h"
#include "test.h"

#define CRTC_FRAME_US (ATI_CRTC_H_TOTAL * ATI_CRTC_V_TOTAL * 1000UL / ATI_BOARD_REFERENCE_KHZ)
#define CRTC_COUNT_US 100000UL
#define CRTC_FRAME_TIMEOUT_US 20000U
#define CP_RING_TIMEOUT_US 20000U
#define ABSENT_ADDRESS 0x21U
#define I2C_SLOW_PRESCALE 0x4040U
#define I2C_MIN_SAMPLES 20U
#define I2C_TIME_LIMIT 0x10U
#define I2C_TIMEOUT_US 20000U
#define I2C_STATUS_MASK (W218X_I2C_CNTL_0_I2C_DONE | W218X_I2C_CNTL_0_I2C_NACK | W218X_I2C_CNTL_0_I2C_HALT)
#define INT0_DISCHARGE_MIN_US 1000U
#define INT0_DISCHARGE_TIMEOUT_US 200000U
#define INT0_CAPTURE_WAIT_US 100U
#define INT0_DRIVE_US 10U
#define INT0_RELEASE_RUNS 3U
#define PIN_SETTLE_US 100U

static bool cli_complete_once(void) {
	uint32_t elapsed_us = 0;
	return ati_cli_execute(0, 16, &elapsed_us);
}

static void test_int0_output(void) {
	test_category("MM_INT0 output");
	gpio_init_input(GPIO_MM_INT0, GPIO_IS_NONE, GPIO_PS_MANUAL, GPIO_PDPU_PULLUP, GPIO_ENAQ_OFF);
	ati_mm_write(W218X_CLI_CNTL, ati_mm_read(W218X_CLI_CNTL) | W218X_CLI_CNTL_EN_CLI);
	test_check("released at reset", !ati_int0_is_low());

	ati_mm_write(W218X_GEN_INT_CNTL, W218X_GEN_INT_CNTL_CLI_ACTIVE_INT_EN);
	test_check("CLI transfer completes", cli_complete_once());
	test_check("reset CIF_CNTL/CIF_IO: a pending source leaves the pin released", !ati_int0_is_low());
	ati_mm_write(W218X_CIF_IO, ati_mm_read(W218X_CIF_IO) | W218X_CIF_IO_INTB_SRP);
	test_check("CIF_IO.INTB_SRP alone leaves the pin released", !ati_int0_is_low());
	uint32_t cif_cntl = ati_mm_read(W218X_CIF_CNTL) & ~W218X_CIF_CNTL_INTERRUPT_ACTIVE_HIGH;
	ati_mm_write(W218X_CIF_CNTL, cif_cntl | W218X_CIF_CNTL_INTB_OE);
	test_check("CIF_CNTL.INTB_OE drives the pending source low", ati_int0_is_low());
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_CLI_ACTIVE_STAT);
	test_check("released while no source is pending", !ati_int0_is_low());
	test_check("CLI transfer completes", cli_complete_once());
	test_check("pending and enabled source pulls the pin low", ati_int0_is_low());
	test_check("CRTC_INT_MASK hides the CLI source too", ati_int0_is_masked_by(W218X_DSP_INT_MASK_CRTC_INT_MASK));
	ati_mm_write(W218X_GEN_INT_CNTL, 0);
	test_check("GEN_INT_CNTL masking releases the pin", !ati_int0_is_low());
	ati_mm_write(W218X_GEN_INT_CNTL, W218X_GEN_INT_CNTL_CLI_ACTIVE_INT_EN);
	test_check("unmasking a still pending source pulls it low again", ati_int0_is_low());
	ati_mm_write(W218X_CIF_CNTL, ati_mm_read(W218X_CIF_CNTL) & ~W218X_CIF_CNTL_INTB_OE);
	test_check("clearing INTB_OE releases the pin", !ati_int0_is_low());
	ati_mm_write(W218X_CIF_CNTL, ati_mm_read(W218X_CIF_CNTL) | W218X_CIF_CNTL_INTB_OE);
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_CLI_ACTIVE_STAT);
	test_check("acknowledging the status releases the pin", !ati_int0_is_low());
}

static void int0_input_init(uint32_t pull) {
	gpio_init_input(GPIO_MM_INT0, GPIO_IS_NONE, GPIO_PS_MANUAL, pull, GPIO_ENAQ_OFF);
}

static uint32_t int0_fall_us(void) {
	stopwatch_t started = stopwatch_get();
	while (gpio_get(GPIO_MM_INT0) && stopwatch_elapsed_us(started) < INT0_DISCHARGE_TIMEOUT_US)
		test_watchdog_serve();
	return stopwatch_elapsed_us(started);
}

static void test_int0_active_high(void) {
	test_category("MM_INT0 output, INTERRUPT_ACTIVE_HIGH");
	ati_mm_write(W218X_CIF_CNTL, ati_mm_read(W218X_CIF_CNTL) | W218X_CIF_CNTL_INTERRUPT_ACTIVE_HIGH);
	test_check("nothing pending: the pin follows a pull-up", !ati_int0_is_low());
	int0_input_init(GPIO_PDPU_PULLDOWN);
	test_check("nothing pending: the pin follows a pull-down", ati_int0_is_low());
	test_check("CLI transfer completes", cli_complete_once());
	test_check("a pending source drives the pin high", !ati_int0_is_low());
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_CLI_ACTIVE_STAT);
	test_check("acknowledging the status releases the pin", ati_int0_is_low());

	int0_input_init(GPIO_PDPU_NONE);
	test_check("CLI transfer completes", cli_complete_once());
	test_check("a pending source drives the pin high without a pull", !ati_int0_is_low());
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_CLI_ACTIVE_STAT);
	uint32_t fall_us = int0_fall_us();
	printf("# the released pin falls after %lu us\n", fall_us);
	test_check("the released pin without a pull keeps its level and then falls",
		test_u32_in_interval(fall_us, INT0_DISCHARGE_MIN_US, INT0_DISCHARGE_TIMEOUT_US - 1));
	ati_mm_write(W218X_CIF_IO, ati_mm_read(W218X_CIF_IO) | W218X_CIF_IO_EN_INTB_PD);
	test_check("CLI transfer completes", cli_complete_once());
	test_check("a pending source drives the pin high against EN_INTB_PD", !ati_int0_is_low());
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_CLI_ACTIVE_STAT);
	test_check("EN_INTB_PD pulls the released pin low", ati_int0_is_low());
	ati_mm_write(W218X_CIF_IO, ati_mm_read(W218X_CIF_IO) & ~W218X_CIF_IO_EN_INTB_PD);

	int0_input_init(GPIO_PDPU_PULLUP);
	ati_mm_write(W218X_CIF_CNTL, ati_mm_read(W218X_CIF_CNTL) & ~W218X_CIF_CNTL_INTERRUPT_ACTIVE_HIGH);
}

static uint32_t int0_masked_fall_us(bool is_acknowledged) {
	ati_mm_write(W218X_GEN_INT_CNTL, W218X_GEN_INT_CNTL_CLI_ACTIVE_INT_EN);
	test_check("CLI transfer completes", cli_complete_once());
	test_check("the pending source drives the pin high", !ati_int0_is_low());
	ati_mm_write(W218X_GEN_INT_CNTL, 0);
	if (is_acknowledged)
		ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_CLI_ACTIVE_STAT);
	uint32_t fall_us = int0_fall_us();
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_CLI_ACTIVE_STAT);
	return fall_us;
}

static void test_int0_masked_fall(void) {
	test_category("MM_INT0 fall while masked, INTERRUPT_ACTIVE_HIGH");
	int0_input_init(GPIO_PDPU_NONE);
	ati_mm_update(W218X_CIF_CNTL, 0, W218X_CIF_CNTL_INTERRUPT_ACTIVE_HIGH | W218X_CIF_CNTL_INTB_OE);

	uint32_t masked_us = int0_masked_fall_us(false);
	uint32_t acknowledged_us = int0_masked_fall_us(true);
	uint32_t pwrmgt_cntl = ati_mm_read(W218X_PWRMGT_CNTL);
	ati_mm_update(W218X_PWRMGT_CNTL, 0, W218X_PWRMGT_CNTL_PWM_ENABLE | W218X_PWRMGT_CNTL_PWM_FAST_NOML_HW_EN |
		W218X_PWRMGT_CNTL_PWM_NOML_FAST_HW_EN);
	uint32_t power_managed_us = int0_masked_fall_us(true);
	ati_mm_write(W218X_PWRMGT_CNTL, pwrmgt_cntl);
	printf("# fall after the mask %lu us, with an acknowledge %lu us, with automatic power modes %lu us\n",
		masked_us, acknowledged_us, power_managed_us);
	test_check("a masked source leaves the pin high for as long as an acknowledged one",
		masked_us >= INT0_DISCHARGE_MIN_US && masked_us < INT0_DISCHARGE_TIMEOUT_US);
	test_check("an acknowledge while masked does not speed the fall up",
		acknowledged_us >= INT0_DISCHARGE_MIN_US && acknowledged_us < INT0_DISCHARGE_TIMEOUT_US);
	test_check("automatic power modes do not speed the fall up",
		power_managed_us >= INT0_DISCHARGE_MIN_US && power_managed_us < INT0_DISCHARGE_TIMEOUT_US);

	int0_input_init(GPIO_PDPU_PULLUP);
	ati_mm_update(W218X_CIF_CNTL, W218X_CIF_CNTL_INTERRUPT_ACTIVE_HIGH, 0);
}

static void int0_drive(bool is_high) {
	gpio_init_output(GPIO_MM_INT0, GPIO_OS_NONE, GPIO_PS_MANUAL, is_high, GPIO_PPEN_PUSHPULL, GPIO_PDPU_NONE, GPIO_ENAQ_OFF);
	stopwatch_usleep(INT0_DRIVE_US);
}

static uint32_t int0_driven_fall_us(uint32_t pull) {
	int0_drive(true);
	int0_input_init(pull);
	return int0_fall_us();
}

static bool int0_stays_low(void) {
	int0_drive(false);
	int0_input_init(GPIO_PDPU_NONE);
	stopwatch_t started = stopwatch_get();
	while (stopwatch_elapsed_us(started) < INT0_DISCHARGE_TIMEOUT_US) {
		if (gpio_get(GPIO_MM_INT0)) {
			printf("# the pin rises after %lu us\n", stopwatch_elapsed_us(started));
			return false;
		}
		test_watchdog_serve();
	}
	return true;
}

/* The CPU drives the pin only while the chip has released it. */
static void test_int0_released(void) {
	test_category("MM_INT0 released by the chip and driven by the CPU");
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_CLI_ACTIVE_STAT);
	ati_mm_write(W218X_GEN_INT_CNTL, W218X_GEN_INT_CNTL_CLI_ACTIVE_INT_EN);
	int0_input_init(GPIO_PDPU_NONE);
	ati_mm_update(W218X_CIF_CNTL, 0, W218X_CIF_CNTL_INTERRUPT_ACTIVE_HIGH | W218X_CIF_CNTL_INTB_OE);

	for (uint32_t i = 0; i < INT0_RELEASE_RUNS; i++) {
		test_check("CLI transfer completes", cli_complete_once());
		ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_CLI_ACTIVE_STAT);
		uint32_t chip_us = int0_fall_us();
		uint32_t cpu_us = int0_driven_fall_us(GPIO_PDPU_NONE);
		uint32_t pull_down_us = int0_driven_fall_us(GPIO_PDPU_PULLDOWN);
		ati_mm_update(W218X_CIF_CNTL, W218X_CIF_CNTL_INTB_OE, 0);
		uint32_t disabled_us = int0_driven_fall_us(GPIO_PDPU_NONE);
		ati_mm_update(W218X_CIF_CNTL, 0, W218X_CIF_CNTL_INTB_OE);
		printf("# fall after the chip %lu us, after the CPU %lu us, without INTB_OE %lu us, with a pull-down %lu us\n",
			chip_us, cpu_us, disabled_us, pull_down_us);
	}

	test_check("CLI transfer completes", cli_complete_once());
	test_check("the pending source drives the pin high", !ati_int0_is_low());
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_CLI_ACTIVE_STAT);
	test_check("a released pin that the CPU pulls low stays low", int0_stays_low());

	int0_input_init(GPIO_PDPU_PULLUP);
	ati_mm_update(W218X_CIF_CNTL, W218X_CIF_CNTL_INTERRUPT_ACTIVE_HIGH, 0);
}

static bool pin_level_with_pull(uint32_t pin, uint32_t pull) {
	gpio_init_input(pin, GPIO_IS_NONE, GPIO_PS_MANUAL, pull, GPIO_ENAQ_OFF);
	stopwatch_usleep_wd(PIN_SETTLE_US);
	return gpio_get(pin);
}

static bool pin_is_released(uint32_t pin) {
	return pin_level_with_pull(pin, GPIO_PDPU_PULLUP) && !pin_level_with_pull(pin, GPIO_PDPU_PULLDOWN);
}

static bool pin_is_driven(uint32_t pin, bool is_high) {
	return pin_level_with_pull(pin, GPIO_PDPU_PULLUP) == is_high && pin_level_with_pull(pin, GPIO_PDPU_PULLDOWN) == is_high;
}

static void test_idle_outputs(void) {
	test_category("idle interrupt pins");
	static const struct {
		const char *name;
		uint32_t pin;
		uint32_t drive;
		uint32_t control;
		uint32_t enable;
		uint32_t active_high;
		uint32_t pull_control;
		uint32_t pull_down;
	} OUTPUTS[] = {
		{ "MM_INT0", GPIO_MM_INT0, W218X_CIF_WRITE_DBG_INT0_ALWAYS_DRIVEN, W218X_CIF_CNTL, W218X_CIF_CNTL_INTB_OE,
			W218X_CIF_CNTL_INTERRUPT_ACTIVE_HIGH, W218X_CIF_IO, W218X_CIF_IO_EN_INTB_PD },
		{ "MM_INT1", GPIO_MM_INT1, W218X_CIF_WRITE_DBG_INT1_ALWAYS_DRIVEN, W218X_CIF_CNTL_DBG,
			W218X_CIF_CNTL_DBG_INT1_OE, W218X_CIF_CNTL_DBG_INT1_ACTIVE_HIGH, W218X_CIF_CNTL_DBG,
			W218X_CIF_CNTL_DBG_EN_INT1_PD },
	};
	ati_mm_write(W218X_GEN_INT_CNTL, 0);
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_CLI_ACTIVE_STAT);
	for (uint32_t i = 0; i < ARRAY_SIZE(OUTPUTS); i++) {
		uint32_t pin = OUTPUTS[i].pin;
		uint32_t control = ati_mm_read(OUTPUTS[i].control);
		printf("# %s\n", OUTPUTS[i].name);
		ati_mm_update(OUTPUTS[i].control, OUTPUTS[i].active_high, OUTPUTS[i].enable);
		test_check("active low: the idle pin is released", pin_is_released(pin));
		ati_mm_update(W218X_CIF_WRITE_DBG, 0, OUTPUTS[i].drive);
		test_check("active low, always driven: the idle pin is driven high", pin_is_driven(pin, true));
		ati_mm_update(OUTPUTS[i].control, 0, OUTPUTS[i].active_high);
		test_check("active high, always driven: the idle pin is driven low", pin_is_driven(pin, false));
		ati_mm_update(OUTPUTS[i].control, OUTPUTS[i].enable, 0);
		test_check("always driven without the output enable: the pin is released", pin_is_released(pin));
		ati_mm_update(W218X_CIF_WRITE_DBG, OUTPUTS[i].drive, 0);
		ati_mm_update(OUTPUTS[i].control, 0, OUTPUTS[i].enable);
		test_check("active high: the idle pin is released", pin_is_released(pin));
		ati_mm_update(OUTPUTS[i].pull_control, 0, OUTPUTS[i].pull_down);
		test_check("active high with the pull-down of the pad: the idle pin is low", pin_is_driven(pin, false));
		ati_mm_update(OUTPUTS[i].control, OUTPUTS[i].active_high, 0);
		test_check("active low: the pull-down of the pad has no effect", pin_is_released(pin));
		ati_mm_update(OUTPUTS[i].pull_control, OUTPUTS[i].pull_down, 0);
		ati_mm_write(OUTPUTS[i].control, control);
	}

	ati_mm_write(W218X_GEN_INT_CNTL, W218X_GEN_INT_CNTL_CLI_ACTIVE_INT_EN);
	ati_mm_update(W218X_CIF_CNTL, 0, W218X_CIF_CNTL_INTERRUPT_ACTIVE_HIGH | W218X_CIF_CNTL_INTB_OE);
	ati_mm_update(W218X_CIF_WRITE_DBG, 0, W218X_CIF_WRITE_DBG_INT0_ALWAYS_DRIVEN);
	int0_input_init(GPIO_PDPU_NONE);
	test_check("CLI transfer completes", cli_complete_once());
	test_check("always driven: a pending source drives the pin high", !ati_int0_is_low());
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_CLI_ACTIVE_STAT);
	test_check("always driven: the pin falls with the acknowledge", ati_int0_is_low());
	ati_mm_update(W218X_CIF_WRITE_DBG, W218X_CIF_WRITE_DBG_INT0_ALWAYS_DRIVEN, 0);

	int0_input_init(GPIO_PDPU_PULLUP);
	ati_mm_update(W218X_CIF_CNTL, W218X_CIF_CNTL_INTERRUPT_ACTIVE_HIGH, 0);
}

static bool int0_event_is_captured(void) {
	CAPCOM_CC3_SRC(CAPCOM1) = MOD_SRC_CLRR;
	test_check("CLI transfer completes", cli_complete_once());
	stopwatch_usleep_wd(INT0_CAPTURE_WAIT_US);
	return (CAPCOM_CC3_SRC(CAPCOM1) & MOD_SRC_SRR) != 0;
}

static void int0_handle_event(void) {
	ati_mm_write(W218X_GEN_INT_CNTL, 0);
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_CLI_ACTIVE_STAT);
	ati_mm_write(W218X_GEN_INT_CNTL, W218X_GEN_INT_CNTL_CLI_ACTIVE_INT_EN);
}

static void test_int0_capture(void) {
	test_category("MM_INT0 captured by CAPCOM1 CC3, INTERRUPT_ACTIVE_HIGH");
	static const struct {
		const char *name;
		uint32_t gap_us;
		bool is_captured;
	} CASES[] = {
		{ "an event 1 ms after the last one makes no edge", 1000, false },
		{ "an event 10 ms after the last one makes no edge", 10000, false },
		{ "an event after the fall of the pin is captured", INT0_DISCHARGE_TIMEOUT_US, true },
	};
	GPIO_PIN(GPIO_MM_INT0) = GPIO_IS_ALT1 | GPIO_PS_ALT;
	CAPCOM_CLC(CAPCOM1) = 1 << MOD_CLC_RMC_SHIFT;
	CAPCOM_PISEL(CAPCOM1) = 0;
	CAPCOM_CCM0(CAPCOM1) = CAPCOM_CCM0_MOD3_RISING_EDGE;
	ati_mm_update(W218X_CIF_CNTL, 0, W218X_CIF_CNTL_INTERRUPT_ACTIVE_HIGH | W218X_CIF_CNTL_INTB_OE);
	ati_mm_write(W218X_GEN_INT_CNTL, W218X_GEN_INT_CNTL_CLI_ACTIVE_INT_EN);

	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		int0_handle_event();
		stopwatch_usleep_wd(INT0_DISCHARGE_TIMEOUT_US);
		test_check("the first event is captured", int0_event_is_captured());
		int0_handle_event();
		stopwatch_usleep_wd(CASES[i].gap_us);
		test_check(CASES[i].name, int0_event_is_captured() == CASES[i].is_captured);
	}
	int0_handle_event();

	ati_mm_update(W218X_CIF_WRITE_DBG, 0, W218X_CIF_WRITE_DBG_INT0_ALWAYS_DRIVEN);
	test_check("always driven: the first event is captured", int0_event_is_captured());
	int0_handle_event();
	test_check("always driven: an event right after the last one is captured", int0_event_is_captured());
	ati_mm_write(W218X_GEN_INT_CNTL, 0);
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_CLI_ACTIVE_STAT);
	test_check("always driven: a masked event makes no edge", !int0_event_is_captured());
	ati_mm_write(W218X_GEN_INT_CNTL, W218X_GEN_INT_CNTL_CLI_ACTIVE_INT_EN);
	stopwatch_usleep_wd(INT0_CAPTURE_WAIT_US);
	test_check("always driven: the end of the mask makes it", (CAPCOM_CC3_SRC(CAPCOM1) & MOD_SRC_SRR) != 0);
	int0_handle_event();
	ati_mm_update(W218X_CIF_WRITE_DBG, W218X_CIF_WRITE_DBG_INT0_ALWAYS_DRIVEN, 0);

	CAPCOM_CCM0(CAPCOM1) = 0;
	CAPCOM_CC3_SRC(CAPCOM1) = MOD_SRC_CLRR;
	int0_input_init(GPIO_PDPU_PULLUP);
	ati_mm_update(W218X_CIF_CNTL, W218X_CIF_CNTL_INTERRUPT_ACTIVE_HIGH, 0);
}

static void test_int1_output(void) {
	test_category("MM_INT1 output");
	gpio_init_input(GPIO_MM_INT1, GPIO_IS_NONE, GPIO_PS_MANUAL, GPIO_PDPU_PULLUP, GPIO_ENAQ_OFF);
	ati_mm_update(W218X_CIF_CNTL_DBG, W218X_CIF_CNTL_DBG_INT1_ACTIVE_HIGH, W218X_CIF_CNTL_DBG_INT1_OE);
	ati_mm_write(W218X_GEN_INT_CNTL, W218X_GEN_INT_CNTL_CLI_ACTIVE_INT_EN);
	test_check("CLI transfer completes", cli_complete_once());
	stopwatch_usleep_wd(20);
	test_check("a GEN_INT_STATUS source does not reach MM_INT1", gpio_get(GPIO_MM_INT1));
	test_check("the same source drives MM_INT0", ati_int0_is_low());
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_CLI_ACTIVE_STAT);
}

static uint32_t status_events(uint32_t status_bit, uint32_t duration_us) {
	uint32_t events = 0;
	ati_mm_write(W218X_GEN_INT_STATUS, status_bit);
	stopwatch_t started = stopwatch_get();
	while (stopwatch_elapsed_us(started) < duration_us) {
		if (ati_mm_read(W218X_GEN_INT_STATUS) & status_bit) {
			events++;
			ati_mm_write(W218X_GEN_INT_STATUS, status_bit);
		}
	}
	return events;
}

static bool pending_source_drives_int0(uint32_t status_bit, uint32_t enable_bit, uint32_t mask) {
	ati_mm_write(W218X_GEN_INT_CNTL, enable_bit);
	bool low = ati_int0_is_low() && ati_int0_is_masked_by(mask);
	ati_mm_write(W218X_GEN_INT_STATUS, status_bit);
	bool released = !ati_int0_is_low();
	ati_mm_write(W218X_GEN_INT_CNTL, 0);
	return low && released;
}

static bool wait_status(uint32_t status_bit) {
	stopwatch_t started = stopwatch_get();
	while ((ati_mm_read(W218X_GEN_INT_STATUS) & status_bit) == 0) {
		if (stopwatch_elapsed_us(started) > CRTC_FRAME_TIMEOUT_US)
			return false;
	}
	return true;
}

struct crtc_source {
	const char *name;
	uint32_t bit;
	uint32_t enable;
};

static void test_crtc_sources(void) {
	test_category("CRTC sources on MM_INT0");
	ati_mm_write(W218X_GEN_INT_CNTL, 0);
	ati_crtc_start(W218X_GRAPHIC_CNTL_EN_CRTC | W218X_GRAPHIC_CNTL_UNK1);
	stopwatch_usleep_wd(30000);
	static const struct crtc_source SOURCES[] = {
		{ "VBLANK", W218X_GEN_INT_STATUS_CRTC_VBLANK_STAT, W218X_GEN_INT_CNTL_CRTC_VBLANK_INT_EN },
		{ "VLINE", W218X_GEN_INT_STATUS_CRTC_VLINE_STAT, W218X_GEN_INT_CNTL_CRTC_VLINE_INT_EN },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(SOURCES); i++) {
		uint32_t events = status_events(SOURCES[i].bit, CRTC_COUNT_US);
		printf("# %s: %lu events in %lu ms, one frame is %lu us\n", SOURCES[i].name, events, CRTC_COUNT_US / 1000,
			CRTC_FRAME_US);
		test_check("the status bit is set once per frame",
			test_u32_in_interval(events, CRTC_COUNT_US / CRTC_FRAME_US - 1, CRTC_COUNT_US / CRTC_FRAME_US + 1));
		ati_mm_write(W218X_GEN_INT_STATUS, SOURCES[i].bit);
		test_check("the next frame sets it again", wait_status(SOURCES[i].bit));
		test_check("enabled in GEN_INT_CNTL, it drives MM_INT0 until acknowledged",
			pending_source_drives_int0(SOURCES[i].bit, SOURCES[i].enable, W218X_DSP_INT_MASK_CRTC_INT_MASK));
	}
}

static void test_cp_sources(void) {
	test_category("CP sources on MM_INT0");
	if (!cp_microcode_is_present()) {
		test_skip("CP sources on MM_INT0", "the board firmware has no CP microcode at the known address");
		return;
	}
	cp_load_microcode();
	cp_ring_init();
	uint32_t sources = W218X_GEN_INT_STATUS_GUI_IDLE_STAT | W218X_GEN_INT_STATUS_PM4_IDLE_INT_STAT;
	ati_mm_write(W218X_GEN_INT_STATUS, sources);
	test_eq_u32("acknowledging an idle CP clears GUI_IDLE but not the PM4_IDLE level",
		W218X_GEN_INT_STATUS_PM4_IDLE_INT_STAT, ati_mm_read(W218X_GEN_INT_STATUS) & sources);
	cp_ring_put(cp_type0(W218X_SCRATCH_REG0, 1));
	cp_ring_put(0x1234);
	test_check("the CP processes a ring packet", cp_ring_commit(CP_RING_TIMEOUT_US));
	test_eq_u32("the processed ring sets GUI_IDLE", W218X_GEN_INT_STATUS_GUI_IDLE_STAT,
		ati_mm_read(W218X_GEN_INT_STATUS) & W218X_GEN_INT_STATUS_GUI_IDLE_STAT);
	test_check("GUI_IDLE enabled in GEN_INT_CNTL drives MM_INT0 until acknowledged",
		pending_source_drives_int0(W218X_GEN_INT_STATUS_GUI_IDLE_STAT, W218X_GEN_INT_CNTL_GUI_IDLE_INT_EN,
			W218X_DSP_INT_MASK_GUI_IDLE_INT_MASK));
	ati_mm_write(W218X_GEN_INT_CNTL, W218X_GEN_INT_CNTL_PM4_IDLE_INT_EN);
	test_check("PM4_IDLE enabled in GEN_INT_CNTL drives MM_INT0 while the CP is idle", ati_int0_is_low());
	test_check("PM4_IDLE_INT_MASK hides it", ati_int0_is_masked_by(W218X_DSP_INT_MASK_PM4_IDLE_INT_MASK));
	ati_mm_write(W218X_GEN_INT_CNTL, 0);
	test_check("masking PM4_IDLE releases MM_INT0", !ati_int0_is_low());
}

static bool transfer_sets_i2c_status(uint8_t address, bool is_acknowledged) {
	static const uint8_t REGISTER = 0;
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_I2C_DATA_STAT);
	test_check_invariant("the transfer ends with the expected acknowledge",
		camera_bus_write(address, &REGISTER, sizeof(REGISTER)) == is_acknowledged);
	return (ati_mm_read(W218X_GEN_INT_STATUS) & W218X_GEN_INT_STATUS_I2C_DATA_STAT) != 0;
}

static void test_i2c_busy(void) {
	uint32_t control = W218X_I2C_CNTL_0_I2C_DRIVE_EN | W218X_I2C_CNTL_0_I2C_DRIVE_SEL |
		(I2C_SLOW_PRESCALE << W218X_I2C_CNTL_0_I2C_PRESCALE_SHIFT);
	ati_mm_write(W218X_I2C_CNTL_0, control | W218X_I2C_CNTL_0_I2C_SOFT_RST | I2C_STATUS_MASK);
	ati_mm_write(W218X_I2C_CNTL_0, control | I2C_STATUS_MASK);
	ati_mm_write(W218X_I2C_DATA, ABSENT_ADDRESS << 1);
	ati_mm_write(W218X_I2C_DATA, 0);
	ati_mm_write(W218X_I2C_CNTL_1, (1U << W218X_I2C_CNTL_1_I2C_DATA_COUNT_SHIFT) |
		(1U << W218X_I2C_CNTL_1_I2C_ADDR_COUNT_SHIFT) | (I2C_TIME_LIMIT << W218X_I2C_CNTL_1_I2C_TIME_LIMIT_SHIFT));
	ati_mm_write(W218X_I2C_CNTL_0, control | W218X_I2C_CNTL_0_I2C_START | W218X_I2C_CNTL_0_I2C_STOP |
		W218X_I2C_CNTL_0_I2C_GO);
	uint32_t samples = 0;
	uint32_t busy_samples = 0;
	stopwatch_t started = stopwatch_get();
	while (stopwatch_elapsed_us(started) < I2C_TIMEOUT_US) {
		bool is_busy = (ati_mm_read(W218X_GEN_INT_STATUS) & W218X_GEN_INT_STATUS_I2C_BUSY) != 0;
		if ((ati_mm_read(W218X_I2C_CNTL_0) & W218X_I2C_CNTL_0_I2C_GO) == 0)
			break;
		samples++;
		busy_samples += is_busy;
	}
	printf("# I2C_BUSY in %lu of %lu samples with I2C_GO, I2C_CNTL_0 0x%08lX\n", busy_samples, samples,
		ati_mm_read(W218X_I2C_CNTL_0));
	test_check("I2C_BUSY is set while I2C_GO is set", samples >= I2C_MIN_SAMPLES && busy_samples == samples);
	test_eq_u32("I2C_BUSY is clear after the transfer", 0,
		ati_mm_read(W218X_GEN_INT_STATUS) & W218X_GEN_INT_STATUS_I2C_BUSY);
}

static void test_i2c_source(void) {
	test_category("I2C source on MM_INT0");
	uint32_t enable = W218X_GEN_INT_CNTL_I2C_DATA_INT_EN;
	uint32_t id = 0;
	ati_camera_start();
	const struct camera_sensor *sensor = camera_sensor_detect(&id);
	if (!test_check("a camera sensor answers", sensor != NULL))
		return;
	ati_mm_write(W218X_GEN_INT_CNTL, 0);
	test_check("a transfer sets no status bit while the source is disabled",
		!transfer_sets_i2c_status(sensor->address, true));
	test_i2c_busy();
	ati_mm_write(W218X_GEN_INT_CNTL, enable);
	test_check("an acknowledged transfer sets the bit", transfer_sets_i2c_status(sensor->address, true));
	test_check("it drives MM_INT0 until acknowledged",
		pending_source_drives_int0(W218X_GEN_INT_STATUS_I2C_DATA_STAT, enable, W218X_DSP_INT_MASK_I2C_INT_MASK));
	ati_mm_write(W218X_GEN_INT_CNTL, enable);
	test_check("a transfer without an answer sets the bit", transfer_sets_i2c_status(ABSENT_ADDRESS, false));
	ati_mm_write(W218X_GEN_INT_CNTL, 0);
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_I2C_DATA_STAT);
	ati_camera_stop();
}

int main(void) {
	test_start("ATI interrupts");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	test_int0_output();
	test_int0_active_high();
	test_int0_masked_fall();
	test_int0_released();
	test_idle_outputs();
	test_int0_capture();
	test_int1_output();
	test_crtc_sources();
	test_cp_sources();
	test_i2c_source();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
