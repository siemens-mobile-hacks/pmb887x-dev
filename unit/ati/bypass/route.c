#include <pmb887x.h>
#include <lcd/PCF8882.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "ati/layers/layers.h"
#include "lcd/lcd-controller.h"
#include "lcd/lcd-transport.h"
#include "test.h"

#define PANEL_STATUS_BYTES 5U
#define DISPLAY_ON_BYTE 3U
#define DISPLAY_ON_BIT ((PCF8882_RDDST_DISPLAY_ON >> 8) & 0xFFU)
#define PANEL_PORT W218X_CLIBYP_CLIBYP_CLI_PORT_SELECT
#define BYTE_SWAP W218X_CLIBYP_CLIBYP_DATA_BYTE_SWAP
#define ROUTE_BITS (PANEL_PORT | BYTE_SWAP)

/* The host pins of DQ7:0, which DIF does not use in the bypass. */
static const uint32_t LOW_DATA_PINS[] = {
	GPIO_CIF_D0, GPIO_CIF_D1, GPIO_CIF_D2, GPIO_CIF_D3, GPIO_CIF_D4, GPIO_CIF_D5, GPIO_CIF_D6, GPIO_CIF_D7,
};

struct route {
	const char *name;
	uint32_t options;
	uint8_t low_byte;
	uint8_t high_byte;
	bool is_display_on;
};

static bool read_display_on(bool *is_on) {
	uint8_t status[PANEL_STATUS_BYTES] = { 0 };
	if (!lcd_transport->read_command(PCF8882_RDDST, status, sizeof(status)))
		return false;
	*is_on = (status[DISPLAY_ON_BYTE] & DISPLAY_ON_BIT) != 0;
	return true;
}

static void drive_low_data_pins(uint8_t value) {
	for (uint32_t i = 0; i < ARRAY_SIZE(LOW_DATA_PINS); i++)
		gpio_init_output(LOW_DATA_PINS[i], GPIO_OS_NONE, GPIO_PS_MANUAL, (value >> i) & 1U, GPIO_PPEN_PUSHPULL,
			GPIO_PDPU_NONE, GPIO_ENAQ_OFF);
}

/* The panel executes a command from either half of the bus, so the display state names the half that reached it. */
static void check_route(const struct route *route) {
	bool is_on = false;
	bool is_ready = lcd_transport->write_command(PCF8882_DISPON) && read_display_on(&is_on) && is_on;
	ati_mm_update(W218X_CLIBYP, ROUTE_BITS, route->options);
	ati_board_lcd_bypass_set(true);
	drive_low_data_pins(route->low_byte);
	bool is_written = lcd_transport->write_command(route->high_byte);
	ati_board_lcd_bypass_set(false);
	ati_mm_update(W218X_CLIBYP, ROUTE_BITS, ati_board_lcd_bypass_route & ROUTE_BITS);
	test_check(route->name, is_ready && is_written && read_display_on(&is_on) && is_on == route->is_display_on);
}

int main(void) {
	test_start("ATI W218x bypass route");
	const struct lcd_controller *lcd = ati_panel_open();
	if (lcd == NULL)
		return test_finish();
	static const struct route ROUTES[] = {
		{ "DATA_BYTE_SWAP passes DQ15:8", PANEL_PORT | BYTE_SWAP, PCF8882_NOP, PCF8882_DISPOFF, false },
		{ "DATA_BYTE_SWAP ignores DQ7:0", PANEL_PORT | BYTE_SWAP, PCF8882_DISPOFF, PCF8882_NOP, true },
		{ "without DATA_BYTE_SWAP DQ7:0 passes", PANEL_PORT, PCF8882_DISPOFF, PCF8882_NOP, false },
		{ "without DATA_BYTE_SWAP DQ15:8 is ignored", PANEL_PORT, PCF8882_NOP, PCF8882_DISPOFF, true },
		{ "CLI_PORT_SELECT 0 does not reach the panel on the second port", BYTE_SWAP, PCF8882_DISPOFF,
			PCF8882_DISPOFF, true },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(ROUTES); i++)
		check_route(&ROUTES[i]);
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
