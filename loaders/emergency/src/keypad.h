#pragma once

#include <stdint.h>

enum keypad_key {
	KEYPAD_KEY_UP,
	KEYPAD_KEY_DOWN,
	KEYPAD_KEY_LEFT,
	KEYPAD_KEY_RIGHT,
	KEYPAD_KEY_CENTER,
	KEYPAD_KEY_SOFT_LEFT,
	KEYPAD_KEY_SOFT_RIGHT,
	KEYPAD_KEY_SEND,
	KEYPAD_KEY_END,
	KEYPAD_KEY_STAR,
	KEYPAD_KEY_HASH,
};

#define KEYPAD_EMERGENCY_COMBO	((1U << KEYPAD_KEY_STAR) | (1U << KEYPAD_KEY_HASH) | (1U << KEYPAD_KEY_END))

static inline uint32_t keypad_mask(enum keypad_key key) {
	return 1U << key;
}

void keypad_configure(void);
uint32_t keypad_scan(void);
