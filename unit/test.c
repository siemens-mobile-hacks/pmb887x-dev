#include "test.h"

#include <pmb887x.h>
#include <sio.h>
#include <stopwatch.h>
#include <string.h>

#define PHONE_INFO_STRING_SIZE 16
#define TEST_TIMEOUT_MS 3000
#define TEST_HEARTBEAT_MS 100
#define SERIAL_UNPLUG_TIMEOUT_MS 120000
#define SERIAL_RECONNECT_TIMEOUT_MS 60000
#define HOST_LINE_SETTLE_MS 300
#define HOST_LINE_TIMEOUT_MS 2500
#define RTC_T14_RELOAD 61440
#define RTC_SECOND_COUNTER 0x3FF
#define CONSOLE_INIT_BAUD_RATE 115200
#define RTC_CLOCK_CONTROL (RTC_CTRL_PU32K | RTC_CTRL_CLK32KEN)
#define RTC_SYNC_CONTROL (RTC_CLOCK_CONTROL | RTC_CTRL_CLK_SEL)
#define TEST_EBUCLC2_EBU_PLL (1 << SCU_EBUCLC2_FLAG1_SHIFT)
#define TEST_EBUCLC2_EBU_PLL_READY (1 << SCU_EBUCLC2_READY_SHIFT)
#define TEST_PLL_NDIV 3
#define TEST_PLL_MDIV 0
#ifdef PMB8876
#define TEST_PHASE4_K1 2
#define TEST_PHASE4_K2 1
#else
#define TEST_PHASE4_K1 4
#define TEST_PHASE4_K2 2
#endif

#if TEST_COLOR
#define COLOR_RESET "\x1B[0m"
#define COLOR_RED "\x1B[31m"
#define COLOR_GREEN "\x1B[32m"
#define COLOR_YELLOW "\x1B[33m"
#define COLOR_CYAN "\x1B[36m"
#else
#define COLOR_RESET ""
#define COLOR_RED ""
#define COLOR_GREEN ""
#define COLOR_YELLOW ""
#define COLOR_CYAN ""
#endif

static struct test_state {
	unsigned int assertions;
	unsigned int failures;
} state;

static test_fault_jmp_t fault_recovery;
static volatile bool fault_recovery_armed;
static volatile uint32_t fault_nesting;

/* r0 = ctx; returns 0 on the direct call, 1 when the fault handler longjmps back here. */
__attribute__((naked)) int test_fault_setjmp(test_fault_jmp_t *) {
	__asm__("stmia r0!, {r4-r11}\n\t"
		"str sp, [r0], #4\n\t"
		"str lr, [r0], #4\n\t"
		"mrs r1, cpsr\n\t"
		"str r1, [r0]\n\t"
		"mov r0, #0\n\t"
		"bx lr");
}

/* r0 = ctx; unwinds the exception stack, switches back to the mode that armed the recovery and returns 1 there. */
__attribute__((naked, noreturn)) void test_fault_longjmp(test_fault_jmp_t *) {
	__asm__("mrs r1, cpsr\n\t"
		"and r1, r1, #0x1F\n\t"
		"cmp r1, #0x17\n\t"
		"ldreq sp, =_stack_abt\n\t"
		"ldrne sp, =_stack_und\n\t"
		"ldr r1, [r0, #40]\n\t"
		"msr cpsr_cxsf, r1\n\t"
		"ldmia r0!, {r4-r11}\n\t"
		"ldr sp, [r0], #4\n\t"
		"ldr lr, [r0], #4\n\t"
		"mov r0, #1\n\t"
		"bx lr\n\t"
		".ltorg");
}

test_fault_jmp_t *test_fault_arm(void) {
	fault_nesting = 0;
	fault_recovery_armed = true;
	return &fault_recovery;
}

void test_fault_guard_end(void) {
	fault_recovery_armed = false;
}

static void fault_putc(char c) {
	USART_TXB(USART0) = c;
	while ((USART_RIS(USART0) & USART_RIS_TX) == 0)
		;
	USART_ICR(USART0) |= USART_ICR_TX;
}

static void fault_put_hex(uint32_t value) {
	fault_putc('0');
	fault_putc('x');
	for (int shift = 28; shift >= 0; shift -= 4) {
		uint32_t nibble = (value >> shift) & 0xF;

		fault_putc(nibble < 10 ? (char) ('0' + nibble) : (char) ('A' + nibble - 10));
	}
}

