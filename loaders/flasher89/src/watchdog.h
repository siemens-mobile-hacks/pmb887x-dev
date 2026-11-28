#pragma once

void watchdog_start(void);
void watchdog_halt(void) __attribute__((noreturn));
void watchdog_report_progress(void);
