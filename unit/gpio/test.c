#include <pmb887x.h>

#include "test.h"

#ifdef PMB8875
#define GPIO_PIN_COUNT 77
#else
#define GPIO_PIN_COUNT 114
#endif

#define PROBE_PIN 22

static void test_register_layout(void) {
	test_eq_u32("input selector occupies bits 2:0", GENMASK(2, 0), GPIO_IS);
	test_eq_u32("output selector occupies bits 6:4", GENMASK(6, 4), GPIO_OS);
	test_eq_u32("GPIO selection is bit 8", BIT(8), GPIO_PS);
	test_eq_u32("GPIO data is bit 9", BIT(9), GPIO_DATA);
	test_eq_u32("GPIO direction is bit 10", BIT(10), GPIO_DIR);
	test_eq_u32("open-drain selection is bit 12", BIT(12), GPIO_PPEN);
	test_eq_u32("pull selection occupies bits 14:13", GENMASK(14, 13), GPIO_PDPU);
	test_eq_u32("output disable is bit 15", BIT(15), GPIO_ENAQ);
}

static void test_reset_values(void) {
	GPIO_CLC = MOD_CLC_DISR;
	test_eq_u32("clock control disabled value", MOD_CLC_DISR | MOD_CLC_DISS, GPIO_CLC);
	GPIO_CLC = 1 << MOD_CLC_RMC_SHIFT;
	test_module_clock("module clock is enabled", GPIO_CLC);
	test_module_id("module ID", 0xF023C000, GPIO_ID);
}

static void test_pad_register_width(void) {
	bool registers_are_16_bit = true;
	for (uint32_t pin = 0; pin < GPIO_PIN_COUNT; pin++) {
		uint32_t value = GPIO_PIN(pin);
		if ((value & GENMASK(31, 16)) != 0) {
			registers_are_16_bit = false;
		}
	}
	printf("# GPIO: pins=%u PIN22=%08X\n", GPIO_PIN_COUNT, (unsigned int) GPIO_PIN(PROBE_PIN));
	test_check("all pad-control registers are 16 bits wide", registers_are_16_bit);
}

struct pad_reset {
	uint32_t pin;
	uint32_t value;
};

/* Pads read after BROM on CX75 (PMB8875), C81 and E71 (PMB8876); every other pad reads 0xC100. */
static const struct pad_reset PAD_RESET[] = {
#ifdef PMB8875
	{ 0, 0xA100 }, { 1, 0xA100 }, { 2, 0xA100 }, { 3, 0xA100 }, { 4, 0xA100 }, { 5, 0xA100 },
	{ 6, 0xA100 }, { 7, 0xA100 }, { 8, 0xA100 }, { 9, 0xA100 }, { 10, 0xA100 }, { 13, 0xA100 },
	{ 14, 0xA100 }, { 15, 0xA100 }, { 26, 0xA100 }, { 28, 0x8100 }, { 29, 0x8100 }, { 30, 0x0810 },
	{ 42, 0xC801 }, { 47, 0xA100 }, { 53, 0xA100 }, { 54, 0xA100 }, { 55, 0xA100 }, { 58, 0xC900 },
	{ 59, 0x8900 }, { 60, 0x0010 }, { 63, 0xA100 }, { 64, 0x0811 }, { 65, 0x0811 }, { 66, 0x0811 },
	{ 67, 0x0811 }, { 68, 0x0811 }, { 69, 0x0811 }, { 70, 0x0811 }, { 71, 0x0811 }, { 72, 0x0811 },
	{ 73, 0x0811 }, { 74, 0x0811 }, { 75, 0x0811 }, { 76, 0x0811 },
#else
	{ 0, 0xA100 }, { 1, 0xA100 }, { 2, 0xA100 }, { 3, 0xA100 }, { 4, 0xA100 }, { 5, 0xA100 },
	{ 6, 0xA100 }, { 7, 0xA100 }, { 8, 0xA100 }, { 9, 0xA100 }, { 10, 0xA100 }, { 13, 0xA100 },
	{ 14, 0xA100 }, { 15, 0xA100 }, { 25, 0xA100 }, { 26, 0xA100 }, { 28, 0x8100 }, { 29, 0x8100 },
	{ 42, 0xC801 }, { 47, 0xA100 }, { 53, 0xA100 }, { 54, 0xA100 }, { 55, 0xA100 }, { 58, 0xC900 },
	{ 59, 0x8900 }, { 60, 0x0010 }, { 63, 0xA100 }, { 64, 0x0811 }, { 65, 0x0811 }, { 66, 0x0811 },
	{ 67, 0x0811 }, { 68, 0x0811 }, { 69, 0x0811 }, { 70, 0x0811 }, { 71, 0x0811 }, { 72, 0x0811 },
	{ 73, 0x0811 }, { 74, 0x0811 }, { 75, 0x0811 }, { 76, 0x0811 }, { 77, 0xA100 }, { 96, 0xA100 },
	{ 97, 0xA100 }, { 98, 0xA100 }, { 111, 0xA100 },
#endif
};

