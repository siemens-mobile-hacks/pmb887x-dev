#include <pmb887x.h>
#include <string.h>

#include "ati/common/ati.h"
#include "ati/image-path/image-path.h"
#include "test.h"

#define SRAM_BLOCK_SIZE 0x10000U
#define SECOND_BLOCK (ATI_SRAM_BASE + SRAM_BLOCK_SIZE)
#define MOVED_SRAM 0x300000U
#define MARK_LOW 0x5A000001U
#define MARK_HIGH 0x5A000002U
#define MARK_LOST 0x5A000003U
#define MARK_LAST 0x5A000004U
#define SDRAM_COLUMN_BITS 7U
#define SDRAM_ROW_BITS 11U
#define BANK_LOW_BIT (SDRAM_COLUMN_BITS + 2)
#define SDRAM_SETTLE_US 100U
#define STATUS_TIMEOUT_US 10000U
#define POWER_DOWN_MS 1000U
#define IMAGE_WIDTH 96U
#define IMAGE_LINES 64U
#define IMAGE_PIXELS (IMAGE_WIDTH * IMAGE_LINES)
#define IMAGE_WORDS (IMAGE_PIXELS * 3 / 2 / 4)
#define IMAGE_COPY (ATI_SDRAM_BASE + 0x4000U)
#define ROW_BITS_BASE 9U
#define ROW_AND_COLUMN_BITS_MAX 12U
#define SPEED_VALUES 4U
#define COPY_FILL 0x96969696U
#define PAGE_TIMER_LOW_BITS (0xFU << W218X_MEM_EXT_CNTL_MEM_PAGE_TIMER_SHIFT)
#define MMREG_1CC_UNK0_LOW_BITS (0x1FU << W218X_MMREG_1CC_UNK0_SHIFT)
#define MMREG_1CC_UNK8_MIDDLE_BITS (0x1FU << (W218X_MMREG_1CC_UNK8_SHIFT + 4))

enum timing_effect {
	TIMING_NONE,
	TIMING_SLOWER,
	TIMING_VARIES,
};

static const uint32_t OFFSETS[] = {
	0x000000, 0x000004, 0x000100, 0x000200, 0x000400, 0x000800, 0x001000, 0x002000, 0x004000, 0x008000,
	0x010000, 0x020000, 0x040000, 0x080000, 0x100000,
};

static const uint32_t UNMAPPED[] = { 0x0A0000, 0x120000, 0x1F0000, 0x200000, 0x400000, 0x7F0000, 0xA00000, 0xF00000 };

static uint32_t image_words[IMAGE_WORDS];

static uint32_t get_mark(uint32_t offset) {
	return 0xC0000000 | offset;
}

static void write_sdram_marks(void) {
	for (uint32_t i = 0; i < ARRAY_SIZE(OFFSETS); i++)
		ati_write32(ATI_SDRAM_BASE + OFFSETS[i], get_mark(OFFSETS[i]));
}

static uint32_t count_lost_marks(void) {
	uint32_t errors = 0;
	for (uint32_t i = 0; i < ARRAY_SIZE(OFFSETS); i++)
		errors += ati_read(ATI_SDRAM_BASE + OFFSETS[i]) != get_mark(OFFSETS[i]);
	return errors;
}

static bool wait_memory_status(uint32_t mask, uint32_t value) {
	stopwatch_t started = stopwatch_get();
	while ((ati_mm_read(W218X_MC_STATUS) & mask) != value) {
		if (stopwatch_elapsed_us(started) > STATUS_TIMEOUT_US)
			return false;
	}
	return true;
}

