#include <pmb887x.h>

#include "amd.h"
#include "test.h"

#define INLINE static inline __attribute__((always_inline))
#define TRACE_SAMPLES 128
#define PROGRAM_VALUE 0x5A3C
#define PROGRAM_DELAYS 32
#define PROGRAM_DELAY_STEP_US 4
#define COMPLETION_PROGRAMS 128
#define PROGRESS_RUN_US 300000
#define PROGRESS_MAX_CYCLES 40000
#define PROGRAM_MAX_CYCLES 400
#define BUFFER_WORDS 32
#define SUSPEND_MAX_US 20
#define SUSPEND_VISIBLE_NS 2500
#define STALL_TICKS (CPU_OSC_FREQ / 1000 * 100)
#define STATUS_TOGGLES (AMD_STATUS_TOGGLE | AMD_STATUS_ERASE_TOGGLE)

struct suspend_result {
	uint32_t latency;
	uint16_t before[2];
	uint16_t suspended[2];
	uint16_t resumed[2];
	uint32_t resume_time;
};

struct progress_result {
	uint32_t cycles;
	uint32_t run;
	uint32_t suspending;
	uint32_t worst;
	uint32_t resume_time;
	bool is_finished;
};

static const uint32_t ERASE_DELAYS_US[] = { 0, 10, 30, 45, 60, 100, 1000, 20000 };
static const uint32_t PROGRESS_RUNS_US[] = { 2, 5, 10, 20, 50, 200, 2000 };
static const uint32_t PROGRAM_RUNS_US[] = { 2, 5, 10, 20, 30, 40, 60, 100, 200 };

static uint32_t trace_time[TRACE_SAMPLES];
static uint16_t trace[TRACE_SAMPLES];
static uint32_t next_word;

static uint32_t ticks_to_us(uint32_t ticks) {
	return (uint64_t) ticks * 1000000 / CPU_OSC_FREQ;
}

static uint32_t ticks_to_ns(uint32_t ticks) {
	return (uint64_t) ticks * 1000000000 / CPU_OSC_FREQ;
}

static uint32_t us_to_ticks(uint32_t us) {
	return (uint64_t) us * CPU_OSC_FREQ / 1000000;
}

INLINE void wait_until(uint32_t start, uint32_t ticks) {
	while (STM_TIM0 - start < ticks)
		;
}

/* Returns the time from start to the first read of a pair without a DQ6 toggle. */
INLINE uint32_t poll_stable(uint32_t address, uint32_t start) {
	uint16_t previous = MMIO16(address);
	uint32_t elapsed;
	bool toggles;
	do {
		elapsed = STM_TIM0 - start;
		uint16_t status = MMIO16(address);
		toggles = ((status ^ previous) & AMD_STATUS_TOGGLE) != 0;
		previous = status;
	} while (toggles && elapsed < STALL_TICKS);
	return elapsed;
}

static __SRAM uint32_t write_and_capture(uint32_t address, uint16_t value) {
	MMIO16(address) = value;
	uint32_t start = STM_TIM0;
	for (uint32_t i = 0; i < TRACE_SAMPLES; i++) {
		trace[i] = MMIO16(address);
		trace_time[i] = STM_TIM0 - start;
	}
	return start;
}

static __SRAM void write_and_suspend(
	uint32_t address,
	uint16_t value,
	uint32_t bank,
	uint32_t delay,
	struct suspend_result *result
) {
	MMIO16(address) = value;
	uint32_t start = STM_TIM0;
	wait_until(start, delay);
	result->before[0] = MMIO16(address);
	result->before[1] = MMIO16(address);
	MMIO16(bank) = AMD_CMD_ERASE_SUSPEND;
	result->latency = poll_stable(address, STM_TIM0);
	result->suspended[0] = MMIO16(address);
	result->suspended[1] = MMIO16(address);
	MMIO16(bank) = AMD_CMD_ERASE_RESUME;
	result->resume_time = STM_TIM0;
	result->resumed[0] = MMIO16(address);
	result->resumed[1] = MMIO16(address);
}

