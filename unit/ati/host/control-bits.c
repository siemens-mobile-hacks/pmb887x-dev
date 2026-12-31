#include <pmb887x.h>

#include "ati/common/2d-engine.h"
#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "test.h"

#define SRAM_AREA 0x110000U
#define SURFACE 0x112000U
#define PITCH 32U
#define COLOR 0xF00FU
#define COLOR_PAIR ((COLOR << 16) | COLOR)
#define AREA_WORDS 64U
#define PATTERN_MULTIPLIER 0x9E3779B1U
#define HALFWORD_PAIR 0xDEADBEEFU
#define ABSENT_I2C_ADDRESS 0x42U
#define TIMER_PERIOD 99U
#define RUN_US 1000U
#define IDLE_TIMEOUT_US 5000U
#define I2C_TIMEOUT_US 100000U
#define I2C_PRESCALE 0x0202U
#define FRAME_US 40000U
#define RESET_BITS 23U
#define REGISTER_BITS 32U

enum failure {
	FAILURE_SRAM = 1 << 0,
	FAILURE_SDRAM = 1 << 1,
	FAILURE_REGISTER = 1 << 2,
	FAILURE_HALFWORDS = 1 << 3,
	FAILURE_FILL = 1 << 4,
	FAILURE_CRTC = 1 << 5,
	FAILURE_TIMER = 1 << 6,
	FAILURE_I2C = 1 << 7,
	FAILURE_SILENCE = 1 << 8,
};

#define SILENT_FROM_START (FAILURE_SRAM | FAILURE_SILENCE)

struct check {
	enum failure failure;
	bool (*is_working)(void);
};

static uint32_t get_pattern(uint32_t index) {
	return (index + 1) * PATTERN_MULTIPLIER;
}

static bool is_area_working(uint32_t base) {
	for (uint32_t i = 0; i < AREA_WORDS; i++)
		ati_write32(base + i * sizeof(uint32_t), get_pattern(i));
	for (uint32_t i = 0; i < AREA_WORDS; i++) {
		uint32_t value;
		if (!ati_read32(base + i * sizeof(uint32_t), &value) || value != get_pattern(i))
			return false;
	}
	return true;
}

static bool is_sram_working(void) {
	return is_area_working(SRAM_AREA);
}

static bool is_sdram_working(void) {
	return is_area_working(ATI_SDRAM_BASE);
}

static bool is_register_working(void) {
	uint32_t value;
	ati_mm_write(W218X_SCRATCH_REG0, get_pattern(0));
	return ati_read32(ATI_MM_BASE + W218X_SCRATCH_REG0, &value) && value == get_pattern(0);
}

static bool is_halfword_write_working(void) {
	uint32_t value;
	ati_address_write(W218X_HOST_INDEX_BAM_DWORD, SRAM_AREA);
	MMIO16(ati_board_data_window) = HALFWORD_PAIR & 0xFFFF;
	MMIO16(ati_board_data_window + 2) = HALFWORD_PAIR >> 16;
	return ati_read32(SRAM_AREA, &value) && value == HALFWORD_PAIR;
}

static bool is_fill_working(void) {
	ati_write32(SURFACE, 0);
	ati_2d_patcopy_start(GMC_SOLID_FILL_16BPP, SURFACE, PITCH, COLOR, 2, 1);
	return ati_engine_wait_idle(stopwatch_get(), IDLE_TIMEOUT_US) && ati_read(SURFACE) == COLOR_PAIR;
}

static bool is_crtc_running(void) {
	uint32_t line = ati_mm_read(W218X_GEN_STATUS) & W218X_GEN_STATUS_LINE;
	stopwatch_t started = stopwatch_get();
	while (stopwatch_elapsed_us(started) < RUN_US) {
		if ((ati_mm_read(W218X_GEN_STATUS) & W218X_GEN_STATUS_LINE) != line)
			return true;
	}
	return false;
}

