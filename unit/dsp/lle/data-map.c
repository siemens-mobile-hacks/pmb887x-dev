#include <pmb887x.h>
#include <gen/dsp.h>

#include "data-map-8876.inc"
#include "dsp/dsp-hw.h"
#include "test.h"

#define RUNNER_ADDRESS 0x0100
#define BUS_VALUES_INDEX 0x0080
#define COUNT_INDEX 0x0082
#define COMPLETE_INDEX 0x0083
#define COMPLETE_MARKER 0xA55A
#define ADDRESSES_INDEX 0x0100
#define RESULTS_INDEX 0x0200

#define WINDOW_WORDS 0x100

static const uint16_t BUS_VALUES[] = { 0x1234, 0xFFFF };

struct empty_register {
	const char *name;
	uint16_t address;
};

struct repeated_ram {
	const char *name;
	uint16_t base;
	uint16_t period;
};

static const struct empty_register EMPTY_REGISTERS[] = {
	{ "INT", TEAK_CIPH_BASE - 1 },
	{ "CIPH", TEAK_TMR1_BASE - 1 },
	{ "TMR2", TEAK_EQ_BASE - 1 },
	{ "MCS", TEAK_DSP_BASE - 1 },
	{ "DSP", TEAK_MOD_BASE - 1 },
};

static const struct repeated_ram REPEATED_RAMS[] = {
	{ "I2S1", TEAK_I2S1_RAM_BASE, 0x80 },
	{ "I2S2", TEAK_I2S2_RAM_BASE, 0x80 },
	{ "I2S3", TEAK_I2S3_RAM_BASE, 0x80 },
	{ "CIPH", TEAK_CIPHER_RAM_BASE, 0x40 },
};

static uint16_t read_word(uint16_t address) {
	uint16_t value = 0;
	dsp_hw_read_data(address, &value, 1);
	return value;
}

static void test_empty_registers(void) {
	char name[64];

	test_category("Empty register addresses");
	for (size_t i = 0; i < ARRAY_SIZE(BUS_VALUES); i++)
		dsp_hw_shared_memory[BUS_VALUES_INDEX + i] = BUS_VALUES[i];
	for (size_t i = 0; i < ARRAY_SIZE(EMPTY_REGISTERS); i++)
		dsp_hw_shared_memory[ADDRESSES_INDEX + i] = EMPTY_REGISTERS[i].address;
	dsp_hw_shared_memory[COUNT_INDEX] = ARRAY_SIZE(EMPTY_REGISTERS);
	dsp_hw_shared_memory[COMPLETE_INDEX] = 0;
	if (!test_check("the program reads the addresses", dsp_hw_branch(RUNNER_ADDRESS) &&
			dsp_hw_wait_shared(COMPLETE_INDEX, COMPLETE_MARKER, 100)))
		return;

	for (size_t i = 0; i < ARRAY_SIZE(EMPTY_REGISTERS); i++) {
		for (size_t j = 0; j < ARRAY_SIZE(BUS_VALUES); j++) {
			sprintf(name, "%s after %04X on the bus", EMPTY_REGISTERS[i].name, BUS_VALUES[j]);
			test_eq_u32(name, 0, dsp_hw_shared_memory[RESULTS_INDEX + i * ARRAY_SIZE(BUS_VALUES) + j]);
		}
	}
}

static void test_repeated_rams(void) {
	char name[64];

	for (size_t i = 0; i < ARRAY_SIZE(REPEATED_RAMS); i++) {
		uint16_t base = REPEATED_RAMS[i].base;
		uint16_t period = REPEATED_RAMS[i].period;

		for (uint16_t offset = period; offset < WINDOW_WORDS; offset += period) {
			uint16_t written = 0x0005 + offset;
			dsp_hw_write_data(base, &written, 1);
			sprintf(name, "%s RAM is readable at %04X", REPEATED_RAMS[i].name, base + offset);
			test_eq_u32(name, written, read_word(base + offset));

			written = 0x0009 + offset;
			dsp_hw_write_data(base + offset, &written, 1);
			sprintf(name, "%s RAM is writable at %04X", REPEATED_RAMS[i].name, base + offset);
			test_eq_u32(name, written, read_word(base));
		}
	}
}

int main(void) {
	test_start("DSP data address map");
	DSP_CLC = 1 << MOD_CLC_RMC_SHIFT;

	if (!test_check("Mask ROM boot dispatcher becomes ready", dsp_hw_reset()))
		return test_finish();
	test_category("Repeated RAM");
	test_repeated_rams();

	DSP_COM_CLEAR = UINT16_MAX;
	if (!test_check("boot commands load the program", dsp_hw_load_image(DSP_DATA_MAP_8876, sizeof(DSP_DATA_MAP_8876))))
		return test_finish();
	test_empty_registers();

	(void) dsp_hw_reset();
	return test_finish();
}
