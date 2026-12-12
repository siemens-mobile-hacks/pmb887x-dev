#pragma once

#include <pmb887x.h>
#include <usb-descriptors.h>

#ifndef EP0_SIZE
#define EP0_SIZE 32
#endif
#define BULK_SIZE 64
#define EP0_OUT_SLOT 0
#define EP0_IN_SLOT 1
#define USB_TEST_TIMEOUT_MS 1200

/* Clearing bit 2 prevents enumeration on EP0 OUT and stalls traffic on bulk IN. */
#define EP_CONTROL_REQUIRED_BIT2 BIT(2)

enum usb_test_operation {
	USB_TEST_IN,
	USB_TEST_OUT,
	USB_TEST_STALL_IN,
	USB_TEST_NAK_IN,
	USB_TEST_CLEAR_HALT,
	USB_TEST_RESET,
	USB_TEST_DESCRIPTOR,
	USB_TEST_DMA_IN,
	USB_TEST_DMA_IN_PAUSED,
	USB_TEST_DMA_OUT,
	USB_TEST_DUPLEX,
	USB_TEST_IN_PADDED,
};

extern const struct usb_device_descriptor USB_TEST_DEVICE;

void usb_test_prepare(void);
bool usb_test_init(void);
bool usb_test_attach(void);
bool usb_test_next_request(struct usb_setup *setup, stopwatch_t start);
bool usb_test_handle_request(const struct usb_setup *setup);
bool usb_test_release_console(void);
bool usb_test_wait_for_connection(void);
bool usb_test_connect(void);
bool usb_test_enumerate(stopwatch_t start);
bool usb_test_start_transfer(enum usb_test_operation operation, uint32_t endpoint, size_t size);
bool usb_test_wait_host(void);
bool usb_test_transfer(enum usb_test_operation operation, uint32_t endpoint, size_t size);
bool usb_test_configure(uint32_t ep, uint32_t start, uint32_t size_code);
bool usb_test_wait_setup(void);
void usb_test_read_setup(struct usb_setup *setup);
bool usb_test_ep0_send(const void *data, size_t length);
void usb_test_ep0_ack(void);
void usb_test_fill(uint32_t ep, uint8_t *bytes, size_t size);