static void test_unmapped(void) {
	test_category("Unmapped addresses");
	ati_write32(ATI_SRAM_BASE, MARK_LOW);
	ati_write32(SECOND_BLOCK, MARK_HIGH);
	uint32_t errors = 0;
	for (uint32_t i = 0; i < ARRAY_SIZE(UNMAPPED); i++) {
		ati_write32(UNMAPPED[i], MARK_LOST);
		uint32_t value = ati_read(UNMAPPED[i]);
		if (value == MARK_LOW)
			continue;
		printf("# 0x%06lX reads 0x%08lX\n", UNMAPPED[i], value);
		errors++;
	}
	test_eq_u32("reads return the first 64 KiB of the SRAM", 0, errors);
	test_eq_u32("writes do not reach the first SRAM block", MARK_LOW, ati_read(ATI_SRAM_BASE));
	test_eq_u32("writes do not reach the second SRAM block", MARK_HIGH, ati_read(SECOND_BLOCK));
	test_eq_u32("addresses wrap at 24 bits", MARK_HIGH, ati_read(SECOND_BLOCK | BIT(24)));
}

static void test_sram_location(void) {
	test_category("SRAM location and blocks");
	uint32_t location = ati_mm_read(W218X_MC_FB_LOCATION);
	uint32_t control = ati_mm_read(W218X_MEM_CNTL);
	ati_mm_write(W218X_MC_FB_LOCATION, ((MOVED_SRAM >> 8) << W218X_MC_FB_LOCATION_MC_FB_START_SHIFT) |
		(((MOVED_SRAM + ATI_SRAM_SIZE - 1) >> 8) << W218X_MC_FB_LOCATION_MC_FB_TOP_SHIFT));
	test_eq_u32("MC_FB_LOCATION moves the SRAM", MARK_HIGH, ati_read(MOVED_SRAM + SRAM_BLOCK_SIZE));
	test_eq_u32("the old address of the second block is unmapped", MARK_LOW, ati_read(SECOND_BLOCK));

	ati_mm_write(W218X_MC_FB_LOCATION, ((ATI_SRAM_BASE >> 8) << W218X_MC_FB_LOCATION_MC_FB_START_SHIFT) |
		(((SECOND_BLOCK - 1) >> 8) << W218X_MC_FB_LOCATION_MC_FB_TOP_SHIFT));
	test_eq_u32("MC_FB_TOP closes the second block", MARK_LOW, ati_read(SECOND_BLOCK));
	ati_mm_write(W218X_MC_FB_LOCATION, location);

	ati_mm_write(W218X_MEM_CNTL, control & ~W218X_MEM_CNTL_EN_MEM_CH1);
	test_eq_u32("without EN_MEM_CH1 the second block reads the first one", MARK_LOW, ati_read(SECOND_BLOCK));
	ati_mm_write(W218X_MEM_CNTL, control & ~W218X_MEM_CNTL_EN_MEM_CH0);
	test_eq_u32("without EN_MEM_CH0 the first block reads the second one", MARK_HIGH, ati_read(ATI_SRAM_BASE));
	ati_mm_write(W218X_MEM_CNTL, control);
	test_eq_u32("the first block keeps its data", MARK_LOW, ati_read(ATI_SRAM_BASE));
	test_eq_u32("the second block too", MARK_HIGH, ati_read(SECOND_BLOCK));
}

static uint32_t encode_location(uint32_t first, uint32_t last) {
	return ((first >> 8) << W218X_MC_EXT_MEM_LOCATION_MC_EXT_MEM_START_SHIFT) |
		((last >> 8) << W218X_MC_EXT_MEM_LOCATION_MC_EXT_MEM_TOP_SHIFT);
}

