#include "device.h"
#include "test.h"

enum irq_source {
	IRQ_READY,
	IRQ_DONE,
};

enum clear_order {
	GLOBAL_FIRST,
	LOCAL_FIRST,
};

static const struct irq_case {
	uint32_t ep;
	size_t size;
	enum irq_source enabled;
	enum clear_order order;
} CASES[] = {
	{ 2, BULK_SIZE, IRQ_READY, GLOBAL_FIRST },
	{ 2, BULK_SIZE, IRQ_READY, LOCAL_FIRST },
	{ 2, BULK_SIZE, IRQ_DONE, GLOBAL_FIRST },
	{ 2, 7, IRQ_READY, GLOBAL_FIRST },
	{ 2, 7, IRQ_DONE, GLOBAL_FIRST },
	{ 2, 7, IRQ_DONE, LOCAL_FIRST },
	{ 8, BULK_SIZE, IRQ_READY, GLOBAL_FIRST },
	{ 8, BULK_SIZE, IRQ_READY, LOCAL_FIRST },
	{ 8, BULK_SIZE, IRQ_DONE, GLOBAL_FIRST },
	{ 10, 7, IRQ_READY, GLOBAL_FIRST },
	{ 10, 7, IRQ_DONE, GLOBAL_FIRST },
	{ 10, 7, IRQ_DONE, LOCAL_FIRST },
};

static bool usb_irq_pending(void) {
	return (VIC_IRQ_CON & VIC_IRQ_CON_NUM) == VIC_USB_IRQ;
}

static bool test_irq(const struct irq_case *c) {
	bool high = c->ep >= 8;
	uint32_t mask = BIT(c->ep % 8);
	volatile uint32_t *ready = high ? &USB_EP_READY_INT_STATUS_HIGH : &USB_EP_READY_INT_STATUS_LOW;
	volatile uint32_t *done = high ? &USB_EP_DONE_INT_STATUS_HIGH : &USB_EP_DONE_INT_STATUS_LOW;
	uint32_t event = high ? USB_EVENT_INT_STATUS_EP_DONE_HIGH : USB_EVENT_INT_STATUS_EP_DONE_LOW;
	bool full = c->size == BULK_SIZE;
	uint32_t summary = high ? USB_GLOBAL_INT_STATUS_EP_READY_HIGH : USB_GLOBAL_INT_STATUS_EP_READY_LOW;
	if (!full)
		summary = USB_GLOBAL_INT_STATUS_EVENT;

	if (!usb_test_configure(c->ep, 0x20, 2))
		return false;
	USB_EP_READY_INT_ENABLE_LOW = !high && c->enabled == IRQ_READY ? mask : 0;
	USB_EP_READY_INT_ENABLE_HIGH = high && c->enabled == IRQ_READY ? mask : 0;
	USB_EP_DONE_INT_ENABLE_LOW = !high && c->enabled == IRQ_DONE ? mask : 0;
	USB_EP_DONE_INT_ENABLE_HIGH = high && c->enabled == IRQ_DONE ? mask : 0;
	USB_EVENT_INT_ENABLE = USB_EVENT_INT_ENABLE_EP_DONE_LOW | USB_EVENT_INT_ENABLE_EP_DONE_HIGH;
	USB_EVENT_INT_STATUS = UINT8_MAX;
	USB_GLOBAL_INT_STATUS = UINT8_MAX;
	if (!usb_test_transfer(USB_TEST_OUT, c->ep, c->size))
		return test_check("Host completes the IRQ test transfer", false);

	uint32_t events = USB_EVENT_INT_STATUS;
	uint32_t global = USB_GLOBAL_INT_STATUS & (USB_GLOBAL_INT_STATUS_EVENT |
		USB_GLOBAL_INT_STATUS_EP_READY_LOW | USB_GLOBAL_INT_STATUS_EP_READY_HIGH);
	bool ready_set = *ready & mask;
	bool done_set = *done & mask;
	bool masked = !usb_irq_pending();
	USB_GLOBAL_INT_ENABLE = USB_GLOBAL_INT_ENABLE_EVENT | USB_GLOBAL_INT_ENABLE_EP_READY_LOW |
		USB_GLOBAL_INT_ENABLE_EP_READY_HIGH;
	bool irq = usb_irq_pending();

	volatile uint32_t *local = full ? ready : done;
	bool independent;
	if (c->order == GLOBAL_FIRST) {
		USB_GLOBAL_INT_STATUS = summary;
		independent = !usb_irq_pending() && (*local & mask) && USB_EVENT_INT_STATUS == events;
		*local = mask;
		USB_EVENT_INT_STATUS = event;
	} else {
		*local = mask;
		USB_EVENT_INT_STATUS = event;
		independent = usb_irq_pending() && (USB_GLOBAL_INT_STATUS & summary);
		USB_GLOBAL_INT_STATUS = summary;
	}
	bool cleared = !usb_irq_pending() && !(USB_GLOBAL_INT_STATUS & summary) &&
		!((*ready | *done) & mask) && !(USB_EVENT_INT_STATUS & event);
	USB_GLOBAL_INT_ENABLE = 0;

	printf("# EP%lu OUT, %u bytes, only %s enabled, clear %s first\n", c->ep, c->size,
		c->enabled == IRQ_READY ? "READY" : "DONE", c->order == GLOBAL_FIRST ? "global" : "local");
	bool enabled = full ? c->enabled == IRQ_READY : c->enabled == IRQ_DONE;
	test_check("OUT latches only the matching local source", ready_set == full && done_set != full);
	test_eq_u32("Only enabled DONE reaches the event bank", enabled && !full ? event : 0, events);
	test_eq_u32("Global summary selects the enabled source", enabled ? summary : 0, global);
	test_check("Global enable gates delivery to the VIC", masked && irq == enabled);
	test_check("First W1C leaves the other interrupt level intact", independent);
	test_check("Both W1C operations clear the sources and drop IRQ", cleared);
	return true;
}

int main(void) {
	if (!usb_test_connect())
		return 1;
	test_start("USB endpoint IRQ routing");
	cpu_enable_irq(false);
	VIC_IRQ_ACK = 1;
	VIC_IRQ_CON = 0;
	VIC_CON(VIC_USB_IRQ) = 1;
	for (size_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		if (!test_irq(&CASES[i]))
			break;
	}
	return test_finish();
}
