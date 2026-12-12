#include <pmb887x.h>
#include <string.h>

#include "boot.h"
#include "elf.h"
#include "fat.h"
#include "watchdog.h"

#define SERIAL_RECOVERY_BASE	0xB0100000
#define SERIAL_RECOVERY_LIMIT	0xB0800000

/* EL71 v45 cgu_initialize_early leaves CPU_DIV_EN clear and writes CLK48M_CLKSEL code 1. */
#define BOOTCORE_STM_DIVIDER	26
#define BOOTCORE_PLL_NDIV		3
#define BOOTCORE_CPU_DIV		1
#define BOOTCORE_CLK48M_CLKSEL	1

extern const uint8_t serial_recovery_start[];
extern const uint8_t serial_recovery_end[];

bool fat_read(__attribute__((unused)) fat_file_t *_file, uint32_t offset, void *buffer, uint32_t size) {
	if (offset > (uint32_t) (serial_recovery_end - serial_recovery_start) ||
		size > (uint32_t) (serial_recovery_end - serial_recovery_start) - offset)
		return false;
	memcpy(buffer, serial_recovery_start + offset, size);
	return true;
}

static void serial_apply_bootcore_clocks(void) {
	STM_CLC = (BOOTCORE_STM_DIVIDER << MOD_CLC_RMC_SHIFT) | (BOOTCORE_STM_DIVIDER << STM_CLC_RMC2_SHIFT);

	uint32_t osc = CGU_OSC & ~CGU_OSC_PLL_POWER_UP;
	CGU_OSC = osc;
	osc = (osc & ~(CGU_OSC_NDIV | CGU_OSC_MDIV)) | (BOOTCORE_PLL_NDIV << CGU_OSC_NDIV_SHIFT);
	CGU_OSC = osc;
	CGU_OSC = osc | CGU_OSC_PLL_POWER_UP;
	while ((CGU_STAT & CGU_STAT_LOCK) == 0);
	CGU_OSC = osc | CGU_OSC_PLL_POWER_UP | CGU_OSC_PLL_BYPASS_N;

	CGU_CON1 = CGU_CON1_FPI1_CLKSEL_PLL_DIV_2 |
		CGU_CON1_FSYS_CLKSEL_PLL |
		CGU_CON1_AHB_CLKSEL_PLL |
		CGU_CON1_FPI2_CLKSEL_PLL;
	CGU_CON2 = CGU_CON2_DSP_CLKSEL_DISABLE |
		CGU_CON2_EBU_CLKSEL_PLL |
		(BOOTCORE_CPU_DIV << CGU_CON2_CPU_DIV_SHIFT) |
		(BOOTCORE_CLK48M_CLKSEL << CGU_CON2_CLK48M_CLKSEL_SHIFT) |
		CGU_CON2_MS_CLKSEL_DISABLE_01;
	CGU_CON3 = CGU_CON3_AHB_PER_CLKSEL_PLL_DIV_2;
}

int main(void) {
	if ((STM_CLC & MOD_CLC_RMC) == 0)
		STM_CLC = 1 << MOD_CLC_RMC_SHIFT;
	watchdog_start();

	cpu_enable_irq(false);
	serial_apply_bootcore_clocks();
	stopwatch_update();
	cpu_enable_irq(true);

	fat_file_t file = { 0 };
	uint32_t entry;
	if (!elf_load(&file, SERIAL_RECOVERY_BASE, SERIAL_RECOVERY_LIMIT, &entry)) {
		while (true)
			wdt_serve();
	}

	watchdog_stop();
	boot_clean_caches_for_execution();
	((void (*)(void)) entry)();
	while (true)
		wdt_serve();
}
