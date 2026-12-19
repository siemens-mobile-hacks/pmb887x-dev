#include <pmb887x.h>
#include <cpu.h>
#include <stopwatch.h>
#include <gen/dsp.h>

#include "dsp/dsp-hw.h"
#include "test.h"

#define READY_MARKER 0xA55A
#define COMMAND_RUN 1
#define COMMAND_DONE 2
#define LONG_TRANSFER_WORDS 48
#define SHORT_TRANSFER_WORDS 16
#define TRANSFERS 16
#define UNITS_TOLERANCE_X100 50

#ifdef PMB8875
#include "i2s-pcm-rate-8875.inc"
#define DSP_I2S_PCM_RATE_IMAGE DSP_I2S_PCM_RATE_8875
#else
#include "i2s-pcm-rate-8876.inc"
#define DSP_I2S_PCM_RATE_IMAGE DSP_I2S_PCM_RATE_8876
#endif

struct pcm_configuration {
	const char *name;
	uint16_t ctrl;
	uint16_t num0;
	uint16_t den0;
	uint16_t txconf;
	uint16_t rxconf;
	uint32_t divider_units_per_word;
};

#define CTRL_TX (TEAK_I2S1_CTRL_I2SON | TEAK_I2S1_CTRL_I2STXSTART | TEAK_I2S1_CTRL_TXPCM)
#define CTRL_RX (TEAK_I2S1_CTRL_I2SON | TEAK_I2S1_CTRL_I2SRXSTART | TEAK_I2S1_CTRL_RXPCM)
#define CTRL_BOTH (CTRL_TX | CTRL_RX)
#define BT_NUM0 (TEAK_I2S1_NUM0_FREF_CLOCK_104MHZ | 9)
#define BT_DEN0 0x0659
#define WIDE_FRAME (TEAK_I2S1_TXCONF_PERIOD_CLOCKS_32 | TEAK_I2S1_TXCONF_WIDTH_BITS_32)

static const struct pcm_configuration CONFIGURATIONS[] = {
	{ "the firmware Bluetooth configuration lasts 18 bit clocks per word", CTRL_BOTH, BT_NUM0, BT_DEN0,
		TEAK_I2S1_TXCONF_WA0_LEN, TEAK_I2S1_RXCONF_WA1_LEN, 72 },
	{ "WA0_LEN alone lengthens the transmitted word to 18 bit clocks", CTRL_TX, BT_NUM0, BT_DEN0,
		TEAK_I2S1_TXCONF_WA0_LEN, 0, 72 },
	{ "WA1_LEN alone lengthens the received word to 18 bit clocks", CTRL_RX, BT_NUM0, BT_DEN0,
		0, TEAK_I2S1_RXCONF_WA1_LEN, 72 },
	{ "without WA_LEN a PCM word lasts 17 bit clocks", CTRL_BOTH, BT_NUM0, BT_DEN0, 0, 0, 68 },
	{ "PERIOD and WIDTH do not change the PCM word", CTRL_BOTH, BT_NUM0, BT_DEN0, WIDE_FRAME, WIDE_FRAME, 68 },
};

static void load_addresses(void) {
	dsp_hw_shared_memory[0x0010] = TEAK_I2S1_CTRL;
	dsp_hw_shared_memory[0x0011] = TEAK_I2S1_CSEL;
	dsp_hw_shared_memory[0x0012] = TEAK_I2S1_NUM0;
	dsp_hw_shared_memory[0x0013] = TEAK_I2S1_DEN0;
	dsp_hw_shared_memory[0x0014] = TEAK_I2S1_NUM1;
	dsp_hw_shared_memory[0x0015] = TEAK_I2S1_DEN1;
	dsp_hw_shared_memory[0x0016] = TEAK_I2S1_TXCONF;
	dsp_hw_shared_memory[0x0017] = TEAK_I2S1_RXCONF;
	dsp_hw_shared_memory[0x0018] = TEAK_I2S1_TXINTADDR;
	dsp_hw_shared_memory[0x0019] = TEAK_I2S1_RXINTADDR;
}

