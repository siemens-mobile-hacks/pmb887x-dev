#include "md5.h"

#include <string.h>

static const uint8_t md5_shifts[64] = {
	7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22,
	5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20,
	4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23,
	6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21,
};

static const uint32_t md5_constants[64] = {
	0xD76AA478, 0xE8C7B756, 0x242070DB, 0xC1BDCEEE, 0xF57C0FAF, 0x4787C62A, 0xA8304613, 0xFD469501,
	0x698098D8, 0x8B44F7AF, 0xFFFF5BB1, 0x895CD7BE, 0x6B901122, 0xFD987193, 0xA679438E, 0x49B40821,
	0xF61E2562, 0xC040B340, 0x265E5A51, 0xE9B6C7AA, 0xD62F105D, 0x02441453, 0xD8A1E681, 0xE7D3FBC8,
	0x21E1CDE6, 0xC33707D6, 0xF4D50D87, 0x455A14ED, 0xA9E3E905, 0xFCEFA3F8, 0x676F02D9, 0x8D2A4C8A,
	0xFFFA3942, 0x8771F681, 0x6D9D6122, 0xFDE5380C, 0xA4BEEA44, 0x4BDECFA9, 0xF6BB4B60, 0xBEBFBC70,
	0x289B7EC6, 0xEAA127FA, 0xD4EF3085, 0x04881D05, 0xD9D4D039, 0xE6DB99E5, 0x1FA27CF8, 0xC4AC5665,
	0xF4292244, 0x432AFF97, 0xAB9423A7, 0xFC93A039, 0x655B59C3, 0x8F0CCC92, 0xFFEFF47D, 0x85845DD1,
	0x6FA87E4F, 0xFE2CE6E0, 0xA3014314, 0x4E0811A1, 0xF7537E82, 0xBD3AF235, 0x2AD7D2BB, 0xEB86D391,
};

static void md5_transform(md5_t *md5, const uint8_t block[MD5_BLOCK_SIZE]) {
	uint32_t words[16];
	memcpy(words, block, sizeof(words));

	uint32_t a = md5->state[0];
	uint32_t b = md5->state[1];
	uint32_t c = md5->state[2];
	uint32_t d = md5->state[3];

	for (uint32_t round = 0; round < 64; round++) {
		uint32_t mix;
		uint32_t word_index;
		if (round < 16) {
			mix = (b & c) | (~b & d);
			word_index = round;
		} else if (round < 32) {
			mix = (d & b) | (~d & c);
			word_index = (5 * round + 1) % 16;
		} else if (round < 48) {
			mix = b ^ c ^ d;
			word_index = (3 * round + 5) % 16;
		} else {
			mix = c ^ (b | ~d);
			word_index = (7 * round) % 16;
		}

		uint32_t sum = a + mix + md5_constants[round] + words[word_index];
		a = d;
		d = c;
		c = b;
		b += (sum << md5_shifts[round]) | (sum >> (32 - md5_shifts[round]));
	}

	md5->state[0] += a;
	md5->state[1] += b;
	md5->state[2] += c;
	md5->state[3] += d;
}

void md5_init(md5_t *md5) {
	md5->state[0] = 0x67452301;
	md5->state[1] = 0xEFCDAB89;
	md5->state[2] = 0x98BADCFE;
	md5->state[3] = 0x10325476;
	md5->size = 0;
}

void md5_update(md5_t *md5, const void *data, uint32_t size) {
	const uint8_t *bytes = data;
	uint32_t block_offset = md5->size % MD5_BLOCK_SIZE;
	md5->size += size;

	while (size != 0) {
		uint32_t part_size = MD5_BLOCK_SIZE - block_offset;
		if (part_size > size)
			part_size = size;
		memcpy(md5->block + block_offset, bytes, part_size);
		bytes += part_size;
		size -= part_size;
		block_offset += part_size;

		if (block_offset == MD5_BLOCK_SIZE) {
			md5_transform(md5, md5->block);
			block_offset = 0;
		}
	}
}

void md5_finish(md5_t *md5, uint8_t digest[MD5_DIGEST_SIZE]) {
	static const uint8_t padding[MD5_BLOCK_SIZE] = { 0x80 };
	uint64_t size_bits = md5->size * 8;
	uint32_t block_offset = md5->size % MD5_BLOCK_SIZE;
	uint32_t padding_size = (block_offset < 56 ? 56 : 120) - block_offset;

	md5_update(md5, padding, padding_size);
	md5_update(md5, &size_bits, sizeof(size_bits));
	memcpy(digest, md5->state, MD5_DIGEST_SIZE);
}
