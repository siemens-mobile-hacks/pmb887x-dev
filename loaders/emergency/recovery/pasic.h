#pragma once

#include <stdbool.h>
#include <stdint.h>

enum pasic_family {
	PASIC_FAMILY_DIALOG_4,
	PASIC_FAMILY_ST_4,
	PASIC_FAMILY_DIALOG_5,
	PASIC_FAMILY_ST_5,
	PASIC_FAMILY_DIALOG_6,
	PASIC_FAMILY_ST_6,
	PASIC_FAMILY_UNKNOWN = 15,
};

typedef struct pasic_t pasic_t;

struct pasic_t {
	uint8_t hwid;
	enum pasic_family family;
	uint8_t revision;
};

bool pasic_init(pasic_t *pasic, uint8_t hwid);
void pasic_set_backlight(const pasic_t *pasic, uint8_t percent);
void pasic_restore_registers(void);
void pasic_extend_watchdog_timeout(void);
void pasic_power_off(void);