static void test_sdram_location(void) {
	test_category("SDRAM location");
	ati_sdram_start();
	write_sdram_marks();
	uint32_t location = ati_mm_read(W218X_MC_EXT_MEM_LOCATION);
	uint32_t half = ATI_SDRAM_BASE + (ATI_SDRAM_SIZE / 2);
	ati_write32(half - sizeof(uint32_t), MARK_LAST);
	ati_mm_write(W218X_MC_EXT_MEM_LOCATION, encode_location(ATI_SDRAM_BASE, half - 1));
	test_eq_u32("MC_EXT_MEM_TOP: the last address stays", MARK_LAST, ati_read(half - sizeof(uint32_t)));
	test_eq_u32("MC_EXT_MEM_TOP: the address after it is unmapped", MARK_LOW, ati_read(half));
	ati_mm_write(W218X_MC_EXT_MEM_LOCATION, encode_location(half, ATI_SDRAM_BASE + ATI_SDRAM_SIZE - 1));
	test_eq_u32("MC_EXT_MEM_START does not close the addresses below it", get_mark(0), ati_read(ATI_SDRAM_BASE));
	test_eq_u32("MC_EXT_MEM_START does not move the data", get_mark(0x100000), ati_read(half));
	ati_mm_write(W218X_MC_EXT_MEM_LOCATION, encode_location(ATI_SDRAM_BASE, ATI_SDRAM_BASE + 2 * ATI_SDRAM_SIZE - 1));
	test_eq_u32("a longer window repeats the SDRAM", get_mark(0x000004),
		ati_read(ATI_SDRAM_BASE + ATI_SDRAM_SIZE + 4));
	ati_mm_write(W218X_MC_EXT_MEM_LOCATION, location);
}

static uint32_t get_cell(uint32_t offset, uint32_t extra_columns, uint32_t rows) {
	uint32_t column = offset & (BIT(BANK_LOW_BIT) - 1);
	uint32_t bank_and_row = (offset >> (BANK_LOW_BIT + extra_columns)) & (BIT(rows + 1) - 1);
	return (column | (bank_and_row << BANK_LOW_BIT)) & (ATI_SDRAM_SIZE - 1);
}

static void test_sdram_geometry(void) {
	test_category("SDRAM geometry");
	uint32_t geometry = ati_mm_read(W218X_MC_EXT_BLK_CNTL) &
		~(W218X_MC_EXT_BLK_CNTL_COL_BITS | W218X_MC_EXT_BLK_CNTL_ROW_BITS | W218X_MC_EXT_BLK_CNTL_BANKS_4);
	for (uint32_t columns = 0; columns < 4; columns++) {
		uint32_t errors = 0;
		for (uint32_t rows = ROW_BITS_BASE; rows <= SDRAM_ROW_BITS; rows++) {
			if (columns + rows > ROW_AND_COLUMN_BITS_MAX)
				continue;
			ati_mm_write(W218X_MC_EXT_BLK_CNTL, geometry | (columns << W218X_MC_EXT_BLK_CNTL_COL_BITS_SHIFT) |
				((rows - ROW_BITS_BASE) << W218X_MC_EXT_BLK_CNTL_ROW_BITS_SHIFT));
			stopwatch_usleep_wd(SDRAM_SETTLE_US);
			for (uint32_t i = 0; i < ARRAY_SIZE(OFFSETS); i++) {
				uint32_t expected = get_mark(get_cell(OFFSETS[i], columns, rows));
				uint32_t value = ati_read(ATI_SDRAM_BASE + OFFSETS[i]);
				if (value == expected)
					continue;
				printf("# %lu rows, offset 0x%06lX: 0x%08lX, expected 0x%08lX\n", rows, OFFSETS[i], value, expected);
				errors++;
			}
		}
		char name[96];
		snprintf(name, sizeof(name), "COL_BITS %lu: column, bank, row from the low address bits up", columns);
		test_eq_u32(name, 0, errors);
	}
	ati_mm_write(W218X_MC_EXT_BLK_CNTL, geometry |
		((SDRAM_ROW_BITS - ROW_BITS_BASE) << W218X_MC_EXT_BLK_CNTL_ROW_BITS_SHIFT));
	stopwatch_usleep_wd(SDRAM_SETTLE_US);
	test_eq_u32("the package geometry finds the data again", 0, count_lost_marks());
}

