#include <pmb887x.h>

#include "ati/common/2d-engine.h"
#include "ati/common/ati.h"
#include "test.h"

#define SURFACE 0x110000U
#define PITCH 32U
#define COLOR 0xF00FU
#define COLOR_PAIR ((COLOR << 16) | COLOR)
#define PULSE_US 100U
#define IDLE_TIMEOUT_US 10000U
#define RESET_BITS 23U
#define BRUSH_WITHOUT_ENGINE (3U << W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE_SHIFT)
#define LONG_SIDE 1000U

struct kept_register {
	const char *name;
	uint32_t offset;
	uint32_t value;
};

struct busy_case {
	const char *name;
	uint32_t gmc;
	uint32_t width;
	uint32_t height;
};

static const struct kept_register KEPT_REGISTERS[] = {
	{ "GRAPHIC_OFFSET", W218X_GRAPHIC_OFFSET, 0x00020020 },
	{ "OV1_BUF0_Y_PNTR", W218X_OV1_BUF0_Y_PNTR, 0x00020020 },
	{ "CURSOR1_OFFSET", W218X_CURSOR1_OFFSET, 0x00020020 },
	{ "GAMMA_SLOPE", W218X_GAMMA_SLOPE, 0x00020022 },
	{ "VIP_H_WINDOW", W218X_VIP_H_WINDOW, 0x00200020 },
	{ "RTDMA_VIP_BUF0_Y_PNTR", W218X_RTDMA_VIP_BUF0_Y_PNTR, 0x00020020 },
	{ "RTDMA_VP_WR_BUF_PITCH", W218X_RTDMA_VP_WR_BUF_PITCH, 0x00000020 },
	{ "JM_IMAGE_CNTRL", W218X_JM_IMAGE_CNTRL, 0x00200020 },
	{ "DST_OFFSET", W218X_DST_OFFSET, 0x00020020 },
	{ "DP_BRUSH_FRGD_CLR", W218X_DP_BRUSH_FRGD_CLR, 0x00020022 },
	{ "SCRATCH_REG0", W218X_SCRATCH_REG0, 0x00020022 },
	{ "GEN_INT_CNTL", W218X_GEN_INT_CNTL, W218X_GEN_INT_CNTL_CRTC_VLINE_INT_EN },
	{ "FLASH_TICK", W218X_FLASH_TICK, 0x00000022 },
};

static void pulse_reset(uint32_t mask) {
	ati_mm_update(W218X_RBBM_SOFT_RESET, 0, mask);
	stopwatch_usleep_wd(PULSE_US);
	ati_mm_update(W218X_RBBM_SOFT_RESET, mask, 0);
	stopwatch_usleep_wd(PULSE_US);
}

static bool is_engine_idle(void) {
	return ati_engine_wait_idle(stopwatch_get(), IDLE_TIMEOUT_US);
}

static bool is_fill_working(void) {
	ati_write32(SURFACE, 0);
	ati_2d_patcopy_start(GMC_SOLID_FILL_16BPP, SURFACE, PITCH, COLOR, 2, 1);
	return is_engine_idle() && ati_read(SURFACE) == COLOR_PAIR;
}

static void test_registers(void) {
	test_category("Registers");
	uint32_t changes = 0;
	for (uint32_t bit = 0; bit < RESET_BITS; bit++) {
		if (BIT(bit) == W218X_RBBM_SOFT_RESET_SOFT_RESET_HI)
			continue;
		for (uint32_t i = 0; i < ARRAY_SIZE(KEPT_REGISTERS); i++)
			ati_mm_write(KEPT_REGISTERS[i].offset, KEPT_REGISTERS[i].value);
		pulse_reset(BIT(bit));
		for (uint32_t i = 0; i < ARRAY_SIZE(KEPT_REGISTERS); i++) {
			uint32_t value = ati_mm_read(KEPT_REGISTERS[i].offset);
			if (value == KEPT_REGISTERS[i].value)
				continue;
			printf("# bit %lu changes %s to 0x%08lX\n", bit, KEPT_REGISTERS[i].name, value);
			changes++;
		}
	}
	test_eq_u32("the block resets keep the registers of every block", 0, changes);
	ati_mm_write(W218X_GEN_INT_CNTL, 0);
}

