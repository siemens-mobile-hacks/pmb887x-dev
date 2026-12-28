#include <pmb887x.h>

#include <string.h>

#include "intel.h"
#include "test.h"

#define SEARCH_ALIGNMENT (1u << 18)
#define WORD_SAMPLES 32
#define BUFFER_SAMPLES 8
#define PROGRAM_REGION_SEGMENT_SIZE 32
#define BLANK_CHECK_SAMPLES 8
#define CFI_TYPICAL_DIVISOR 8
#define ERASE_RUN_BEFORE_SUSPEND_MS 100
#define ERASE_SUSPENDED_MS 200
#define SUSPEND_CYCLES 10
#define SUSPEND_CYCLE_MS 20
#define READY_TIMEOUT_FACTOR 2
#define WATCHDOG_SERVE_INTERVAL_US 50000

struct timed_operation {
	uint16_t status;
	bool busy_seen;
	uint32_t elapsed_us;
};

struct duration_limits {
	const char *name;
	uint32_t typical_us;
	uint32_t max_us;
};

static uint32_t stm_ticks_to_us(uint32_t ticks) {
	return (uint64_t) ticks * 1000000 / CPU_OSC_FREQ;
}

static uint32_t stm_elapsed_us(uint32_t start) {
	return stm_ticks_to_us(STM_TIM0 - start);
}

static struct timed_operation wait_ready_timed(uint32_t address, uint32_t start, uint32_t timeout_us) {
	struct timed_operation operation = { 0 };

	uint32_t served = STM_TIM0;

	operation.status = MMIO16(address);
	operation.busy_seen = (operation.status & STATUS_READY) == 0;
	while ((operation.status & STATUS_READY) == 0 && stm_elapsed_us(start) < timeout_us) {
		if (stm_elapsed_us(served) >= WATCHDOG_SERVE_INTERVAL_US) {
			test_watchdog_serve();
			served = STM_TIM0;
		}
		operation.status = MMIO16(address);
	}
	operation.elapsed_us = stm_elapsed_us(start);
	return operation;
}

static struct duration_limits word_limits(const struct flash_device *flash) {
	return (struct duration_limits) {
		"word program", flash->cfi.word_program_typical_us, flash->cfi.word_program_max_us
	};
}

static struct duration_limits buffer_limits(const struct flash_device *flash) {
	return (struct duration_limits) {
		"buffer program", flash->cfi.buffer_program_typical_us, flash->cfi.buffer_program_max_us
	};
}

