#pragma once

#include <pmb887x.h>

#include <common/flash/flash.h>

#include "frame.h"

#define PROTOCOL_VERSION		1
#define PROTOCOL_MAX_CHUNK_SIZE	0x10000

enum error_code {
	ERROR_NONE = 0,
	ERROR_UNKNOWN_COMMAND = 1,
	ERROR_INVALID_ARGUMENT = 2,
	ERROR_FLASH = 3,
	ERROR_TIMEOUT = 4,
	ERROR_VERIFY = 5,
	ERROR_PROTECTED = 6,
	ERROR_NOT_BLANK = 7,
	ERROR_NO_WRITE_SESSION = 8,
	ERROR_HASH = 9,
};

enum encoding {
	ENCODING_RAW,
	ENCODING_LZ4,
};

typedef struct error_response_t error_response_t;
typedef struct range_request_t range_request_t;

struct error_response_t {
	uint32_t code;
	uint32_t device_status;
	uint32_t address;
};

struct range_request_t {
	uint32_t address;
	uint32_t size;
	uint8_t space;
	uint8_t reserved[3];
};

_Static_assert(sizeof(range_request_t) == 12, "range request layout");
_Static_assert(sizeof(error_response_t) == 12, "error response layout");

extern uint8_t protocol_chunk[PROTOCOL_MAX_CHUNK_SIZE];

void protocol_send_error(uint8_t seq, enum error_code code);
void protocol_send_result(uint8_t seq, error_response_t error);
error_response_t protocol_encode_flash_result(flash_result_t result);
void protocol_start_busy(uint8_t seq);
void protocol_report_busy(void);