static bool measure_transfers(
	const struct pcm_configuration *configuration,
	uint16_t words_per_transfer,
	uint32_t *elapsed_us
) {
	dsp_hw_shared_memory[0x0020] = configuration->ctrl;
	dsp_hw_shared_memory[0x0021] = 3 << TEAK_I2S1_CSEL_RXCLKSEL_SHIFT;
	dsp_hw_shared_memory[0x0022] = configuration->num0;
	dsp_hw_shared_memory[0x0023] = configuration->den0;
	dsp_hw_shared_memory[0x0024] = configuration->num0;
	dsp_hw_shared_memory[0x0025] = configuration->den0;
	dsp_hw_shared_memory[0x0026] = configuration->txconf;
	dsp_hw_shared_memory[0x0027] = configuration->rxconf;
	dsp_hw_shared_memory[0x0028] = words_per_transfer;
	dsp_hw_shared_memory[0x0029] = words_per_transfer;
	dsp_hw_shared_memory[0x002A] = TRANSFERS;

	stopwatch_t start = stopwatch_get();
	dsp_hw_shared_memory[0x0001] = COMMAND_RUN;
	if (!dsp_hw_wait_shared(0x0001, COMMAND_DONE, 10000))
		return false;
	*elapsed_us = stopwatch_elapsed_us(start);
	return true;
}

int main(void) {
	test_start("DSP I2S1 PCM word rate test");
	DSP_CLC = 1 << MOD_CLC_RMC_SHIFT;

	if (!test_check("Mask ROM boot dispatcher becomes ready", dsp_hw_reset()))
		return test_finish();
	DSP_COM_CLEAR = UINT16_MAX;
	if (!test_check("boot commands load the I2S PCM rate runner",
		dsp_hw_load_image(DSP_I2S_PCM_RATE_IMAGE, sizeof(DSP_I2S_PCM_RATE_IMAGE)))) {
		return test_finish();
	}
	dsp_hw_shared_memory[0x0000] = 0;
	dsp_hw_shared_memory[0x0001] = 0;
	load_addresses();
	if (!test_check("BRANCH starts the I2S PCM rate runner", dsp_hw_branch(DSP_HW_STARTUP_ADDRESS)))
		return test_finish();
	if (!test_check("I2S PCM rate runner becomes ready", dsp_hw_wait_shared(0, READY_MARKER, 100)))
		return test_finish();

	test_category("PCM word length in divider units (four per bit clock)");
	for (size_t i = 0; i < ARRAY_SIZE(CONFIGURATIONS); i++) {
		const struct pcm_configuration *configuration = &CONFIGURATIONS[i];
		uint32_t long_us;
		uint32_t short_us;
		bool measured = measure_transfers(configuration, LONG_TRANSFER_WORDS, &long_us) &&
			measure_transfers(configuration, SHORT_TRANSFER_WORDS, &short_us);
		if (!test_check("PCM transfers stop at the programmed positions", measured && long_us > short_us))
			continue;

		uint32_t numerator = configuration->num0 & TEAK_I2S1_NUM0_NUMERATOR;
		uint64_t divider_hz = (uint64_t) cpu_get_ms_freq() * numerator / configuration->den0;
		uint32_t words = (LONG_TRANSFER_WORDS - SHORT_TRANSFER_WORDS) * TRANSFERS;
		uint32_t units_x100 = (uint64_t) (long_us - short_us) * divider_hz / words / 10000;
		printf("# %lu words in %lu us: %lu.%02lu divider units per word\n", words, long_us - short_us,
			units_x100 / 100, units_x100 % 100);
		uint32_t expected_x100 = configuration->divider_units_per_word * 100;
		test_check(configuration->name, units_x100 + UNITS_TOLERANCE_X100 >= expected_x100 &&
			units_x100 <= expected_x100 + UNITS_TOLERANCE_X100);
	}
	return test_finish();
}
