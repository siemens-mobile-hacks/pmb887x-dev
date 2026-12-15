#include <pmb887x.h>
#include <pmic/D1094XX.h>

#include "i2c.h"
#include "test.h"

#define CLICK D1094XX_MONO_CONTROL_KEY_CLICK_EN

enum click_action {
	PLAY,
	PLAYER,
	STOP,
	RETRIGGER,
	CHANGE_FREQUENCY,
	CHANGE_DUTY,
	MUTE_INTERVAL,
};

struct click {
	uint8_t gain;
	uint8_t tone;
	enum click_action action;
};

static const uint32_t FREQUENCIES[] = { 1460, 2881, 4377, 5762 };

static const struct click CASES[] = {
	{ 0x62, 0x1F, PLAY },
	{ 0x79, 0x1F, PLAY },
	{ 0x5C, 0x00, PLAY },
	{ 0x5C, 0x07, PLAY },
	{ 0x79, 0x67, PLAYER },
	{ 0x1C, 0x1F, STOP },
	{ 0x1C, 0x1F, RETRIGGER },
	{ 0x1C, 0x1F, CHANGE_FREQUENCY },
	{ 0x1C, 0x1F, CHANGE_DUTY },
	{ 0x1C, 0x1F, MUTE_INTERVAL },
};

static void write_reg(uint8_t reg, uint8_t value) {
	if (!i2c_smbus_write_byte(D1094XX_I2C_ADDR, reg, value))
		test_check("click register write", false);
}

static uint8_t read_reg(uint8_t reg) {
	uint8_t value = 0;
	if (!i2c_smbus_read_byte(D1094XX_I2C_ADDR, reg, &value))
		test_check("click register read", false);
	return value;
}

static void start_click(uint8_t gain, uint8_t tone) {
	write_reg(D1094XX_AMPLIFIER_GAIN_2, gain);
	write_reg(D1094XX_TONE_CONTROL, tone);
	write_reg(D1094XX_MONO_CONTROL, CLICK);
}

static void check_window(const char *name, stopwatch_t start, uint32_t early_us, uint32_t late_us) {
	while (stopwatch_elapsed_us(start) < early_us);
	uint8_t before = read_reg(D1094XX_MONO_CONTROL);
	uint32_t before_us = stopwatch_elapsed_us(start);
	while (stopwatch_elapsed_us(start) < late_us);
	uint8_t after = read_reg(D1094XX_MONO_CONTROL);
	uint32_t after_us = stopwatch_elapsed_us(start);
	if (!test_check(name, (before & CLICK) && !(after & CLICK)))
		printf("# read %02X at %lu us and %02X at %lu us\n", before, before_us, after, after_us);
}

static void check_end(const char *name, stopwatch_t start, uint32_t expected_us) {
	check_window(name, start, expected_us - 530, expected_us + 60);
}

