#include "usb.h"

#include <pmb887x.h>

#if defined(BOARD_HAS_PMIC_D1094XX)
#include <gen/peripheral/pmic/D1094XX.h>
#elif defined(BOARD_HAS_PMIC_PMB6812)
#include <gen/peripheral/pmic/PMB6812.h>
#include <pmb681x.h>
#endif

#define USB_DETACH_MS 90
#define USB_FLUSH_TIMEOUT_MS 500

enum usb_endpoint_t {
	USB_IN_ENDPOINT = 3,
	USB_OUT_ENDPOINT = 4,
};

enum usb_slot_t {
	USB_IN_SLOT = 4,
	USB_OUT_SLOT = 5,
};

static bool usb_in_packet_pending;
static bool usb_write_failed;

static uint32_t usb_slot_get_byte_count(uint32_t slot) {
	return USB_EP_COUNT_LOW(slot) |
		((USB_EP_COUNT_HIGH(slot) & USB_EP_COUNT_HIGH_VALUE) << 8);
}

static uint32_t usb_in_get_max_packet_size(void) {
	return USB_EP_MAX_PACKET_LOW(USB_IN_ENDPOINT) |
		((USB_EP_MAX_PACKET_HIGH(USB_IN_ENDPOINT) & USB_EP_MAX_PACKET_HIGH_VALUE) << 8);
}

bool usb_device_init(void) {
#ifdef BOARD_HAS_PMIC_PMB6812
	i2c_init();
	if (!pmb681x_reg_write(PMB6812_USBCTRL, PMB6812_USBCTRL_LUSBMD_ON))
		return false;
#endif

	SCU_RST_REQ |= SCU_RST_REQ_USB;
	SCU_RST_REQ &= ~SCU_RST_REQ_USB;
	USB_CLC = 1 << MOD_CLC_RMC_SHIFT;
	USB_CONTROL = 0;
	USB_CFG = USB_CFG_DRIVE_ENABLE;
	usb_in_packet_pending = false;
	usb_write_failed = false;
	stopwatch_msleep_wd(USB_DETACH_MS);
	USB_CONTROL = USB_CONTROL_ENABLE;
	return true;
}

bool usb_device_attach(void) {
#ifdef BOARD_HAS_PMIC_D1094XX
	i2c_init();
	uint8_t supply;
	if (!i2c_smbus_read_byte(D1094XX_I2C_ADDR, D1094XX_SUPPLY_ENABLE_2, &supply))
		return false;
	supply |= D1094XX_SUPPLY_ENABLE_2_VREGUSB_EN;
	if (!i2c_smbus_write_byte(D1094XX_I2C_ADDR, D1094XX_SUPPLY_ENABLE_2, supply))
		return false;
#endif

#ifdef GPIO_SERIAL_EN
	GPIO_PIN(GPIO_SERIAL_EN) = GPIO_PS_MANUAL | GPIO_DIR_OUT | GPIO_DATA_LOW;
#elif defined(GPIO_USB_SWITCH_EN)
	GPIO_PIN(GPIO_USB_SWITCH_EN) = GPIO_PS_MANUAL | GPIO_DIR_OUT | GPIO_DATA_LOW;
#endif
	USB_CFG = USB_CFG_PHY_ENABLE | USB_CFG_DRIVE_ENABLE;
#ifdef BOARD_HAS_PMIC_PMB6812
	if (!pmb681x_reg_write(PMB6812_USBCTRL, PMB6812_USBCTRL_LUSBMD_ON | PMB6812_USBCTRL_PULLUP_PULLUP)) {
		USB_CFG = USB_CFG_DRIVE_ENABLE;
		return false;
	}
#endif
	return true;
}

bool usb_is_configured(void) {
	uint32_t clk48m_source = CGU_CON2 & CGU_CON2_CLK48M_CLKSEL;
	if (clk48m_source != CGU_CON2_CLK48M_CLKSEL_OSC && clk48m_source != CGU_CON2_CLK48M_CLKSEL_PHASE4)
		return false;
	if ((USB_CLC & MOD_CLC_DISS) != 0)
		return false;
	if ((USB_DEVICE_ADDRESS & USB_DEVICE_ADDRESS_ADDRESS) == 0)
		return false;
	return usb_in_get_max_packet_size() != 0;
}

