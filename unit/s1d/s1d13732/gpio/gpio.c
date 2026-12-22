#include <pmb887x.h>

#include "s1d/common/s1d.h"
#include "s1d/s1d13732/common/s1d13732-board.h"
#include "s1d/s1d13732/common/s1d13732-host.h"
#include "test.h"

#define OUTPUTS (S1D13732_GPIO_CFG_0_GPIO0_CFG | S1D13732_GPIO_CFG_0_GPIO1_CFG)

static uint16_t read_levels(void) {
	return s1d13732_register_read(S1D13732_GPIO_STATUS_0) & OUTPUTS;
}

static void check_levels(const char *name) {
	for (uint16_t levels = 0; levels <= OUTPUTS; levels++) {
		s1d13732_register_write(S1D13732_GPIO_STATUS_0, levels);
		test_eq_u32(name, levels, read_levels());
	}
}

int main(void) {
	test_start("S1D13732 GPIO");
	s1d_init();

	test_category("Outputs");
	s1d13732_register_write(S1D13732_GPIO_CFG_0, OUTPUTS);
	check_levels("level reads back in power save");
	s1d_start();
	check_levels("level reads back with the clock running");

	test_category("Software reset");
	s1d13732_register_write(S1D13732_SW_RESET, 0);
	test_eq_u32("direction is kept", OUTPUTS, s1d13732_register_read(S1D13732_GPIO_CFG_0) & OUTPUTS);
	test_eq_u32("level is kept", OUTPUTS, read_levels());

	test_category("Inputs");
	s1d13732_register_write(S1D13732_GPIO_CFG_0, 0);
	s1d13732_register_write(S1D13732_GPIO_INPUT_EN_0, OUTPUTS);
	s1d13732_register_write(S1D13732_GPIO_PULL_DOWN_CTRL_0, OUTPUTS);
	stopwatch_usleep_wd(1000);
	test_eq_u32("pull-down brings a released pin low", 0, read_levels());
	return test_finish();
}
