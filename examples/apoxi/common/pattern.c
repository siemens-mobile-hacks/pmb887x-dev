#include "pattern.h"

#include <stdbool.h>
#include <string.h>

#define PATTERN_MAX_SIZE	128
#define PATTERN_ALIGNMENT	sizeof(uint32_t)
#define PATTERN_FULL_MASK	0xFF

typedef struct pattern_byte_t pattern_byte_t;

struct pattern_byte_t {
	uint8_t value;
	uint8_t mask;
};

static int decode_hex_nibble(char digit) {
	if (digit >= '0' && digit <= '9')
		return digit - '0';
	if (digit >= 'a' && digit <= 'f')
		return digit - 'a' + 10;
	if (digit >= 'A' && digit <= 'F')
		return digit - 'A' + 10;
	return -1;
}

static size_t decode_flash_pattern(pattern_byte_t pattern[PATTERN_MAX_SIZE], const char *text) {
	const char *end = text + strlen(text);
	size_t size_bytes = 0;
	while (text < end) {
		if (*text == ' ' || *text == '\t' || *text == '\n' || *text == '\r') {
			text++;
			continue;
		}
		if (end - text < 2)
			return 0;
		if (size_bytes == PATTERN_MAX_SIZE)
			return 0;

		pattern_byte_t byte = { 0 };
		for (size_t digit = 0; digit < 2; digit++) {
			char character = *text++;
			if (character == '?')
				continue;
			int nibble = decode_hex_nibble(character);
			if (nibble < 0)
				return 0;
			size_t shift = (1 - digit) * 4;
			byte.value |= nibble << shift;
			byte.mask |= 0xF << shift;
		}
		pattern[size_bytes++] = byte;
	}
	return size_bytes;
}

static size_t find_anchor(const pattern_byte_t *pattern, size_t size_bytes) {
	for (size_t i = 0; i < size_bytes; i++) {
		if (pattern[i].mask == PATTERN_FULL_MASK)
			return i;
	}
	return 0;
}

static bool is_match(const uint8_t *data, const pattern_byte_t *pattern, size_t size_bytes) {
	for (size_t i = 0; i < size_bytes; i++) {
		if (((data[i] ^ pattern[i].value) & pattern[i].mask) != 0)
			return false;
	}
	return true;
}

uintptr_t find_flash_pattern(const char *text, uintptr_t address, size_t max_size_bytes) {
	if (!address || (address % PATTERN_ALIGNMENT))
		return 0;
	pattern_byte_t pattern[PATTERN_MAX_SIZE];
	size_t pattern_size_bytes = decode_flash_pattern(pattern, text);
	if (!pattern_size_bytes || pattern_size_bytes > max_size_bytes)
		return 0;
	if (max_size_bytes - 1 > UINTPTR_MAX - address)
		return 0;

	const uint8_t *flash = (const uint8_t *) address;
	size_t anchor = find_anchor(pattern, pattern_size_bytes);
	pattern_byte_t anchor_byte = pattern[anchor];
	for (size_t offset = 0; offset + pattern_size_bytes <= max_size_bytes; offset += PATTERN_ALIGNMENT) {
		if (((flash[offset + anchor] ^ anchor_byte.value) & anchor_byte.mask) != 0)
			continue;
		if (is_match(flash + offset, pattern, pattern_size_bytes))
			return address + offset;
	}
	return 0;
}