/* Writes the last command of an operation and suspends it after every run, until it finishes or cycles end. */
static __SRAM struct progress_result run_in_parts(
	uint32_t address,
	uint16_t command,
	uint32_t bank,
	uint32_t run,
	uint32_t cycles
) {
	struct progress_result result = { 0 };
	MMIO16(address) = command;
	result.resume_time = STM_TIM0;
	while (result.cycles < cycles) {
		wait_until(result.resume_time, run);
		MMIO16(bank) = AMD_CMD_ERASE_SUSPEND;
		uint32_t issued = STM_TIM0;
		result.run += issued - result.resume_time;
		uint32_t latency = poll_stable(address, issued);
		result.suspending += latency;
		result.worst = latency > result.worst ? latency : result.worst;
		MMIO16(bank) = AMD_CMD_ERASE_RESUME;
		result.resume_time = STM_TIM0;
		uint16_t first = MMIO16(address);
		if (((first ^ MMIO16(address)) & AMD_STATUS_TOGGLE) == 0) {
			result.is_finished = true;
			break;
		}
		result.cycles++;
	}
	return result;
}

/* Keeps the last statuses before the data appears. */
static __SRAM uint16_t program_and_trace_end(uint32_t address, uint16_t value, uint16_t last[2]) {
	MMIO16(address) = value;
	uint32_t start = STM_TIM0;
	uint16_t status = 0;
	do {
		last[0] = last[1];
		last[1] = status;
		status = MMIO16(address);
	} while (status != value && STM_TIM0 - start < STALL_TICKS);
	return status;
}

static __SRAM uint32_t measure_erase_timer(uint32_t sector) {
	MMIO16(sector) = AMD_CMD_SECTOR_ERASE;
	uint32_t start = STM_TIM0;
	uint32_t elapsed;
	do {
		elapsed = STM_TIM0 - start;
	} while ((MMIO16(sector) & AMD_STATUS_ERASE_STARTED) == 0 && elapsed < STALL_TICKS);
	return elapsed;
}

static uint32_t wait_stable(uint32_t address, uint32_t start, uint32_t timeout_us) {
	uint32_t elapsed;
	uint16_t changed;
	do {
		changed = MMIO16(address);
		changed ^= MMIO16(address);
		elapsed = ticks_to_us(STM_TIM0 - start);
		test_watchdog_serve();
	} while ((changed & AMD_STATUS_TOGGLE) != 0 && elapsed < timeout_us);
	return elapsed;
}

static uint32_t wait_erase(const struct amd_flash *flash, uint32_t sector, uint32_t start) {
	test_watchdog_reset();
	return wait_stable(sector, start, flash->cfi.block_erase_max_ms * 1000);
}

static void prepare_erase(uint32_t bank) {
	amd_command(bank, AMD_CMD_ERASE_SETUP);
	amd_unlock(bank);
}

static uint32_t take_word(uint32_t sector) {
	return sector + 2 * next_word++;
}

static bool has_toggle(const uint16_t status[2], uint16_t bit) {
	return ((status[0] ^ status[1]) & bit) != 0;
}

static void print_trace(const char *name) {
	printf("# %s\n", name);
	for (uint32_t i = 0; i < TRACE_SAMPLES; i++) {
		bool is_repeat = i > 1 && ((trace[i] ^ trace[i - 1]) & ~STATUS_TOGGLES) == 0 &&
			((trace[i] ^ trace[i - 2]) & STATUS_TOGGLES) == 0;
		if (!is_repeat)
			printf("#   %4lu us %04X\n", ticks_to_us(trace_time[i]), trace[i]);
	}
	printf("#   %4lu us %04X, last\n", ticks_to_us(trace_time[TRACE_SAMPLES - 1]), trace[TRACE_SAMPLES - 1]);
}

static bool trace_is_blank(void) {
	for (uint32_t i = 0; i < TRACE_SAMPLES; i++) {
		if (trace[i] != 0xFFFF)
			return false;
	}
	return true;
}

static void test_early_status(const struct amd_flash *flash, uint32_t sector) {
	uint32_t address = take_word(sector);

	test_category("Status right after a command");
	amd_command(amd_bank_of(flash, sector), AMD_CMD_PROGRAM);
	uint32_t start = write_and_capture(address, PROGRAM_VALUE);
	wait_stable(address, start, flash->cfi.word_program_max_us);
	print_trace("word program");
	bool toggles_at_once = true;
	for (uint32_t i = 1; i < 8; i++)
		toggles_at_once &= has_toggle(&trace[i - 1], AMD_STATUS_TOGGLE);
	test_check("DQ6 toggles from the first reads of a program", toggles_at_once);
	test_eq_u32("word is programmed", PROGRAM_VALUE, MMIO16(address));
}

