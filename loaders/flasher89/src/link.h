#pragma once

#include <stdbool.h>
#include <stdint.h>

void link_init(void);
bool link_is_usb(void);
void link_suspend(void);
void link_resume(void);
bool link_read(void *data, uint32_t size, uint32_t idle_timeout_ms);
void link_write(const void *data, uint32_t size);
void link_write_async(const void *data, uint32_t size);
void link_flush(void);
void link_set_speed(uint32_t baud_rate);
void link_confirm_speed(void);
void link_restore_unconfirmed_speed(void);