uint32_t usb_read_packet(void *data, uint32_t capacity) {
	uint8_t *bytes = data;
	uint32_t endpoint_mask = BIT(USB_OUT_ENDPOINT);

	USB_GLOBAL_INT_ENABLE = 0;
	while (((USB_EP_READY_INT_STATUS_LOW | USB_EP_DONE_INT_STATUS_LOW) & endpoint_mask) == 0 &&
		usb_slot_get_byte_count(USB_OUT_SLOT) == 0);

	uint32_t size = 0;
	if (!(USB_EP_CONFIG(USB_OUT_SLOT) & USB_EP_CONFIG_ZLP))
		size = usb_slot_get_byte_count(USB_OUT_SLOT);
	for (uint32_t index = 0; index < size; index++) {
		uint8_t byte = USB_EP_DATA(USB_OUT_SLOT);
		if (index < capacity)
			bytes[index] = byte;
	}

	USB_EP_READY_INT_STATUS_LOW = endpoint_mask;
	USB_EP_DONE_INT_STATUS_LOW = endpoint_mask;
	USB_EP_CONFIG(USB_OUT_SLOT) &= ~(USB_EP_CONFIG_ZLP | USB_EP_CONFIG_NAK | USB_EP_CONFIG_STALL);
	USB_EP_CONTROL(USB_OUT_SLOT) &= ~USB_EP_CONTROL_COMMIT;
	USB_EP_CONTROL(USB_OUT_SLOT) |= USB_EP_CONTROL_FLUSH | USB_EP_CONTROL_ARM;
	return size;
}

static bool usb_wait_in_packet(void) {
	if (!usb_in_packet_pending)
		return true;
	if (!(USB_EP_DONE_INT_STATUS_LOW & BIT(USB_IN_ENDPOINT))) {
		stopwatch_t start = stopwatch_get();
		uint32_t ticks_per_ms = stopwatch_ticks_per_ms();
		if (!ticks_per_ms)
			ticks_per_ms = cpu_get_stm_freq() / 1000;
		stopwatch_t timeout = (stopwatch_t) USB_FLUSH_TIMEOUT_MS * ticks_per_ms;
		while (!(USB_EP_DONE_INT_STATUS_LOW & BIT(USB_IN_ENDPOINT))) {
			if (stopwatch_elapsed(start) >= timeout)
				return false;
			wdt_serve();
		}
	}
	usb_in_packet_pending = false;
	return true;
}

bool usb_flush(void) {
	if (!usb_wait_in_packet())
		return false;
	bool complete = !usb_write_failed;
	usb_write_failed = false;
	return complete;
}

bool usb_write_packet(const void *data, uint32_t size) {
	const uint8_t *bytes = data;
	uint32_t endpoint_mask = BIT(USB_IN_ENDPOINT);
	uint32_t max_packet_size = usb_in_get_max_packet_size();

	if (max_packet_size == 0 || size > max_packet_size)
		return false;

	USB_GLOBAL_INT_ENABLE = 0;
	if (!usb_wait_in_packet())
		return false;

	USB_EP_READY_INT_STATUS_LOW = endpoint_mask;
	USB_EP_DONE_INT_STATUS_LOW = endpoint_mask;
	USB_EP_CONTROL(USB_IN_SLOT) &= ~USB_EP_CONTROL_COMMIT;
	for (uint32_t index = 0; index < size; index++)
		USB_EP_DATA(USB_IN_SLOT) = bytes[index];

	if (size == 0) {
		USB_EP_CONFIG(USB_IN_SLOT) |= USB_EP_CONFIG_ZLP;
		USB_EP_CONTROL(USB_IN_SLOT) |= USB_EP_CONTROL_COMMIT;
		USB_EP_CONFIG(USB_IN_SLOT) &= ~(USB_EP_CONFIG_NAK | USB_EP_CONFIG_STALL);
	} else {
		USB_EP_CONTROL(USB_IN_SLOT) |= USB_EP_CONTROL_COMMIT;
		USB_EP_CONFIG(USB_IN_SLOT) &= ~(USB_EP_CONFIG_ZLP | USB_EP_CONFIG_NAK | USB_EP_CONFIG_STALL);
	}
	usb_in_packet_pending = true;
	return true;
}

void usb_write(const void *data, uint32_t size) {
	const uint8_t *bytes = data;
	uint32_t max_packet_size = usb_in_get_max_packet_size();

	for (uint32_t offset = 0; offset < size; offset += max_packet_size) {
		if (!usb_write_packet(bytes + offset, MIN(size - offset, max_packet_size))) {
			usb_write_failed = true;
			return;
		}
	}
}
