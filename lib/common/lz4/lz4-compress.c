#include "lz4.h"

#include <string.h>

#define LZ4_HASH_BITS			13
#define LZ4_HASH_MULTIPLIER		2654435761U
#define LZ4_MIN_MATCH_SIZE		4
#define LZ4_MAX_INPUT_SIZE		0x10000
#define LZ4_LAST_LITERALS_SIZE	5
#define LZ4_LAST_MATCH_DISTANCE	12
#define LZ4_TOKEN_MAX_SIZE		15
#define LZ4_SIZE_BYTE_MAX		255
#define LZ4_SKIP_SHIFT			6

typedef struct lz4_output_t lz4_output_t;

struct lz4_output_t {
	uint8_t *data;
	uint32_t size;
	uint32_t capacity;
	bool is_overflowed;
};

_Static_assert(LZ4_POSITION_COUNT == 1 << LZ4_HASH_BITS, "position table size");

static uint32_t lz4_read_sequence(const uint8_t *data) {
	return data[0] | (data[1] << 8) | (data[2] << 16) | ((uint32_t) data[3] << 24);
}

static void lz4_output_write(lz4_output_t *output, const uint8_t *data, uint32_t size) {
	if (size > output->capacity - output->size) {
		output->is_overflowed = true;
		return;
	}
	memcpy(output->data + output->size, data, size);
	output->size += size;
}

static uint32_t lz4_size_to_token_field(uint32_t size) {
	return size < LZ4_TOKEN_MAX_SIZE ? size : LZ4_TOKEN_MAX_SIZE;
}

static void lz4_output_write_size_extension(lz4_output_t *output, uint32_t size) {
	if (size < LZ4_TOKEN_MAX_SIZE)
		return;

	uint32_t rest = size - LZ4_TOKEN_MAX_SIZE;
	uint8_t full_byte = LZ4_SIZE_BYTE_MAX;
	for (; rest >= LZ4_SIZE_BYTE_MAX; rest -= LZ4_SIZE_BYTE_MAX)
		lz4_output_write(output, &full_byte, sizeof(full_byte));
	uint8_t last_byte = rest;
	lz4_output_write(output, &last_byte, sizeof(last_byte));
}

static void lz4_output_write_literals(
	lz4_output_t *output,
	const uint8_t *literals,
	uint32_t literals_size,
	uint32_t match_token
) {
	uint8_t token = (lz4_size_to_token_field(literals_size) << 4) | match_token;
	lz4_output_write(output, &token, sizeof(token));
	lz4_output_write_size_extension(output, literals_size);
	lz4_output_write(output, literals, literals_size);
}

uint32_t lz4_compress(
	uint16_t positions[LZ4_POSITION_COUNT],
	const uint8_t *input,
	uint32_t input_size,
	uint8_t *output_data,
	uint32_t output_capacity
) {
	lz4_output_t output = { .data = output_data, .capacity = output_capacity };
	uint32_t literals_start = 0;
	uint32_t position = 0;
	uint32_t miss_count = 0;

	if (input_size > LZ4_MAX_INPUT_SIZE)
		return 0;

	memset(positions, 0, LZ4_POSITION_COUNT * sizeof(positions[0]));
	while (position + LZ4_LAST_MATCH_DISTANCE <= input_size) {
		uint32_t sequence = lz4_read_sequence(input + position);
		uint32_t hash = (sequence * LZ4_HASH_MULTIPLIER) >> (32 - LZ4_HASH_BITS);
		uint32_t candidate = positions[hash];
		positions[hash] = position;
		if (candidate >= position || lz4_read_sequence(input + candidate) != sequence) {
			position += 1 + (miss_count >> LZ4_SKIP_SHIFT);
			miss_count++;
			continue;
		}
		miss_count = 0;
		while (position > literals_start && candidate > 0 && input[position - 1] == input[candidate - 1]) {
			position--;
			candidate--;
		}

		uint32_t match_end = input_size - LZ4_LAST_LITERALS_SIZE;
		uint32_t match_size = LZ4_MIN_MATCH_SIZE;
		while (position + match_size < match_end && input[candidate + match_size] == input[position + match_size])
			match_size++;

		uint32_t match_extra_size = match_size - LZ4_MIN_MATCH_SIZE;
		uint32_t match_offset = position - candidate;
		uint8_t offset_bytes[2] = { match_offset & 0xFF, match_offset >> 8 };
		lz4_output_write_literals(
			&output, input + literals_start, position - literals_start, lz4_size_to_token_field(match_extra_size)
		);
		lz4_output_write(&output, offset_bytes, sizeof(offset_bytes));
		lz4_output_write_size_extension(&output, match_extra_size);

		position += match_size;
		literals_start = position;
	}

	lz4_output_write_literals(&output, input + literals_start, input_size - literals_start, 0);
	return output.is_overflowed ? 0 : output.size;
}
