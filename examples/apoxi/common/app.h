#pragma once

#include <stddef.h>
#include <stdint.h>

#define APOXI_APP_ARG_COUNT 16
#define APOXI_APP_LOG_CAPACITY 1024

typedef struct apoxi_app_io_t apoxi_app_io_t;

struct apoxi_app_io_t {
	uint32_t input[APOXI_APP_ARG_COUNT];
	uint32_t output[APOXI_APP_ARG_COUNT];
	uint32_t log_length;
	uint32_t log_truncated;
	uint32_t old_handler_offset;
	char log[APOXI_APP_LOG_CAPACITY];
};

typedef void (*apoxi_app_entry_t)(void);

void apoxi_app_run(void);
void apoxi_app_main(apoxi_app_io_t *io);
void apoxi_app_log_printf(apoxi_app_io_t *io, const char *format, ...) __attribute__((format(printf, 2, 3)));
