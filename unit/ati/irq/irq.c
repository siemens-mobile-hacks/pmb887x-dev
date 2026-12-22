#include <pmb887x.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "ati/common/cp.h"
#include "test.h"

#define CRTC_FRAME_US (ATI_CRTC_H_TOTAL * ATI_CRTC_V_TOTAL * 1000UL / ATI_BOARD_REFERENCE_KHZ)
#define CRTC_COUNT_US 100000UL
#define CRTC_FRAME_TIMEOUT_US 20000U
#define CP_RING_TIMEOUT_US 20000U
#define INT0_DISCHARGE_MIN_US 1000U
#define INT0_DISCHARGE_TIMEOUT_US 200000U

static bool int0_is_low(void) {
	stopwatch_usleep_wd(20);
	return !gpio_get(GPIO_MM_INT0);
}

static bool cli_complete_once(void) {
	uint32_t elapsed_us = 0;
	return ati_cli_execute(0, 16, &elapsed_us);
}

static void test_int0_output(void) {
	test_category("MM_INT0 output");
	gpio_init_input(GPIO_MM_INT0, GPIO_IS_NONE, GPIO_PS_MANUAL, GPIO_PDPU_PULLUP, GPIO_ENAQ_OFF);
	ati_mm_write(W218X_CLI_CNTL, ati_mm_read(W218X_CLI_CNTL) | W218X_CLI_CNTL_EN_CLI);
	test_check("released at reset", !int0_is_low());

	ati_mm_write(W218X_GEN_INT_CNTL, W218X_GEN_INT_CNTL_CLI_ACTIVE_INT_EN);
	test_check("CLI transfer completes", cli_complete_once());
	test_check("reset CIF_CNTL/CIF_IO: a pending source leaves the pin released", !int0_is_low());
	ati_mm_write(W218X_CIF_IO, ati_mm_read(W218X_CIF_IO) | W218X_CIF_IO_INTB_SRP);
	test_check("CIF_IO.INTB_SRP alone leaves the pin released", !int0_is_low());
	uint32_t cif_cntl = ati_mm_read(W218X_CIF_CNTL) & ~W218X_CIF_CNTL_INTERRUPT_ACTIVE_HIGH;
	ati_mm_write(W218X_CIF_CNTL, cif_cntl | W218X_CIF_CNTL_INTB_OE);
	test_check("CIF_CNTL.INTB_OE drives the pending source low", int0_is_low());
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_CLI_ACTIVE_STAT);
	test_check("released while no source is pending", !int0_is_low());
	test_check("CLI transfer completes", cli_complete_once());
	test_check("pending and enabled source pulls the pin low", int0_is_low());
	ati_mm_write(W218X_GEN_INT_CNTL, 0);
	test_check("GEN_INT_CNTL masking releases the pin", !int0_is_low());
	ati_mm_write(W218X_GEN_INT_CNTL, W218X_GEN_INT_CNTL_CLI_ACTIVE_INT_EN);
	test_check("unmasking a still pending source pulls it low again", int0_is_low());
	ati_mm_write(W218X_CIF_CNTL, ati_mm_read(W218X_CIF_CNTL) & ~W218X_CIF_CNTL_INTB_OE);
	test_check("clearing INTB_OE releases the pin", !int0_is_low());
	ati_mm_write(W218X_CIF_CNTL, ati_mm_read(W218X_CIF_CNTL) | W218X_CIF_CNTL_INTB_OE);
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_CLI_ACTIVE_STAT);
	test_check("acknowledging the status releases the pin", !int0_is_low());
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
	test_check("nothing pending: the pin follows a pull-up", !int0_is_low());
	int0_input_init(GPIO_PDPU_PULLDOWN);
	test_check("nothing pending: the pin follows a pull-down", int0_is_low());
	test_check("CLI transfer completes", cli_complete_once());
	test_check("a pending source drives the pin high", !int0_is_low());
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_CLI_ACTIVE_STAT);
	test_check("acknowledging the status releases the pin", int0_is_low());

	int0_input_init(GPIO_PDPU_NONE);
	test_check("CLI transfer completes", cli_complete_once());
	test_check("a pending source drives the pin high without a pull", !int0_is_low());
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_CLI_ACTIVE_STAT);
	uint32_t fall_us = int0_fall_us();
	printf("# the released pin falls after %lu us\n", fall_us);
	test_check("the released pin without a pull keeps its level and then falls",
		test_u32_in_interval(fall_us, INT0_DISCHARGE_MIN_US, INT0_DISCHARGE_TIMEOUT_US - 1));
	ati_mm_write(W218X_CIF_IO, ati_mm_read(W218X_CIF_IO) | W218X_CIF_IO_EN_INTB_PD);
	test_check("CLI transfer completes", cli_complete_once());
	test_check("a pending source drives the pin high against EN_INTB_PD", !int0_is_low());
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_CLI_ACTIVE_STAT);
	test_check("EN_INTB_PD pulls the released pin low", int0_is_low());
	ati_mm_write(W218X_CIF_IO, ati_mm_read(W218X_CIF_IO) & ~W218X_CIF_IO_EN_INTB_PD);

	int0_input_init(GPIO_PDPU_PULLUP);
	ati_mm_write(W218X_CIF_CNTL, ati_mm_read(W218X_CIF_CNTL) & ~W218X_CIF_CNTL_INTERRUPT_ACTIVE_HIGH);
}

static void test_int1_output(void) {
	test_category("MM_INT1 output");
	gpio_init_input(GPIO_MM_INT1, GPIO_IS_NONE, GPIO_PS_MANUAL, GPIO_PDPU_PULLUP, GPIO_ENAQ_OFF);
	ati_mm_update(W218X_CIF_CNTL_DBG, W218X_CIF_CNTL_DBG_INT1_ACTIVE_HIGH, W218X_CIF_CNTL_DBG_INT1_OE);
	ati_mm_write(W218X_GEN_INT_CNTL, W218X_GEN_INT_CNTL_CLI_ACTIVE_INT_EN);
	test_check("CLI transfer completes", cli_complete_once());
	stopwatch_usleep_wd(20);
	test_check("a GEN_INT_STATUS source does not reach MM_INT1", gpio_get(GPIO_MM_INT1));
	test_check("the same source drives MM_INT0", int0_is_low());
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

static bool pending_source_drives_int0(uint32_t status_bit, uint32_t enable_bit) {
	ati_mm_write(W218X_GEN_INT_CNTL, enable_bit);
	stopwatch_usleep(20);
	bool low = int0_is_low();
	ati_mm_write(W218X_GEN_INT_STATUS, status_bit);
	stopwatch_usleep(20);
	bool released = !int0_is_low();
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
			pending_source_drives_int0(SOURCES[i].bit, SOURCES[i].enable));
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
		pending_source_drives_int0(W218X_GEN_INT_STATUS_GUI_IDLE_STAT, W218X_GEN_INT_CNTL_GUI_IDLE_INT_EN));
	ati_mm_write(W218X_GEN_INT_CNTL, W218X_GEN_INT_CNTL_PM4_IDLE_INT_EN);
	test_check("PM4_IDLE enabled in GEN_INT_CNTL drives MM_INT0 while the CP is idle", int0_is_low());
	ati_mm_write(W218X_GEN_INT_CNTL, 0);
	test_check("masking PM4_IDLE releases MM_INT0", !int0_is_low());
}

int main(void) {
	test_start("ATI interrupts");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	test_int0_output();
	test_int0_active_high();
	test_int1_output();
	test_crtc_sources();
	test_cp_sources();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