static bool is_timer_running(void) {
	uint32_t count = ati_mm_read(W218X_TIMER_COUNT);
	stopwatch_usleep(RUN_US);
	return ati_mm_read(W218X_TIMER_COUNT) != count;
}

static bool is_i2c_ending(void) {
	const uint32_t status = W218X_I2C_CNTL_0_I2C_DONE | W218X_I2C_CNTL_0_I2C_NACK | W218X_I2C_CNTL_0_I2C_HALT;
	uint32_t control = W218X_I2C_CNTL_0_I2C_DRIVE_EN | W218X_I2C_CNTL_0_I2C_DRIVE_SEL |
		(I2C_PRESCALE << W218X_I2C_CNTL_0_I2C_PRESCALE_SHIFT);
	ati_mm_write(W218X_I2C_CNTL_0, control | W218X_I2C_CNTL_0_I2C_SOFT_RST | status);
	ati_mm_write(W218X_I2C_CNTL_0, control | status);
	ati_mm_write(W218X_I2C_DATA, ABSENT_I2C_ADDRESS);
	ati_mm_write(W218X_I2C_DATA, 0);
	ati_mm_write(W218X_I2C_CNTL_1, 1 | (1 << W218X_I2C_CNTL_1_I2C_ADDR_COUNT_SHIFT) |
		(1 << W218X_I2C_CNTL_1_I2C_TIME_LIMIT_SHIFT));
	ati_mm_write(W218X_I2C_CNTL_0, control | W218X_I2C_CNTL_0_I2C_START | W218X_I2C_CNTL_0_I2C_STOP |
		W218X_I2C_CNTL_0_I2C_GO);
	stopwatch_t started = stopwatch_get();
	while ((ati_mm_read(W218X_I2C_CNTL_0) & W218X_I2C_CNTL_0_I2C_GO) != 0) {
		if (stopwatch_elapsed_us(started) > I2C_TIMEOUT_US)
			return false;
	}
	return true;
}

static bool is_chip_answering(void) {
	uint32_t id;
	return ati_read32(ATI_MM_BASE + W218X_CHIP_ID, &id) && id == ATI_CHIP_ID;
}

static uint32_t find_failures(void) {
	static const struct check CHECKS[] = {
		{ FAILURE_SRAM, is_sram_working },
		{ FAILURE_SDRAM, is_sdram_working },
		{ FAILURE_REGISTER, is_register_working },
		{ FAILURE_HALFWORDS, is_halfword_write_working },
		{ FAILURE_FILL, is_fill_working },
		{ FAILURE_CRTC, is_crtc_running },
		{ FAILURE_TIMER, is_timer_running },
		{ FAILURE_I2C, is_i2c_ending },
	};
	uint32_t failures = 0;
	uint32_t timeouts = ati_read_timeouts;
	test_watchdog_reset();
	for (uint32_t i = 0; i < ARRAY_SIZE(CHECKS); i++) {
		failures |= CHECKS[i].is_working() ? 0 : CHECKS[i].failure;
		bool is_chip_silent = ati_read_timeouts != timeouts;
		if (is_chip_silent)
			break;
	}
	if (!is_chip_answering())
		failures |= FAILURE_SILENCE;
	ati_read_timeouts = timeouts;
	return failures;
}

static void start_chip(void) {
	ati_power_on();
	ati_sdram_start();
	ati_crtc_start(W218X_GRAPHIC_CNTL_EN_CRTC | W218X_GRAPHIC_CNTL_UNK1);
	ati_mm_write(W218X_TIMER_PERIOD, TIMER_PERIOD);
	ati_mm_write(W218X_TIMER_CNTL, W218X_TIMER_CNTL_TIMER_EN);
}

