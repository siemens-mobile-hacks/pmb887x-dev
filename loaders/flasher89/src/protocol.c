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

error_response_t protocol_encode_flash_result(flash_result_t result) {
	error_response_t error = { .device_status = result.device_status, .address = result.address };
	switch (result.status) {
		case FLASH_STATUS_DONE:
			error.code = ERROR_NONE;
			break;
		case FLASH_STATUS_FAILED:
			error.code = ERROR_FLASH;
			break;
		case FLASH_STATUS_TIMEOUT:
			error.code = ERROR_TIMEOUT;
			break;
		case FLASH_STATUS_MISMATCH:
			error.code = ERROR_VERIFY;
			break;
		case FLASH_STATUS_PROTECTED:
			error.code = ERROR_PROTECTED;
			break;
		case FLASH_STATUS_NOT_BLANK:
			error.code = ERROR_NOT_BLANK;
			break;
	}
	return error;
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
