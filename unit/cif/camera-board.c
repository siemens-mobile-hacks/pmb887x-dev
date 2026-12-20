#include <pmb887x.h>

#include "camera/camera-bus.h"
#include "camera-board.h"

#if defined(GPIO_CIF_PD) && defined(GPIO_CAM_CLKOUT) && defined(GPIO_I2C_2_CLK)

#define CAMERA_POWER_SETTLE_US	10000
#define CAMERA_CLOCK_SETTLE_US	30000

/* The firmware moves the only I2C module from its own pins to the camera pins (a0579cac). */
static void camera_bus_select(void) {
	GPIO_PIN(GPIO_I2C_SCL) = GPIO_ENAQ_TRISTATE;
	GPIO_PIN(GPIO_I2C_SDA) = GPIO_ENAQ_TRISTATE;
	GPIO_PIN(GPIO_I2C_2_DAT) = GPIO_IS_ALT1 | GPIO_OS_ALT1 | GPIO_DATA_HIGH | GPIO_PPEN_OPENDRAIN;
	GPIO_PIN(GPIO_I2C_2_CLK) = GPIO_IS_ALT3 | GPIO_OS_ALT3 | GPIO_DATA_HIGH | GPIO_PPEN_OPENDRAIN;
}

void camera_board_power_on(void) {
	gpio_init_output(
		GPIO_CIF_PD,
		GPIO_OS_NONE,
		GPIO_PS_MANUAL,
		true,
		GPIO_PPEN_PUSHPULL,
		GPIO_PDPU_NONE,
		GPIO_ENAQ_OFF
	);
	stopwatch_usleep_wd(CAMERA_POWER_SETTLE_US);
	GPIO_PIN(GPIO_CAM_CLKOUT) = GPIO_OS_ALT0 | GPIO_PS_ALT;
	CGU_CON3 = (CGU_CON3 & ~CGU_CON3_CLKOUT2_CLKDIV) | CGU_CON3_CLKOUT2_EN | CGU_CON3_CLKOUT2_CLKDIV_DIV8;
	stopwatch_usleep_wd(CAMERA_CLOCK_SETTLE_US);
	i2c_init();
	camera_bus_select();
}

bool camera_bus_write(uint8_t address, uint8_t reg, uint8_t value) {
	uint8_t data[] = { reg, value };
	return i2c_write(address, data, sizeof(data));
}

/* SCCB has no repeated start: the register address and the read are separate transfers. */
bool camera_bus_read(uint8_t address, uint8_t reg, uint8_t *value) {
	return i2c_write(address, &reg, 1) && i2c_read(address, value, 1);
}

#else
#error No camera implementation for this board
#endif
