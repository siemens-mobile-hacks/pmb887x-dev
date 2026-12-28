#include <pmb887x.h>

#include "intel.h"
#include "test.h"

#define SEARCH_ALIGNMENT (1u << 18)
#define INLINE static inline __attribute__((always_inline))
#define PROGRAM_VALUE 0x5A3C
#define PROGRAM_DELAYS 32
#define PROGRAM_DELAY_STEP_US 5
#define PROGRAM_MAX_CYCLES 400
#define PROGRESS_TIME_US 300000
#define SUSPEND_MAX_US 30
#define SUSPEND_VISIBLE_US 5
#define STALL_TICKS (CPU_OSC_FREQ / 1000 * 100)
#define WORD_COUNT_SAMPLES 8
#define WORD_PROGRAMS 8
#define STATUS_SUSPENDED (STATUS_ERASE_SUSPEND | STATUS_PROGRAM_SUSPEND)

struct suspend_result {
	uint32_t latency;
	uint32_t resume_time;
	uint16_t first;
	uint16_t before;
	uint16_t suspended;
	uint16_t resumed;
};

struct progress_result {
	uint32_t cycles;
	uint32_t run;
	uint32_t suspending;
	uint32_t worst;
	uint32_t resume_time;
	bool is_finished;
};

static const uint32_t ERASE_DELAYS_US[] = { 0, 2, 5, 10, 30, 60, 100, 1000, 20000, 300000 };
static const uint32_t PROGRESS_RUNS_US[] = { 2, 5, 10, 20, 50, 100, 200, 500, 2000, 10000 };
static const uint32_t PROGRAM_RUNS_US[] = { 2, 5, 10, 20, 50, 100 };
static const uint32_t WORD_COUNTS[] = { 1, 2, 4, 8, 9, 16, 32, 64, 128, 256, 512 };

static uint32_t next_buffer;

static uint32_t ticks_to_us(uint32_t ticks) {
	return (uint64_t) ticks * 1000000 / CPU_OSC_FREQ;
}

static uint32_t us_to_ticks(uint32_t us) {
	return (uint64_t) us * CPU_OSC_FREQ / 1000000;
}

INLINE void wait_until(uint32_t start, uint32_t ticks) {
	while (STM_TIM0 - start < ticks)
		;
}

INLINE uint32_t poll_ready(uint32_t address, uint32_t start, uint16_t *status) {
	uint32_t elapsed;
	do {
		elapsed = STM_TIM0 - start;
		*status = MMIO16(address);
	} while ((*status & STATUS_READY) == 0 && elapsed < STALL_TICKS);
	return elapsed;
}

static __SRAM void write_and_suspend(uint32_t address, uint16_t value, uint32_t delay, struct suspend_result *result) {
	MMIO16(address) = value;
	uint32_t start = STM_TIM0;
	result->first = MMIO16(address);
	wait_until(start, delay);
	result->before = MMIO16(address);
	MMIO16(address) = CFI_CMD_PROGRAM_ERASE_SUSPEND;
	result->latency = poll_ready(address, STM_TIM0, &result->suspended);
	result->resume_time = STM_TIM0;
	result->resumed = result->suspended;
	if ((result->suspended & STATUS_SUSPENDED) == 0)
		return;
	MMIO16(address) = CFI_CMD_CONFIRM;
	result->resume_time = STM_TIM0;
	result->resumed = MMIO16(address);
}

/* Confirms an operation and suspends it after every run, until it finishes or cycles end. */
static __SRAM struct progress_result run_in_parts(uint32_t address, uint32_t run, uint32_t cycles) {
	struct progress_result result = { 0 };
	MMIO16(address) = CFI_CMD_CONFIRM;
	result.resume_time = STM_TIM0;
	while (result.cycles < cycles) {
		wait_until(result.resume_time, run);
		MMIO16(address) = CFI_CMD_PROGRAM_ERASE_SUSPEND;
		uint32_t issued = STM_TIM0;
		result.run += issued - result.resume_time;
		uint16_t status;
		uint32_t latency = poll_ready(address, issued, &status);
		result.suspending += latency;
		result.worst = latency > result.worst ? latency : result.worst;
		if ((status & STATUS_SUSPENDED) == 0) {
			result.is_finished = true;
			break;
		}
		MMIO16(address) = CFI_CMD_CONFIRM;
		result.resume_time = STM_TIM0;
		result.cycles++;
	}
	return result;
}

static uint32_t wait_ready(uint32_t address, uint32_t start, uint32_t timeout_us, uint16_t *status) {
	uint32_t elapsed;
	do {
		*status = MMIO16(address);
		elapsed = ticks_to_us(STM_TIM0 - start);
		test_watchdog_serve();
	} while ((*status & STATUS_READY) == 0 && elapsed < timeout_us);
	return elapsed;
}

static bool is_success(uint16_t status) {
	return (status & (STATUS_READY | STATUS_SUSPENDED | STATUS_ERRORS)) == STATUS_READY;
}

static uint32_t take_buffer(const struct flash_device *flash) {
	return flash->test_block + flash->cfi.write_buffer_size * next_buffer++;
}

