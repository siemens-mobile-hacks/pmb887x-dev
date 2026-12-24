#include <pmb887x.h>

#include "cgu/clock.h"
#include "ebu-clock.h"
#include "flash.h"
#include "test.h"

struct profile {
	const char *name;
	struct flash_settings settings;
};

/* The first profile of a table comes from the firmware of a phone with the chip, so it has to pass. */
static const struct profile PROFILES_L18[] = {
	{ "PMB8875 firmware", { EBU_CON_BUSCLK_LMB_DIV2, FLASH_BURST_BUSCON, 0x89321220, 0x4B43, 0x20CF } },
	{ "PMB8875, EBU_CON=0", { 0, FLASH_BURST_BUSCON, 0x89321220, 0x4B43, 0x20CF } },
	{ "C81/S75 firmware", { 0, FLASH_BURST_BUSCON, 0x89221222, 0x4F43, 0x20C3 } },
	{ "code prefetch", { 0, FLASH_BURST_BUSCON | EBU_BUSCON_PRE, 0x89321220, 0x4B43, 0x20CF } },
	{ "APOXI phases", { 0, FLASH_BURST_BUSCON, 0x80821222, 0x4B43, 0x20CF } },
	{ "no read recovery", { 0, FLASH_BURST_BUSCON, 0x89320220, 0x4B43, 0x20CF } },
	{ "chip clock 1/1", { 0, FLASH_BURST_BUSCON, 0x80811222, 0x4B03, 0x38CF } },
	{ "1/1 and prefetch", { 0, FLASH_BURST_BUSCON | EBU_BUSCON_PRE, 0x80811222, 0x4B03, 0x38CF } },
	{ "latency 3, prefetch", { 0, FLASH_BURST_BUSCON | EBU_BUSCON_PRE, 0x80821222, 0x4B43, 0x18CF } },
	{ "chip clock 1/3", { 0, FLASH_BURST_BUSCON, 0x80831222, 0x4B83, 0x20CF } },
	{ "chip clock 1/4", { 0, FLASH_BURST_BUSCON, 0x80841222, 0x4BC3, 0x20CF } },
	{ "latency 3", { 0, FLASH_BURST_BUSCON, 0x80821222, 0x4B43, 0x18CF } },
	{ "latency 5", { 0, FLASH_BURST_BUSCON, 0x80821222, 0x4B43, 0x28CF } },
};

static const struct profile PROFILES_M18[] = {
	{ "E71/EL71 firmware", { 0, FLASH_BURST_BUSCON, 0x8CE11222, 0x4D03, 0x5003 } },
	{ "SL98 firmware", { 0, FLASH_BURST_BUSCON, 0x8CE11222, 0x4F03, 0x5003 } },
	{ "S68 firmware", { 0, FLASH_BURST_BUSCON, 0x8D221222, 0x4D43, 0x2803 } },
	{ "LG phases", { 0, FLASH_BURST_BUSCON, 0x80810022, 0x4D03, 0x5003 } },
	{ "code prefetch", { 0, FLASH_BURST_BUSCON | EBU_BUSCON_PRE, 0x8CE11222, 0x4D03, 0x5003 } },
	{ "chip clock 1/2", { 0, FLASH_BURST_BUSCON, 0x80821222, 0x4D43, 0x5003 } },
	{ "latency 9", { 0, FLASH_BURST_BUSCON, 0x80811222, 0x4D03, 0x4803 } },
	{ "latency 11", { 0, FLASH_BURST_BUSCON, 0x80811222, 0x4D03, 0x5803 } },
};

static bool profile_run(const struct flash_chip *chip, const struct profile *profile) {
	flash_set_settings(&profile->settings);
	struct flash_speed speed;
	flash_measure_speed(chip, &speed);
	struct flash_errors errors = { 0 };
	flash_test(chip, &errors);

	printf("# %-20s | %4lu %4lu %4lu | %4lu %4lu | %s\n",
		profile->name, speed.next_line_ns, speed.far_line_ns, speed.far_word_ns, speed.next_code_line_ns,
		speed.far_code_line_ns, errors.count == 0 ? "ok" : "FAIL");
	if (errors.count != 0)
		printf("#   %lu bad chunks, first at %08lX\n", errors.count, errors.address);
	return errors.count == 0;
}

int main(void) {
	test_start("NOR flash timing benchmark");
	cgu_pll_enable();
	cgu_ahb_select(CGU_AHB_PLL);
	ebu_clock_select_pll();
	stopwatch_update();
	flash_map_init();
	struct flash_chip chip;
	if (!flash_detect(&chip)) {
		test_skip("flash benchmark", "no known chip with the Intel command set on CS0");
		return test_finish();
	}
	printf("# flash %04lX:%04lX, %lu MB\n", chip.manufacturer, chip.device, (uint32_t) (chip.bytes >> 20));
	printf("# CPU %lu Hz, EBU %lu Hz\n", cpu_get_freq(), cpu_get_ebu_freq());
	if (!test_check("slowest settings read the same data twice", flash_read_reference(&chip)))
		return test_finish();

	const struct profile *profiles = chip.family == FLASH_FAMILY_M18 ? PROFILES_M18 : PROFILES_L18;
	size_t profile_count = chip.family == FLASH_FAMILY_M18 ? ARRAY_SIZE(PROFILES_M18) : ARRAY_SIZE(PROFILES_L18);
	printf("# %-20s | %4s %4s %4s | %4s %4s |\n", "32-byte line, ns", "next", "far", "word", "code", "far");
	const struct profile slowest = { "slowest", FLASH_SLOWEST_SETTINGS };
	profile_run(&chip, &slowest);
	test_check("firmware settings read the same data", profile_run(&chip, &profiles[0]));
	for (size_t i = 1; i < profile_count; i++)
		profile_run(&chip, &profiles[i]);
	return test_finish();
}