static void test_sdram_retention(void) {
	test_category("SDRAM power");
	uint32_t both = W218X_MC_STATUS_MEM_POWER_UP_STAT | W218X_MC_STATUS_MEM_POWER_DOWN_STAT;
	ati_mm_update(W218X_MEM_EXT_CNTL, 0, W218X_MEM_EXT_CNTL_MEM_POWER_DOWN);
	test_check("MEM_POWER_DOWN is reported in MC_STATUS", wait_memory_status(both, both));
	test_eq_u32("the powered down SDRAM is unmapped", MARK_LOW, ati_read(ATI_SDRAM_BASE));
	for (uint32_t ms = 0; ms < POWER_DOWN_MS; ms++)
		stopwatch_usleep_wd(1000);
	ati_mm_update(W218X_MEM_EXT_CNTL, W218X_MEM_EXT_CNTL_MEM_POWER_DOWN, 0);
	test_check("the wake is reported in MC_STATUS", wait_memory_status(both, W218X_MC_STATUS_MEM_POWER_UP_STAT));
	test_eq_u32("one second of power-down keeps the data", 0, count_lost_marks());
	ati_sdram_start();
	test_eq_u32("a second MEM_SDRAM_RESET keeps the data", 0, count_lost_marks());
}

/* Data of an earlier copy would hide writes that the SDRAM loses. */
static void clear_images(void) {
	ati_image_fill(ATI_SDRAM_BASE, IMAGE_WORDS * sizeof(uint32_t), COPY_FILL);
	ati_image_fill(IMAGE_COPY, IMAGE_WORDS * sizeof(uint32_t), COPY_FILL);
}

static void write_image(void) {
	ati_image_write_noise(ATI_SDRAM_BASE, image_words, IMAGE_WORDS);
}

static bool run_sdram_copy(uint32_t *elapsed_us) {
	struct ati_image_path path = ati_image_get_copy(ATI_SDRAM_BASE, IMAGE_COPY, IMAGE_WIDTH, IMAGE_LINES);
	ati_image_path_reset();
	ati_image_path_configure(&path);
	return ati_image_path_run(elapsed_us);
}

static bool is_copy_right(void) {
	static uint32_t copy[IMAGE_WORDS];
	ati_read_words(IMAGE_COPY, copy, IMAGE_WORDS);
	return memcmp(copy, image_words, sizeof(copy)) == 0;
}

static void test_sdram_timing(void) {
	test_category("MEM_EXT_TIMING_CNTL");
	if (test_is_qemu()) {
		test_skip("SDRAM timing fields", "requires the access times of the SDRAM");
		return;
	}
	static const struct {
		const char *name;
		uint32_t mask;
		enum timing_effect effect;
	} FIELDS[] = {
		{ "MEM_TRP", W218X_MEM_EXT_TIMING_CNTL_MEM_TRP, TIMING_SLOWER },
		{ "MEM_TRCD", W218X_MEM_EXT_TIMING_CNTL_MEM_TRCD, TIMING_VARIES },
		{ "MEM_TRAS", W218X_MEM_EXT_TIMING_CNTL_MEM_TRAS, TIMING_NONE },
		{ "MEM_TRRD", W218X_MEM_EXT_TIMING_CNTL_MEM_TRRD, TIMING_NONE },
		{ "MEM_TR2W", W218X_MEM_EXT_TIMING_CNTL_MEM_TR2W, TIMING_SLOWER },
		{ "MEM_TWR", W218X_MEM_EXT_TIMING_CNTL_MEM_TWR, TIMING_SLOWER },
		{ "MEM_TWR_MODE", W218X_MEM_EXT_TIMING_CNTL_MEM_TWR_MODE, TIMING_SLOWER },
	};
	ati_power_on();
	ati_sdram_start();
	for (uint32_t i = 0; i < ARRAY_SIZE(FIELDS); i++) {
		uint32_t reset = ati_mm_read(W218X_MEM_EXT_TIMING_CNTL);
		uint32_t elapsed_us[2] = { 0 };
		bool is_right = true;
		for (uint32_t is_long = 0; is_long < 2; is_long++) {
			clear_images();
			write_image();
			ati_mm_write(W218X_MEM_EXT_TIMING_CNTL, is_long ? reset | FIELDS[i].mask : reset & ~FIELDS[i].mask);
			is_right &= run_sdram_copy(&elapsed_us[is_long]) && is_copy_right();
			ati_mm_write(W218X_MEM_EXT_TIMING_CNTL, reset);
		}
		uint32_t short_us = elapsed_us[0];
		uint32_t long_us = elapsed_us[1];
		test_watchdog_reset();
		printf("# %s: %lu us with the smallest value, %lu us with the largest\n", FIELDS[i].name, short_us, long_us);
		if (!test_check("the data stay right", is_right))
			continue;
		if (FIELDS[i].effect == TIMING_SLOWER)
			test_check("the largest value is slower", long_us > short_us * 103 / 100);
		if (FIELDS[i].effect == TIMING_NONE)
			test_check("both take the same time", test_u32_in_interval(long_us, short_us * 99 / 100,
				short_us * 101 / 100));
	}
}

