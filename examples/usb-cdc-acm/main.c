#include <pmb887x.h>
#include <printf/printf.h>
#include <stdarg.h>
#include <usb-cdc-acm.h>

#include "cgu/clock.h"

#define USB_CONNECT_TIMEOUT_MS 60000
#define CDC_WRITE_TIMEOUT_MS 100
#define HELLO_INTERVAL_MS 1000

struct cdc_tx_buffer {
	char data[CDC_DATA_SIZE];
	size_t length;
};

static struct usb_cdc_status status;

static uint32_t usb_slot_get_count(uint32_t slot) {
	return USB_EP_COUNT_LOW(slot) | ((USB_EP_COUNT_HIGH(slot) & USB_EP_COUNT_HIGH_VALUE) << 8);
}

static void cdc_drain_out(void) {
	uint32_t slot = CDC_DATA_OUT_EP + 1;
	uint32_t count = usb_slot_get_count(slot);
	for (uint32_t index = 0; index < count; index++)
		(void) USB_EP_DATA(slot);
	USB_EP_CONFIG(slot) &= ~(USB_EP_CONFIG_ZLP | USB_EP_CONFIG_NAK | USB_EP_CONFIG_STALL);
	USB_EP_CONTROL(slot) |= USB_EP_CONTROL_ARM;
}

static void usb_poll(void) {
	status = usb_cdc_poll();
	if (status.configured && ((USB_EP_READY_INT_STATUS_LOW | USB_EP_DONE_INT_STATUS_LOW) & BIT(CDC_DATA_OUT_EP))) {
		USB_EP_READY_INT_STATUS_LOW = BIT(CDC_DATA_OUT_EP);
		USB_EP_DONE_INT_STATUS_LOW = BIT(CDC_DATA_OUT_EP);
		cdc_drain_out();
	}
}

static void usb_clk48m_enable(void) {
	cgu_pll_set(7, 1);
	cgu_phases_enable(CGU_PHASE4);
	cgu_phase_set_divider(4, 4, 2);
	CGU_CON2 = (CGU_CON2 & ~CGU_CON2_CLK48M_CLKSEL) | CGU_CON2_CLK48M_CLKSEL_PHASE4;
#ifdef PMB8876
	CGU_CON3 = (CGU_CON3 & ~CGU_CON3_CLK48M_CLKDIV) | CGU_CON3_CLK48M_CLKDIV_DIV1;
#endif
}

static bool cdc_wait_in_empty(void) {
	uint32_t slot = CDC_DATA_IN_EP + 1;
	stopwatch_t start = stopwatch_get();
	while (usb_slot_get_count(slot) != CDC_DATA_SIZE) {
		usb_poll();
		if (!status.dtr || stopwatch_elapsed_ms(start) >= CDC_WRITE_TIMEOUT_MS)
			return false;
	}
	return true;
}

static void cdc_write(const char *data, size_t length) {
	uint32_t slot = CDC_DATA_IN_EP + 1;

	while (length != 0) {
		if (!cdc_wait_in_empty())
			return;

		size_t size = MIN(length, CDC_DATA_SIZE);
		for (size_t index = 0; index < size; index++)
			USB_EP_DATA(slot) = data[index];
		if (size < CDC_DATA_SIZE)
			USB_EP_CONTROL(slot) |= USB_EP_CONTROL_COMMIT;
		USB_EP_CONFIG(slot) &= ~(USB_EP_CONFIG_ZLP | USB_EP_CONFIG_NAK | USB_EP_CONFIG_STALL);
		data += size;
		length -= size;
	}
}

static void cdc_buffer_putc(char character, void *opaque) {
	struct cdc_tx_buffer *buffer = opaque;

	buffer->data[buffer->length++] = character;
	if (buffer->length == sizeof(buffer->data)) {
		cdc_write(buffer->data, buffer->length);
		buffer->length = 0;
	}
}

static void cdc_printf(const char *format, ...) {
	struct cdc_tx_buffer buffer = { .length = 0 };
	va_list args;

	va_start(args, format);
	vfctprintf(cdc_buffer_putc, &buffer, format, args);
	va_end(args);
	cdc_write(buffer.data, buffer.length);
}

int main(void) {
	wdt_init();
	usb_clk48m_enable();
	printf("USB CDC ACM: waiting up to %u s for a terminal\n", USB_CONNECT_TIMEOUT_MS / 1000);
	if (!usb_cdc_start()) {
		printf("USB CDC ACM: failed to start the USB device\n");
		return 1;
	}

	stopwatch_t start = stopwatch_get();
	stopwatch_t last_hello = start;
	uint32_t hello_count = 0;
	while (stopwatch_elapsed_ms(start) < USB_CONNECT_TIMEOUT_MS) {
		wdt_serve();
		usb_poll();
		if (!status.dtr || stopwatch_elapsed_ms(last_hello) < HELLO_INTERVAL_MS)
			continue;

		last_hello = stopwatch_get();
		hello_count++;
		cdc_printf("Hello, world! #%lu (%lu baud)\r\n", hello_count, status.baud_rate);
	}

	USB_CFG = 0;
	printf("USB CDC ACM: done, %lu hello lines sent\n", hello_count);
	return 0;
}

__IRQ void data_abort_handler(void) {
	printf("data_abort_handler\n");
	while (true);
}

__IRQ void undef_handler(void) {
	printf("undef_handler\n");
	while (true);
}

__IRQ void prefetch_abort_handler(void) {
	printf("prefetch_abort_handler\n");
	while (true);
}