static void test_held_resets(void) {
	test_category("Held bits of RBBM_SOFT_RESET");
	static const struct {
		const char *name;
		uint32_t bit;
		uint32_t held;
		uint32_t released;
	} CASES[] = {
		{ "SOFT_RESET_CP", W218X_RBBM_SOFT_RESET_SOFT_RESET_CP, FAILURE_REGISTER | FAILURE_SILENCE, SILENT_FROM_START },
		{ "SOFT_RESET_MC", W218X_RBBM_SOFT_RESET_SOFT_RESET_MC, SILENT_FROM_START, SILENT_FROM_START },
		{ "SOFT_RESET_I2C", W218X_RBBM_SOFT_RESET_SOFT_RESET_I2C, FAILURE_SILENCE, SILENT_FROM_START },
		{ "SOFT_RESET_E2", W218X_RBBM_SOFT_RESET_SOFT_RESET_E2, FAILURE_FILL, 0 },
		{ "SOFT_RESET_DISP", W218X_RBBM_SOFT_RESET_SOFT_RESET_DISP, FAILURE_CRTC, 0 },
	};
	uint32_t other_bits = (BIT(RESET_BITS) - 1) & ~W218X_RBBM_SOFT_RESET_SOFT_RESET_HI;
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		printf("# %s\n", CASES[i].name);
		start_chip();
		ati_mm_write(W218X_RBBM_SOFT_RESET, CASES[i].bit);
		test_eq_u32("what stops while it is held", CASES[i].held, find_failures());
		ati_mm_write(W218X_RBBM_SOFT_RESET, 0);
		test_eq_u32("and after the release", CASES[i].released, find_failures());
		other_bits &= ~CASES[i].bit;
	}
	uint32_t effective = 0;
	for (uint32_t bit = 0; bit < RESET_BITS; bit++) {
		if ((other_bits & BIT(bit)) == 0)
			continue;
		start_chip();
		ati_mm_write(W218X_RBBM_SOFT_RESET, BIT(bit));
		effective |= find_failures() != 0 ? BIT(bit) : 0;
	}
	test_eq_u32("the other bits stop none of these blocks", 0, effective);
}

static void test_debug_bits(void) {
	test_category("Single bits of the debug registers");
	static const struct {
		const char *name;
		uint32_t offset;
		uint32_t bits;
		uint32_t effective;
	} REGISTERS[] = {
		{ "MEM_ARB", W218X_MEM_ARB, 10, 0 },
		{ "MC_BIST_CNTL", W218X_MC_BIST_CNTL, 23, 0 },
		{ "CIF_WRITE_DBG", W218X_CIF_WRITE_DBG, REGISTER_BITS, 0 },
		{ "CIF_CNTL_DBG", W218X_CIF_CNTL_DBG, REGISTER_BITS, 0 },
		{ "CIF_READ_DBG", W218X_CIF_READ_DBG, REGISTER_BITS, W218X_CIF_READ_DBG_EN_INVALIDATE_BY_DW_ADDR_CHANGED },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(REGISTERS); i++) {
		uint32_t effective = 0;
		for (uint32_t bit = 0; bit < REGISTERS[i].bits; bit++) {
			start_chip();
			ati_mm_write(REGISTERS[i].offset, ati_mm_read(REGISTERS[i].offset) ^ BIT(bit));
			effective |= find_failures() != 0 ? BIT(bit) : 0;
		}
		test_eq_u32(REGISTERS[i].name, REGISTERS[i].effective, effective);
	}
}

/* The CPU interface has one read buffer for the even and one for the odd dwords. */
static void test_read_invalidation(void) {
	test_category("CIF_READ_DBG.EN_INVALIDATE_BY_DW_ADDR_CHANGED");
	uint32_t timeouts = ati_read_timeouts;
	uint32_t value;
	start_chip();
	ati_write32(SRAM_AREA + 8, 0);
	ati_mm_update(W218X_CIF_READ_DBG, 0, W218X_CIF_READ_DBG_EN_INVALIDATE_BY_DW_ADDR_CHANGED);
	test_check("an even dword is read", ati_read32(SRAM_AREA, &value));
	test_check("the same dword is read again", ati_read32(SRAM_AREA, &value));
	test_check("an odd dword is read", ati_read32(SRAM_AREA + 4, &value));
	test_check("another even dword is read after the odd one", ati_read32(SRAM_AREA + 8, &value));
	test_check("a second even dword in a row gets no answer", !ati_read32(SRAM_AREA, &value));
	test_check("no later read gets an answer", !ati_read32(SRAM_AREA + 4, &value));
	ati_write32(SRAM_AREA + 8, HALFWORD_PAIR);
	ati_soft_reset();
	test_check("a write goes on", ati_read32(SRAM_AREA + 8, &value) && value == HALFWORD_PAIR);
	ati_read_timeouts = timeouts;
}

