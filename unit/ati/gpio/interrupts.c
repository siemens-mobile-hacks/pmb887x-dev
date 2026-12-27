#include <pmb887x.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "test.h"

#define PIN 1U
#define OTHER_PIN 2U
#define GROUP_PINS 16U
#define GROUP_D_FIRST_PIN 20U
#define SELECTABLE_GPIO_COUNT 32U
#define SELECTABLE_PINS_D (BIT(SELECTABLE_GPIO_COUNT - GROUP_D_FIRST_PIN) - 1)
#define STATUS_MASK (W218X_GEN_INT_STATUS_CRTC_HWINT1_STAT | W218X_GEN_INT_STATUS_CRTC_HWINT2_STAT)

struct pin_group {
	uint32_t data;
	uint32_t pad_control;
	uint32_t first_number;
	uint32_t pins;
};

struct interrupt {
	const char *name;
	uint32_t status;
	uint32_t enable;
	uint32_t position_shift;
	uint32_t falling;
	uint32_t debounce;
};

static const struct pin_group GROUPS[] = {
	{ W218X_GPIO_DATA, W218X_GPIO_CNTL1, 0, ATI_BOARD_FREE_PINS_A },
	{ W218X_GPIO_DATA2, W218X_GPIO_CNTL3, 16, ATI_BOARD_FREE_PINS_B },
	{ W218X_GPIO_DATA3, W218X_GPIO_CNTL5, GROUP_D_FIRST_PIN, ATI_BOARD_FREE_PINS_D & SELECTABLE_PINS_D },
};

static const struct interrupt INTERRUPTS[] = {
	{ "HWINT1", W218X_GEN_INT_STATUS_CRTC_HWINT1_STAT, W218X_GEN_INT_CNTL_CRTC_HWINT1_INT_EN,
		W218X_HW_INT_HWINT1_POS_SHIFT, W218X_HW_INT_HWINT1_POL, W218X_HW_INT_HWINT1_EN_DB },
	{ "HWINT2", W218X_GEN_INT_STATUS_CRTC_HWINT2_STAT, W218X_GEN_INT_CNTL_CRTC_HWINT2_INT_EN,
		W218X_HW_INT_HWINT2_POS_SHIFT, W218X_HW_INT_HWINT2_POL, W218X_HW_INT_HWINT2_EN_DB },
};

static void drive_pins(const struct pin_group *group, uint32_t levels) {
	ati_mm_write(group->data, (group->pins << W218X_GPIO_DATA_GIO_OE_SHIFT) |
		(levels << W218X_GPIO_DATA_GIO_OUT_SHIFT));
}

static uint32_t take_status(void) {
	uint32_t status = ati_mm_read(W218X_GEN_INT_STATUS) & STATUS_MASK;
	ati_mm_write(W218X_GEN_INT_STATUS, STATUS_MASK);
	return status;
}

static uint32_t get_status_after_rise(const struct pin_group *group, uint32_t pin) {
	drive_pins(group, 0);
	take_status();
	drive_pins(group, BIT(pin));
	return take_status();
}

static uint32_t get_status_after_fall(const struct pin_group *group, uint32_t pin) {
	drive_pins(group, BIT(pin));
	take_status();
	drive_pins(group, 0);
	return take_status();
}

static void enable_receivers(void) {
	for (uint32_t i = 0; i < ARRAY_SIZE(GROUPS); i++) {
		ati_mm_write(GROUPS[i].pad_control, GROUPS[i].pins << W218X_GPIO_CNTL1_GIO_SCHMEN_SHIFT);
		drive_pins(&GROUPS[i], 0);
	}
}

static void test_positions(const struct interrupt *interrupt) {
	uint32_t errors = 0;
	uint32_t pins = 0;
	const struct interrupt *other = &INTERRUPTS[interrupt == &INTERRUPTS[0] ? 1 : 0];
	for (uint32_t i = 0; i < ARRAY_SIZE(GROUPS); i++) {
		const struct pin_group *group = &GROUPS[i];
		for (uint32_t pin = 0; pin < GROUP_PINS; pin++) {
			if ((group->pins & BIT(pin)) == 0)
				continue;
			uint32_t number = group->first_number + pin;
			uint32_t other_number = number == PIN ? OTHER_PIN : PIN;
			ati_mm_write(W218X_HW_INT, (number << interrupt->position_shift) | (other_number << other->position_shift));
			uint32_t status = get_status_after_rise(group, pin);
			if (status != interrupt->status) {
				printf("# GPIO%lu: status %lX\n", number, status);
				errors++;
			}
			pins++;
			test_watchdog_reset();
		}
	}
	printf("# %lu pins\n", pins);
	test_eq_u32("a rising edge of the selected GPIO sets only its own status", 0, errors);
}