static void test_completion(const struct amd_flash *flash, uint32_t sector) {
	uint32_t bank = amd_bank_of(flash, sector);
	uint32_t unsettled = 0;
	uint32_t failed = 0;

	test_category("Data at the end of a program");
	for (uint32_t i = 0; i < COMPLETION_PROGRAMS; i++) {
		uint32_t address = take_word(sector);
		uint16_t value = i & 1 ? 0xA5C3 : PROGRAM_VALUE;
		uint16_t last[2] = { 0, 0 };
		amd_command(bank, AMD_CMD_PROGRAM);
		failed += program_and_trace_end(address, value, last) != value;
		if (((last[0] ^ last[1]) & ~STATUS_TOGGLES) != 0) {
			unsettled++;
			printf("# program %lu ends with %04X %04X %04X\n", i, last[0], last[1], value);
		}
	}
	printf("# %lu of %u programs show unsettled data\n", unsettled, COMPLETION_PROGRAMS);
	test_eq_u32("every program reaches its data", 0, failed);
}

static void test_program_suspend(const struct amd_flash *flash, uint32_t sector) {
	uint32_t bank = amd_bank_of(flash, sector);
	uint32_t suspended = 0;
	uint32_t finished = 0;
	uint32_t worst = 0;
	bool completed = true;

	test_category("Program suspend at every stage");
	for (uint32_t i = 0; i < PROGRAM_DELAYS; i++) {
		uint32_t address = take_word(sector);
		struct suspend_result result;
		amd_command(bank, AMD_CMD_PROGRAM);
		write_and_suspend(address, PROGRAM_VALUE, bank, us_to_ticks(i * PROGRAM_DELAY_STEP_US), &result);
		uint32_t rest_us = wait_stable(address, result.resume_time, flash->cfi.word_program_max_us);
		bool was_busy = has_toggle(result.before, AMD_STATUS_TOGGLE);
		bool is_resumed = has_toggle(result.resumed, AMD_STATUS_TOGGLE);
		completed &= MMIO16(address) == PROGRAM_VALUE;
		if (!was_busy)
			break;
		printf("# suspend after %3lu us: latency %2lu us, status %04X %04X, resumed %u, rest %lu us\n",
			i * PROGRAM_DELAY_STEP_US, ticks_to_us(result.latency), result.suspended[0], result.suspended[1],
			is_resumed, rest_us);
		if (is_resumed) {
			suspended++;
			worst = result.latency > worst ? result.latency : worst;
		} else {
			finished++;
		}
	}
	printf("# %lu suspended, %lu finished instead\n", suspended, finished);
	test_check("every program completes", completed);
	test_check("program suspends", suspended > 0);
	test_check("program suspends within the documented time", ticks_to_us(worst) <= SUSPEND_MAX_US);
}

static void test_erase_timer(const struct amd_flash *flash, uint32_t sector) {
	test_category("Erase timer");
	prepare_erase(amd_bank_of(flash, sector));
	uint32_t start = write_and_capture(sector, AMD_CMD_SECTOR_ERASE);
	print_trace("sector erase");
	test_eq_u32("DQ3 is clear right after the erase command", 0, trace[0] & AMD_STATUS_ERASE_STARTED);
	test_check("DQ6 toggles during the erase timer", has_toggle(trace, AMD_STATUS_TOGGLE));
	wait_erase(flash, sector, start);
	test_eq_u32("sector is erased", 0xFFFF, MMIO16(sector));

	prepare_erase(amd_bank_of(flash, sector));
	uint32_t timer_us = ticks_to_us(measure_erase_timer(sector));
	wait_erase(flash, sector, STM_TIM0);
	printf("# DQ3 rises after %lu us\n", timer_us);
	test_check("the erase timer lasts at least the documented 50 us", timer_us >= 50);
	test_check("the erase starts within 100 us", timer_us <= 100);
}

