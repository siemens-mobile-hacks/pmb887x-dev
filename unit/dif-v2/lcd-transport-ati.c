#include <pmb887x.h>
#include <lcd/PCF8882.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "lcd/lcd-controller.h"
#include "lcd/lcd-transport.h"
#include "lcd-transport-ati.h"
#include "test.h"

#define DIF_TIMEOUT_MS 100U
#define PANEL_DATA_PADS (0xFFU << ATI_LCD_PAD_LCDD8)
#define PANEL_CONTROL_PADS (W218X_GENLCD_CNTL1_DCLK_OE | W218X_GENLCD_CNTL1_LS_OE | W218X_GENLCD_CNTL1_GS_OE)
#define PANEL_IDLE_PADS \
	(BIT(ATI_LCD_PAD_LCDD16) | BIT(ATI_LCD_PAD_DCLK) | BIT(ATI_LCD_PAD_LS) | BIT(ATI_LCD_PAD_GS) | \
		BIT(ATI_LCD_PAD_GCLK))
#define PANEL_SLEEP_IN_US 150000U
#define PANEL_RESET_PULSE_US 1000000U
#define PANEL_RESET_RECOVERY_US 150000U
#define BYPASS_WRITE_TIM1 (0x10U << DIF_LCDTIM1_ACCESSCYCLE_SHIFT)
#define BYPASS_WRITE_TIM2 \
	((0x0CU << DIF_LCDTIM2_CSDEACT_SHIFT) | (0x02U << DIF_LCDTIM2_WRRDACT_SHIFT) | \
		(0x08U << DIF_LCDTIM2_WRRDDEACT_SHIFT))

static bool bypass_active;
static enum ati_board_panel panel;

static void dif_select_pins(void) {
	uint32_t control = GPIO_IS_ALT0 | GPIO_OS_ALT0 | GPIO_PS_ALT | GPIO_DATA_HIGH;
	GPIO_PIN(GPIO_DIF_CD) = control;
	GPIO_PIN(GPIO_DIF_CS1) = control;
	GPIO_PIN(GPIO_DIF_WR) = control;
	GPIO_PIN(GPIO_DIF_RD) = control;

	GPIO_PIN(GPIO_DIF_D0) = GPIO_IS_ALT0 | GPIO_OS_ALT0 | GPIO_PS_ALT;
	uint32_t data = GPIO_IS_ALT0 | GPIO_OS_ALT0 | GPIO_PS_ALT | GPIO_PDPU_PULLDOWN;
	GPIO_PIN(GPIO_DIF_D1) = data;
	GPIO_PIN(GPIO_DIF_D2) = data;
	GPIO_PIN(GPIO_DIF_D3) = data;
	GPIO_PIN(GPIO_DIF_D4) = data;
	GPIO_PIN(GPIO_DIF_D5) = data;
	GPIO_PIN(GPIO_DIF_D6) = data;
	GPIO_PIN(GPIO_DIF_D7) = data;
}

static void dif_configure(void) {
	DIF_CLC = 1U << MOD_CLC_RMC_SHIFT;
	DIF_RUNCTRL = 0;
	DIF_CON = 0;
	DIF_PERREG = DIF_PERREG_DIFPERMODE_PARALLEL;
	DIF_TXFIFO_CFG = DIF_TXFIFO_CFG_TXBS_8_WORD | DIF_TXFIFO_CFG_TXFA_4 | DIF_TXFIFO_CFG_TXFC;
	DIF_RXFIFO_CFG = DIF_RXFIFO_CFG_RXBS_4_WORD | DIF_RXFIFO_CFG_RXFA_4 | DIF_RXFIFO_CFG_RXFC;
	DIF_LCDTIM1 = BYPASS_WRITE_TIM1;
	DIF_LCDTIM2 = BYPASS_WRITE_TIM2;
	DIF_CSREG = DIF_CSREG_CS1 | DIF_CSREG_CD | DIF_CSREG_BSCONF_1x8BIT;
	DIF_RUNCTRL = DIF_RUNCTRL_RUN;
}

