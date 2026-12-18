#include <pmb887x.h>
#include <stopwatch.h>

#include <string.h>

#include "amd.h"
#include "test.h"

#define WORD_SAMPLES 32
#define BUFFER_SAMPLES 8
#define CFI_TYPICAL_DIVISOR 8
#define READY_TIMEOUT_FACTOR 2
#define WATCHDOG_SERVE_INTERVAL_US 50000
#define ERASE_RUN_BEFORE_SUSPEND_MS 100
#define ERASE_SUSPENDED_MS 200
#define SHORT_BUFFER_OFFSET 0x8000

static const uint32_t SHORT_BUFFER_WORDS[] = { 1, 2, 4, 8 };

struct duration_limits {
	const char *name;
	uint32_t typical_us;
	uint32_t max_us;
};

struct timed_operation {
	bool done;
	uint32_t elapsed_us;
};

static uint32_t ticks_to_us(stopwatch_t ticks) {
	return (uint64_t) ticks * 1000000 / stopwatch_ticks_per_s();
}

static struct timed_operation wait_ready_timed(uint32_t address, stopwatch_t start, uint32_t timeout_us) {
	stopwatch_t served = stopwatch_get();
	uint16_t previous = MMIO16(address);
	uint16_t status = MMIO16(address);
	while (((status ^ previous) & AMD_STATUS_TOGGLE) != 0 && ticks_to_us(stopwatch_elapsed(start)) < timeout_us) {
		if (ticks_to_us(stopwatch_elapsed(served)) >= WATCHDOG_SERVE_INTERVAL_US) {
			test_watchdog_serve();
			served = stopwatch_get();
		}
		previous = status;
		status = MMIO16(address);
	}
	return (struct timed_operation) {
		((status ^ previous) & AMD_STATUS_TOGGLE) == 0,
		ticks_to_us(stopwatch_elapsed(start)),
	};
}

static struct duration_limits word_limits(const struct amd_flash *flash) {
	return (struct duration_limits) {
		"word program", flash->cfi.word_program_typical_us, flash->cfi.word_program_max_us
	};
}

static struct duration_limits buffer_limits(const struct amd_flash *flash) {
	return (struct duration_limits) {
		"buffer program", flash->cfi.buffer_program_typical_us, flash->cfi.buffer_program_max_us
	};
}

static struct duration_limits erase_limits(const struct amd_flash *flash) {
	return (struct duration_limits) {
		"sector erase", flash->cfi.block_erase_typical_ms * 1000, flash->cfi.block_erase_max_ms * 1000
	};
}

static uint32_t timeout_us(struct duration_limits limits) {
	return limits.max_us * READY_TIMEOUT_FACTOR;
}

static void print_duration(const char *what, uint32_t measured_us, struct duration_limits limits) {
	uint32_t percent = limits.typical_us ? (uint64_t) measured_us * 100 / limits.typical_us : 0;
	printf("# %s: %lu us, %lu.%02lu x CFI typical %lu us, CFI max %lu us\n",
		what, measured_us, percent / 100, percent % 100, limits.typical_us, limits.max_us);
}

static void check_duration(const char *name, uint32_t measured_us, struct duration_limits limits) {
	print_duration(limits.name, measured_us, limits);
	test_check(name, test_u32_in_interval(measured_us, limits.typical_us / CFI_TYPICAL_DIVISOR, limits.max_us));
}

static void sort_u32(uint32_t *values, uint32_t count) {
	for (uint32_t i = 1; i < count; i++) {
		uint32_t value = values[i];
		uint32_t j = i;
		for (; j > 0 && values[j - 1] > value; j--)
			values[j] = values[j - 1];
		values[j] = value;
	}
}

static void check_samples(const char *name, uint32_t *samples, uint32_t count, struct duration_limits limits) {
	sort_u32(samples, count);
	printf("# %s over %lu operations: min %lu us, median %lu us, max %lu us\n",
		limits.name, count, samples[0], samples[count / 2], samples[count - 1]);
	print_duration("median", samples[count / 2], limits);
	test_check(name, (
		samples[0] >= limits.typical_us / CFI_TYPICAL_DIVISOR &&
		samples[count - 1] <= limits.max_us
	));
}

static void fill_buffer(uint16_t *data, uint32_t words, uint32_t seed) {
	for (uint32_t word = 0; word < words; word++)
		data[word] = (uint16_t) (0xA55A ^ (seed * 0x1021) ^ (word * 0x0101));
}

static struct timed_operation program_word_timed(const struct amd_flash *flash, uint32_t address, uint16_t value) {
	amd_command(amd_bank_of(flash, address), AMD_CMD_PROGRAM);
	stopwatch_t start = stopwatch_get();
	MMIO16(address) = value;
	return wait_ready_timed(address, start, timeout_us(word_limits(flash)));
}

