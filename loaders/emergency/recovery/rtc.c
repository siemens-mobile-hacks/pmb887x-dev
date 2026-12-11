#include "rtc.h"

#include <pmb887x.h>

#define RTC_INTERFACE_ENABLE	0xAA
#define RTC_ACCESS_DELAY_US		62
#define RTC_SECONDS_PER_DAY		86400
#define RTC_MIN_VALID_YEAR		2000
#define RTC_EPOCH_YEAR			1970

static uint32_t rtc_read_counter(bool *is_valid) {
	if ((RTC_CLC & MOD_CLC_DISS) != 0)
		RTC_CLC = 1 << MOD_CLC_RMC_SHIFT;
	SCU_RTCIF = RTC_INTERFACE_ENABLE;
	RTC_CTRL |= RTC_CTRL_CLK_SEL;
	RTC_CTRL |= RTC_CTRL_CLK_SEL;
	stopwatch_usleep_wd(RTC_ACCESS_DELAY_US);

	*is_valid = (RTC_CTRL & RTC_CTRL_RTCBAD) == 0;
	uint32_t seconds = RTC_CNT;

	RTC_CTRL &= ~RTC_CTRL_CLK_SEL;
	RTC_CTRL &= ~RTC_CTRL_CLK_SEL;
	SCU_RTCIF = 0;
	return seconds;
}

static bool rtc_is_leap_year(uint32_t year) {
	return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

static void rtc_days_to_date(uint32_t days, rtc_time_t *time) {
	static const uint8_t DAYS_IN_MONTH[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

	uint32_t year = RTC_EPOCH_YEAR;
	while (days >= (rtc_is_leap_year(year) ? 366u : 365u)) {
		days -= rtc_is_leap_year(year) ? 366 : 365;
		year++;
	}

	uint32_t month = 0;
	while (true) {
		uint32_t month_days = DAYS_IN_MONTH[month] + (month == 1 && rtc_is_leap_year(year) ? 1 : 0);
		if (days < month_days)
			break;
		days -= month_days;
		month++;
	}

	time->year = year;
	time->month = month + 1;
	time->day = days + 1;
}

bool rtc_read_time(rtc_time_t *time) {
	bool is_valid;
	uint32_t seconds = rtc_read_counter(&is_valid);
	uint32_t seconds_of_day = seconds % RTC_SECONDS_PER_DAY;

	rtc_days_to_date(seconds / RTC_SECONDS_PER_DAY, time);
	time->hour = seconds_of_day / 3600;
	time->minute = seconds_of_day / 60 % 60;
	time->second = seconds_of_day % 60;
	return is_valid && time->year >= RTC_MIN_VALID_YEAR;
}
