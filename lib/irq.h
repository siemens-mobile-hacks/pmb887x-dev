#pragma once

#include <pmb887x.h>

typedef void (*irq_handler_t)(void);

void irq_set_handler(uint32_t irq, irq_handler_t handler);
