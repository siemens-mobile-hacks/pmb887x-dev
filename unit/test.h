#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct test_fault_jmp_t {
	uint32_t r4, r5, r6, r7, r8, r9, r10, r11;
	uint32_t sp, lr, cpsr;
} test_fault_jmp_t;

void test_prepare(void);
void test_start(const char *name);
void test_category(const char *name);
int test_finish(void);
bool test_wait_serial_disconnect(void);
bool test_wait_serial_reconnect(void);
bool test_set_host_line(const char *line, bool active);
void test_expect_reset(const char *name);
void test_audio_expect_tone(uint32_t frequency_hz, uint32_t sample_rate_hz, uint32_t duration_ms);
void test_audio_play_tone(uint32_t frequency_hz, uint32_t duration_ms, int level_db);
void test_skip(const char *name, const char *reason);
bool test_check_invariant(const char *name, bool condition);
bool test_check(const char *name, bool condition);
bool test_eq_u32(const char *name, uint32_t expected, uint32_t actual);
bool test_id_u32(const char *name, uint32_t expected, uint32_t actual);
bool test_module_id(const char *name, uint32_t expected, uint32_t actual);
bool test_module_clock(const char *name, uint32_t clc);
bool test_amba_part_id(const char *name, uint16_t expected, uint32_t id0, uint32_t id1);
bool test_eq_memory(const char *name, const void *expected, const volatile void *actual, size_t size);
bool test_wait_for_flag(const volatile uint32_t *reg, uint32_t flag, uint32_t timeout_ms);

bool test_u32_in_interval(uint32_t value, uint32_t first, uint32_t last);
bool test_is_qemu(void);
uint32_t test_stm_ticks_per_ms(void);
bool test_elapsed_bound_ms(uint64_t start, uint32_t ms);
void test_rtc_init(void);
bool test_rtc_second_elapsed(void);
void test_rtc_wait_second(void);
void test_heartbeat(void);
void test_heartbeat_end(void);
void test_watchdog_serve(void);
void test_watchdog_reset(void);
void test_console_restore(uint32_t divider, uint32_t fractional_divider);
void test_fault_decode(uint32_t pc, uint32_t far);
/*
 * Arm recovery around a guarded body.  Returns 0 when the arm itself completed; if a fault is
 * taken before test_fault_guard_end(), the handler prints the fields and longjmps back, so
 * this call returns 1 at the same point and the body's writes must not be trusted.  Both
 * paths must call test_fault_guard_end() from the function that armed the recovery.
 */
#define test_fault_guard() test_fault_setjmp(test_fault_arm())
test_fault_jmp_t *test_fault_arm(void);
__attribute__((returns_twice)) int test_fault_setjmp(test_fault_jmp_t *context);
void test_fault_guard_end(void);
void test_spin(unsigned int iterations);
