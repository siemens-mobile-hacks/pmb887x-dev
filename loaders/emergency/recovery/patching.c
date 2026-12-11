#include "patching.h"

#include <pmb887x.h>
#include <stdlib.h>
#include <string.h>

#define PATCHING_BOOTCORE_SIZE	0x40000
#define PATCHING_CHUNK_SIZE		256
#define PATCHING_ALL_WRITES		UINT32_MAX

static uint8_t patching_block[FLASH_MAX_BLOCK_SIZE] __attribute__((aligned(4)));
static uint32_t patching_order[VKP_MAX_WRITES];
static uint32_t patching_overlaps[VKP_MAX_WRITES];
static bool patching_is_changed[VKP_MAX_WRITES];
static const vkp_patch_t *patching_patch;
static uint32_t patching_max_size;

static int patching_compare_index(const void *a, const void *b) {
	uint32_t first = *(const uint32_t *) a;
	uint32_t second = *(const uint32_t *) b;
	return (first > second) - (first < second);
}

static int patching_compare_address(const void *a, const void *b) {
	const vkp_write_t *first = &patching_patch->writes[*(const uint32_t *) a];
	const vkp_write_t *second = &patching_patch->writes[*(const uint32_t *) b];
	if (first->address != second->address)
		return first->address < second->address ? -1 : 1;
	return patching_compare_index(a, b);
}

static void patching_sort(const vkp_patch_t *patch) {
	patching_patch = patch;
	patching_max_size = 0;
	for (uint32_t i = 0; i < patch->count; i++) {
		patching_order[i] = i;
		patching_max_size = MAX(patching_max_size, patch->writes[i].size);
	}
	qsort(patching_order, patch->count, sizeof(patching_order[0]), patching_compare_address);
}

static uint32_t patching_find_first(uint32_t address) {
	uint32_t low = 0;
	uint32_t high = patching_patch->count;
	uint32_t start = address > patching_max_size ? address - patching_max_size : 0;
	while (low < high) {
		uint32_t middle = (low + high) / 2;
		if (patching_patch->writes[patching_order[middle]].address < start) {
			low = middle + 1;
		} else {
			high = middle;
		}
	}
	return low;
}

static bool patching_is_earlier(uint32_t index, uint32_t current, enum patching_direction direction) {
	if (current == PATCHING_ALL_WRITES)
		return true;
	return direction == PATCHING_APPLY ? index < current : index > current;
}

static uint32_t patching_collect_changed(
	uint32_t start,
	uint32_t end,
	uint32_t current,
	enum patching_direction direction
) {
	uint32_t count = 0;
	for (uint32_t i = patching_find_first(start); i < patching_patch->count; i++) {
		uint32_t index = patching_order[i];
		const vkp_write_t *write = &patching_patch->writes[index];
		if (write->address >= end)
			break;
		bool is_overlapping = write->address + write->size > start;
		if (is_overlapping && patching_is_earlier(index, current, direction) && patching_is_changed[index])
			patching_overlaps[count++] = index;
	}
	qsort(patching_overlaps, count, sizeof(patching_overlaps[0]), patching_compare_index);
	if (direction == PATCHING_REVERT) {
		for (uint32_t i = 0; i < count / 2; i++) {
			uint32_t swapped = patching_overlaps[i];
			patching_overlaps[i] = patching_overlaps[count - 1 - i];
			patching_overlaps[count - 1 - i] = swapped;
		}
	}
	return count;
}

static const uint8_t *patching_get_replacement(const vkp_write_t *write, enum patching_direction direction) {
	if (direction == PATCHING_APPLY)
		return &patching_patch->data[write->new_offset];
	return write->has_old ? &patching_patch->data[write->old_offset] : NULL;
}

static void patching_overlay(
	uint8_t *data,
	uint32_t start,
	uint32_t end,
	uint32_t count,
	enum patching_direction direction
) {
	for (uint32_t i = 0; i < count; i++) {
		const vkp_write_t *write = &patching_patch->writes[patching_overlaps[i]];
		const uint8_t *replacement = patching_get_replacement(write, direction);
		uint32_t first = MAX(start, write->address);
		uint32_t last = MIN(end, write->address + write->size);
		memcpy(&data[first - start], &replacement[first - write->address], last - first);
	}
}

static bool patching_is_current(
	const flash_chip_t *chip,
	const vkp_write_t *write,
	uint32_t index,
	const uint8_t *expected,
	enum patching_direction direction
) {
	uint8_t current[PATCHING_CHUNK_SIZE];
	for (uint32_t done = 0; done < write->size; done += sizeof(current)) {
		uint32_t start = write->address + done;
		uint32_t size = MIN(write->size - done, sizeof(current));
		memcpy(current, (const void *) (chip->address + start), size);
		uint32_t count = patching_collect_changed(start, start + size, index, direction);
		patching_overlay(current, start, start + size, count, direction);
		if (memcmp(current, &expected[done], size) != 0)
			return false;
	}
	return true;
}

static void patching_add_conflict(patching_check_t *check, const vkp_write_t *write) {
	if (check->conflicts == 0) {
		check->conflict_address = FLASHING_BASE + write->address;
		check->conflict_line = write->line;
	}
	check->conflicts++;
}