static void play_click(stopwatch_t epoch, struct click click, bool cold) {
	start_click(click.gain, click.tone);
	stopwatch_t start = stopwatch_get();
	uint32_t offset_us = stopwatch_elapsed_us(epoch);
	const char *action = "play";
	if (click.action != PLAY && click.action != PLAYER)
		stopwatch_msleep(6);
	switch (click.action) {
		case PLAY:
			if (cold)
				check_window("cold start includes wakeup delay", start, 22000, 24600);
			break;
		case PLAYER:
			action = "player";
			write_reg(D1094XX_AMPLIFIER_GAIN_2, 0x62);
			test_eq_u32("player click active after unmute", CLICK, read_reg(D1094XX_MONO_CONTROL));
			check_end("player click lasts seven cycles", start, 2430);
			break;
		case STOP:
			action = "stop";
			write_reg(D1094XX_MONO_CONTROL, 0);
			test_eq_u32("clearing bit 3 cancels a click", 0, read_reg(D1094XX_MONO_CONTROL));
			break;
		case RETRIGGER:
			action = "retrigger";
			write_reg(D1094XX_MONO_CONTROL, CLICK);
			check_end("writing one while busy preserves the deadline", start, 21233);
			break;
		case CHANGE_FREQUENCY:
			action = "frequency";
			write_reg(D1094XX_AMPLIFIER_GAIN_2, 0x5C);
			check_end("frequency change speeds up remaining cycles", start, 13900);
			break;
		case CHANGE_DUTY:
			action = "duty";
			write_reg(D1094XX_TONE_CONTROL, 0x7F);
			check_end("duty change preserves the deadline", start, 21233);
			break;
		case MUTE_INTERVAL:
			action = "mute";
			write_reg(D1094XX_AMPLIFIER_GAIN_2, 0x39);
			stopwatch_msleep(6);
			write_reg(D1094XX_AMPLIFIER_GAIN_2, 0x1C);
			check_end("counter runs through mute", start, 21233);
			break;
	}
	printf("# HOST-CMD: AUDIO_CLICK us=%lu gain=%u tone=%u action=%s\n", offset_us, click.gain, click.tone, action);
	stopwatch_msleep_wd(45);
}

int main(void) {
	test_start("Dialog key click");
	i2c_init();
	if (!test_id_u32("D1601AA", 0x86, read_reg(D1094XX_IDENTIFICATION)))
		return test_finish();

	stopwatch_t epoch = stopwatch_get();
	for (uint32_t pitch = 0; pitch < ARRAY_SIZE(FREQUENCIES); pitch++) {
		for (uint32_t duty = 0; duty < 4; duty++) {
			struct click click = { (pitch << 6) | 0x1C, (duty << 5) | 31, PLAY };
			play_click(epoch, click, pitch == 0 && duty == 0);
		}
	}
	for (size_t i = 0; i < ARRAY_SIZE(CASES); i++)
		play_click(epoch, CASES[i], false);

	test_category("cycle count and frequency");
	char name[80];
	for (uint32_t code = 0; code < ARRAY_SIZE(FREQUENCIES); code++) {
		snprintf(name, sizeof(name), "31 cycles at %lu Hz", FREQUENCIES[code]);
		start_click((code << 6) | 0x39, 31);
		check_end(name, stopwatch_get(), 31000000 / FREQUENCIES[code]);
	}

	start_click(0x39, 0);
	test_eq_u32("zero cycles clear by the first read", 0, read_reg(D1094XX_MONO_CONTROL));
	for (uint8_t cycles = 1; cycles < 31; cycles++) {
		snprintf(name, sizeof(name), "duration code %u at 1460 Hz", cycles);
		start_click(0x39, cycles);
		check_end(name, stopwatch_get(), cycles * 1000000 / FREQUENCIES[0]);
	}

	start_click(0x39, 0x9F);
	stopwatch_t start = stopwatch_get();
	test_eq_u32("tone bit 7 reads zero", 31, read_reg(D1094XX_TONE_CONTROL));
	stopwatch_msleep(6);
	write_reg(D1094XX_TONE_CONTROL, 2);
	check_end("duration change leaves active count intact", start, 21233);

	start_click(0x39, 31);
	stopwatch_msleep(6);
	write_reg(D1094XX_MONO_CONTROL, 0);
	write_reg(D1094XX_MONO_CONTROL, CLICK);
	check_end("restart after cancellation loads the full count", stopwatch_get(), 21233);
	stopwatch_msleep_wd(850);
	write_reg(D1094XX_MONO_CONTROL, CLICK);
	check_end("generator stays warm for 850 ms", stopwatch_get(), 21233);

	stopwatch_msleep_wd(1100);
	write_reg(D1094XX_MONO_CONTROL, CLICK);
	check_window("generator wakes again after 1100 ms", stopwatch_get(), 22000, 24600);
	printf("# HOST-CMD: AUDIO_END us=%lu\n", stopwatch_elapsed_us(epoch));
	return test_finish();
}
