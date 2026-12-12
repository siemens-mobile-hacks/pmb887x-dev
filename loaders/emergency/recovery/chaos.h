#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "flash-disk.h"

enum chaos_command {
	CHAOS_BSL = 0x30,
	CHAOS_HELLO = 0xA5,
	CHAOS_PING = 'A',
	CHAOS_SET_SPEED = 'H',
	CHAOS_INFO = 'I',
	CHAOS_QUIT = 'Q',
	CHAOS_TEST = 'T',
	CHAOS_READ = 'R',
	CHAOS_FLASH = 'F',
	CHAOS_CRC = 'C',
	CHAOS_KEEPALIVE = '.',
};

struct chaos_status {
	uint32_t command;
	uint32_t address;
	uint32_t length;
	uint32_t transferred;
	uint32_t elapsed_ms;
};

void chaos_start(void (*report)(void), struct flash_writer *writer);
bool chaos_poll(void);
extern struct chaos_status chaos_progress;
