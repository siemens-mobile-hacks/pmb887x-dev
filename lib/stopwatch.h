#pragma once

#include <pmb887x.h>

#define NS_PER_US 1000ULL
#define NS_PER_MS 1000000ULL
#define NS_PER_S 1000000000ULL

typedef uint64_t stopwatch_t;

void stopwatch_init(void);
void stopwatch_update(void);

void stopwatch_usleep(uint32_t us);
void stopwatch_usleep_wd(uint32_t us);

stopwatch_t stopwatch_get(void);
stopwatch_t stopwatch_elapsed_ns(stopwatch_t start);

uint32_t stopwatch_elapsed_us(stopwatch_t start);
uint32_t stopwatch_elapsed_ms(stopwatch_t start);
uint32_t stopwatch_elapsed_s(stopwatch_t start);

inline void stopwatch_msleep(uint32_t ms) {
	stopwatch_usleep(ms * 1000);
}

inline void stopwatch_msleep_wd(uint32_t ms) {
	stopwatch_usleep_wd(ms * 1000);
}

inline void stopwatch_sleep(uint32_t s) {
	stopwatch_usleep(s * 1000000);
}

inline void stopwatch_sleep_wd(uint32_t s) {
	stopwatch_usleep_wd(s * 1000000);
}