static void prepare_word_program(const struct flash_device *flash, uint32_t address) {
	MMIO16(address) = CFI_CMD_CLEAR_STATUS_REGISTER;
	MMIO16(address) = flash->cfi.command_set == P_ID_INTEL_PERFORMANCE ? CFI_CMD_PROGRAM_SETUP :
		CFI_CMD_WORD_PROGRAM_SETUP;
}

static void prepare_buffer_program(const struct flash_device *flash, uint32_t address, uint32_t words) {
	MMIO16(address) = CFI_CMD_CLEAR_STATUS_REGISTER;
	cfi_enter_status(address);
	MMIO16(address) = flash->cfi.command_set == P_ID_INTEL_PERFORMANCE ? CFI_CMD_BUFFER_PROGRAM :
		CFI_CMD_BUFFERED_PROGRAM;
	cfi_wait_ready(address);
	MMIO16(address) = words - 1;
	for (uint32_t word = 0; word < words; word++)
		MMIO16(address + word * 2) = PROGRAM_VALUE + word;
}

static bool is_buffer_programmed(uint32_t address, uint32_t words) {
	cfi_enter_read_array(address);
	for (uint32_t word = 0; word < words; word++) {
		if (MMIO16(address + word * 2) != PROGRAM_VALUE + word)
			return false;
	}
	return true;
}

static void prepare_erase(const struct flash_device *flash) {
	test_watchdog_reset();
	MMIO16(flash->test_block) = CFI_CMD_CLEAR_STATUS_REGISTER;
	MMIO16(flash->test_block) = CFI_CMD_BLOCK_ERASE_SETUP;
}

static void test_word_program(const struct flash_device *flash) {
	uint32_t address = take_buffer(flash);

	test_category("Word program time");
	for (uint32_t word = 0; word < WORD_PROGRAMS; word++) {
		uint16_t status;
		prepare_word_program(flash, address + word * 2);
		uint32_t elapsed = cfi_write_timed(address + word * 2, PROGRAM_VALUE + word, &status);
		printf("# word %lu: %lu us\n", word, ticks_to_us(elapsed));
	}
	test_check("every word is programmed", is_buffer_programmed(address, WORD_PROGRAMS));
}

static void test_word_counts(const struct flash_device *flash) {
	bool programmed = true;

	test_category("Program time by word count");
	for (uint32_t i = 0; i < ARRAY_SIZE(WORD_COUNTS); i++) {
		uint32_t words = WORD_COUNTS[i];
		if (words > flash->cfi.write_buffer_size / 2)
			break;
		uint32_t best = UINT32_MAX;
		uint32_t worst = 0;
		for (uint32_t sample = 0; sample < WORD_COUNT_SAMPLES; sample++) {
			uint32_t address = take_buffer(flash);
			prepare_buffer_program(flash, address, words);
			uint16_t status;
			uint32_t elapsed = cfi_write_timed(address, CFI_CMD_CONFIRM, &status);
			programmed &= is_buffer_programmed(address, words);
			best = elapsed < best ? elapsed : best;
			worst = elapsed > worst ? elapsed : worst;
		}
		printf("# %2lu words: %lu..%lu us\n", words, ticks_to_us(best), ticks_to_us(worst));
	}
	test_check("every buffer is programmed", programmed);
}

static void test_program_suspend(const struct flash_device *flash) {
	uint32_t suspended = 0;
	uint32_t worst = 0;
	bool busy_at_once = true;
	bool completed = true;

	test_category("Program suspend at every stage");
	for (uint32_t i = 0; i < PROGRAM_DELAYS; i++) {
		uint32_t address = take_buffer(flash);
		struct suspend_result result;
		uint16_t status;
		prepare_word_program(flash, address);
		write_and_suspend(address, PROGRAM_VALUE, us_to_ticks(i * PROGRAM_DELAY_STEP_US), &result);
		uint32_t rest_us = wait_ready(address, result.resume_time, flash->cfi.word_program_max_us, &status);
		printf("# suspend after %3lu us (%04X): latency %2lu us, status %04X, resumed %04X, rest %lu us\n",
			i * PROGRAM_DELAY_STEP_US, result.before, ticks_to_us(result.latency), result.suspended, result.resumed,
			rest_us);
		busy_at_once &= (result.first & STATUS_READY) == 0;
		completed &= is_success(status) && is_buffer_programmed(address, 1);
		suspended += (result.suspended & STATUS_PROGRAM_SUSPEND) != 0;
		worst = result.latency > worst ? result.latency : worst;
	}
	test_check("the first read after a program shows a busy status", busy_at_once);
	test_check("program suspends", suspended > 0);
	test_check("every program completes", completed);
	test_check("program suspends within the documented time", ticks_to_us(worst) <= SUSPEND_MAX_US);
}

