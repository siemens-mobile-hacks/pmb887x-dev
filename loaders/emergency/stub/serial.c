#include <pmb887x.h>
#include <string.h>

#include "boot.h"
#include "elf.h"
#include "fat.h"
#include "watchdog.h"

#define SERIAL_RECOVERY_BASE	0xB0100000
#define SERIAL_RECOVERY_LIMIT	0xB0800000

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
	STM_CLC = 0x1A1A00;
	uint32_t osc = CGU_OSC;
	CGU_OSC = osc & ~1U;
	osc &= 0xF0C0FFFE;
	CGU_OSC = osc | 0x30000;
	CGU_OSC = osc | 0x30001;
	while ((CGU_STAT & 0x2000) == 0);
	CGU_OSC = osc | 0x30101;
	CGU_CON1 = 0x2220002;
	CGU_CON2 = 0x10004127;
	CGU_CON3 = 2;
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