static void patching_check_write(
	const flash_chip_t *chip,
	uint32_t index,
	enum patching_direction direction,
	patching_check_t *check
) {
	const vkp_write_t *write = &patching_patch->writes[index];
	bool is_apply = direction == PATCHING_APPLY;
	patching_is_changed[index] = false;
	if (!is_apply && !write->is_undoable)
		return;

	const uint8_t *replacement = patching_get_replacement(write, direction);
	const uint8_t *expected = NULL;
	if (!is_apply)
		expected = &patching_patch->data[write->new_offset];
	else if (write->has_old)
		expected = &patching_patch->data[write->old_offset];

	bool is_in_flash = write->address < chip->size && write->size <= chip->size - write->address;
	if (!replacement || !is_in_flash) {
		patching_add_conflict(check, write);
		return;
	}
	if (patching_is_current(chip, write, index, replacement, direction))
		return;
	if (expected && !patching_is_current(chip, write, index, expected, direction)) {
		patching_add_conflict(check, write);
		return;
	}

	patching_is_changed[index] = true;
	check->changes++;
	check->is_bootcore_changed |= write->address < PATCHING_BOOTCORE_SIZE;
}

void patching_check(const vkp_patch_t *patch, enum patching_direction direction, patching_check_t *check) {
	*check = (patching_check_t) { .changes = 0 };
	const flash_chip_t *chip = flashing_mount();
	if (!chip) {
		check->conflicts = patch->count;
		return;
	}

	patching_sort(patch);
	for (uint32_t i = 0; i < patch->count; i++) {
		uint32_t index = direction == PATCHING_APPLY ? i : patch->count - 1 - i;
		patching_check_write(chip, index, direction, check);
	}
}

static bool patching_measure_blocks(const flash_chip_t *chip, uint32_t *total) {
	*total = 0;
	uint32_t block_end = 0;
	for (uint32_t i = 0; i < patching_patch->count; i++) {
		uint32_t index = patching_order[i];
		if (!patching_is_changed[index])
			continue;
		const vkp_write_t *write = &patching_patch->writes[index];
		uint32_t address = MAX(write->address, block_end);
		while (address < write->address + write->size) {
			flash_block_t block;
			if (!flash_get_block(FLASH_SPACE_MAIN, chip->address + address, &block))
				return false;
			*total += block.size;
			block_end = block.address - chip->address + block.size;
			address = block_end;
		}
	}
	return true;
}

static flashing_result_t patching_process_blocks(
	const flash_chip_t *chip,
	enum patching_direction direction,
	bool verify,
	uint32_t total,
	uint8_t digest[MD5_DIGEST_SIZE],
	flashing_progress_t progress
) {
	uint32_t done = 0;
	uint32_t end_address = 0;
	md5_t md5;
	md5_init(&md5);
	for (uint32_t offset = 0; offset < chip->size;) {
		uint32_t start = offset;
		flash_block_t block;
		if (!flash_get_block(FLASH_SPACE_MAIN, chip->address + start, &block)) {
			return (flashing_result_t) {
				.outcome = verify ? FLASHING_VERIFY_FAILED : FLASHING_FAILED,
				.flash = { .status = FLASH_STATUS_FAILED, .address = chip->address + start },
			};
		}
		offset += block.size;
		uint32_t count = patching_collect_changed(start, offset, PATCHING_ALL_WRITES, direction);
		if (count == 0)
			continue;

		if (!progress(block.address, done, total)) {
			return (flashing_result_t) {
				.outcome = verify ? FLASHING_VERIFY_CANCELLED : FLASHING_CANCELLED,
				.flash = { .address = block.address },
			};
		}
		memcpy(patching_block, (const void *) block.address, block.size);
		if (!verify)
			patching_overlay(patching_block, start, offset, count, direction);
		md5_update(&md5, patching_block, block.size);

		if (!verify) {
			flash_result_t result = flash_block_write(&block, patching_block);
			if (result.status != FLASH_STATUS_DONE)
				return (flashing_result_t) { .outcome = FLASHING_FAILED, .flash = result };
		}
		done += block.size;
		end_address = block.address + block.size;
	}
	md5_finish(&md5, digest);
	progress(end_address, done, total);
	return (flashing_result_t) { .outcome = FLASHING_DONE };
}

flashing_result_t patching_execute(
	const vkp_patch_t *patch,
	enum patching_direction direction,
	flashing_progress_t progress,
	void (*start_verify)(void)
) {
	patching_check_t check;
	patching_check(patch, direction, &check);
	const flash_chip_t *chip = flashing_mount();
	if (!chip || check.conflicts != 0)
		return (flashing_result_t) { .outcome = FLASHING_FAILED, .flash = { .status = FLASH_STATUS_FAILED } };

	uint32_t total;
	if (!patching_measure_blocks(chip, &total))
		return (flashing_result_t) { .outcome = FLASHING_FAILED, .flash = { .status = FLASH_STATUS_FAILED } };
	if (total == 0)
		return (flashing_result_t) { .outcome = FLASHING_DONE };

	uint8_t expected[MD5_DIGEST_SIZE];
	flashing_result_t result = patching_process_blocks(chip, direction, false, total, expected, progress);
	if (result.outcome != FLASHING_DONE)
		return result;

	uint8_t actual[MD5_DIGEST_SIZE];
	start_verify();
	result = patching_process_blocks(chip, direction, true, total, actual, progress);
	if (result.outcome == FLASHING_DONE && memcmp(expected, actual, sizeof(actual)) != 0)
		result.outcome = FLASHING_MD5_MISMATCH;
	return result;
}