#define PAD_RESET_DEFAULT 0xC100

static uint32_t pad_reset_value(uint32_t pin) {
	for (size_t i = 0; i < ARRAY_SIZE(PAD_RESET); i++) {
		if (PAD_RESET[i].pin == pin)
			return PAD_RESET[i].value;
	}
	return PAD_RESET_DEFAULT;
}

/* BROM configures the USART0 pads 11 and 12, the preloader the watchdog pad 62. */
static bool pad_is_set_by_boot(uint32_t pin) {
	return pin == 11 || pin == 12 || pin == 62;
}

static void test_pad_start_state(void) {
	uint32_t mismatches = 0;
	for (uint32_t pin = 0; pin < GPIO_PIN_COUNT; pin++) {
		if (pad_is_set_by_boot(pin))
			continue;
		uint32_t value = GPIO_PIN(pin) & ~GPIO_DATA;
		if (value != pad_reset_value(pin)) {
			printf("# GPIO%u=%04X, expected %04X\n", (unsigned int) pin, (unsigned int) value,
				(unsigned int) pad_reset_value(pin));
			mismatches++;
		}
	}
	test_eq_u32("pads start with their reset configuration", 0, mismatches);
}

static void test_unused_input_pad(void) {
	uint32_t initial = GPIO_PIN(PROBE_PIN);

	if (initial != 0xC100) {
		test_skip("GPIO22 pull resistor behavior", "GPIO22 is active on this board");
		return;
	}
	test_eq_u32("GPIO22 starts as a tristated GPIO input with pulldown", 0xC100, initial);

	GPIO_PIN(PROBE_PIN) = GPIO_ENAQ_TRISTATE | GPIO_PS_MANUAL | GPIO_PDPU_PULLUP;
	test_spin(1000);
	test_check("GPIO22 internal pullup drives an otherwise unused input high", (GPIO_PIN(PROBE_PIN) & GPIO_DATA) != 0);

	GPIO_PIN(PROBE_PIN) = GPIO_ENAQ_TRISTATE | GPIO_PS_MANUAL | GPIO_PDPU_PULLDOWN;
	test_spin(1000);
	test_eq_u32("GPIO22 internal pulldown drives the input low", 0, GPIO_PIN(PROBE_PIN) & GPIO_DATA);

	GPIO_PIN(PROBE_PIN) = initial;
	test_eq_u32("GPIO22 configuration is restored", initial, GPIO_PIN(PROBE_PIN));
}

static void test_i2c_bus_pads(void) {
	static const struct {
		const char *name;
		uint32_t pin;
	} lines[] = {
		{ "SCL", GPIO_I2C_SCL },
		{ "SDA", GPIO_I2C_SDA },
	};

	for (size_t i = 0; i < ARRAY_SIZE(lines); i++) {
		char name[96];

		GPIO_PIN(lines[i].pin) = GPIO_PS_MANUAL | GPIO_DIR_IN | GPIO_PPEN_OPENDRAIN | GPIO_PDPU_PULLDOWN;
		test_spin(1000);
		sprintf(name, "I2C %s external pullup overrides the internal pulldown", lines[i].name);
		test_check(name, (GPIO_PIN(lines[i].pin) & GPIO_DATA) != 0);
	}
}

int main(void) {
	test_start("GPIO peripheral test");

	test_category("Reset values");
	test_reset_values();
	test_category("Pad state at test start");
	test_pad_start_state();
	test_category("Register layout");
	test_register_layout();
	test_category("Pad register width");
	test_pad_register_width();
	test_category("Unused input pad");
	test_unused_input_pad();
	test_category("I2C bus pads");
	test_i2c_bus_pads();

	return test_finish();
}