/* One line: "\n# EXC <type> <label>=<hex>", label up to four immediate characters.  The
   leading newline terminates whatever was on the line before; the caller ends the run of
   fields with one newline. */
static void fault_field(char type, char a, char b, char c, char d, uint32_t value) {
	fault_putc('\n');
	fault_putc('#');
	fault_putc(' ');
	fault_putc('E');
	fault_putc('X');
	fault_putc('C');
	fault_putc(' ');
	fault_putc(type);
	fault_putc(' ');
	fault_putc(a);
	if (b != 0) {
		fault_putc(b);
		if (c != 0) {
			fault_putc(c);
			if (d != 0)
				fault_putc(d);
		}
	}
	fault_putc('=');
	fault_put_hex(value);
}

static void __attribute__((noreturn)) exception_report(char type, uint32_t lr, uint32_t spsr, uint32_t fsr,
	uint32_t far) {
	/* One entry prints the fields; a re-fault while printing sends nothing further and
	   goes straight to the recovery or the spin, so the reporter cannot recurse forever. */
	if (fault_nesting++ == 0) {
		fault_field(type, 'L', 'R', 0, 0, lr);
		fault_field(type, 'S', 'P', 'S', 'R', spsr);
		fault_field(type, 'F', 'S', 'R', 0, fsr);
		fault_field(type, 'F', 'A', 'R', 0, far);
		fault_putc('\n');
	}

	if (fault_recovery_armed)
		test_fault_longjmp(&fault_recovery);

	test_fault_decode(lr, far);
	while (true)
		__asm__ volatile("nop");
}

/* A suite that knows its own register map names the block here (see test.h); the decode runs
   only after the fields have reached the log. */
__attribute__((weak)) void test_fault_decode(
	uint32_t _pc __attribute__((unused)),
	uint32_t _far __attribute__((unused))
) {
}

__IRQ void data_abort_handler(void) {
	uint32_t link;
	uint32_t spsr;
	uint32_t fault_status;
	uint32_t fault_address;
	__asm__ volatile("mov %0, lr" : "=r" (link));
	__asm__ volatile("mrs %0, spsr" : "=r" (spsr));
	__asm__ volatile("mrc p15, 0, %0, c5, c0, 0" : "=r" (fault_status));
	__asm__ volatile("mrc p15, 0, %0, c6, c0, 0" : "=r" (fault_address));
	exception_report('D', link - 8, spsr, fault_status, fault_address);
}

__IRQ void prefetch_abort_handler(void) {
	uint32_t link;
	uint32_t spsr;
	uint32_t fault_status;
	uint32_t fault_address;
	__asm__ volatile("mov %0, lr" : "=r" (link));
	__asm__ volatile("mrs %0, spsr" : "=r" (spsr));
	__asm__ volatile("mrc p15, 0, %0, c5, c0, 1" : "=r" (fault_status));
	__asm__ volatile("mrc p15, 0, %0, c6, c0, 2" : "=r" (fault_address));
	exception_report('P', link - 4, spsr, fault_status, fault_address);
}

__IRQ void undef_handler(void) {
	uint32_t link;
	uint32_t spsr;
	__asm__ volatile("mov %0, lr" : "=r" (link));
	__asm__ volatile("mrs %0, spsr" : "=r" (spsr));
	exception_report('U', link - 4, spsr, 0, 0);
}

static bool read_flash_string(char *destination, size_t size, uint32_t address) {
	const volatile char *source = (const volatile char *) address;

	destination[0] = 0;
	for (size_t i = 0; i < size; i++) {
		char value = source[i];

		if (value == 0) {
			destination[i] = 0;
			return i != 0;
		}
		if (value < 0x20 || value > 0x7E) {
			destination[0] = 0;
			return false;
		}
		destination[i] = value;
	}
	destination[0] = 0;

	return false;
}

static bool read_phone_info(char *vendor, char *model, uint32_t model_address, uint32_t vendor_address) {
	char found_vendor[PHONE_INFO_STRING_SIZE];
	char found_model[PHONE_INFO_STRING_SIZE];

	if (!read_flash_string(found_vendor, sizeof(found_vendor), vendor_address))
		return false;
	if (!read_flash_string(found_model, sizeof(found_model), model_address))
		return false;

	memcpy(vendor, found_vendor, sizeof(found_vendor));
	memcpy(model, found_model, sizeof(found_model));

	return true;
}

