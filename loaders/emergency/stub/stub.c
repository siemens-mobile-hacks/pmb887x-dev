#include <pmb887x.h>
#include <string.h>

#include "boot.h"
#include "loader.h"
#include "sd.h"

#define STUB_RECOVERY_BASE		0xA8100000
#define STUB_RECOVERY_LIMIT		0xA8800000

extern uint8_t _stub_data_load[];
extern uint8_t _stub_data_start[];
extern uint8_t _stub_data_end[];
extern uint8_t _stub_bss_start[];
extern uint8_t _stub_bss_end[];

void __attribute__((noreturn)) stub_enter_sdram(uint32_t bootcore_sp);
void __attribute__((noreturn)) stub_return_to_bootcore(uint32_t bootcore_sp);

static bool stub_is_column_pressed(uint32_t column) {
	GPIO_PIN(column) = GPIO_PS_MANUAL | GPIO_DIR_OUT | GPIO_PPEN_OPENDRAIN | GPIO_DATA_LOW;
	bool is_pressed = !gpio_get(GPIO_KP_IN4);
	GPIO_PIN(column) = GPIO_PS_MANUAL | GPIO_DIR_OUT | GPIO_PPEN_OPENDRAIN | GPIO_DATA_HIGH;
	return is_pressed;
}

static bool stub_read_combo(void) {
	GPIO_PIN(GPIO_KP_IN0) = GPIO_PS_MANUAL | GPIO_DIR_IN | GPIO_PDPU_PULLUP;
	GPIO_PIN(GPIO_KP_IN4) = GPIO_PS_MANUAL | GPIO_DIR_IN | GPIO_PDPU_PULLUP;
	GPIO_PIN(GPIO_KP_OUT0) = GPIO_PS_MANUAL | GPIO_DIR_OUT | GPIO_PPEN_OPENDRAIN | GPIO_DATA_HIGH;
	GPIO_PIN(GPIO_KP_OUT2) = GPIO_PS_MANUAL | GPIO_DIR_OUT | GPIO_PPEN_OPENDRAIN | GPIO_DATA_HIGH;
	return !gpio_get(GPIO_KP_IN0) && gpio_get(GPIO_KP_IN4) && stub_is_column_pressed(GPIO_KP_OUT0) &&
		stub_is_column_pressed(GPIO_KP_OUT2);
}

bool stub_is_menu_requested(void) {
	uint32_t end = GPIO_PIN(GPIO_KP_IN0);
	uint32_t row = GPIO_PIN(GPIO_KP_IN4);
	uint32_t star = GPIO_PIN(GPIO_KP_OUT0);
	uint32_t hash = GPIO_PIN(GPIO_KP_OUT2);
	bool is_requested = stub_read_combo();
	GPIO_PIN(GPIO_KP_IN0) = end;
	GPIO_PIN(GPIO_KP_IN4) = row;
	GPIO_PIN(GPIO_KP_OUT0) = star;
	GPIO_PIN(GPIO_KP_OUT2) = hash;
	return is_requested;
}

void __attribute__((noreturn)) stub_start_menu(uint32_t bootcore_sp) {
	((void (*)(void)) boot_get_early_init())();
	stub_enter_sdram(bootcore_sp);
}

void __attribute__((noreturn)) stub_run_loader(uint32_t bootcore_sp) {
	memcpy(_stub_data_start, _stub_data_load, _stub_data_end - _stub_data_start);
	memset(_stub_bss_start, 0, _stub_bss_end - _stub_bss_start);
	wdt_init();

	uint32_t entry;
	bool is_loaded = loader_load_recovery(STUB_RECOVERY_BASE, STUB_RECOVERY_LIMIT, &entry);
	sd_power_off();
	if (!is_loaded)
		stub_return_to_bootcore(bootcore_sp);

	boot_clean_caches_for_execution();
	((void (*)(void)) entry)();
	stub_return_to_bootcore(bootcore_sp);
}