static struct duration_limits erase_limits(const struct flash_device *flash) {
	return (struct duration_limits) {
		"block erase", flash->cfi.block_erase_typical_ms * 1000, flash->cfi.block_erase_max_ms * 1000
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

static void check_success(const char *name, struct timed_operation operation) {
	bool ok = (operation.status & STATUS_READY) != 0 && (operation.status & STATUS_ERRORS) == 0;
	test_check(name, ok);
	if (!ok)
		printf("# status=%04X after %lu us\n", operation.status, operation.elapsed_us);
}

static uint32_t other_partition_address(const struct flash_device *flash) {
	uint32_t partition_size = flash->cfi.size / flash->partitions;
	uint32_t offset = flash->test_block - flash->base;
	return flash->base + (offset >= partition_size ? offset - partition_size : offset + partition_size);
}

static struct timed_operation program_word_timed(const struct flash_device *flash, uint32_t address, uint16_t value) {
	MMIO16(address) = CFI_CMD_CLEAR_STATUS_REGISTER;
	MMIO16(address) = flash->cfi.command_set == P_ID_INTEL_PERFORMANCE ? CFI_CMD_PROGRAM_SETUP :
		CFI_CMD_WORD_PROGRAM_SETUP;
	uint32_t start = STM_TIM0;
	MMIO16(address) = value;
	struct timed_operation operation = wait_ready_timed(address, start, timeout_us(word_limits(flash)));
	cfi_enter_read_array(address);
	return operation;
}

static uint32_t start_buffer_program(const struct flash_device *flash, uint32_t address, const uint16_t *data) {
	uint32_t words = flash->cfi.write_buffer_size / 2;

	MMIO16(address) = CFI_CMD_CLEAR_STATUS_REGISTER;
	cfi_enter_status(address);
	MMIO16(address) = flash->cfi.command_set == P_ID_INTEL_PERFORMANCE ? CFI_CMD_BUFFER_PROGRAM :
		CFI_CMD_BUFFERED_PROGRAM;
	cfi_wait_ready(address);
	MMIO16(address) = words - 1;
	for (uint32_t word = 0; word < words; word++)
		MMIO16(address + word * 2) = data[word];
	uint32_t start = STM_TIM0;
	MMIO16(address) = CFI_CMD_CONFIRM;
	return start;
}

static uint32_t start_erase(uint32_t address) {
	MMIO16(address) = CFI_CMD_CLEAR_STATUS_REGISTER;
	MMIO16(address) = CFI_CMD_BLOCK_ERASE_SETUP;
	uint32_t start = STM_TIM0;
	MMIO16(address) = CFI_CMD_CONFIRM;
	return start;
}

static void fill_buffer(uint16_t *data, uint32_t words, uint32_t seed) {
	for (uint32_t word = 0; word < words; word++)
		data[word] = (uint16_t) (0xA55A ^ (seed * 0x1021) ^ (word * 0x0101));
}

static uint32_t suspend_timed(uint32_t address, uint32_t timeout_us, uint16_t *status, uint32_t *issued) {
	uint32_t start = STM_TIM0;
	*issued = start;
	MMIO16(address) = CFI_CMD_PROGRAM_ERASE_SUSPEND;
	MMIO16(address) = CFI_CMD_READ_STATUS_REGISTER;
	struct timed_operation operation = wait_ready_timed(address, start, timeout_us);
	*status = operation.status;
	return operation.elapsed_us;
}

static void resume(uint32_t address) {
	MMIO16(address) = CFI_CMD_CONFIRM;
	MMIO16(address) = CFI_CMD_READ_STATUS_REGISTER;
}

static uint32_t test_blank_check(const struct flash_device *flash, const char *name, uint16_t expected) {
	uint32_t samples[BLANK_CHECK_SAMPLES];
	uint16_t status = expected;

	test_category(name);
	for (uint32_t i = 0; i < BLANK_CHECK_SAMPLES; i++) {
		MMIO16(flash->test_block) = CFI_CMD_CLEAR_STATUS_REGISTER;
		MMIO16(flash->test_block) = CFI_CMD_BLANK_CHECK_SETUP;
		uint16_t sample_status;
		samples[i] = stm_ticks_to_us(cfi_write_timed(flash->test_block, CFI_CMD_CONFIRM, &sample_status));
		cfi_enter_read_array(flash->test_block);
		if (sample_status != expected)
			status = sample_status;
	}
	MMIO16(flash->test_block) = CFI_CMD_CLEAR_STATUS_REGISTER;

	sort_u32(samples, BLANK_CHECK_SAMPLES);
	printf("# blank check over %u operations: min %lu us, median %lu us, max %lu us\n", BLANK_CHECK_SAMPLES,
		samples[0], samples[BLANK_CHECK_SAMPLES / 2], samples[BLANK_CHECK_SAMPLES - 1]);
	test_check("blank check takes time", samples[0] > 0);
	test_eq_u32("blank check status", expected, status);
	return samples[BLANK_CHECK_SAMPLES / 2];
}

static void test_blank_check_position(const struct flash_device *flash, uint32_t blank_us) {
	uint32_t last_word = flash->test_block + flash->test_block_size - PROGRAM_REGION_SEGMENT_SIZE;
	uint32_t middle_word = flash->test_block + flash->test_block_size / 2;

	test_check("word near the block end is programmed",
		(cfi_program_word(flash, last_word, 0, false) & STATUS_ERRORS) == 0);
	uint32_t last_us = test_blank_check(flash, "Blank check with a word near the end programmed", STATUS_READY | BIT(5));
	test_check("blank check reads up to the word near the end", last_us > blank_us * 3 / 4);
	test_check("middle word is programmed", (cfi_program_word(flash, middle_word, 0, false) & STATUS_ERRORS) == 0);
	uint32_t middle_us = test_blank_check(flash, "Blank check with the middle word programmed", STATUS_READY | BIT(5));
	test_check("blank check stops at the middle word",
		test_u32_in_interval(middle_us, blank_us / 4, blank_us * 3 / 4));
	test_check("block erase after the blank checks completes",
		(cfi_erase_block(flash->test_block, false) & STATUS_ERRORS) == 0);
}

static void test_word_program(const struct flash_device *flash) {
	uint32_t samples[WORD_SAMPLES];
	bool busy = true;
	bool written = true;

	test_category("Word program");
	for (uint32_t i = 0; i < WORD_SAMPLES; i++) {
		uint32_t address = flash->test_block + i * flash->cfi.write_buffer_size;
		uint16_t value = (uint16_t) (0x5AA5 ^ (i * 0x0F0F));
		struct timed_operation operation = program_word_timed(flash, address, value);
		busy &= operation.busy_seen;
		written &= (operation.status & STATUS_ERRORS) == 0 && MMIO16(address) == value;
		samples[i] = operation.elapsed_us;
	}
	test_check("word program reports busy until done", busy);
	test_check("programmed words read back", written);
	check_samples("word program time is between CFI typical / 8 and CFI max", samples, WORD_SAMPLES,
		word_limits(flash));
}

static void test_buffer_program(const struct flash_device *flash, uint32_t other_address,
	const uint16_t *other_sample) {
	uint32_t samples[BUFFER_SAMPLES];
	uint16_t data[512];
	uint32_t words = flash->cfi.write_buffer_size / 2;
	bool busy = true;
	bool written = true;
	bool other_partition_readable = true;

	test_category("Buffer program");
	for (uint32_t i = 0; i < BUFFER_SAMPLES; i++) {
		uint32_t address = flash->test_block + (WORD_SAMPLES + i) * flash->cfi.write_buffer_size;
		fill_buffer(data, words, i);
		uint32_t start = start_buffer_program(flash, address, data);
		uint16_t busy_status = MMIO16(address);
		other_partition_readable &= memcmp((const void *) other_address, other_sample,
			MAP_SAMPLE_WORDS * sizeof(uint16_t)) == 0;
		struct timed_operation operation = wait_ready_timed(address, start, timeout_us(buffer_limits(flash)));
		cfi_enter_read_array(address);
		busy &= (busy_status & STATUS_READY) == 0;
		written &= (operation.status & STATUS_ERRORS) == 0 &&
			memcmp((const void *) address, data, words * sizeof(uint16_t)) == 0;
		samples[i] = operation.elapsed_us;
	}
	test_check("busy partition reads status with SR7 clear", busy);
	test_check("programmed buffers read back", written);
	if (flash->partitions > 1) {
		test_check("another partition reads array data while programming", other_partition_readable);
	} else {
		test_skip("another partition reads array data while programming", "single partition");
	}
	check_samples("buffer program time is between CFI typical / 8 and CFI max", samples, BUFFER_SAMPLES,
		buffer_limits(flash));
}

static void test_read_array_while_busy(const struct flash_device *flash) {
	uint16_t data[512];
	uint32_t words = flash->cfi.write_buffer_size / 2;
	uint32_t address = flash->test_block + (WORD_SAMPLES + BUFFER_SAMPLES + 1) * flash->cfi.write_buffer_size;

	test_category("Read array while busy");
	fill_buffer(data, words, BUFFER_SAMPLES + 1);
	start_buffer_program(flash, address, data);
	uint16_t busy_status = MMIO16(address);
	MMIO16(address) = CFI_CMD_READ_ARRAY;
	stopwatch_usleep_wd(timeout_us(buffer_limits(flash)));
	bool is_array = memcmp((const void *) address, data, words * sizeof(uint16_t)) == 0;
	cfi_enter_status(address);
	uint16_t status = MMIO16(address);
	cfi_enter_read_array(address);

	test_check("partition is busy after the buffer confirm", (busy_status & STATUS_READY) == 0);
	test_check("read array issued while busy reads the programmed data after completion", is_array);
	test_check("buffer program completes without errors", (status & (STATUS_READY | STATUS_ERRORS)) == STATUS_READY);
}

static void test_program_suspend(const struct flash_device *flash) {
	uint16_t data[512];
	uint32_t words = flash->cfi.write_buffer_size / 2;
	uint32_t address = flash->test_block + (WORD_SAMPLES + BUFFER_SAMPLES) * flash->cfi.write_buffer_size;

	test_category("Program suspend");
	fill_buffer(data, words, BUFFER_SAMPLES);
	uint32_t start = start_buffer_program(flash, address, data);
	uint16_t status;
	uint32_t issued;
	uint32_t latency_us = suspend_timed(address, timeout_us(word_limits(flash)), &status, &issued);
	uint32_t active_before_us = stm_ticks_to_us(issued - start);
	stopwatch_msleep_wd(1);
	uint32_t resumed = STM_TIM0;
	resume(address);
	struct timed_operation operation = wait_ready_timed(address, resumed, timeout_us(buffer_limits(flash)));
	cfi_enter_read_array(address);
	printf("# program suspend latency: %lu us, status=%04X\n", latency_us, status);
	printf("# program ran %lu us before the suspend and %lu us after the resume\n", active_before_us,
		operation.elapsed_us);
	if (!(status & STATUS_PROGRAM_SUSPEND)) {
		test_skip("program suspend", "program completed before suspend");
		cfi_enter_read_array(address);
		return;
	}
	test_check("program suspend sets SR7 and SR2", (status & (STATUS_READY | STATUS_PROGRAM_SUSPEND)) ==
		(STATUS_READY | STATUS_PROGRAM_SUSPEND));
	test_check("program suspend latency is within the CFI word program maximum",
		latency_us <= word_limits(flash).max_us);
	check_success("suspended buffer program completes after resume", operation);
	test_eq_memory("suspended buffer program writes the data", data, (const void *) address,
		words * sizeof(uint16_t));
	check_duration("active program time with a suspend stays within CFI limits",
		active_before_us + operation.elapsed_us, buffer_limits(flash));
}

static void test_erase(const struct flash_device *flash, uint32_t other_address, const uint16_t *other_sample,
	const char *name) {
	uint32_t start = start_erase(flash->test_block);
	uint16_t busy_status = MMIO16(flash->test_block);
	bool other_partition_readable = memcmp((const void *) other_address, other_sample,
		MAP_SAMPLE_WORDS * sizeof(uint16_t)) == 0;
	struct timed_operation operation = wait_ready_timed(flash->test_block, start,
		timeout_us(erase_limits(flash)));
	cfi_enter_read_array(flash->test_block);

	test_check("erase reports busy until done", (busy_status & STATUS_READY) == 0);
	if (flash->partitions > 1) {
		test_check("another partition reads array data while erasing", other_partition_readable);
	} else {
		test_skip("another partition reads array data while erasing", "single partition");
	}
	check_success("block erase completes", operation);
	test_check("erased block is blank", cfi_range_is_blank(flash->test_block, flash->test_block_size));
	check_duration(name, operation.elapsed_us, erase_limits(flash));
}

static uint32_t find_spare_block(const struct flash_device *flash) {
	uint32_t address = flash->test_block + flash->test_block_size;
	bool inside_chip = address + flash->test_block_size <= flash->base + flash->cfi.size;
	if (!inside_chip || !cfi_range_is_blank(address, flash->test_block_size))
		return 0;
	return address;
}

static void program_word_during_erase_suspend(const struct flash_device *flash, uint32_t spare_block) {
	if (!spare_block) {
		test_skip("word program during erase suspend", "no blank neighbour block");
		return;
	}
	uint16_t unlock_status = cfi_unlock_block(spare_block, false);
	test_check("neighbour block unlocks", (unlock_status & STATUS_ERRORS) == 0);
	struct timed_operation operation = program_word_timed(flash, spare_block, 0x1234);
	check_success("word program during erase suspend completes", operation);
	test_eq_u32("word programmed during erase suspend reads back", 0x1234, MMIO16(spare_block));
	check_duration("word program during erase suspend stays within CFI limits", operation.elapsed_us,
		word_limits(flash));
}

static void test_erase_suspend(const struct flash_device *flash, uint32_t spare_block) {
	test_category("Erase suspend");
	uint16_t program_status = cfi_program_word(flash, flash->test_block, 0x0000, false);
	test_check("test block is programmed before the suspended erase",
		(program_status & (STATUS_READY | STATUS_ERRORS)) == STATUS_READY);

	uint32_t start = start_erase(flash->test_block);
	stopwatch_msleep_wd(ERASE_RUN_BEFORE_SUSPEND_MS);
	uint16_t status;
	uint32_t issued;
	uint32_t latency_us = suspend_timed(flash->test_block, timeout_us(word_limits(flash)), &status, &issued);
	uint32_t active_before_us = stm_ticks_to_us(issued - start);
	printf("# erase suspend latency: %lu us, status=%04X\n", latency_us, status);
	if (!(status & STATUS_ERASE_SUSPEND)) {
		test_skip("erase suspend", "erase completed before suspend");
		cfi_enter_read_array(flash->test_block);
		return;
	}
	test_check("erase suspend sets SR7 and SR6", (status & (STATUS_READY | STATUS_ERASE_SUSPEND)) ==
		(STATUS_READY | STATUS_ERASE_SUSPEND));
	test_check("erase suspend latency is within the CFI word program maximum",
		latency_us <= word_limits(flash).max_us);

	cfi_enter_read_array(flash->test_block);
	program_word_during_erase_suspend(flash, spare_block);
	stopwatch_msleep_wd(ERASE_SUSPENDED_MS);
	uint32_t resumed = STM_TIM0;
	resume(flash->test_block);
	struct timed_operation operation = wait_ready_timed(flash->test_block, resumed, timeout_us(erase_limits(flash)));
	cfi_enter_read_array(flash->test_block);
	check_success("suspended erase completes after resume", operation);
	test_check("suspended erase leaves a blank block", cfi_range_is_blank(flash->test_block,
		flash->test_block_size));
	printf("# erase ran %lu us before the suspend and %lu us after the resume\n", active_before_us,
		operation.elapsed_us);
	check_duration("active erase time with a suspend stays within CFI limits",
		active_before_us + operation.elapsed_us, erase_limits(flash));
}

static void test_repeated_erase_suspend(const struct flash_device *flash) {
	test_category("Repeated erase suspend");
	uint32_t start = start_erase(flash->test_block);
	uint32_t suspended_us = 0;
	uint32_t suspends = 0;
	bool latency_ok = true;
	uint32_t worst_latency_us = 0;
	uint16_t status = MMIO16(flash->test_block);

	for (uint32_t cycle = 0; cycle < SUSPEND_CYCLES && (status & STATUS_READY) == 0; cycle++) {
		stopwatch_msleep_wd(SUSPEND_CYCLE_MS);
		uint32_t issued;
		uint32_t latency_us = suspend_timed(flash->test_block, timeout_us(word_limits(flash)), &status, &issued);
		if (!(status & STATUS_ERASE_SUSPEND))
			break;
		suspends++;
		worst_latency_us = latency_us > worst_latency_us ? latency_us : worst_latency_us;
		latency_ok &= latency_us <= word_limits(flash).max_us;
		stopwatch_msleep_wd(SUSPEND_CYCLE_MS);
		uint32_t resumed = STM_TIM0;
		resume(flash->test_block);
		suspended_us += stm_ticks_to_us(resumed - issued);
		status = MMIO16(flash->test_block);
	}
	struct timed_operation operation = wait_ready_timed(flash->test_block, start,
		timeout_us(erase_limits(flash)) + suspended_us);
	cfi_enter_read_array(flash->test_block);

	printf("# %lu suspends, worst latency %lu us, suspended for %lu us\n", suspends, worst_latency_us,
		suspended_us);
	test_check("erase accepts repeated suspends", suspends == SUSPEND_CYCLES);
	test_check("every suspend latency is within the CFI word program maximum", latency_ok);
	check_success("erase with repeated suspends completes", operation);
	check_duration("active erase time with repeated suspends stays within CFI limits",
		operation.elapsed_us - suspended_us, erase_limits(flash));
}

static void test_idle_suspend(const struct flash_device *flash) {
	test_category("Suspend while idle");
	uint16_t status;
	uint32_t issued;
	uint32_t latency_us = suspend_timed(flash->test_block, timeout_us(word_limits(flash)), &status, &issued);
	printf("# idle suspend: %lu us, status=%04X\n", latency_us, status);
	test_eq_u32("suspend without an operation sets no suspend bits", 0,
		status & (STATUS_ERASE_SUSPEND | STATUS_PROGRAM_SUSPEND));
	test_check("suspend without an operation leaves the device ready", (status & STATUS_READY) != 0);
	cfi_enter_read_array(flash->test_block);
}

static void test_timing(struct flash_device *flash) {
	uint32_t other_address = other_partition_address(flash);
	uint16_t other_sample[MAP_SAMPLE_WORDS];
	memcpy(other_sample, (const void *) other_address, sizeof(other_sample));
	printf("# %lu partitions, reading %08lX during operations\n", flash->partitions, other_address);
	printf("# CFI word %lu/%lu us, buffer %lu/%lu us, erase %lu/%lu ms (typical/max)\n",
		flash->cfi.word_program_typical_us, flash->cfi.word_program_max_us,
		flash->cfi.buffer_program_typical_us, flash->cfi.buffer_program_max_us,
		flash->cfi.block_erase_typical_ms, flash->cfi.block_erase_max_ms);
	uint32_t spare_block = find_spare_block(flash);

	test_check("test block unlocks", (cfi_unlock_block(flash->test_block, false) & STATUS_ERRORS) == 0);
	bool has_blank_check = flash->cfi.command_set == P_ID_INTEL_PERFORMANCE;
	test_idle_suspend(flash);
	uint32_t blank_us = 0;
	if (has_blank_check)
		blank_us = test_blank_check(flash, "Blank check of a blank block", STATUS_READY);
	test_word_program(flash);
	test_buffer_program(flash, other_address, other_sample);
	if (flash->features & BIT(2)) {
		test_program_suspend(flash);
	} else {
		test_skip("program suspend", "not supported");
	}
	test_read_array_while_busy(flash);
	if (has_blank_check) {
		uint32_t programmed_us = test_blank_check(flash, "Blank check of a programmed block", STATUS_READY | BIT(5));
		test_check("blank check stops at the first word", programmed_us < blank_us / 4);
	}

	test_category("Block erase");
	test_erase(flash, other_address, other_sample,
		"programmed block erase time is between CFI typical / 8 and CFI max");
	test_erase(flash, other_address, other_sample, "blank block erase time is between CFI typical / 8 and CFI max");
	if (has_blank_check)
		test_blank_check_position(flash, blank_us);

	if (flash->features & BIT(1)) {
		test_erase_suspend(flash, spare_block);
		test_repeated_erase_suspend(flash);
	} else {
		test_skip("erase suspend", "not supported");
	}

	test_category("Cleanup");
	if (spare_block && !cfi_range_is_blank(spare_block, flash->test_block_size)) {
		test_check("neighbour block erase completes", (cfi_erase_block(spare_block, false) & STATUS_ERRORS) == 0);
		test_check("neighbour block is blank again", cfi_range_is_blank(spare_block, flash->test_block_size));
	}
	if (spare_block)
		cfi_lock_block(spare_block, false);
	test_check("test block is blank", cfi_range_is_blank(flash->test_block, flash->test_block_size));
	test_check("test block locks again", (cfi_lock_block(flash->test_block, false) & STATUS_ERRORS) == 0);
	test_eq_memory("other partition is unchanged", other_sample, (const void *) other_address,
		sizeof(other_sample));
}

int main(void) {
	test_start("Intel flash timing test");
	struct flash_device flash = { 0 };
	bool found = cfi_find_test_flash(&flash, SEARCH_ALIGNMENT);
	test_check("blank test block exists", found);
	if (found) {
		test_timing(&flash);
		cfi_disable_chip_selects();
	}
	return test_finish();
}