static void test_engine(void) {
	test_category("2D engine");
	static const struct busy_case CASES[] = {
		{ "an operation without its host data",
			(GMC_SRCCOPY_16BPP & ~W218X_DP_GUI_MASTER_CNTL_GMC_DP_SRC_SOURCE) |
				W218X_DP_GUI_MASTER_CNTL_GMC_DP_SRC_SOURCE_HOSTDATA_BIT, 16, 2 },
		{ "a long fill", GMC_SOLID_FILL_16BPP, LONG_SIDE, LONG_SIDE },
		{ "a brush datatype that hangs the engine",
			(GMC_SOLID_FILL_16BPP & ~W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE) | BRUSH_WITHOUT_ENGINE, 16, 2 },
	};
	uint32_t other_resets = (BIT(RESET_BITS) - 1) &
		~(W218X_RBBM_SOFT_RESET_SOFT_RESET_HI | W218X_RBBM_SOFT_RESET_SOFT_RESET_E2);
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		char name[96];
		ati_2d_patcopy_start(CASES[i].gmc, SURFACE, PITCH, COLOR, CASES[i].width, CASES[i].height);
		bool is_busy = !is_engine_idle();
		for (uint32_t bit = 0; bit < RESET_BITS; bit++) {
			if (other_resets & BIT(bit))
				pulse_reset(BIT(bit));
		}
		uint32_t active = W218X_RBBM_STATUS_GUI_ACTIVE | W218X_RBBM_STATUS_E2_BUSY;
		is_busy &= (ati_mm_read(W218X_RBBM_STATUS) & active) == active;
		snprintf(name, sizeof(name), "%s: the other resets do not end it", CASES[i].name);
		test_check(name, is_busy);

		ati_mm_update(W218X_RBBM_SOFT_RESET, 0, W218X_RBBM_SOFT_RESET_SOFT_RESET_E2);
		bool is_idle = (ati_mm_read(W218X_RBBM_STATUS) & active) == 0;
		ati_mm_update(W218X_RBBM_SOFT_RESET, W218X_RBBM_SOFT_RESET_SOFT_RESET_E2, 0);
		snprintf(name, sizeof(name), "%s: SOFT_RESET_E2 ends it at once and the next fill works", CASES[i].name);
		test_check(name, is_idle && is_fill_working());
		test_watchdog_reset();
	}
}

static bool is_chip_answering(void) {
	return ati_mm_read(W218X_CHIP_ID) == ATI_CHIP_ID;
}

static void test_host_interface(void) {
	test_category("SOFT_RESET_HI");
	const uint32_t cp = W218X_RBBM_SOFT_RESET_SOFT_RESET_CP;
	const uint32_t hi = W218X_RBBM_SOFT_RESET_SOFT_RESET_HI;

	ati_soft_reset();
	ati_mm_write(W218X_SCRATCH_REG0, COLOR_PAIR);
	pulse_reset(hi);
	test_check("the chip answers after a pulse", is_chip_answering());
	test_eq_u32("a pulse keeps the registers", COLOR_PAIR, ati_mm_read(W218X_SCRATCH_REG0));

	pulse_reset(cp | hi);
	test_eq_u32("a common pulse with SOFT_RESET_CP after it silences the chip", 0, ati_mm_read(W218X_CHIP_ID));

	ati_soft_reset();
	pulse_reset(cp | hi);
	test_check("the chip answers when the common pulse is the first one", is_chip_answering());

	ati_soft_reset();
	pulse_reset(cp);
	test_check("the chip answers after SOFT_RESET_CP", is_chip_answering());
	test_check("a 2D fill works after SOFT_RESET_CP", is_fill_working());
	pulse_reset(hi);
	test_check("the chip answers when a 2D fill runs between SOFT_RESET_CP and SOFT_RESET_HI", is_chip_answering());

	ati_soft_reset();
	pulse_reset(cp);
	pulse_reset(hi);
	test_eq_u32("SOFT_RESET_HI right after SOFT_RESET_CP silences the chip", 0, ati_mm_read(W218X_CHIP_ID));
	ati_soft_reset();
	test_check("CFG_STATUS.SOFT_RESET brings the chip back", is_chip_answering());
}

int main(void) {
	test_start("ATI W218x block soft resets");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	test_registers();
	test_engine();
	test_host_interface();
	return test_finish();
}
