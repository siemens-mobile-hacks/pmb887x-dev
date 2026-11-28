#include <pmb887x.h>

extern uint32_t _vectors_table_start, _vectors_irq_address;

static irq_handler_t irq_handlers[VIC_IRQ_COUNT] = { 0 };

static __IRQ void irq_dispatch(void) {
	irq_handler_t handler = irq_handlers[VIC_IRQ_CURRENT];
	if (handler)
		handler();
	VIC_IRQ_ACK = 1;
}

void irq_set_handler(uint32_t irq, irq_handler_t handler) {
	uintptr_t vector_offset = (uintptr_t) &_vectors_irq_address - (uintptr_t) &_vectors_table_start;
	uint32_t *installed_irq_address = (uint32_t *) vector_offset;

	irq_handlers[irq] = handler;
	*installed_irq_address = (uint32_t) irq_dispatch;
}
