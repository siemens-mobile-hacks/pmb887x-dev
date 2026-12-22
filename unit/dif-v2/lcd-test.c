#include <pmb887x.h>

#include "lcd/lcd-controller-test.h"
#include "lcd/lcd-controller.h"
#include "lcd/lcd-transport.h"
#include "lcd-board.h"
#if defined(BOARD_SIEMENS_C81)
#include "lcd-transport-ati.h"
#endif
#include "test.h"

#if !defined(BOARD_SIEMENS_E71) && !defined(BOARD_SIEMENS_EL71) && !defined(BOARD_LG_KE970) && \
	!defined(BOARD_SIEMENS_C81)
#error The DIFv2 LCD test currently requires BOARD=siemens-e71, siemens-el71, lg-ke970 or siemens-c81
#endif

static void test_reset_values(void) {
	test_category("Reset values");
	SCU_RST_REQ |= SCU_RST_REQ_DISP;
	SCU_RST_REQ &= ~SCU_RST_REQ_DISP;

	test_eq_u32("CLC reset value", MOD_CLC_DISR | MOD_CLC_DISS, DIF_CLC);
	DIF_CLC = 1U << MOD_CLC_RMC_SHIFT;
	test_module_id("module ID", 0xF043C000, DIF_ID);
	test_eq_u32("RUNCTRL reset value", 0, DIF_RUNCTRL);
	test_eq_u32("CON reset value", 0, DIF_CON);
	test_eq_u32("PERREG reset value", 0, DIF_PERREG);
	test_eq_u32("CSREG reset value", 0, DIF_CSREG);
	test_eq_u32("LCDTIM1 reset value", 0, DIF_LCDTIM1);
	test_eq_u32("LCDTIM2 reset value", 0, DIF_LCDTIM2);
	test_eq_u32("STARTLCDRD reset value", 0, DIF_STARTLCDRD);
	test_eq_u32("STAT reset value", 0, DIF_STAT);
	test_eq_u32("COEFF_REG1 reset value", 0, DIF_COEFF_REG1);
	test_eq_u32("COEFF_REG2 reset value", 0, DIF_COEFF_REG2);
	test_eq_u32("COEFF_REG3 reset value", 0, DIF_COEFF_REG3);
	test_eq_u32("OFFSET reset value", 0, DIF_OFFSET);
	test_eq_u32("PBCCON reset value", 0, DIF_PBCCON);
	test_eq_u32("BMREG0 identity mapping", 0x14830820, DIF_BMREG0);
	test_eq_u32("BMREG1 identity mapping", 0x2D4920E6, DIF_BMREG1);
	test_eq_u32("BMREG2 identity mapping", 0x460F39AC, DIF_BMREG2);
	test_eq_u32("BMREG3 identity mapping", 0x5ED55272, DIF_BMREG3);
	test_eq_u32("BMREG4 identity mapping", 0x779B6B38, DIF_BMREG4);
	test_eq_u32("BMREG5 identity mapping", 0x000003FE, DIF_BMREG5);
	test_eq_u32("BCSEL0 reset value", 0, DIF_BCSEL0);
	test_eq_u32("BCSEL1 reset value", 0, DIF_BCSEL1);
	test_eq_u32("BCREG reset value", 0, DIF_BCREG);
	test_eq_u32("INVERT_BIT reset value", 0, DIF_INVERT_BIT);
	test_eq_u32("SYNC_CONFIG reset value", 0, DIF_SYNC_CONFIG);
	test_eq_u32("SYNC_COUNT reset value", 0, DIF_SYNC_COUNT);
	test_eq_u32("BR reset value", 0, DIF_BR);
	test_eq_u32("FDIV reset value", 0, DIF_FDIV);
	test_eq_u32("RXFIFO_CFG reset value", DIF_RXFIFO_CFG_RXBS_4_WORD, DIF_RXFIFO_CFG);
	test_eq_u32("RPS_STAT reset value", 0, DIF_RPS_STAT);
	test_eq_u32("RXFFS_STAT reset value", 0, DIF_RXFFS_STAT);
	test_eq_u32("TXFIFO_CFG reset value", DIF_TXFIFO_CFG_TXBS_8_WORD, DIF_TXFIFO_CFG);
	test_eq_u32("TPS_CTRL reset value", 0, DIF_TPS_CTRL);
	test_eq_u32("TXFFS_STAT reset value", 0, DIF_TXFFS_STAT);
	// ERRIRQSM may be retained while CLC is disabled and configured by a previous payload.
	test_eq_u32("ERRIRQSS reset value", 0, DIF_ERRIRQSS);
	test_eq_u32("RIS reset value", 0, DIF_RIS);
	test_eq_u32("IMSC reset value", 0, DIF_IMSC);
	test_eq_u32("MIS reset value", 0, DIF_MIS);
	test_eq_u32("DMAE reset value", 0, DIF_DMAE);
}

#if defined(BOARD_SIEMENS_C81)
const struct lcd_transport *lcd_transport = &lcd_transport_ati;

static const struct lcd_controller *controller_detect(bool *can_read) {
	*can_read = true;
	return lcd_transport_ati_detect_controller();
}
#else
const struct lcd_transport *lcd_transport = &lcd_transport_dif;

static const struct lcd_controller *controller_detect(bool *can_read) {
	uint32_t detected_id = UINT32_MAX;
	const struct lcd_controller *lcd = lcd_controller_detect(&detected_id);
	if (lcd == NULL)
		return NULL;
	test_check("controller ID is supported by selected backend", lcd_controller_matches_id(lcd, detected_id));
	*can_read = detected_id != LCD_CONTROLLER_ID_UNAVAILABLE;
	return lcd;
}
#endif

int main(void) {
	test_start("DIFv2 LCD controller");
	test_reset_values();

	lcd_transport->init();
	lcd_board_initialize_light();

	test_category("Controller detection and initialization");
	bool can_read = false;
	const struct lcd_controller *lcd = controller_detect(&can_read);
	test_check("supported LCD controller detected", lcd != NULL);
	if (lcd == NULL)
		return test_finish();
	lcd_controller_reset(lcd);
	test_check("controller initializes", lcd->initialize());
	lcd_board_enable_backlight();

	lcd_test_controller(lcd, can_read);

	return test_finish();
}