static void test_sdram_interface(void) {
	test_category("SDRAM interface: values that keep the data right");
	static const struct {
		const char *name;
		uint32_t reg;
		uint32_t mask;
		uint32_t working_values;
	} FIELDS[] = {
		{ "MEM_WDOE_CNTL", W218X_MEM_EXT_CNTL, W218X_MEM_EXT_CNTL_MEM_WDOE_CNTL, 0x02 },
		{ "MEM_EXT_CNTL.UNK7", W218X_MEM_EXT_CNTL, W218X_MEM_EXT_CNTL_UNK7, 0x01 },
		{ "MEM_EXT_CNTL.UNK22", W218X_MEM_EXT_CNTL, W218X_MEM_EXT_CNTL_UNK22, 0x33 },
		{ "MEM_TRISTATE_MCK", W218X_MEM_EXT_CNTL, W218X_MEM_EXT_CNTL_MEM_TRISTATE_MCK, 0x01 },
		{ "MEM_TRISTATE_MCKE", W218X_MEM_EXT_CNTL, W218X_MEM_EXT_CNTL_MEM_TRISTATE_MCKE, 0x01 },
		{ "MEM_READ_LATENCY", W218X_MEM_SDRAM_MODE_REG, W218X_MEM_SDRAM_MODE_REG_MEM_READ_LATENCY, 0x01 },
		{ "MEM_SCHMEN_LATENCY", W218X_MEM_SDRAM_MODE_REG, W218X_MEM_SDRAM_MODE_REG_MEM_SCHMEN_LATENCY, 0x0B },
		{ "MEM_CAS_LATENCY", W218X_MEM_SDRAM_MODE_REG, W218X_MEM_SDRAM_MODE_REG_MEM_CAS_LATENCY, 0x09 },
		{ "MEM_SCHMEN_EXTEND", W218X_MEM_SDRAM_MODE_REG, W218X_MEM_SDRAM_MODE_REG_MEM_SCHMEN_EXTEND, 0x02 },
		{ "DATA_BUS_32BIT", W218X_MEM_SDRAM_MODE_REG, W218X_MEM_SDRAM_MODE_REG_DATA_BUS_32BIT, 0x03 },
		{ "MC_EXT_BLK_CNTL.UNK0", W218X_MC_EXT_BLK_CNTL, W218X_MC_EXT_BLK_CNTL_UNK0, 0x01 },
		{ "EXT_MEM_CFG24", W218X_MC_EXT_BLK_CNTL, W218X_MC_EXT_BLK_CNTL_EXT_MEM_CFG24, 0x03 },
		{ "MC_EXT_BLK_CNTL.UNK25", W218X_MC_EXT_BLK_CNTL, W218X_MC_EXT_BLK_CNTL_UNK25, 0x01 },
		{ "MEM_PAGE_TIMER", W218X_MEM_EXT_CNTL, PAGE_TIMER_LOW_BITS, 0xFFFF },
		{ "MEM_HW_POWER_DOWN_EN", W218X_MEM_EXT_CNTL, W218X_MEM_EXT_CNTL_MEM_HW_POWER_DOWN_EN, 0x03 },
		{ "MEM_REFRESH_DIS", W218X_MEM_EXT_TIMING_CNTL, W218X_MEM_EXT_TIMING_CNTL_MEM_REFRESH_DIS, 0x03 },
		{ "MMREG_1CC.UNK0", W218X_MMREG_1CC, MMREG_1CC_UNK0_LOW_BITS, 0xFFFFFFFF },
		{ "MMREG_1CC.UNK8", W218X_MMREG_1CC, MMREG_1CC_UNK8_MIDDLE_BITS, 0xFFFFFFFF },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(FIELDS); i++) {
		uint32_t lowest_bit = FIELDS[i].mask & (~FIELDS[i].mask + 1);
		uint32_t working_values = 0;
		for (uint32_t value = 0; value <= FIELDS[i].mask / lowest_bit; value++) {
			ati_soft_reset();
			ati_sdram_start();
			clear_images();
			ati_mm_update(FIELDS[i].reg, FIELDS[i].mask, value * lowest_bit);
			write_image();
			uint32_t elapsed_us;
			bool is_right = run_sdram_copy(&elapsed_us) && is_copy_right();
			working_values |= is_right ? BIT(value) : 0;
			test_watchdog_reset();
		}
		test_eq_u32(FIELDS[i].name, FIELDS[i].working_values, working_values);
	}
}