static bool dif_wait_idle(void) {
	stopwatch_t started = stopwatch_get();
	while ((DIF_STAT & DIF_STAT_BSY) != 0 && stopwatch_elapsed_ms(started) < DIF_TIMEOUT_MS)
		test_watchdog_serve();
	return (DIF_STAT & DIF_STAT_BSY) == 0;
}

static bool dif_write_byte(bool command, uint8_t value) {
	if (!dif_wait_idle())
		return false;
	DIF_RUNCTRL = 0;
	DIF_CSREG = DIF_CSREG_CS1 | DIF_CSREG_BSCONF_1x8BIT | (command ? DIF_CSREG_CD : 0);
	DIF_RUNCTRL = DIF_RUNCTRL_RUN;
	DIF_TXD = value;
	return dif_wait_idle();
}

static void bypass_enter(void) {
	if (bypass_active)
		return;
	dif_select_pins();
	ati_board_lcd_bypass_set(true);
	bypass_active = true;
}

static void bypass_leave(void) {
	if (!bypass_active)
		return;
	ati_board_lcd_bypass_set(false);
	bypass_active = false;
}

static uint32_t panel_selected_pads(void) {
	return PANEL_IDLE_PADS & ~BIT(ati_board_panel_select_pad);
}

static void panel_pads_set(uint32_t levels) {
	ati_mm_write(W218X_LCD_PAD_OUT, W218X_LCD_PAD_OUT_GPIO_ALL | levels);
}

static void panel_pads_drive_data(bool output) {
	ati_mm_write(W218X_LCDD_CNTL2, (output ? PANEL_DATA_PADS : 0) | BIT(ATI_LCD_PAD_LCDD16));
	ati_mm_write(W218X_LCD_PAD_IE, output ? 0 : PANEL_DATA_PADS);
}

static void panel_pads_begin(void) {
	bypass_leave();
	panel_pads_set(PANEL_IDLE_PADS);
}

static bool panel_pads_end(uint32_t timeouts) {
	panel_pads_drive_data(true);
	return ati_read_timeouts == timeouts;
}

static void panel_pads_write_command(uint8_t command) {
	panel_pads_drive_data(true);
	uint32_t levels = (panel_selected_pads() & ~(PANEL_DATA_PADS | BIT(ATI_LCD_PAD_LS))) |
		((uint32_t) command << ATI_LCD_PAD_LCDD8);
	panel_pads_set(levels);
	panel_pads_set(levels & ~BIT(ATI_LCD_PAD_GS));
	panel_pads_set(levels);
}

static uint8_t panel_pads_read_byte(void) {
	panel_pads_set(panel_selected_pads() & ~BIT(ATI_LCD_PAD_GCLK));
	uint32_t levels = ati_mm_read(W218X_LCD_PAD_IN);
	panel_pads_set(panel_selected_pads());
	return levels >> ATI_LCD_PAD_LCDD8;
}

static void transport_init(void) {
	if (!ati_power_on())
		printf("# ATI does not answer after power-up\n");
	panel = ati_board_panel_detect();
	dif_configure();
	ati_mm_write(W218X_LCDD_CNTL2, PANEL_DATA_PADS | BIT(ATI_LCD_PAD_LCDD16));
	ati_mm_write(W218X_GENLCD_CNTL1, PANEL_CONTROL_PADS);
	ati_mm_write(W218X_GENLCD_CNTL2, W218X_GENLCD_CNTL2_GCLK_OE);
	/* GCLK is the panel XRD and is not bypassed: outside the pad GPIO mode the CLI core holds it low and the panel
	 * drives the bus in every data cycle, and every switch between the core and GPIO modes can strobe GS. The pads
	 * therefore enter the GPIO mode once, with GCLK high, and keep it; bypass drives the bypassed pads over it. */
	panel_pads_set(PANEL_IDLE_PADS);
	ati_mm_update(W218X_HOST_IF_CNTL, 0, W218X_HOST_IF_CNTL_DIF_BYPASS_DISCONNECT);
	ati_mm_write(W218X_CLIBYP, W218X_CLIBYP_CLIBYP_ENABLE | W218X_CLIBYP_CLIBYP_PIN_POL |
		W218X_CLIBYP_CLIBYP_PIN_SELECT | ati_board_lcd_bypass_route);
}

