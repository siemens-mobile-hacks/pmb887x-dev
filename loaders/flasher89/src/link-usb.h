#pragma once

#include <stdbool.h>
#include <stdint.h>

#include <pmb887x.h>

void link_usb_resume(void);
bool link_usb_read(uint8_t *bytes, uint32_t size, stopwatch_t idle_timeout);
void link_usb_continue_tx(void);
bool link_usb_is_tx_idle(void);