static stopwatch_t start_buffer_program(
	const struct amd_flash *flash,
	uint32_t sector,
	uint32_t address,
	const uint16_t *data,
	uint32_t words
) {
	amd_unlock(amd_bank_of(flash, sector));
	MMIO16(address) = AMD_CMD_WRITE_TO_BUFFER;
	MMIO16(address) = words - 1;
	for (uint32_t word = 0; word < words; word++)
		MMIO16(address + word * 2) = data[word];
	stopwatch_t start = stopwatch_get();
	MMIO16(address + (words - 1) * 2) = AMD_CMD_PROGRAM_BUFFER_TO_FLASH;
	return start;
}

static stopwatch_t start_erase(const struct amd_flash *flash, uint32_t sector) {
	uint32_t bank = amd_bank_of(flash, sector);
	amd_command(bank, AMD_CMD_ERASE_SETUP);
	amd_unlock(bank);
	stopwatch_t start = stopwatch_get();
	MMIO16(sector) = AMD_CMD_SECTOR_ERASE;
	return start;
}

static void test_word_program(const struct amd_flash *flash, uint32_t sector) {
	uint32_t samples[WORD_SAMPLES];
	bool done = true;
	bool written = true;

	test_category("Word program");
	for (uint32_t i = 0; i < WORD_SAMPLES; i++) {
		uint32_t address = sector + i * 2;
		uint16_t value = (uint16_t) (0x5AA5 ^ (i * 0x0F0F));
		struct timed_operation operation = program_word_timed(flash, address, value);
		done &= operation.done;
		written &= MMIO16(address) == value;
		samples[i] = operation.elapsed_us;
	}
	test_check("word programs complete", done);
	test_check("programmed words read back", written);
	check_samples("word program time is between CFI typical / 8 and CFI max", samples, WORD_SAMPLES,
		word_limits(flash));
}

static void test_buffer_program(const struct amd_flash *flash, uint32_t sector) {
	uint32_t samples[BUFFER_SAMPLES];
	uint16_t data[256];
	uint32_t words = flash->cfi.write_buffer_size / 2;
	bool done = true;
	bool written = true;

	test_category("Buffer program");
	for (uint32_t i = 0; i < BUFFER_SAMPLES; i++) {
		uint32_t address = sector + (i + 1) * flash->cfi.write_buffer_size;
		fill_buffer(data, words, i);
		stopwatch_t start = start_buffer_program(flash, sector, address, data, words);
		uint32_t last = address + (words - 1) * 2;
		struct timed_operation operation = wait_ready_timed(last, start, timeout_us(buffer_limits(flash)));
		done &= operation.done;
		written &= memcmp((const void *) address, data, words * sizeof(uint16_t)) == 0;
		samples[i] = operation.elapsed_us;
	}
	test_check("buffer programs complete", done);
	test_check("programmed buffers read back", written);
	check_samples("buffer program time is between CFI typical / 8 and CFI max", samples, BUFFER_SAMPLES,
		buffer_limits(flash));
}

static void test_short_buffer_program(const struct amd_flash *flash, uint32_t sector) {
	uint16_t data[8];
	bool done = true;
	bool written = true;
	uint32_t worst_us = 0;

	test_category("Short buffer program");
	for (size_t i = 0; i < ARRAY_SIZE(SHORT_BUFFER_WORDS); i++) {
		uint32_t words = SHORT_BUFFER_WORDS[i];
		uint32_t address = sector + SHORT_BUFFER_OFFSET + i * flash->cfi.write_buffer_size;
		fill_buffer(data, words, BUFFER_SAMPLES + i);
		stopwatch_t start = start_buffer_program(flash, sector, address, data, words);
		uint32_t last = address + (words - 1) * 2;
		struct timed_operation operation = wait_ready_timed(last, start, timeout_us(buffer_limits(flash)));
		printf("# %lu-word buffer program: %lu us\n", words, operation.elapsed_us);
		done &= operation.done;
		written &= memcmp((const void *) address, data, words * sizeof(uint16_t)) == 0;
		worst_us = operation.elapsed_us > worst_us ? operation.elapsed_us : worst_us;
	}
	test_check("short buffer programs complete", done);
	test_check("short buffers read back", written);
	test_check("short buffer program time is within the CFI buffer maximum", worst_us <= buffer_limits(flash).max_us);
}

static void test_erase(const struct amd_flash *flash, uint32_t sector, uint32_t size, const char *name) {
	stopwatch_t start = start_erase(flash, sector);
	struct timed_operation operation = wait_ready_timed(sector, start, timeout_us(erase_limits(flash)));
	test_check("sector erase completes", operation.done);
	test_check("erased sector is blank", cfi_range_is_blank(sector, size));
	check_duration(name, operation.elapsed_us, erase_limits(flash));
}

