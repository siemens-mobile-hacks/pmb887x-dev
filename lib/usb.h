#pragma once

#include <stdbool.h>
#include <stdint.h>

bool usb_device_init(void);
bool usb_device_attach(void);
bool usb_is_configured(void);
uint32_t usb_read_packet(void *data, uint32_t capacity);
bool usb_flush(void);
bool usb_write_packet(const void *data, uint32_t size);
void usb_write(const void *data, uint32_t size);
