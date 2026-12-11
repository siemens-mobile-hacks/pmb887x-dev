#pragma once

#include <stdbool.h>
#include <stdint.h>

#define FULLFLASH_TEXT_SIZE		16
#define FULLFLASH_IMEI_LENGTH	15
#define FULLFLASH_OTP_IMEI_SIZE	8
#define FULLFLASH_KEY_SIZE		16
#define FULLFLASH_SKEY_SIZE		4
#define FULLFLASH_OTP_ESN_SIZE	4
#define FULLFLASH_ESN_LENGTH	8

typedef struct fullflash_reader_t fullflash_reader_t;
typedef struct fullflash_info_t fullflash_info_t;

struct fullflash_reader_t {
	bool (*read)(void *context, uint32_t offset, void *buffer, uint32_t size);
	void *context;
	uint32_t size;
};

struct fullflash_info_t {
	bool has_bootcore;
	uint8_t bootcore_major;
	uint8_t bootcore_minor;
	char model[FULLFLASH_TEXT_SIZE + 1];
	char vendor[FULLFLASH_TEXT_SIZE + 1];
	char imei[FULLFLASH_IMEI_LENGTH + 1];
	bool has_hash;
	bool has_bkey;
	bool has_skey;
	uint8_t hash[FULLFLASH_KEY_SIZE];
	uint8_t bkey[FULLFLASH_KEY_SIZE];
	uint8_t skey[FULLFLASH_SKEY_SIZE];
};

bool fullflash_read_info(const fullflash_reader_t *reader, bool with_keys, fullflash_info_t *info);
bool fullflash_decode_otp_esn(const uint8_t *otp, char *esn);
bool fullflash_decode_otp_imei(const uint8_t *otp, char *imei);