static void test_erase_suspend(const struct amd_flash *flash, uint32_t sector, uint32_t size) {
	uint32_t bank = amd_bank_of(flash, sector);

	test_category("Erase suspend");
	struct timed_operation program = program_word_timed(flash, sector, 0x0000);
	test_check("test sector is programmed before the suspended erase", program.done && MMIO16(sector) == 0x0000);

	stopwatch_t start = start_erase(flash, sector);
	stopwatch_msleep_wd(ERASE_RUN_BEFORE_SUSPEND_MS);
	stopwatch_t issued = stopwatch_get();
	MMIO16(bank) = AMD_CMD_ERASE_SUSPEND;
	struct timed_operation suspend = wait_ready_timed(sector, issued, timeout_us(word_limits(flash)));
	printf("# erase suspend latency: %lu us\n", suspend.elapsed_us);
	test_check("erase suspend stops DQ6", suspend.done);
	test_check("erase suspend latency is within the CFI word program maximum",
		suspend.elapsed_us <= word_limits(flash).max_us);

	stopwatch_msleep_wd(ERASE_SUSPENDED_MS);
	stopwatch_t resumed = stopwatch_get();
	MMIO16(bank) = AMD_CMD_ERASE_RESUME;
	struct timed_operation operation = wait_ready_timed(sector, resumed, timeout_us(erase_limits(flash)));
	uint32_t before_us = ticks_to_us(issued - start);
	printf("# erase ran %lu us before the suspend and %lu us after the resume\n", before_us, operation.elapsed_us);
	test_check("suspended erase completes after resume", operation.done);
	test_check("suspended erase leaves a blank sector", cfi_range_is_blank(sector, size));
	check_duration("active erase time with a suspend stays within CFI limits", before_us + operation.elapsed_us,
		erase_limits(flash));
}

static void test_program_suspend(const struct amd_flash *flash, uint32_t sector) {
	uint16_t data[256];
	uint32_t words = flash->cfi.write_buffer_size / 2;
	uint32_t address = sector + (BUFFER_SAMPLES + 1) * flash->cfi.write_buffer_size;
	uint32_t last = address + (words - 1) * 2;
	uint32_t bank = amd_bank_of(flash, sector);

	test_category("Program suspend");
	fill_buffer(data, words, BUFFER_SAMPLES + ARRAY_SIZE(SHORT_BUFFER_WORDS));
	stopwatch_t start = start_buffer_program(flash, sector, address, data, words);
	stopwatch_t issued = stopwatch_get();
	MMIO16(bank) = AMD_CMD_PROGRAM_SUSPEND;
	struct timed_operation suspend = wait_ready_timed(last, issued, timeout_us(word_limits(flash)));
	printf("# program suspend latency: %lu us\n", suspend.elapsed_us);
	test_check("program suspend stops DQ6", suspend.done);
	test_check("program suspend latency is within the CFI word program maximum",
		suspend.elapsed_us <= word_limits(flash).max_us);

	stopwatch_msleep_wd(1);
	stopwatch_t resumed = stopwatch_get();
	MMIO16(bank) = AMD_CMD_PROGRAM_RESUME;
	struct timed_operation operation = wait_ready_timed(last, resumed, timeout_us(buffer_limits(flash)));
	uint32_t before_us = ticks_to_us(issued - start);
	printf("# program ran %lu us before the suspend and %lu us after the resume\n", before_us, operation.elapsed_us);
	test_check("suspended buffer program completes after resume", operation.done);
	test_eq_memory("suspended buffer program writes the data", data, (const void *) address,
		words * sizeof(uint16_t));
	check_duration("active program time with a suspend stays within CFI limits", before_us + operation.elapsed_us,
		buffer_limits(flash));
}

int main(void) {
	test_start("AMD CFI flash timing test");
	EBU_CLC = 1 << MOD_CLC_RMC_SHIFT;

	struct amd_flash flash;
	if (!amd_find_flash(&flash)) {
		test_skip("AMD CFI flash", "no AMD CFI flash found");
		return test_finish();
	}
	uint32_t sector;
	uint32_t size;
	if (!amd_find_blank_sector(&flash, flash.base, &sector, &size)) {
		test_skip("AMD flash timing", "no blank sector outside the first bank");
		return test_finish();
	}
	printf("# test sector %08lX, %lu KiB\n", sector, size >> 10);
	printf("# CFI word %lu/%lu us, buffer %lu/%lu us, erase %lu/%lu ms (typical/max)\n",
		flash.cfi.word_program_typical_us, flash.cfi.word_program_max_us,
		flash.cfi.buffer_program_typical_us, flash.cfi.buffer_program_max_us,
		flash.cfi.block_erase_typical_ms, flash.cfi.block_erase_max_ms);
	amd_write_dyb(&flash, sector, AMD_CMD_DYB_CLEAR);

	test_word_program(&flash, sector);
	test_buffer_program(&flash, sector);
	test_short_buffer_program(&flash, sector);
	test_program_suspend(&flash, sector);

	test_category("Sector erase");
	test_erase(&flash, sector, size, "programmed sector erase time is between CFI typical / 8 and CFI max");
	test_erase(&flash, sector, size, "blank sector erase time is between CFI typical / 8 and CFI max");

	test_erase_suspend(&flash, sector, size);

	amd_write_dyb(&flash, sector, AMD_CMD_DYB_SET);
	return test_finish();
}
