#pragma once

#include <stdbool.h>
#include <stdint.h>

#include <common/flash/flash.h>
#include <common/md5/md5.h>

#include "fullflash.h"
#include "storage.h"

#define FLASHING_BASE	0xA0000000

enum flashing_outcome {
	FLASHING_DONE,
	FLASHING_CANCELLED,
	FLASHING_FAILED,
	FLASHING_MD5_MISMATCH,
	FLASHING_VERIFY_CANCELLED,
	FLASHING_VERIFY_FAILED,
};

enum flashing_otp_field {
	FLASHING_OTP_ESN,
	FLASHING_OTP_IMEI,
};

typedef struct flashing_range_t flashing_range_t;
typedef struct flashing_result_t flashing_result_t;
typedef bool (*flashing_progress_t)(uint32_t address, uint32_t done, uint32_t total);

struct flashing_result_t {
	enum flashing_outcome outcome;
	flash_result_t flash;
};

struct flashing_range_t {
	uint32_t flash_offset;
	uint32_t file_offset;
	uint32_t size;
	uint8_t md5[MD5_DIGEST_SIZE];
};

const flash_chip_t *flashing_mount(void);
bool flashing_read_otp(enum flashing_otp_field field, uint8_t *data, uint32_t size);
flashing_result_t flashing_write(
	storage_file_t *file,
	flashing_range_t *ranges,
	uint32_t count,
	flashing_progress_t progress
);
enum flashing_outcome flashing_backup(storage_file_t *file, flashing_range_t *range, flashing_progress_t progress);
enum flashing_outcome flashing_verify_md5(
	const fullflash_reader_t *reader,
	uint32_t offset,
	const flashing_range_t *range,
	flashing_progress_t progress
);