/* Measured: once the panel has left sleep, a 10 ms low pulse on its reset pad leaves it ignoring reads until a later
 * long pulse; entering sleep first and holding the pad low for a second always restores it. */
static void transport_reset_controller(void) {
	bypass_enter();
	dif_write_byte(true, PCF8882_SLPIN);
	bypass_leave();
	stopwatch_usleep_wd(PANEL_SLEEP_IN_US);
	panel_pads_set(PANEL_IDLE_PADS & ~BIT(ATI_LCD_PAD_LCDD16));
	stopwatch_usleep_wd(PANEL_RESET_PULSE_US);
	panel_pads_set(PANEL_IDLE_PADS);
	stopwatch_usleep_wd(PANEL_RESET_RECOVERY_US);
}

static bool transport_sync_parallel_interface(void) {
	return true;
}

static bool transport_write_command(uint8_t command) {
	bypass_enter();
	return dif_write_byte(true, command);
}

static bool transport_write_data(const uint8_t *data, uint32_t size) {
	bypass_enter();
	bool success = true;
	for (uint32_t i = 0; i < size; i++)
		success &= dif_write_byte(false, data[i]);
	return success;
}

static bool transport_read_data(uint8_t *data, uint32_t size) {
	uint32_t timeouts = ati_read_timeouts;
	panel_pads_begin();
	panel_pads_drive_data(false);
	for (uint32_t i = 0; i < size; i++) {
		panel_pads_set(panel_selected_pads());
		data[i] = panel_pads_read_byte();
		panel_pads_set(PANEL_IDLE_PADS);
	}
	return panel_pads_end(timeouts);
}

static bool transport_begin_data_stream(void) {
	bypass_enter();
	return true;
}

static bool transport_write_data_word(uint16_t data) {
	return dif_write_byte(false, data >> 8) && dif_write_byte(false, data);
}

static bool transport_end_data_stream(void) {
	return true;
}

/* The panel answers a read only while its chip select stays low from the command through the dummy and data
 * bytes. */
static bool transport_read_command(uint8_t command, uint8_t *data, uint32_t size) {
	uint32_t timeouts = ati_read_timeouts;
	panel_pads_begin();
	panel_pads_set(panel_selected_pads());
	panel_pads_write_command(command);
	panel_pads_drive_data(false);
	panel_pads_set(panel_selected_pads());
	for (uint32_t i = 0; i < size; i++)
		data[i] = panel_pads_read_byte();
	panel_pads_set(PANEL_IDLE_PADS);
	return panel_pads_end(timeouts);
}

void lcd_transport_ati_release_bus(void) {
	bypass_leave();
}

const struct lcd_controller *lcd_transport_ati_detect_controller(void) {
	printf("# panel type %u\n", panel);
	return ati_board_lcd_controller(panel);
}

const struct lcd_transport lcd_transport_ati = {
	.init = transport_init,
	.reset_controller = transport_reset_controller,
	.sync_parallel_interface = transport_sync_parallel_interface,
	.write_command = transport_write_command,
	.write_data = transport_write_data,
	.read_data = transport_read_data,
	.read_command = transport_read_command,
	.begin_data_stream = transport_begin_data_stream,
	.write_data_word = transport_write_data_word,
	.end_data_stream = transport_end_data_stream,
};