static void test_erase_suspend(const struct amd_flash *flash, uint32_t sector) {
	uint32_t bank = amd_bank_of(flash, sector);

	test_category("Erase suspend at every stage");
	for (uint32_t i = 0; i < ARRAY_SIZE(ERASE_DELAYS_US); i++) {
		struct suspend_result result;
		prepare_erase(bank);
		write_and_suspend(sector, AMD_CMD_SECTOR_ERASE, bank, us_to_ticks(ERASE_DELAYS_US[i]), &result);
		uint32_t rest_us = wait_erase(flash, sector, result.resume_time);
		printf("# suspend after %5lu us (%04X): latency %lu us, status %04X %04X, resumed %04X, rest %lu us\n",
			ERASE_DELAYS_US[i], result.before[0], ticks_to_us(result.latency), result.suspended[0],
			result.suspended[1], result.resumed[0], rest_us);
		test_check("DQ2 toggles in the suspended sector", has_toggle(result.suspended, AMD_STATUS_ERASE_TOGGLE));
		test_check("DQ6 does not toggle in the suspended sector", !has_toggle(result.suspended, AMD_STATUS_TOGGLE));
		test_check("erase continues after the resume", has_toggle(result.resumed, AMD_STATUS_TOGGLE));
		test_check("erase suspends within the documented time", ticks_to_us(result.latency) <= SUSPEND_MAX_US);
		test_eq_u32("sector is erased", 0xFFFF, MMIO16(sector));
	}
}

static void print_progress(uint32_t run_us, const struct progress_result *result, uint32_t rest_us) {
	uint32_t suspends = result->cycles + result->is_finished;
	printf("# run %4lu us: %5lu suspends, ran %6lu us, latency %lu/%lu ns (mean/max), finished %u, rest %lu us\n",
		run_us, result->cycles, ticks_to_us(result->run), ticks_to_ns(result->suspending / suspends),
		ticks_to_ns(result->worst), result->is_finished, rest_us);
}

static void test_erase_progress(const struct amd_flash *flash, uint32_t sector) {
	uint32_t bank = amd_bank_of(flash, sector);

	test_category("Progress of an erase with short runs");
	for (uint32_t i = 0; i < 2; i++) {
		amd_start_erase_sector(flash, sector);
		printf("# erase without suspends: %lu us\n", wait_erase(flash, sector, STM_TIM0));
	}
	bool completed = true;
	uint32_t worst = 0;
	for (uint32_t i = 0; i < ARRAY_SIZE(PROGRESS_RUNS_US); i++) {
		uint32_t run_us = PROGRESS_RUNS_US[i];
		uint32_t cycles = PROGRESS_RUN_US / run_us;
		cycles = cycles < PROGRESS_MAX_CYCLES ? cycles : PROGRESS_MAX_CYCLES;
		test_watchdog_reset();
		prepare_erase(bank);
		struct progress_result result = run_in_parts(sector, AMD_CMD_SECTOR_ERASE, bank, us_to_ticks(run_us), cycles);
		uint32_t rest_us = wait_erase(flash, sector, result.resume_time);
		print_progress(run_us, &result, rest_us);
		completed &= !result.is_finished && MMIO16(sector) == 0xFFFF;
		worst = result.worst > worst ? result.worst : worst;
	}
	test_check("a running erase needs time to suspend", ticks_to_ns(worst) >= SUSPEND_VISIBLE_NS);
	test_check("a running erase suspends within the documented time", ticks_to_us(worst) <= SUSPEND_MAX_US);
	test_check("every suspend succeeds and every erase completes", completed);
}

static void test_program_progress(const struct amd_flash *flash, uint32_t sector) {
	uint32_t bank = amd_bank_of(flash, sector);
	uint32_t page = sector + 0x10000;
	bool completed = true;

	test_category("Progress of a buffer program with short runs");
	for (uint32_t i = 0; i < 2 * ARRAY_SIZE(PROGRAM_RUNS_US); i++) {
		uint32_t run_us = PROGRAM_RUNS_US[i / 2];
		uint32_t words = i & 1 ? BUFFER_WORDS : 1;
		uint32_t last = page + (words - 1) * 2;
		amd_unlock(bank);
		MMIO16(page) = AMD_CMD_WRITE_TO_BUFFER;
		MMIO16(page) = words - 1;
		for (uint32_t word = 0; word < words; word++)
			MMIO16(page + word * 2) = PROGRAM_VALUE + word;
		struct progress_result result = run_in_parts(last, AMD_CMD_PROGRAM_BUFFER_TO_FLASH, bank, us_to_ticks(run_us),
			PROGRAM_MAX_CYCLES);
		uint32_t rest_us = wait_stable(last, result.resume_time, flash->cfi.buffer_program_max_us);
		printf("# %lu words\n", words);
		print_progress(run_us, &result, rest_us);
		for (uint32_t word = 0; word < words; word++)
			completed &= MMIO16(page + word * 2) == PROGRAM_VALUE + word;
		page += flash->cfi.write_buffer_size;
	}
	test_check("every program completes", completed);
}

