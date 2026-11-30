#include "app.h"

#include <pmb887x.h>
#include <printf/printf.h>
#include <stdarg.h>

#define TCM_START (0xFFFF0000)
#define PRAM_IRQ_HANDLER (TCM_START + 0x38)

static apoxi_app_io_t apoxi_app_io __attribute__((section(".app_io"), aligned(4)));

static void apoxi_app_log_putc(char character, void *argument) {
	apoxi_app_io_t *io = argument;
	if (io->log_length == sizeof(io->log) - 1) {
		io->log_truncated = 1;
		return;
	}
	io->log[io->log_length++] = character;
}

void apoxi_app_log_printf(apoxi_app_io_t *io, const char *format, ...) {
	va_list args;
	va_start(args, format);
	vfctprintf(apoxi_app_log_putc, io, format, args);
	va_end(args);
}

__attribute__((visibility("hidden")))
void apoxi_app_handle_irq(void) {
	apoxi_app_io_t *io = &apoxi_app_io;
	MMIO32(PRAM_IRQ_HANDLER) = io->old_handler_offset;

	io->log_length = 0;
	io->log_truncated = 0;
	apoxi_app_main(io);
	io->log[io->log_length] = '\0';
}