static uint32_t write_interrupted_dword(void) {
	ati_write32(SRAM_AREA, 0);
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_CRTC_VBLANK_STAT);
	ati_address_write(W218X_HOST_INDEX_BAM_DWORD, SRAM_AREA);
	MMIO16(ati_board_data_window) = HALFWORD_PAIR & 0xFFFF;
	stopwatch_usleep_wd(FRAME_US);
	MMIO16(ati_board_data_window + 2) = HALFWORD_PAIR >> 16;
	test_check("an interrupt comes between the halves",
		(ati_mm_read(W218X_GEN_INT_STATUS) & W218X_GEN_INT_STATUS_CRTC_VBLANK_STAT) != 0);
	return ati_read(SRAM_AREA);
}

static void test_pending_access(void) {
	test_category("CIF_CNTL_DBG.EN_INT_TO_RST_PENDING_ACCESS");
	start_chip();
	ati_mm_write(W218X_GEN_INT_CNTL, W218X_GEN_INT_CNTL_CRTC_VBLANK_INT_EN);
	test_eq_u32("without the bit the dword is whole", HALFWORD_PAIR, write_interrupted_dword());
	ati_mm_update(W218X_CIF_CNTL_DBG, 0, W218X_CIF_CNTL_DBG_EN_INT_TO_RST_PENDING_ACCESS);
	test_eq_u32("with the bit too", HALFWORD_PAIR, write_interrupted_dword());
}

static void test_effective_bits(void) {
	test_category("Bits that stop one block");
	static const struct {
		const char *name;
		uint32_t offset;
		uint32_t bit;
		uint32_t failures;
	} CASES[] = {
		{ "MMREG_23E8 bit 3: the 2D engine writes nothing", W218X_MMREG_23E8,
			2U << W218X_MMREG_23E8_UNK2_SHIFT, FAILURE_FILL },
		{ "CIF_PF_CNTL bit 30: host reads of the memory return a wrong word", W218X_CIF_PF_CNTL,
			1U << W218X_CIF_PF_CNTL_CIF_SPARE_6_R_SHIFT,
			FAILURE_SRAM | FAILURE_SDRAM | FAILURE_HALFWORDS | FAILURE_FILL },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		start_chip();
		ati_mm_update(CASES[i].offset, 0, CASES[i].bit);
		test_eq_u32(CASES[i].name, CASES[i].failures, find_failures());
		ati_mm_update(CASES[i].offset, CASES[i].bit, 0);
		test_eq_u32("every block works without the bit", 0, find_failures());
	}
}

static void test_strap_write(void) {
	test_category("STRAPS.UNK28");
	uint32_t id;
	start_chip();
	uint32_t timeouts = ati_read_timeouts;
	ati_mm_write(W218X_STRAPS, W218X_STRAPS_UNK28);
	test_check("a written 1 silences the chip", !is_chip_answering());
	ati_soft_reset();
	test_check("CFG_STATUS.SOFT_RESET does not bring it back", !ati_read32(ATI_MM_BASE + W218X_CHIP_ID, &id));
	test_check("a power-up does", ati_power_on() && is_chip_answering());
	ati_read_timeouts = timeouts;
}

int main(void) {
	test_start("ATI W218x control bits");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	start_chip();
	if (!test_eq_u32("every block works at reset", 0, find_failures()))
		return test_finish();
	test_held_resets();
	test_debug_bits();
	test_read_invalidation();
	test_pending_access();
	test_effective_bits();
	test_strap_write();
	test_check("no other read timed out", ati_read_timeouts == 0);
	return test_finish();
}