static void test_two_sectors(const struct amd_flash *flash, uint32_t sector, uint32_t size) {
	uint32_t second = sector + size;
	uint32_t bank = amd_bank_of(flash, sector);

	test_category("Two sectors in one erase");
	if (amd_bank_of(flash, second) != bank || !cfi_range_is_blank(second, size)) {
		test_skip("two sectors", "the next sector is not blank");
		return;
	}
	amd_write_dyb(flash, second, AMD_CMD_DYB_CLEAR);
	for (uint32_t i = 0; i < 2; i++) {
		amd_start_program_word(flash, sector + i * size, 0);
		wait_stable(sector + i * size, STM_TIM0, flash->cfi.word_program_max_us);
	}
	prepare_erase(bank);
	MMIO16(sector) = AMD_CMD_SECTOR_ERASE;
	MMIO16(second) = AMD_CMD_SECTOR_ERASE;
	uint32_t elapsed_us = wait_erase(flash, sector, STM_TIM0);
	printf("# both sectors: %lu us\n", elapsed_us);
	test_eq_u32("first sector is erased", 0xFFFF, MMIO16(sector));
	test_eq_u32("second sector is erased", 0xFFFF, MMIO16(second));
	if (!cfi_range_is_blank(second, size)) {
		amd_start_erase_sector(flash, second);
		wait_erase(flash, second, STM_TIM0);
	}
	test_check("second sector is blank again", cfi_range_is_blank(second, size));
	amd_write_dyb(flash, second, AMD_CMD_DYB_SET);
}

static void test_protected(const struct amd_flash *flash, uint32_t sector) {
	uint32_t bank = amd_bank_of(flash, sector);
	uint32_t address = take_word(sector);

	test_category("Protected sector");
	amd_write_dyb(flash, sector, AMD_CMD_DYB_SET);
	prepare_erase(bank);
	uint32_t start = write_and_capture(sector, AMD_CMD_SECTOR_ERASE);
	print_trace("erase");
	wait_erase(flash, sector, start);
	test_check("protected erase keeps returning array data", trace_is_blank());
	amd_command(bank, AMD_CMD_PROGRAM);
	write_and_capture(address, 0);
	print_trace("program");
	test_check("protected program keeps returning array data", trace_is_blank());
	test_eq_u32("protected word is kept", 0xFFFF, MMIO16(address));
	amd_write_dyb(flash, sector, AMD_CMD_DYB_CLEAR);
}

int main(void) {
	test_start("AMD CFI flash suspend test");
	EBU_CLC = 1 << MOD_CLC_RMC_SHIFT;

	struct amd_flash flash;
	uint32_t sector;
	uint32_t size;
	if (!amd_find_flash(&flash) || !amd_find_blank_sector(&flash, flash.base, &sector, &size)) {
		test_skip("AMD flash suspend", "no blank sector outside the first bank");
		return test_finish();
	}
	printf("# test sector %08lX, %lu KiB\n", sector, size >> 10);
	if (!test_check("fast reads return the same data", cfi_enable_fast_access(flash.cs, flash.base)))
		return test_finish();
	amd_write_dyb(&flash, sector, AMD_CMD_DYB_CLEAR);

	test_early_status(&flash, sector);
	test_completion(&flash, sector);
	test_program_suspend(&flash, sector);
	test_erase_timer(&flash, sector);
	test_erase_suspend(&flash, sector);
	test_protected(&flash, sector);
	test_two_sectors(&flash, sector, size);
	test_program_progress(&flash, sector);
	test_erase_progress(&flash, sector);

	test_check("test sector is blank again", cfi_range_is_blank(sector, size));
	amd_write_dyb(&flash, sector, AMD_CMD_DYB_SET);
	return test_finish();
}
