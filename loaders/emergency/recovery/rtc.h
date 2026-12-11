#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef struct rtc_time_t rtc_time_t;

struct rtc_time_t {
	uint16_t year;
	uint8_t month;
	uint8_t day;
	uint8_t hour;
	uint8_t minute;
	uint8_t second;
};

bool rtc_read_time(rtc_time_t *time);