static void print_hardware(void) {
	char vendor[PHONE_INFO_STRING_SIZE] = "unknown";
	char model[PHONE_INFO_STRING_SIZE] = "unknown";
	uint32_t chip = (SCU_CHIPID & SCU_CHIPID_CHIPD) >> SCU_CHIPID_CHIPD_SHIFT;
	uint32_t revision = (SCU_CHIPID & SCU_CHIPID_CHREV) >> SCU_CHIPID_CHREV_SHIFT;
	const char *cpu = "unknown";

	if (!read_phone_info(vendor, model, 0xA003E000, 0xA003E010))
		read_phone_info(vendor, model, 0xA0000210, 0xA0000220);
	if (chip == 0x1A) {
		cpu = "PMB8875";
	} else if (chip == 0x1B) {
		cpu = "PMB8876";
	}
	printf("# Hardware: vendor=%s, phone=%s, CPU=%s rev=%02X\n", vendor, model, cpu, (unsigned int) revision);
}

static void reset_timeout(void) {
	stopwatch_update();
	wdt_set_max_execution_time(TEST_TIMEOUT_MS);
	wdt_serve();
}

void test_rtc_init(void) {
	reset_timeout();

	SCU_RTCIF = 0xAA;
	RTC_CLC = (1 << MOD_CLC_RMC_SHIFT);
	RTC_CTRL = RTC_SYNC_CONTROL | RTC_CTRL_CLR_RTCBAD | RTC_CTRL_CLR_RTCINT;
	while ((RTC_CON & RTC_CON_ACCPOS) == 0)
		;
	RTC_CON = RTC_CON_PRE;
	RTC_T14 = (RTC_T14_RELOAD << RTC_T14_CNT_SHIFT) | (RTC_T14_RELOAD << RTC_T14_REL_SHIFT);
	RTC_CNT = RTC_SECOND_COUNTER;
	RTC_REL = 0;
	RTC_ALARM = 0;
	RTC_SRC = 0;
	RTC_ISNC = RTC_ISNC_RTC0IE;
	RTC_ISNRC = RTC_ISNRC_RTC0;
	RTC_CON |= RTC_CON_RUN;
	RTC_CTRL = RTC_CLOCK_CONTROL | RTC_CTRL_CLR_RTCINT;
}

bool test_rtc_second_elapsed(void) {
	return (RTC_CTRL & RTC_CTRL_RTCINT) != 0;
}

void test_rtc_wait_second(void) {
	while (!test_rtc_second_elapsed())
		test_spin(1000);

	test_watchdog_serve();
}

static bool report(const char *name, bool passed) {
	state.assertions++;
	printf(
		"%s %u - %s%s%s\n",
		passed ? "ok" : "not ok",
		state.assertions,
		passed ? COLOR_GREEN : COLOR_RED,
		name,
		COLOR_RESET
	);

	if (!passed)
		state.failures++;

	return passed;
}

