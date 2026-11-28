#pragma once

#include <stdint.h>

#define MD5_DIGEST_SIZE	16
#define MD5_BLOCK_SIZE	64

typedef struct md5_t md5_t;

struct md5_t {
	uint32_t state[4];
	uint64_t size;
	uint8_t block[MD5_BLOCK_SIZE];
};

void md5_init(md5_t *md5);
void md5_update(md5_t *md5, const void *data, uint32_t size);
void md5_finish(md5_t *md5, uint8_t digest[MD5_DIGEST_SIZE]);