static void test_erase_suspend(const struct flash_device *flash) {
	uint32_t block = flash->test_block;

	test_category("Erase suspend at every stage");
	for (uint32_t i = 0; i < ARRAY_SIZE(ERASE_DELAYS_US); i++) {
		struct suspend_result result;
		uint16_t status;
		prepare_erase(flash);
		write_and_suspend(block, CFI_CMD_CONFIRM, us_to_ticks(ERASE_DELAYS_US[i]), &result);
		uint32_t rest_us = wait_ready(block, result.resume_time, flash->cfi.block_erase_max_ms * 1000, &status);
		printf("# suspend after %6lu us (%04X): latency %lu us, status %04X, resumed %04X, rest %lu us\n",
			ERASE_DELAYS_US[i], result.before, ticks_to_us(result.latency), result.suspended, result.resumed, rest_us);
		test_check("erase suspends", (result.suspended & STATUS_ERASE_SUSPEND) != 0);
		test_check("erase suspends within the documented time", ticks_to_us(result.latency) <= SUSPEND_MAX_US);
		test_check("erase is busy after the resume", (result.resumed & STATUS_READY) == 0);
		test_check("erase completes", is_success(status));
	}
	cfi_enter_read_array(block);
	test_check("block is blank", cfi_range_is_blank(block, flash->test_block_size));
}

static void print_progress(uint32_t run_us, const struct progress_result *result, uint32_t rest_us) {
	uint32_t suspends = result->cycles + result->is_finished;
	printf("# run %5lu us: %5lu suspends, ran %6lu us, latency %lu/%lu us (mean/max), finished %u, rest %lu us\n",
		run_us, result->cycles, ticks_to_us(result->run), ticks_to_us(result->suspending / suspends),
		ticks_to_us(result->worst), result->is_finished, rest_us);
}

static void test_program_progress(const struct flash_device *flash) {
	uint32_t words = flash->cfi.write_buffer_size / 2;
	uint32_t worst = 0;
	bool completed = true;

	test_category("Progress of a buffer program with short runs");
	for (uint32_t i = 0; i < ARRAY_SIZE(PROGRAM_RUNS_US); i++) {
		uint32_t address = take_buffer(flash);
		uint16_t status;
		prepare_buffer_program(flash, address, words);
		struct progress_result result = run_in_parts(address, us_to_ticks(PROGRAM_RUNS_US[i]), PROGRAM_MAX_CYCLES);
		uint32_t rest_us = wait_ready(address, result.resume_time, flash->cfi.buffer_program_max_us, &status);
		print_progress(PROGRAM_RUNS_US[i], &result, rest_us);
		completed &= is_success(status) && is_buffer_programmed(address, words);
		worst = result.worst > worst ? result.worst : worst;
	}
	test_check("every program completes", completed);
	test_check("a running program needs time to suspend", ticks_to_us(worst) >= SUSPEND_VISIBLE_US);
}

static void test_erase_progress(const struct flash_device *flash) {
	uint32_t block = flash->test_block;
	uint32_t timeout_us = flash->cfi.block_erase_max_ms * 1000;
	uint32_t worst = 0;
	uint16_t status;
	bool completed = true;

	test_category("Progress of an erase with short runs");
	for (uint32_t i = 0; i < 2; i++) {
		prepare_erase(flash);
		MMIO16(block) = CFI_CMD_CONFIRM;
		printf("# erase without suspends: %lu us\n", wait_ready(block, STM_TIM0, timeout_us, &status));
	}
	for (uint32_t i = 0; i < ARRAY_SIZE(PROGRESS_RUNS_US); i++) {
		uint32_t run_us = PROGRESS_RUNS_US[i];
		prepare_erase(flash);
		struct progress_result result = run_in_parts(block, us_to_ticks(run_us),
			PROGRESS_TIME_US / (run_us + SUSPEND_MAX_US));
		uint32_t rest_us = wait_ready(block, result.resume_time, timeout_us, &status);
		print_progress(run_us, &result, rest_us);
		completed &= is_success(status);
		worst = result.worst > worst ? result.worst : worst;
	}
	cfi_enter_read_array(block);
	test_check("every erase completes", completed);
	test_check("a running erase needs time to suspend", ticks_to_us(worst) >= SUSPEND_VISIBLE_US);
	test_check("a running erase suspends within the documented time", ticks_to_us(worst) <= SUSPEND_MAX_US);
}

int main(void) {
	test_start("Intel CFI flash suspend test");
	struct flash_device flash = { 0 };
	if (!cfi_find_test_flash(&flash, SEARCH_ALIGNMENT)) {
		test_skip("Intel flash suspend", "no blank block");
		return test_finish();
	}
	if (!test_check("fast reads return the same data", cfi_enable_fast_access(flash.cs, flash.base)))
		return test_finish();
	test_check("test block unlocks", (cfi_unlock_block(flash.test_block, false) & STATUS_ERRORS) == 0);

	test_word_program(&flash);
	test_word_counts(&flash);
	test_program_suspend(&flash);
	test_program_progress(&flash);
	test_erase_suspend(&flash);
	test_erase_progress(&flash);

	test_check("test block is blank again", cfi_range_is_blank(flash.test_block, flash.test_block_size));
	test_check("test block locks again", (cfi_lock_block(flash.test_block, false) & STATUS_ERRORS) == 0);
	cfi_disable_chip_selects();
	return test_finish();
}