/* The EBU clock switch puts the SDRAM into self-refresh. */
static __SRAM void test_clocks_select_osc(void) {
	bool is_ebu_on_pll = (CGU_CON2 & CGU_CON2_EBU_CLKSEL) == CGU_CON2_EBU_CLKSEL_PLL;
	uint32_t con1_mask = (
		CGU_CON1_AHB_CLKSEL |
		CGU_CON1_FSYS_CLKSEL |
		CGU_CON1_FPI1_CLKSEL |
		CGU_CON1_FPI1_CLKDIV |
		CGU_CON1_FPI2_OSC_DISABLE |
		CGU_CON1_FPI2_CLKSEL |
		CGU_CON1_FPI2_CLKDIV
	);
	uint32_t con1 = (
		CGU_CON1_AHB_CLKSEL_BYPASS |
		CGU_CON1_FSYS_CLKSEL_BYPASS |
		CGU_CON1_FPI1_CLKSEL_OSC |
		CGU_CON1_FPI1_CLKDIV_DIV1 |
		CGU_CON1_FPI2_CLKSEL_OSC |
		CGU_CON1_FPI2_CLKDIV_DIV1
	);
	uint32_t con2_mask = (
		CGU_CON2_DSP_CLKSEL |
		CGU_CON2_EBU_CLKSEL |
		CGU_CON2_CPU_DIV_EN |
		CGU_CON2_CPU_DIV |
		CGU_CON2_MS_CLKSEL
	);
	uint32_t con2 = CGU_CON2_DSP_CLKSEL_OSC | CGU_CON2_EBU_CLKSEL_OSC | CGU_CON2_MS_CLKSEL_CLK_IN;

	EBU_SDRMREF(0) |= EBU_SDRMREF_SELFREN;
	EBU_SDRMREF(0) &= ~EBU_SDRMREF_SELFREN;
	CGU_CON1 = (CGU_CON1 & ~con1_mask) | con1;
	if (is_ebu_on_pll) {
		SCU_EBUCLC2 &= ~TEST_EBUCLC2_EBU_PLL;
		while ((SCU_EBUCLC2 & TEST_EBUCLC2_EBU_PLL_READY) == 0);
	}
	CGU_CON2 = (CGU_CON2 & ~con2_mask) | con2;
	EBU_SDRMREF(0) |= EBU_SDRMREF_SELFREX;
	EBU_SDRMREF(0) &= ~EBU_SDRMREF_SELFREX;

#ifdef PMB8876
	uint32_t con3_mask = (
		CGU_CON3_AHB_PER_CLKSEL |
		CGU_CON3_AHB_PER_CLKDIV |
		CGU_CON3_MMCI_CLKSEL |
		CGU_CON3_MMCI_CLKDIV
	);
	uint32_t con3 = (
		CGU_CON3_AHB_PER_CLKSEL_OSC |
		CGU_CON3_AHB_PER_CLKDIV_DIV1 |
		CGU_CON3_MMCI_CLKSEL_OSC |
		CGU_CON3_MMCI_CLKDIV_DIV1
	);
	CGU_CON3 = (CGU_CON3 & ~con3_mask) | con3;
#endif

	uint32_t phases_1_3 = (
		CGU_OSC_PHASE1_POWER_UP |
		CGU_OSC_PHASE2_POWER_UP |
		CGU_OSC_PHASE3_POWER_UP |
		CGU_OSC_PHASE1_BYPASS_N |
		CGU_OSC_PHASE2_BYPASS_N |
		CGU_OSC_PHASE3_BYPASS_N
	);
	CGU_OSC &= ~(CGU_OSC_PLL_BYPASS_N | phases_1_3);
}

/*
 * The DWD USB boot loader leaves the same PLL core and PHASE4 divider, so on a USB console these
 * writes change nothing and CLK48M never stops.
 */
static __SRAM void test_clocks_configure_pll_clk48m(void) {
	uint32_t pll_core_mask = CGU_OSC_NDIV | CGU_OSC_MDIV | CGU_OSC_PLL_POWER_UP;
	uint32_t pll_core = (
		(TEST_PLL_NDIV << CGU_OSC_NDIV_SHIFT) |
		(TEST_PLL_MDIV << CGU_OSC_MDIV_SHIFT) |
		CGU_OSC_PLL_POWER_UP
	);
	bool is_pll_core_ready = (CGU_OSC & pll_core_mask) == pll_core && (CGU_STAT & CGU_STAT_LOCK) != 0;
	if (!is_pll_core_ready) {
		uint32_t osc = (CGU_OSC & ~pll_core_mask) | pll_core;
		CGU_OSC = osc & ~CGU_OSC_PLL_POWER_UP;
		CGU_OSC = osc;
		while ((CGU_STAT & CGU_STAT_LOCK) == 0);
	}

	uint32_t phase4 = (TEST_PHASE4_K1 << CGU_CON0_PHASE4_K1_SHIFT) | (TEST_PHASE4_K2 << CGU_CON0_PHASE4_K2_SHIFT);
	CGU_CON0 = (CGU_CON0 & ~CGU_CON0_PHASE4_CONFIG) | phase4;
	CGU_OSC |= CGU_OSC_PHASE4_POWER_UP | CGU_OSC_PHASE4_BYPASS_N;
	CGU_CON2 = (CGU_CON2 & ~CGU_CON2_CLK48M_CLKSEL) | CGU_CON2_CLK48M_CLKSEL_PHASE4;
#ifdef PMB8876
	CGU_CON3 = (CGU_CON3 & ~CGU_CON3_CLK48M_CLKDIV) | CGU_CON3_CLK48M_CLKDIV_DIV2;
#endif
}

void test_prepare(void) {
	static bool prepared;
	if (prepared)
		return;

	test_clocks_select_osc();
	test_clocks_configure_pll_clk48m();
	wdt_init();
	printf("TAP version 13\n");
	prepared = true;
}

void test_start(const char *name) {
	test_prepare();
	state = (struct test_state) { 0 };
	reset_timeout();
	printf("# %s%s%s\n", COLOR_CYAN, name, COLOR_RESET);
	print_hardware();
}

