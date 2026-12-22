#pragma once

#include "lcd/lcd-controller.h"

const struct lcd_controller *lcd_transport_ati_detect_controller(void);
void lcd_transport_ati_release_bus(void);
