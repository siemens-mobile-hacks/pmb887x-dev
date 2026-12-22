#include <pmb887x.h>

#include "s1d/common/s1d.h"
#include "s1d/s1d13732/common/s1d13732-board.h"
#include "s1d/s1d13732/common/s1d13732-host.h"
#include "test.h"

#define REGISTER_VALUE 0x0040U
#define PANEL_VALUE 0x0080U

static void send_panel_words(void) {
	gpio_set(GPIO_CIF_CS_DISPLAY, false);
	s1d13732_host_send_command(S1D13732_COMMAND_WRITE);
	s1d13732_host_send_data(S1D13732_SD_IF_EN);
	s1d13732_host_send_data(PANEL_VALUE);
	gpio_set(GPIO_CIF_CS_DISPLAY, true);
}

static void test_register_isolation(void) {
	static const struct {
		const char *name;
		uint16_t bypass_enable;
	} CASES[] = {
		{ "bypass off: panel words do not write a register", 0 },
		{ "bypass on: panel words do not write a register", S1D13732_MISC_CFG_LCD_BYPASS_EN },
	};
	uint16_t mode = S1D13732_BYPASS_MODE_LCD2_SERIAL << S1D13732_MISC_CFG_LCD_BYPASS_MODE_SHIFT;

	test_category("Panel chip select without the register chip select");
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		s1d13732_register_write(S1D13732_MISC_CFG, mode | CASES[i].bypass_enable);
		s1d13732_register_write(S1D13732_SD_IF_EN, REGISTER_VALUE);
		send_panel_words();
		test_eq_u32(CASES[i].name, REGISTER_VALUE, s1d13732_register_read(S1D13732_SD_IF_EN));
		test_eq_u32("next register read works", S1D13732_PRODUCT_ID, s1d13732_register_read(S1D13732_PRODUCT_INFO));
	}
}

static void test_interrupted_transaction(void) {
	test_category("Panel words inside a register write");
	s1d13732_register_write(S1D13732_SD_IF_EN, 0);
	s1d13732_host_select(true);
	s1d13732_host_send_command(S1D13732_COMMAND_WRITE);
	s1d13732_host_select(false);
	send_panel_words();
	s1d13732_host_select(true);
	s1d13732_host_send_data(S1D13732_SD_IF_EN);
	s1d13732_host_select(false);
	s1d13732_host_select(true);
	s1d13732_host_send_data(REGISTER_VALUE);
	s1d13732_host_select(false);
	test_eq_u32("register write completes", REGISTER_VALUE, s1d13732_register_read(S1D13732_SD_IF_EN));
}

int main(void) {
	test_start("S1D13732 serial panel bypass");
	s1d_init();
	s1d13732_board_release_fpdat();
	gpio_set(GPIO_CIF_CS_DISPLAY, true);
	test_register_isolation();
	test_interrupted_transaction();
	return test_finish();
}