void test_category(const char *name) {
	printf("# %s--- %s ---%s\n", COLOR_CYAN, name, COLOR_RESET);
	reset_timeout();
}

int test_finish(void) {
	printf("1..%u\n", state.assertions);
	printf(
		"# result: %s%s%s (%u failed)\n",
		state.failures ? COLOR_RED : COLOR_GREEN,
		state.failures ? "FAIL" : "PASS",
		COLOR_RESET,
		state.failures
	);

	sio_putc(0);

	return state.failures ? 1 : 0;
}

void test_console_restore(uint32_t divider, uint32_t fractional_divider) {
	usart_init(USART0, CONSOLE_INIT_BAUD_RATE);
	USART_BG(USART0) = divider;
	USART_FDV(USART0) = fractional_divider;
}

static bool serial_probe(void) {
	USART_WHBCON(USART0) = USART_WHBCON_CLRFE | USART_WHBCON_CLROE | USART_WHBCON_SETREN;
	USART_RXFCON(USART0) |= USART_RXFCON_RXFFLU;
	sio_putc('?');
	stopwatch_msleep_wd(200);
	uint32_t count = usart_get_rx_fifo_level(USART0);
	for (uint32_t i = 0; i < count; i++) {
		if (USART_RXB(USART0) == '!')
			return true;
	}
	return false;
}

static bool wait_serial_connection(bool connected, uint32_t timeout_ms) {
	stopwatch_t start = stopwatch_get();
	uint32_t matches = 0;
	while (stopwatch_elapsed_ms(start) < timeout_ms) {
		matches = serial_probe() == connected ? matches + 1 : 0;
		if (matches == 2)
			return true;
	}
	return false;
}

bool test_wait_serial_disconnect(void) {
	printf("# Unplug the serial cable from the phone for 5 seconds, then reconnect it\n");
	printf("# HOST-CMD: BEGIN\n# HOST-CMD: WAIT_SERIAL %u\n# HOST-CMD: END\n",
		SERIAL_UNPLUG_TIMEOUT_MS + SERIAL_RECONNECT_TIMEOUT_MS + 5000);
	sio_flush();
	stopwatch_msleep_wd(100);
	if (wait_serial_connection(false, SERIAL_UNPLUG_TIMEOUT_MS))
		return true;
	printf("READY\n");
	return false;
}

bool test_wait_serial_reconnect(void) {
	if (!wait_serial_connection(true, SERIAL_RECONNECT_TIMEOUT_MS))
		return false;
	printf("READY\n");
	return true;
}

bool test_set_host_line(const char *line, bool active) {
	USART_RXFCON(USART0) |= USART_RXFCON_RXFFLU;
	printf("# HOST-CMD: BEGIN\n# HOST-CMD: %s %u\n# HOST-CMD: WAIT %u\n# HOST-CMD: SEND \"!\"\n# HOST-CMD: END\n",
		line, active, HOST_LINE_SETTLE_MS);
	sio_flush();

	stopwatch_t start = stopwatch_get();
	while (usart_get_rx_fifo_level(USART0) == 0 && stopwatch_elapsed_ms(start) < HOST_LINE_TIMEOUT_MS)
		test_watchdog_serve();
	return usart_get_rx_fifo_level(USART0) != 0 && USART_RXB(USART0) == '!';
}

void test_expect_reset(const char *name) {
	USART_RXFCON(USART0) |= USART_RXFCON_RXFFLU;
	printf("# HOST-CMD: EXPECT_RESET %u %u %s\n", state.assertions + 1, state.failures, name);
	while (true) {
		while (usart_get_rx_fifo_level(USART0) == 0)
			test_watchdog_serve();
		if (USART_RXB(USART0) == 'R')
			return;
	}
}

void test_audio_expect_tone(uint32_t frequency_hz, uint32_t sample_rate_hz, uint32_t duration_ms) {
	printf("# HOST-CMD: AUDIO_TONE hz=%lu rate=%lu ms=%lu\n", frequency_hz, sample_rate_hz, duration_ms);
}

void test_audio_play_tone(uint32_t frequency_hz, uint32_t duration_ms, int level_db) {
	printf("# HOST-CMD: AUDIO_PLAY hz=%lu ms=%lu db=%d\n", frequency_hz, duration_ms, level_db);
}

