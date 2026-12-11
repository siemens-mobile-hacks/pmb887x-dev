#include "keypad.h"

#include <pmb887x.h>

#define KEYPAD_SETTLE_LOOPS	4000

struct keypad_position {
	enum keypad_key key;
	uint8_t input;
	uint8_t column;
};

static const uint8_t KEYPAD_INPUTS[] = { GPIO_KP_IN0, GPIO_KP_IN1, GPIO_KP_IN2, GPIO_KP_IN3, GPIO_KP_IN4 };
static const uint8_t KEYPAD_COLUMNS[] = { GPIO_KP_OUT0, GPIO_KP_OUT1, GPIO_KP_OUT2, GPIO_KP_OUT3, GPIO_KP_IN5 };

static const struct keypad_position KEYPAD_MAP[] = {
	{ KEYPAD_KEY_UP,			0, 3 },
	{ KEYPAD_KEY_RIGHT,			1, 3 },
	{ KEYPAD_KEY_CENTER,		2, 3 },
	{ KEYPAD_KEY_LEFT,			3, 3 },
	{ KEYPAD_KEY_DOWN,			4, 3 },
	{ KEYPAD_KEY_SEND,			0, 4 },
	{ KEYPAD_KEY_SOFT_LEFT,		3, 4 },
	{ KEYPAD_KEY_SOFT_RIGHT,	4, 4 },
	{ KEYPAD_KEY_STAR,			4, 0 },
	{ KEYPAD_KEY_HASH,			4, 2 },
};

static void keypad_settle(void) {
	for (volatile uint32_t i = 0; i < KEYPAD_SETTLE_LOOPS; i++);
}

static void keypad_drive_column(uint32_t gpio, bool low) {
	GPIO_PIN(gpio) = GPIO_PS_MANUAL | GPIO_DIR_OUT | GPIO_PPEN_OPENDRAIN | (low ? GPIO_DATA_LOW : GPIO_DATA_HIGH);
}

static uint32_t keypad_read_inputs(void) {
	uint32_t low_inputs = 0;
	keypad_settle();
	for (uint32_t i = 0; i < ARRAY_SIZE(KEYPAD_INPUTS); i++) {
		if (!gpio_get(KEYPAD_INPUTS[i]))
			low_inputs |= BIT(i);
	}
	return low_inputs;
}

void keypad_configure(void) {
	for (uint32_t i = 0; i < ARRAY_SIZE(KEYPAD_INPUTS); i++)
		GPIO_PIN(KEYPAD_INPUTS[i]) = GPIO_PS_MANUAL | GPIO_DIR_IN | GPIO_PDPU_PULLUP;
	for (uint32_t i = 0; i < ARRAY_SIZE(KEYPAD_COLUMNS); i++)
		keypad_drive_column(KEYPAD_COLUMNS[i], false);
}

uint32_t keypad_scan(void) {
	uint32_t grounded_inputs = keypad_read_inputs();
	uint32_t keys = (grounded_inputs & BIT(0)) != 0 ? keypad_mask(KEYPAD_KEY_END) : 0;

	for (uint32_t column = 0; column < ARRAY_SIZE(KEYPAD_COLUMNS); column++) {
		keypad_drive_column(KEYPAD_COLUMNS[column], true);
		uint32_t low_inputs = keypad_read_inputs() & ~grounded_inputs;
		keypad_drive_column(KEYPAD_COLUMNS[column], false);

		for (uint32_t i = 0; i < ARRAY_SIZE(KEYPAD_MAP); i++) {
			if (KEYPAD_MAP[i].column == column && (low_inputs & BIT(KEYPAD_MAP[i].input)) != 0)
				keys |= keypad_mask(KEYPAD_MAP[i].key);
		}
	}
	return keys;
}
