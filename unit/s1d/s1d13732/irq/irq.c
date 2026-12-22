#include <pmb887x.h>

#include "s1d/common/s1d.h"
#include "s1d/s1d13732/common/s1d13732-board.h"
#include "s1d/s1d13732/common/s1d13732-host.h"
#include "s1d/s1d13732/common/s1d13732-rgb.h"
#include "test.h"

#define LINE_SETTLE_US 20U
#define FRAME_TIMEOUT_MS 100U
#define MEMORY_ERRORS \
	(S1D13732_IND_IF_INT_STATUS_MEM_WRITE_ERROR_INT_FLAG | S1D13732_IND_IF_INT_STATUS_MEM_READ_ERROR_INT_FLAG)

static bool is_int_asserted(void) {
	stopwatch_usleep_wd(LINE_SETTLE_US);
	return gpio_get(GPIO_CIF_INT);
}

static void test_manual_requests(void) {
	static const struct {
		const char *name;
		uint16_t request;
		uint16_t enable;
		uint16_t status;
	} SOURCES[] = {
		{ "debug", S1D13732_INT_CTRL_1_DEBUG_MANUAL_INT, S1D13732_INT_CTRL_0_DEBUG_INT_EN,
			S1D13732_INT_STATUS_DEBUG_INT_STATUS },
		{ "BitBLT", S1D13732_INT_CTRL_1_BITBLT_MANUAL_INT, S1D13732_INT_CTRL_0_BITBLT_INT_EN,
			S1D13732_INT_STATUS_BITBLT_INT_STATUS },
		{ "JPEG", S1D13732_INT_CTRL_1_JPEG_MANUAL_INT, S1D13732_INT_CTRL_0_JPEG_INT_EN,
			S1D13732_INT_STATUS_JPEG_INT_STATUS },
		{ "camera", S1D13732_INT_CTRL_1_CAMERA_MANUAL_INT, S1D13732_INT_CTRL_0_CAMERA_INT_EN,
			S1D13732_INT_STATUS_CAMERA_INT_STATUS },
		{ "host", S1D13732_INT_CTRL_1_HOST_MANUAL_INT, S1D13732_INT_CTRL_0_HOST_INT_EN,
			S1D13732_INT_STATUS_HOST_INT_STATUS },
		{ "SD card", S1D13732_INT_CTRL_1_SD_MANUAL_INT, S1D13732_INT_CTRL_0_SD_INT_EN,
			S1D13732_INT_STATUS_SD_INT_STATUS },
	};

	test_category("Manual requests");
	test_check("INT is low without a request", !is_int_asserted());
	for (uint32_t i = 0; i < ARRAY_SIZE(SOURCES); i++) {
		printf("# source: %s\n", SOURCES[i].name);
		s1d13732_register_write(S1D13732_INT_CTRL_0, (uint16_t) ~SOURCES[i].enable);
		s1d13732_register_write(S1D13732_INT_CTRL_1, SOURCES[i].request);
		test_eq_u32(
			"request status ignores the mask",
			SOURCES[i].status,
			s1d13732_register_read(S1D13732_INT_REQ_STATUS)
		);
		test_eq_u32("masked request is hidden", 0, s1d13732_register_read(S1D13732_INT_STATUS));
		test_check("masked request keeps INT low", !is_int_asserted());

		s1d13732_register_write(S1D13732_INT_CTRL_0, SOURCES[i].enable);
		test_eq_u32("enabled request is reported", SOURCES[i].status, s1d13732_register_read(S1D13732_INT_STATUS));
		test_check("enabled request raises INT", is_int_asserted());

		s1d13732_register_write(S1D13732_INT_CTRL_1, 0);
		test_eq_u32("removed request clears the status", 0, s1d13732_register_read(S1D13732_INT_STATUS));
		test_check("removed request lowers INT", !is_int_asserted());
	}
	s1d13732_register_write(S1D13732_INT_CTRL_0, 0);
}

static void test_memory_error(void) {
	uint16_t value;

	test_category("Memory read error");
	s1d13732_register_write(S1D13732_IND_IF_INT_STATUS, MEMORY_ERRORS);
	s1d13732_register_write(S1D13732_INT_CTRL_0, S1D13732_INT_CTRL_0_HOST_INT_EN);
	s1d13732_memory_set_write_address(0);
	s1d13732_burst_read(S1D13732_MEM_PORT, &value, 1);
	test_check("disabled error keeps INT low", !is_int_asserted());
	test_eq_u32("disabled error makes no request", 0, s1d13732_register_read(S1D13732_INT_REQ_STATUS));

	s1d13732_register_write(S1D13732_IND_IF_INT_CTRL, S1D13732_IND_IF_INT_CTRL_MEM_READ_ERROR_INT_EN);
	test_eq_u32(
		"enabled error is a host interrupt",
		S1D13732_INT_STATUS_HOST_INT_STATUS,
		s1d13732_register_read(S1D13732_INT_STATUS)
	);
	test_check("enabled error raises INT", is_int_asserted());

	s1d13732_register_write(S1D13732_IND_IF_INT_STATUS, MEMORY_ERRORS);
	test_eq_u32("clearing the flag clears the status", 0, s1d13732_register_read(S1D13732_INT_STATUS));
	test_check("clearing the flag lowers INT", !is_int_asserted());
	s1d13732_register_write(S1D13732_IND_IF_INT_CTRL, 0);
	s1d13732_register_write(S1D13732_INT_CTRL_0, 0);
}

static bool wait_debug_flag(uint16_t flag) {
	stopwatch_t start = stopwatch_get();
	while ((s1d13732_register_read(S1D13732_DEBUG_STATUS) & flag) == 0) {
		if (stopwatch_elapsed_ms(start) >= FRAME_TIMEOUT_MS)
			return false;
	}
	return true;
}

static void test_frame_event(void) {
	uint16_t flag = S1D13732_DEBUG_STATUS_LCD_IF_COMPLETE_FLAG;

	test_category("Panel frame event");
	s1d13732_rgb_start(256, 256, 20);
	s1d13732_register_write(S1D13732_DEBUG_STATUS, flag);
	test_check("disabled event sets no flag", !wait_debug_flag(flag));

	s1d13732_register_write(S1D13732_INT_CTRL_DEBUG, S1D13732_INT_CTRL_DEBUG_LCD_IF_INT_EN);
	s1d13732_register_write(S1D13732_INT_CTRL_0, S1D13732_INT_CTRL_0_DEBUG_INT_EN);
	test_check("frame sets the flag", wait_debug_flag(flag));
	test_check("frame raises INT", is_int_asserted());
	s1d13732_register_write(S1D13732_DEBUG_STATUS, flag);
	test_eq_u32("writing one clears the flag", 0, s1d13732_register_read(S1D13732_DEBUG_STATUS) & flag);
	test_check("cleared flag lowers INT", !is_int_asserted());
	test_check("next frame sets the flag again", wait_debug_flag(flag));
	s1d13732_register_write(S1D13732_INT_CTRL_DEBUG, 0);
	s1d13732_register_write(S1D13732_INT_CTRL_0, 0);
}

int main(void) {
	test_start("S1D13732 interrupts");
	s1d_init();
	s1d13732_board_release_fpdat();
	gpio_init_input(GPIO_CIF_INT, GPIO_IS_NONE, GPIO_PS_MANUAL, GPIO_PDPU_NONE, GPIO_ENAQ_OFF);
	s1d_start();
	test_manual_requests();
	test_memory_error();
	test_frame_event();
	return test_finish();
}