void test_skip(const char *name, const char *reason) {
	state.assertions++;
	printf("ok %u - %s%s # SKIP %s%s\n", state.assertions, COLOR_YELLOW, name, reason, COLOR_RESET);
	reset_timeout();
}

bool test_check_invariant(const char *name, bool condition) {
	if (!condition) {
		test_heartbeat_end();
		return test_check(name, false);
	}
	reset_timeout();
	return true;
}

bool test_check(const char *name, bool condition) {
	bool passed = report(name, condition);
	reset_timeout();

	return passed;
}

bool test_eq_u32(const char *name, uint32_t expected, uint32_t actual) {
	bool passed = report(name, actual == expected);

	if (!passed) {
		printf("# %sexpected: %08lX%s\n", COLOR_YELLOW, expected, COLOR_RESET);
		printf("# %sactual:   %08lX%s\n", COLOR_RED, actual, COLOR_RESET);
	}

	reset_timeout();

	return passed;
}

bool test_id_u32(const char *name, uint32_t expected, uint32_t actual) {
	printf("# %s: %08lX\n", name, actual);
	return test_eq_u32(name, expected, actual);
}

bool test_module_id(const char *name, uint32_t expected, uint32_t actual) {
	printf("# %s: %08lX\n", name, actual);
	return test_eq_u32(name, expected & ~MOD_ID_REV, actual & ~MOD_ID_REV);
}

bool test_module_clock(const char *name, uint32_t clc) {
	bool enabled = (clc & (MOD_CLC_DISR | MOD_CLC_DISS)) == 0 && (clc & MOD_CLC_RMC) != 0;

	report(name, enabled);
	if (!enabled)
		printf("# %sCLC=%08lX%s\n", COLOR_RED, clc, COLOR_RESET);

	reset_timeout();

	return enabled;
}

bool test_amba_part_id(const char *name, uint16_t expected, uint32_t id0, uint32_t id1) {
	uint16_t actual = (id0 & 0xFF) | ((id1 & 0x0F) << 8);

	return test_id_u32(name, expected, actual);
}

bool test_eq_memory(const char *name, const void *expected, const volatile void *actual, size_t size) {
	const uint8_t *expected_bytes = expected;
	const volatile uint8_t *actual_bytes = actual;
	size_t offset = 0;

	while (offset < size && expected_bytes[offset] == actual_bytes[offset])
		offset++;

	bool passed = report(name, offset == size);
	if (!passed) {
		printf("# %soffset:   %u%s\n", COLOR_YELLOW, (unsigned int) offset, COLOR_RESET);
		printf("# %sexpected: %02X%s\n", COLOR_YELLOW, expected_bytes[offset], COLOR_RESET);
		printf("# %sactual:   %02X%s\n", COLOR_RED, actual_bytes[offset], COLOR_RESET);
	}

	reset_timeout();

	return passed;
}

bool test_wait_for_flag(const volatile uint32_t *reg, uint32_t flag, uint32_t timeout_ms) {
	stopwatch_t start = stopwatch_get();

	while ((*reg & flag) == 0 && stopwatch_elapsed_ms(start) < timeout_ms)
		test_watchdog_serve();
	return (*reg & flag) != 0;
}

bool test_u32_in_interval(uint32_t value, uint32_t first, uint32_t last) {
	return (uint32_t) (value - first) <= (uint32_t) (last - first);
}

bool test_is_qemu(void) {
	return SCU_EMU_ID == SCU_EMU_ID_VALUE_QEMU;
}

uint32_t test_stm_ticks_per_ms(void) {
	uint32_t hz = cpu_get_stm_freq();

	if (hz == 0)
		hz = 26000000;

	return hz / 1000;
}

bool test_elapsed_bound_ms(uint64_t start, uint32_t ms) {
	return stopwatch_elapsed_ns(start) >= (uint64_t) ms * NS_PER_MS;
}

void test_heartbeat(void) {
	static uint64_t last;
	uint64_t now = stopwatch_get();

	if (now - last < TEST_HEARTBEAT_MS * NS_PER_MS)
		return;
	last = now;
	sio_putc('.');
}

/* Ends a heartbeat line a caller started with "# ". */
void test_heartbeat_end(void) {
	sio_putc('\n');
}

void test_watchdog_serve(void) {
	wdt_serve();
}

void test_watchdog_reset(void) {
	reset_timeout();
}

void test_spin(unsigned int iterations) {
	for (volatile unsigned int i = 0; i < iterations; i++) {
	}
}
