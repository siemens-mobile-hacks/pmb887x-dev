#include <pmb887x.h>
#include <pmic/D1094XX.h>

#include "i2c.h"
#include "test.h"

static void write_reg(uint8_t reg, uint8_t value) {
	if (!i2c_smbus_write_byte(D1094XX_I2C_ADDR, reg, value))
		test_check("ringer register write", false);
}

static void start_tone(uint32_t mode, uint32_t hz, uint32_t duty_percent) {
	uint32_t period = 3250000 / hz;
	if (mode == CAPCOM_CCM1_MOD5_MODE1)
		period /= 2;
	CAPCOM_T01CON(CAPCOM1) = 0;
	CAPCOM_T0(CAPCOM1) = 0x10000 - period;
	CAPCOM_T0REL(CAPCOM1) = 0x10000 - period;
	CAPCOM_CC(CAPCOM1, 5) = 0x10000 - period * duty_percent / 100;
	CAPCOM_CCM1(CAPCOM1) = mode;
	CAPCOM_T01CON(CAPCOM1) = CAPCOM_T01CON_T0R_ENABLED;
}

static void play_tone(uint32_t mode, uint32_t hz, uint8_t gain, uint32_t duty_percent) {
	start_tone(mode, hz, duty_percent);
	write_reg(D1094XX_AMPLIFIER_GAIN_0, gain);

	stopwatch_t start = stopwatch_get();
	uint32_t edges = 0;
	uint32_t high_us = 0;
	uint32_t last_us = 0;
	uint32_t previous = GPIO_PIN(GPIO_PM_RINGIN) & GPIO_DATA;
	while (stopwatch_elapsed_ms(start) < 100) {
		uint32_t level = GPIO_PIN(GPIO_PM_RINGIN) & GPIO_DATA;
		if (level == previous)
			continue;

		uint32_t now_us = stopwatch_elapsed_us(start);
		if (previous)
			high_us += now_us - last_us;
		last_us = now_us;
		previous = level;
		edges++;
	}
	while (stopwatch_elapsed_ms(start) < 600)
		test_watchdog_serve();
	write_reg(D1094XX_AMPLIFIER_GAIN_0, 0x39);

	test_audio_expect_tone(hz, 48000, 600);
	uint32_t expected = hz / 5;
	test_check("CC5 drives PM_RINGIN at the programmed frequency",
		test_u32_in_interval(edges, expected - 2, expected + 2));
	uint32_t duty = (high_us + 500) / 1000;
	test_check("PM_RINGIN follows the CC5 duty cycle",
		test_u32_in_interval(duty, duty_percent - 1, duty_percent + 1));
	printf("# %lu edges, %lu us high in 100 ms\n", edges, high_us);
	stopwatch_msleep_wd(300);
}

static void test_mux_audio(void) {
	start_tone(CAPCOM_CCM1_MOD5_MODE3, 1000, 50);
	write_reg(D1094XX_AMPLIFIER_GAIN_0, 0x1C);
	stopwatch_msleep_wd(500);
	GPIO_PIN(GPIO_PM_RINGIN) = GPIO_PS_MANUAL | GPIO_DIR_OUT | GPIO_DATA_LOW;
	stopwatch_msleep_wd(400);
	GPIO_PIN(GPIO_PM_RINGIN) = GPIO_OS_ALT2 | GPIO_PS_ALT;
	stopwatch_msleep_wd(500);
	write_reg(D1094XX_AMPLIFIER_GAIN_0, 0x39);
	test_audio_expect_tone(1000, 48000, 500);
	test_audio_expect_tone(1000, 48000, 500);
	stopwatch_msleep_wd(300);
}

static void test_paired_output(void) {
	uint32_t period = 3250;
	uint32_t reload = 0x10000 - period;
	CAPCOM_T01CON(CAPCOM1) = 0;
	CAPCOM_OUT(CAPCOM1) = 0;
	CAPCOM_T0(CAPCOM1) = reload;
	CAPCOM_T0REL(CAPCOM1) = reload;
	CAPCOM_CC(CAPCOM1, 1) = reload + period / 4;
	CAPCOM_CC(CAPCOM1, 5) = reload + 3 * period / 4;
	CAPCOM_CCM0(CAPCOM1) = CAPCOM_CCM0_MOD1_MODE1;
	CAPCOM_CCM1(CAPCOM1) = CAPCOM_CCM1_MOD5_MODE0;
	CAPCOM_DRM(CAPCOM1) = CAPCOM_DRM_DR1M_CON;
	CAPCOM_T01CON(CAPCOM1) = CAPCOM_T01CON_T0R_ENABLED;
	write_reg(D1094XX_AMPLIFIER_GAIN_0, 0x1C);

	stopwatch_t start = stopwatch_get();
	uint32_t edges = 0;
	uint32_t previous = CAPCOM_OUT(CAPCOM1);
	bool upper_high = false;
	while (stopwatch_elapsed_ms(start) < 100) {
		uint32_t output = CAPCOM_OUT(CAPCOM1);
		upper_high |= (output & CAPCOM_OUT_O5) != 0;
		if ((output ^ previous) & CAPCOM_OUT_O1)
			edges++;
		previous = output;
	}
	while (stopwatch_elapsed_ms(start) < 600)
		test_watchdog_serve();
	write_reg(D1094XX_AMPLIFIER_GAIN_0, 0x39);
	CAPCOM_T01CON(CAPCOM1) = 0;
	test_check("CC1 and CC5 toggle O1 twice per millisecond", test_u32_in_interval(edges, 198, 202));
	test_check("paired CC5 leaves O5 low", !upper_high);
	printf("# Paired O1 produced %lu edges in 100 ms\n", edges);
}

