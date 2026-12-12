#pragma once

#include <stdbool.h>
#include <stdint.h>

#define USB_DMA_CHUNK 2048

extern volatile bool usb_link_configured;
extern volatile bool usb_link_dtr;

bool usb_link_start(uint8_t luns, void (*animate)(void));
void usb_link_stop(void);
bool usb_link_receive(void *data, uint32_t size);

bool usb_link_start_send(const void *data, uint32_t size);
bool usb_link_wait_send(bool finish);
bool usb_link_send(const void *data, uint32_t size);
bool usb_link_poll_reset(void);
bool usb_link_has_packet(uint32_t *size);
void usb_link_stall(void);