static void test_edges(const struct interrupt *interrupt) {
	const struct pin_group *group = &GROUPS[0];
	uint32_t select = PIN << interrupt->position_shift;
	const uint32_t bits[] = { 0, interrupt->debounce };
	for (uint32_t i = 0; i < ARRAY_SIZE(bits); i++) {
		printf("# EN_DB %lu\n", i);
		ati_mm_write(W218X_HW_INT, select | bits[i]);
		test_eq_u32("POL = 0: a rise", interrupt->status, get_status_after_rise(group, PIN) & interrupt->status);
		test_eq_u32("POL = 0: no fall", 0, get_status_after_fall(group, PIN) & interrupt->status);
		ati_mm_write(W218X_HW_INT, select | interrupt->falling | bits[i]);
		test_eq_u32("POL = 1: no rise", 0, get_status_after_rise(group, PIN) & interrupt->status);
		test_eq_u32("POL = 1: a fall", interrupt->status, get_status_after_fall(group, PIN) & interrupt->status);
	}
}

static void test_int0(const struct interrupt *interrupt) {
	const struct pin_group *group = &GROUPS[0];
	ati_mm_write(W218X_HW_INT, PIN << interrupt->position_shift);
	drive_pins(group, 0);
	take_status();
	drive_pins(group, BIT(PIN));
	test_check("a disabled source leaves MM_INT0 released", !ati_int0_is_low());
	ati_mm_write(W218X_GEN_INT_CNTL, interrupt->enable);
	test_check("the latched edge drives MM_INT0 once it is enabled", ati_int0_is_low());
	test_check("CRTC_INT_MASK hides it", ati_int0_is_masked_by(W218X_DSP_INT_MASK_CRTC_INT_MASK));
	ati_mm_write(W218X_GEN_INT_STATUS, interrupt->status);
	test_check("the acknowledge releases MM_INT0 although the pin stays high", !ati_int0_is_low());
	ati_mm_write(W218X_GEN_INT_CNTL, 0);
}

static void test_receiver(void) {
	test_category("Receiver");
	const struct pin_group *group = &GROUPS[0];
	ati_mm_write(W218X_HW_INT, PIN << W218X_HW_INT_HWINT1_POS_SHIFT);
	ati_mm_write(group->pad_control, 0);
	test_eq_u32("a pin with a disabled receiver gives no edge", 0,
		get_status_after_rise(group, PIN) & W218X_GEN_INT_STATUS_CRTC_HWINT1_STAT);
	ati_mm_write(group->pad_control, group->pins << W218X_GPIO_CNTL1_GIO_SCHMEN_SHIFT);
	test_eq_u32("enabling the receiver of a high pin is a rising edge", W218X_GEN_INT_STATUS_CRTC_HWINT1_STAT,
		take_status() & W218X_GEN_INT_STATUS_CRTC_HWINT1_STAT);
}

int main(void) {
	test_start("ATI GPIO interrupts");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	gpio_init_input(GPIO_MM_INT0, GPIO_IS_NONE, GPIO_PS_MANUAL, GPIO_PDPU_PULLUP, GPIO_ENAQ_OFF);
	ati_mm_update(W218X_CIF_CNTL, W218X_CIF_CNTL_INTERRUPT_ACTIVE_HIGH, W218X_CIF_CNTL_INTB_OE);
	enable_receivers();
	for (uint32_t i = 0; i < ARRAY_SIZE(INTERRUPTS); i++) {
		test_category(INTERRUPTS[i].name);
		test_positions(&INTERRUPTS[i]);
		test_edges(&INTERRUPTS[i]);
		test_int0(&INTERRUPTS[i]);
	}
	test_receiver();
	test_check("no read timed out", ati_read_timeouts == 0);
	ati_soft_reset();
	return test_finish();
}
