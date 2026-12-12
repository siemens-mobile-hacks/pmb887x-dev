#pragma once

#include <stdbool.h>
#include <stdint.h>

#define USB_VID 0x1209
#define USB_PID 0x0001
#define CDC_DATA_SIZE 64

#ifdef USB_CDC_CONSOLE_ENDPOINTS
enum cdc_endpoint {
	CDC_NOTIFY_EP = 1,
	CDC_DATA_IN_EP = 3,
	CDC_DATA_OUT_EP = 4,
};

#define CDC_FIFO_SIZE_CODE 5
#define CDC_DATA_OUT_FIFO_START 0x20
#define CDC_NOTIFY_FIFO_START 0x40
#else
enum cdc_endpoint {
	CDC_DATA_IN_EP = 1,
	CDC_DATA_OUT_EP = 2,
	CDC_NOTIFY_EP = 3,
};

#define CDC_FIFO_SIZE_CODE 2
#define CDC_DATA_OUT_FIFO_START 0x08
#define CDC_NOTIFY_FIFO_START 0x04
#endif

#define CDC_FIFO_SIZE (16U << CDC_FIFO_SIZE_CODE)

struct usb_identity {
	const char *manufacturer;
	const char *product;
	const char *serial;
};

struct usb_cdc_status {
	bool configured;
	uint32_t generation;
	bool dtr;
	uint32_t baud_rate;
};

void usb_set_identity(const struct usb_identity *identity);
void usb_cdc_set_status(const void *data, uint8_t size);
bool usb_cdc_start(void);
bool usb_msc_start(uint8_t max_lun);
struct usb_cdc_status usb_cdc_poll(void);
