#include "protocol.h"

#define BUSY_INTERVAL_MS	500

_Alignas(uint32_t) uint8_t protocol_chunk[PROTOCOL_MAX_CHUNK_SIZE];

static uint8_t busy_seq;
static stopwatch_t busy_start;

void protocol_send_error(uint8_t seq, enum error_code code) {
	error_response_t error = { .code = code };
	frame_send(FRAME_ERROR, seq, &error, sizeof(error));
}

void protocol_send_result(uint8_t seq, error_response_t error) {
	if (error.code == ERROR_NONE) {
		frame_send(FRAME_OK, seq, NULL, 0);
	} else {
		frame_send(FRAME_ERROR, seq, &error, sizeof(error));
	}
}

static enum error_code protocol_encode_nor_status(nor_status_t status) {
	switch (status) {
		case NOR_STATUS_DONE:
			return ERROR_NONE;
		case NOR_STATUS_TIMEOUT:
			return ERROR_TIMEOUT;
		case NOR_STATUS_MISMATCH:
			return ERROR_VERIFY;
		case NOR_STATUS_LOCKED:
			return ERROR_PROTECTED;
		case NOR_STATUS_NOT_BLANK:
			return ERROR_NOT_BLANK;
		default:
			return ERROR_FLASH;
	}
}

error_response_t protocol_encode_flash_result(nor_result_t result) {
	return (error_response_t) {
		.code = protocol_encode_nor_status(result.status),
		.device_status = result.device_status,
		.address = result.offset,
	};
}

void protocol_start_busy(uint8_t seq) {
	busy_seq = seq;
	busy_start = stopwatch_get();
}

void protocol_report_busy(void) {
	if (stopwatch_elapsed_ms(busy_start) >= BUSY_INTERVAL_MS) {
		frame_send(FRAME_BUSY, busy_seq, NULL, 0);
		busy_start = stopwatch_get();
	}
}
