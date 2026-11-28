#include <pmb887x.h>

static irq_handler_t irq_handlers[VIC_IRQ_COUNT] = { 0 };

void irq_set_handler(uint32_t irq, irq_handler_t handler) {
	irq_handlers[irq] = handler;
}

__IRQ __attribute__((weak)) void irq_handler(void) {
	irq_handler_t handler = irq_handlers[VIC_IRQ_CURRENT];
	if (handler)
		handler();
	VIC_IRQ_ACK = 1;
}