static void test_pin_mux(void) {
	CAPCOM_T01CON(CAPCOM1) = 0;
	CAPCOM_CCM1(CAPCOM1) = CAPCOM_CCM1_MOD5_MODE3;
	CAPCOM_OUT(CAPCOM1) = 0;
	CAPCOM_T0(CAPCOM1) = 0;
	CAPCOM_T0REL(CAPCOM1) = 0;
	CAPCOM_CC(CAPCOM1, 5) = 3250;
	GPIO_PIN(GPIO_PM_RINGIN) = GPIO_PS_MANUAL | GPIO_DIR_OUT | GPIO_DATA_LOW;
	CAPCOM_T01CON(CAPCOM1) = CAPCOM_T01CON_T0R_ENABLED;
	stopwatch_msleep_wd(2);

	bool cc_high = CAPCOM_OUT(CAPCOM1) & CAPCOM_OUT_O5;
	bool manual = GPIO_PIN(GPIO_PM_RINGIN) & GPIO_DATA;
	GPIO_PIN(GPIO_PM_RINGIN) = GPIO_OS_ALT2 | GPIO_PS_ALT;
	bool alternate = GPIO_PIN(GPIO_PM_RINGIN) & GPIO_DATA;
	CAPCOM_T01CON(CAPCOM1) = 0;
	test_check("manual low masks a running CC5 output", cc_high && !manual);
	test_check("selecting ALT2 during a high pulse exposes it immediately", alternate);
}

static void test_toggle_parity(void) {
	uint32_t reload = 0x10000 - 4 * 3250;
	CAPCOM_T01CON(CAPCOM1) = 0;
	CAPCOM_CCM1(CAPCOM1) = CAPCOM_CCM1_MOD5_MODE1;
	CAPCOM_OUT(CAPCOM1) = 0;
	CAPCOM_T0(CAPCOM1) = reload;
	CAPCOM_T0REL(CAPCOM1) = reload;
	CAPCOM_CC(CAPCOM1, 5) = reload + 3250;
	GPIO_PIN(GPIO_PM_RINGIN) = GPIO_OS_ALT2 | GPIO_PS_ALT;
	CAPCOM_T01CON(CAPCOM1) = CAPCOM_T01CON_T0R_ENABLED;

	stopwatch_msleep_wd(43);
	bool pin_odd = GPIO_PIN(GPIO_PM_RINGIN) & GPIO_DATA;
	bool latch_odd = CAPCOM_OUT(CAPCOM1) & CAPCOM_OUT_O5;
	stopwatch_msleep_wd(44);
	bool pin_even = GPIO_PIN(GPIO_PM_RINGIN) & GPIO_DATA;
	bool latch_even = CAPCOM_OUT(CAPCOM1) & CAPCOM_OUT_O5;
	CAPCOM_T01CON(CAPCOM1) = 0;
	test_check("CC5 pin and latch are high after 11 toggles", pin_odd && latch_odd);
	test_check("CC5 pin and latch are low after 22 toggles", !pin_even && !latch_even);
}

int main(void) {
	test_start("Dialog RINGIN");
	i2c_init();

	GPIO_PIN(GPIO_PM_RINGIN) = GPIO_OS_ALT2 | GPIO_PS_ALT;
	CAPCOM_CLC(CAPCOM1) = 1 << MOD_CLC_RMC_SHIFT;
	CAPCOM_T01CON(CAPCOM1) = 0;
	CAPCOM_CCM0(CAPCOM1) = 0;
	CAPCOM_CCM1(CAPCOM1) = 0;
	CAPCOM_IOC(CAPCOM1) = 0;
	CAPCOM_DRM(CAPCOM1) = CAPCOM_DRM_DR1M_DIS;
	CAPCOM_SEM(CAPCOM1) = 0;
	CAPCOM_SEE(CAPCOM1) = 0;
	CAPCOM_OUT(CAPCOM1) = 0;

	write_reg(D1094XX_AMPLIFIER_GAIN_0, 0x39);
	write_reg(D1094XX_MONO_CONTROL, D1094XX_MONO_CONTROL_RINGIN);
	play_tone(CAPCOM_CCM1_MOD5_MODE3, 1000, 0x1C, 50);
	play_tone(CAPCOM_CCM1_MOD5_MODE3, 2000, 0x1C, 50);
	play_tone(CAPCOM_CCM1_MOD5_MODE3, 1000, 0x16, 50);
	printf("# HOST-CMD: AUDIO_GAIN min_db=6 max_db=10.5\n");
	play_tone(CAPCOM_CCM1_MOD5_MODE3, 1000, 0x1C, 25);
	play_tone(CAPCOM_CCM1_MOD5_MODE1, 1000, 0x1C, 50);
	test_mux_audio();
	test_paired_output();
	write_reg(D1094XX_MONO_CONTROL, 0);
	test_pin_mux();
	test_toggle_parity();
	return test_finish();
}
