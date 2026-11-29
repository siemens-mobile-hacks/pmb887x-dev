#include "xxh32.h"

#include <stdbool.h>

#define XXH32_PRIME1		2654435761U
#define XXH32_PRIME2		2246822519U
#define XXH32_PRIME3		3266489917U
#define XXH32_PRIME4		668265263U
#define XXH32_PRIME5		374761393U
#define XXH32_STRIPE_SIZE	16

typedef uint32_t __attribute__((may_alias)) xxh32_word_t;

static uint32_t xxh32_rotate_left(uint32_t value, uint32_t bits) {
	return (value << bits) | (value >> (32 - bits));
}

static uint32_t xxh32_read_word(const uint8_t *bytes) {
	return bytes[0] | (bytes[1] << 8) | (bytes[2] << 16) | ((uint32_t) bytes[3] << 24);
}

static uint32_t xxh32_round(uint32_t accumulator, uint32_t word) {
	return xxh32_rotate_left(accumulator + word * XXH32_PRIME2, 13) * XXH32_PRIME1;
}

uint32_t xxh32(const void *data, uint32_t size, uint32_t seed) {
	const uint8_t *bytes = data;
	uint32_t offset = 0;
	uint32_t hash = seed + XXH32_PRIME5;

	if (size >= XXH32_STRIPE_SIZE) {
		uint32_t accumulators[4] = {
			seed + XXH32_PRIME1 + XXH32_PRIME2, seed + XXH32_PRIME2, seed, seed - XXH32_PRIME1
		};
		bool is_aligned = ((uintptr_t) bytes & 3) == 0;
		for (; offset + XXH32_STRIPE_SIZE <= size; offset += XXH32_STRIPE_SIZE) {
			for (uint32_t i = 0; i < 4; i++) {
				const uint8_t *word_bytes = bytes + offset + i * 4;
				uint32_t word = is_aligned ? *(const xxh32_word_t *) word_bytes : xxh32_read_word(word_bytes);
				accumulators[i] = xxh32_round(accumulators[i], word);
			}
		}
		hash = xxh32_rotate_left(accumulators[0], 1) + xxh32_rotate_left(accumulators[1], 7) +
			xxh32_rotate_left(accumulators[2], 12) + xxh32_rotate_left(accumulators[3], 18);
	}

	hash += size;
	for (; offset + 4 <= size; offset += 4)
		hash = xxh32_rotate_left(hash + xxh32_read_word(bytes + offset) * XXH32_PRIME3, 17) * XXH32_PRIME4;
	for (; offset < size; offset++)
		hash = xxh32_rotate_left(hash + bytes[offset] * XXH32_PRIME5, 11) * XXH32_PRIME1;

	hash ^= hash >> 15;
	hash *= XXH32_PRIME2;
	hash ^= hash >> 13;
	hash *= XXH32_PRIME3;
	hash ^= hash >> 16;
	return hash;
}
