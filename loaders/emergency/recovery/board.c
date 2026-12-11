#include "board.h"

#include <pmb887x.h>

#define BOARD_HWID_BASE			0x20
#define BOARD_HWID_CODE_MASK	0x0F

static const uint8_t BOARD_HWID_PINS[] = {
	GPIO_HW_DET_MOB_TYPE1,
	GPIO_HW_DET_MOB_TYPE2,
	GPIO_HW_DET_MOB_TYPE3,
	GPIO_HW_DET_MOB_TYPE4,
};

uint8_t board_read_hwid(void) {
	uint32_t code = 0;

	for (uint32_t i = 0; i < ARRAY_SIZE(BOARD_HWID_PINS); i++)
		GPIO_PIN(BOARD_HWID_PINS[i]) = GPIO_PS_MANUAL | GPIO_DIR_IN;
	stopwatch_usleep_wd(100);
	for (uint32_t i = 0; i < ARRAY_SIZE(BOARD_HWID_PINS); i++) {
		if (gpio_get(BOARD_HWID_PINS[i]))
			code |= BIT(i);
	}
	return BOARD_HWID_BASE + (code & BOARD_HWID_CODE_MASK);
}

const char *board_get_model_name(uint8_t hwid) {
	switch (hwid) {
		case BOARD_HWID_S68:
			return "S68";
		case BOARD_HWID_EL71:
			return "EL71";
		case BOARD_HWID_E71:
			return "E71";
	}
	return NULL;
}
