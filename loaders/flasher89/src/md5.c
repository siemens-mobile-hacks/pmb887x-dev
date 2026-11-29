#include "md5.h"

#include <string.h>

#define MD5_INLINE	static inline __attribute__((always_inline))

typedef uint32_t __attribute__((may_alias)) md5_word_t;

MD5_INLINE uint32_t md5_step(uint32_t a, uint32_t b, uint32_t mix, uint32_t input, uint32_t shift) {
	uint32_t sum = a + mix + input;
	return b + ((sum << shift) | (sum >> (32 - shift)));
}

MD5_INLINE uint32_t md5_step_f(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t input, uint32_t shift) {
	return md5_step(a, b, d ^ (b & (c ^ d)), input, shift);
}

MD5_INLINE uint32_t md5_step_g(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t input, uint32_t shift) {
	return md5_step(a, b, c ^ (d & (b ^ c)), input, shift);
}

MD5_INLINE uint32_t md5_step_h(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t input, uint32_t shift) {
	return md5_step(a, b, b ^ c ^ d, input, shift);
}

MD5_INLINE uint32_t md5_step_i(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t input, uint32_t shift) {
	return md5_step(a, b, c ^ (b | ~d), input, shift);
}

static void md5_transform(md5_t *md5, const uint8_t block[MD5_BLOCK_SIZE]) {
	md5_word_t copied_words[16];
	const md5_word_t *words = (const md5_word_t *) block;
	if (((uintptr_t) block & 3) != 0) {
		memcpy(copied_words, block, sizeof(copied_words));
		words = copied_words;
	}

	uint32_t a = md5->state[0];
	uint32_t b = md5->state[1];
	uint32_t c = md5->state[2];
	uint32_t d = md5->state[3];

	a = md5_step_f(a, b, c, d, words[0] + 0xD76AA478, 7);
	d = md5_step_f(d, a, b, c, words[1] + 0xE8C7B756, 12);
	c = md5_step_f(c, d, a, b, words[2] + 0x242070DB, 17);
	b = md5_step_f(b, c, d, a, words[3] + 0xC1BDCEEE, 22);
	a = md5_step_f(a, b, c, d, words[4] + 0xF57C0FAF, 7);
	d = md5_step_f(d, a, b, c, words[5] + 0x4787C62A, 12);
	c = md5_step_f(c, d, a, b, words[6] + 0xA8304613, 17);
	b = md5_step_f(b, c, d, a, words[7] + 0xFD469501, 22);
	a = md5_step_f(a, b, c, d, words[8] + 0x698098D8, 7);
	d = md5_step_f(d, a, b, c, words[9] + 0x8B44F7AF, 12);
	c = md5_step_f(c, d, a, b, words[10] + 0xFFFF5BB1, 17);
	b = md5_step_f(b, c, d, a, words[11] + 0x895CD7BE, 22);
	a = md5_step_f(a, b, c, d, words[12] + 0x6B901122, 7);
	d = md5_step_f(d, a, b, c, words[13] + 0xFD987193, 12);
	c = md5_step_f(c, d, a, b, words[14] + 0xA679438E, 17);
	b = md5_step_f(b, c, d, a, words[15] + 0x49B40821, 22);

	a = md5_step_g(a, b, c, d, words[1] + 0xF61E2562, 5);
	d = md5_step_g(d, a, b, c, words[6] + 0xC040B340, 9);
	c = md5_step_g(c, d, a, b, words[11] + 0x265E5A51, 14);
	b = md5_step_g(b, c, d, a, words[0] + 0xE9B6C7AA, 20);
	a = md5_step_g(a, b, c, d, words[5] + 0xD62F105D, 5);
	d = md5_step_g(d, a, b, c, words[10] + 0x02441453, 9);
	c = md5_step_g(c, d, a, b, words[15] + 0xD8A1E681, 14);
	b = md5_step_g(b, c, d, a, words[4] + 0xE7D3FBC8, 20);
	a = md5_step_g(a, b, c, d, words[9] + 0x21E1CDE6, 5);
	d = md5_step_g(d, a, b, c, words[14] + 0xC33707D6, 9);
	c = md5_step_g(c, d, a, b, words[3] + 0xF4D50D87, 14);
	b = md5_step_g(b, c, d, a, words[8] + 0x455A14ED, 20);
	a = md5_step_g(a, b, c, d, words[13] + 0xA9E3E905, 5);
	d = md5_step_g(d, a, b, c, words[2] + 0xFCEFA3F8, 9);
	c = md5_step_g(c, d, a, b, words[7] + 0x676F02D9, 14);
	b = md5_step_g(b, c, d, a, words[12] + 0x8D2A4C8A, 20);

	a = md5_step_h(a, b, c, d, words[5] + 0xFFFA3942, 4);
	d = md5_step_h(d, a, b, c, words[8] + 0x8771F681, 11);
	c = md5_step_h(c, d, a, b, words[11] + 0x6D9D6122, 16);
	b = md5_step_h(b, c, d, a, words[14] + 0xFDE5380C, 23);
	a = md5_step_h(a, b, c, d, words[1] + 0xA4BEEA44, 4);
	d = md5_step_h(d, a, b, c, words[4] + 0x4BDECFA9, 11);
	c = md5_step_h(c, d, a, b, words[7] + 0xF6BB4B60, 16);
	b = md5_step_h(b, c, d, a, words[10] + 0xBEBFBC70, 23);
	a = md5_step_h(a, b, c, d, words[13] + 0x289B7EC6, 4);
	d = md5_step_h(d, a, b, c, words[0] + 0xEAA127FA, 11);
	c = md5_step_h(c, d, a, b, words[3] + 0xD4EF3085, 16);
	b = md5_step_h(b, c, d, a, words[6] + 0x04881D05, 23);
	a = md5_step_h(a, b, c, d, words[9] + 0xD9D4D039, 4);
	d = md5_step_h(d, a, b, c, words[12] + 0xE6DB99E5, 11);
	c = md5_step_h(c, d, a, b, words[15] + 0x1FA27CF8, 16);
	b = md5_step_h(b, c, d, a, words[2] + 0xC4AC5665, 23);

	a = md5_step_i(a, b, c, d, words[0] + 0xF4292244, 6);
	d = md5_step_i(d, a, b, c, words[7] + 0x432AFF97, 10);
	c = md5_step_i(c, d, a, b, words[14] + 0xAB9423A7, 15);
	b = md5_step_i(b, c, d, a, words[5] + 0xFC93A039, 21);
	a = md5_step_i(a, b, c, d, words[12] + 0x655B59C3, 6);
	d = md5_step_i(d, a, b, c, words[3] + 0x8F0CCC92, 10);
	c = md5_step_i(c, d, a, b, words[10] + 0xFFEFF47D, 15);
	b = md5_step_i(b, c, d, a, words[1] + 0x85845DD1, 21);
	a = md5_step_i(a, b, c, d, words[8] + 0x6FA87E4F, 6);
	d = md5_step_i(d, a, b, c, words[15] + 0xFE2CE6E0, 10);
	c = md5_step_i(c, d, a, b, words[6] + 0xA3014314, 15);
	b = md5_step_i(b, c, d, a, words[13] + 0x4E0811A1, 21);
	a = md5_step_i(a, b, c, d, words[4] + 0xF7537E82, 6);
	d = md5_step_i(d, a, b, c, words[11] + 0xBD3AF235, 10);
	c = md5_step_i(c, d, a, b, words[2] + 0x2AD7D2BB, 15);
	b = md5_step_i(b, c, d, a, words[9] + 0xEB86D391, 21);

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
		if (block_offset == 0 && size >= MD5_BLOCK_SIZE) {
			md5_transform(md5, bytes);
			bytes += MD5_BLOCK_SIZE;
			size -= MD5_BLOCK_SIZE;
			continue;
		}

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