static void test_sdram_layout(void) {
	test_category("Fields that move the data in the SDRAM");
	static const struct {
		const char *name;
		uint32_t reg;
		uint32_t bit;
	} FIELDS[] = {
		{ "DATA_BUS_32BIT", W218X_MEM_SDRAM_MODE_REG, W218X_MEM_SDRAM_MODE_REG_DATA_BUS_32BIT },
		{ "EXT_MEM_CFG24", W218X_MC_EXT_BLK_CNTL, W218X_MC_EXT_BLK_CNTL_EXT_MEM_CFG24 },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(FIELDS); i++) {
		uint32_t elapsed_us;
		ati_soft_reset();
		ati_sdram_start();
		write_image();
		ati_mm_update(FIELDS[i].reg, FIELDS[i].bit, 0);
		printf("# %s\n", FIELDS[i].name);
		test_check("the copy finishes without the bit", run_sdram_copy(&elapsed_us));
		test_check("but the old data are elsewhere", !is_copy_right());
	}
}

static void test_sdram_speed(void) {
	test_category("MMREG_1CC: speed of the SDRAM");
	if (test_is_qemu()) {
		test_skip("MMREG_1CC.UNK24", "requires the access times of the SDRAM");
		return;
	}
	uint32_t elapsed_us[SPEED_VALUES + 1] = { 0 };
	ati_soft_reset();
	ati_sdram_start();
	bool is_right = true;
	for (uint32_t i = 0; i < ARRAY_SIZE(elapsed_us); i++) {
		uint32_t value = W218X_MMREG_1CC_UNK31;
		if (i < SPEED_VALUES)
			value = i << W218X_MMREG_1CC_UNK24_SHIFT;
		clear_images();
		write_image();
		ati_mm_update(W218X_MMREG_1CC, W218X_MMREG_1CC_UNK24, value);
		is_right &= run_sdram_copy(&elapsed_us[i]) && is_copy_right();
		printf("# MMREG_1CC %08lX: %lu us\n", ati_mm_read(W218X_MMREG_1CC), elapsed_us[i]);
	}
	if (!test_check("the data stay right", is_right))
		return;
	test_check("UNK24 0 to 3 make the copy faster", elapsed_us[0] > elapsed_us[1] && elapsed_us[1] > elapsed_us[2] &&
		elapsed_us[2] > elapsed_us[3]);
	test_check("0 is about three times slower than 3", elapsed_us[0] > elapsed_us[3] * 5 / 2);
	test_check("UNK31 makes it faster than UNK24 0", elapsed_us[SPEED_VALUES] < elapsed_us[0] / 2);
}

int main(void) {
	test_start("ATI W218x memory controller");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	test_unmapped();
	test_sram_location();
	test_sdram_location();
	test_sdram_geometry();
	test_sdram_retention();
	test_sdram_timing();
	test_sdram_interface();
	test_sdram_layout();
	test_sdram_speed();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
