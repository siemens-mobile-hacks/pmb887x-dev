#include <pmb887x.h>

#include "ati/common/2d-engine.h"
#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "ati/common/cp.h"
#include "test.h"

#define SURFACE 0x110000U
#define COPY_SOURCE 0x100000U
#define SURFACE_PITCH 256U
#define ENGINE_TIMEOUT_US 200000U
/* Measured on a C81: status reads advance a read; polls closer than 13 us can need one or two more. */
#define READ_STATUS_POLLS 4U
#define STATUS_POLL_GAP_US 20U
#define RD_DATA_RDY_POLLS_MAX 1000U
#define FILL_PS_PER_PIXEL 47000U
#define COPY_PS_PER_PIXEL 95000U
#define E2_ADD_PS_PER_PIXEL 103000U
#define SCLK_XTAL_DIV_9 (8U << W218X_SCLK_CNTL_SCLK_POST_DIV_SLOW_SHIFT)
#define SCLK_PLL2_DIV_9 (W218X_SCLK_CNTL_SCLK_SRC_SEL_PLL2 | (8U << W218X_SCLK_CNTL_SCLK_POST_DIV_FAST_SHIFT))
#define SCLK_PLL2_DIV_16 (W218X_SCLK_CNTL_SCLK_SRC_SEL_PLL2 | (15U << W218X_SCLK_CNTL_SCLK_POST_DIV_FAST_SHIFT))
#define PLL2_START_US 2000U
#define POWER_FAST_ON_ACTIVITY \
	(W218X_PWRMGT_CNTL_PWM_ENABLE | (1 << W218X_PWRMGT_CNTL_PWM_MODE_REQ_SHIFT) | \
		(1 << W218X_PWRMGT_CNTL_PWM_WAKEUP_COND_SHIFT) | W218X_PWRMGT_CNTL_PWM_FAST_NOML_HW_EN | \
		W218X_PWRMGT_CNTL_PWM_NOML_FAST_HW_EN | W218X_PWRMGT_CNTL_PWM_NOML_FAST_COND_ACTIVITY | \
		W218X_PWRMGT_CNTL_PWM_IDLE_TIMER)
#define E2_UNITY_INCREMENT \
	((0x1000U << W218X_SRC_INC_SRC_XINC_SHIFT) | (0x1000U << W218X_SRC_INC_SRC_YINC_SHIFT))
#define E2_GLOBAL_ALPHA_HALF 0x080808U
#define E2_SRC2_NEXT_ROW 4U
#define E2_DOWNSCALE_PS_PER_PIXEL 227000U
#define E2_HALF_INCREMENT \
	((0x0800U << W218X_SRC_INC_SRC_XINC_SHIFT) | (0x0800U << W218X_SRC_INC_SRC_YINC_SHIFT))
#define E2_DOUBLE_INCREMENT \
	((0x2000U << W218X_SRC_INC_SRC_XINC_SHIFT) | (0x2000U << W218X_SRC_INC_SRC_YINC_SHIFT))
#define E2_QUARTER_INCREMENT \
	((0x0400U << W218X_SRC_INC_SRC_XINC_SHIFT) | (0x0400U << W218X_SRC_INC_SRC_YINC_SHIFT))
#define E2_ONE_AND_HALF_INCREMENT \
	((0x1800U << W218X_SRC_INC_SRC_XINC_SHIFT) | (0x1800U << W218X_SRC_INC_SRC_YINC_SHIFT))
#define E2_ONE_AND_HALF_DOWNSCALE_PS_PER_PIXEL 165000U
#define E2_DATATYPE \
	(W218X_DP_DATATYPE_DP_DST_DATATYPE_BPP16_565 | \
		W218X_DP_DATATYPE_DP_BRUSH_DATATYPE_NONE | \
		W218X_DP_DATATYPE_DP_SRC2_TYPE | \
		W218X_DP_DATATYPE_DP_SRC2_DATATYPE_COLOR_SAME_AS_DST | \
		W218X_DP_DATATYPE_DP_SRC_DATATYPE_COLOR_SAME_AS_DST)
#define CP_TIMEOUT_US 200000U
#define CP_SHORT_DWORDS 1000UL
#define CP_LONG_DWORDS 4000UL
#define CP_REPEATS 5UL
#define CP_NS_PER_DWORD 127U
#define ME_ROUTINE 0x20U
#define ME_EXTRA_INSNS 8U
#define ME_PACKETS 1500U
#define ME_NS_PER_INSN 97U


struct fill_size {
	uint32_t width;
	uint32_t height;
};

static const struct fill_size FILL_SIZES[] = {
	{ 256, 32 },
	{ 256, 64 },
	{ 256, 128 },
};

struct engine_params {
	uint32_t e2_datatype;
	uint32_t e2_increment;
};

static const struct engine_params E2_UNITY = { E2_DATATYPE, E2_UNITY_INCREMENT };

static void engine_configure_fill(
	const struct fill_size *_size __attribute__((unused)),
	const struct engine_params *_params __attribute__((unused))
) {
	ati_mm_write(W218X_DP_GUI_MASTER_CNTL, GMC_SOLID_FILL_16BPP);
	ati_mm_write(W218X_DP_BRUSH_FRGD_CLR, 0x5555);
	ati_mm_write(W218X_DP_MIX, DP_MIX_PATCOPY);
}

static void engine_configure_copy(
	const struct fill_size *_size __attribute__((unused)),
	const struct engine_params *_params __attribute__((unused))
) {
	ati_mm_write(W218X_SRC_OFFSET, COPY_SOURCE);
	ati_mm_write(W218X_SRC_PITCH, SURFACE_PITCH);
	ati_mm_write(W218X_DP_GUI_MASTER_CNTL, GMC_SRCCOPY_16BPP);
	ati_mm_write(W218X_SRC_X_Y, 0);
}

static void e2_configure(
	const struct fill_size *size,
	const struct engine_params *params,
	uint32_t e2_arithmetic_cntl
) {
	ati_mm_write(W218X_DP_GUI_MASTER_CNTL, GMC_SRCCOPY_16BPP | W218X_DP_GUI_MASTER_CNTL_GMC_DP_OP);
	ati_mm_write(W218X_DP_DATATYPE, params->e2_datatype);
	ati_mm_write(W218X_DP_MIX, W218X_DP_MIX_DP_OP | (ROP3_SRCCOPY << W218X_DP_MIX_DP_ROP3_SHIFT) |
		W218X_DP_MIX_DP_SRC2_SOURCE_MEM_RECTANGULAR | W218X_DP_MIX_DP_SRC_SOURCE_MEM_RECTANGULAR);
	ati_mm_write(W218X_E2_ARITHMETIC_CNTL, e2_arithmetic_cntl);
	ati_mm_write(W218X_GLOBAL_ALPHA, E2_GLOBAL_ALPHA_HALF);
	ati_mm_write(W218X_SRC2_PITCH, SURFACE_PITCH);
	ati_mm_write(W218X_SRC2_OFFSET, COPY_SOURCE);
	ati_mm_write(W218X_SRC2_X_Y, 0);
	ati_mm_write(W218X_SRC2_WIDTH, size->width);
	ati_mm_write(W218X_SRC2_HEIGHT, size->height);
	ati_mm_write(W218X_SRC2_INC, params->e2_increment);
	ati_mm_write(W218X_SRC_PITCH, SURFACE_PITCH);
	ati_mm_write(W218X_SRC_OFFSET, COPY_SOURCE);
	ati_mm_write(W218X_SRC_X_Y, 0);
	ati_mm_write(W218X_SRC_WIDTH, size->width);
	ati_mm_write(W218X_SRC_HEIGHT, size->height);
	ati_mm_write(W218X_SRC_INC, params->e2_increment);
}

static void engine_configure_e2_add(const struct fill_size *size, const struct engine_params *params) {
	e2_configure(size, params, W218X_E2_ARITHMETIC_CNTL_OPCODE_SRC1_ADD_SRC2 | W218X_E2_ARITHMETIC_CNTL_CLAMP);
}

static void engine_configure_e2_blend(const struct fill_size *size, const struct engine_params *params) {
	uint32_t cntl = W218X_E2_ARITHMETIC_CNTL_OPCODE_DST_SADDBLEND_SRC2 | W218X_E2_ARITHMETIC_CNTL_SRCBLEND_GLOBALALPHA;
	e2_configure(size, params, cntl);
}

static void engine_configure_e2_scale(const struct fill_size *size, const struct engine_params *params) {
	e2_configure(size, params, W218X_E2_ARITHMETIC_CNTL_OPCODE_SCALE_SRC2 | W218X_E2_ARITHMETIC_CNTL_SRCBLEND_ZERO |
		W218X_E2_ARITHMETIC_CNTL_DSTBLEND_ZERO);
	ati_mm_write(W218X_SRC_WIDTH, size->width + 1);
	ati_mm_write(W218X_SRC2_WIDTH, size->width + 1);
	ati_mm_write(W218X_SRC2_X_Y, E2_SRC2_NEXT_ROW);
}

typedef void engine_configure_t(const struct fill_size *size, const struct engine_params *params);

static bool engine_execute(
	engine_configure_t *configure,
	const struct engine_params *params,
	const struct fill_size *size,
	uint32_t *elapsed_us
) {
	ati_mm_write(W218X_DST_OFFSET, SURFACE);
	ati_mm_write(W218X_DST_PITCH, SURFACE_PITCH);
	ati_mm_write(W218X_DP_CNTL, DP_CNTL_POSITIVE_X_Y);
	configure(size, params);
	ati_mm_write(W218X_DST_X_Y, 0);
	stopwatch_t started = stopwatch_get();
	ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(size->width, size->height));
	if (!ati_engine_wait_idle(started, ENGINE_TIMEOUT_US))
		return false;
	*elapsed_us = stopwatch_elapsed_us(started);
	return true;
}

static uint32_t engine_ps_per_pixel(
	const char *name,
	engine_configure_t *configure,
	const struct engine_params *params
) {
	uint32_t elapsed_us[ARRAY_SIZE(FILL_SIZES)] = { 0 };
	bool done = true;
	for (uint32_t i = 0; i < ARRAY_SIZE(FILL_SIZES); i++) {
		const struct fill_size *size = &FILL_SIZES[i];
		done &= engine_execute(configure, params, size, &elapsed_us[i]);
		printf("# %lux%lu %s: %lu us\n", size->width, size->height, name, elapsed_us[i]);
	}
	test_check("every operation completes", done);
	test_check("the time grows with the area", elapsed_us[2] > elapsed_us[1] && elapsed_us[1] > elapsed_us[0]);
	uint32_t first_pixels = FILL_SIZES[0].width * FILL_SIZES[0].height;
	uint32_t last_pixels = FILL_SIZES[2].width * FILL_SIZES[2].height;
	uint32_t slope_ps = (elapsed_us[2] - elapsed_us[0]) * 1000000ULL / (last_pixels - first_pixels);
	uint32_t latency_us = elapsed_us[0] - (uint64_t) first_pixels * slope_ps / 1000000;
	printf("# linear fit: %lu ps per pixel, %lu us start latency\n", slope_ps, latency_us);
	return slope_ps;
}

static void test_fill_time(void) {
	test_category("2D solid fill time at the reset clocks");
	ati_mm_write(W218X_DEFAULT_SC_BOTTOM_RIGHT, DEFAULT_SC_BOTTOM_RIGHT_MAX);
	uint32_t slope_ps = engine_ps_per_pixel("fill", engine_configure_fill, &E2_UNITY);
	test_check("a 16 bpp solid fill takes 47 ns per pixel +- 15% at the reset clocks",
		test_u32_in_interval(slope_ps, FILL_PS_PER_PIXEL * 85 / 100, FILL_PS_PER_PIXEL * 115 / 100));
}

static uint32_t copy_ps_per_pixel_with(uint32_t sclk_cntl) {
	ati_mm_update(W218X_SCLK_CNTL, W218X_SCLK_CNTL_SCLK_SRC_SEL | W218X_SCLK_CNTL_SCLK_POST_DIV_FAST |
		W218X_SCLK_CNTL_SCLK_POST_DIV_SLOW, sclk_cntl);
	return engine_ps_per_pixel("SRCCOPY", engine_configure_copy, &E2_UNITY);
}

static void test_sclk_dividers(void) {
	test_category("SCLK dividers");
	ati_pll2_start();
	stopwatch_usleep_wd(PLL2_START_US);
	uint32_t reset_ps = copy_ps_per_pixel_with(0);
	uint32_t xtal_div_9_ps = copy_ps_per_pixel_with(SCLK_XTAL_DIV_9);
	uint32_t pll2_div_9_ps = copy_ps_per_pixel_with(SCLK_PLL2_DIV_9);
	uint32_t pll2_div_16_ps = copy_ps_per_pixel_with(SCLK_PLL2_DIV_16);
	ati_mm_update(W218X_SCLK_CNTL, W218X_SCLK_CNTL_SCLK_SRC_SEL | W218X_SCLK_CNTL_SCLK_POST_DIV_FAST |
		W218X_SCLK_CNTL_SCLK_POST_DIV_SLOW, 0);
	test_check("SCLK_POST_DIV_SLOW 8 divides the reference clock by 9",
		test_u32_in_interval(xtal_div_9_ps, reset_ps * 80 / 10, reset_ps * 100 / 10));
	test_check("SCLK_POST_DIV_FAST 8 divides PLL2 by 9, 15 by 16",
		test_u32_in_interval(pll2_div_16_ps, pll2_div_9_ps * 16 / 9 * 90 / 100, pll2_div_9_ps * 16 / 9 * 110 / 100));
}

static void test_fast_mode_on_activity(void) {
	test_category("Automatic Fast mode");
	ati_pll2_start();
	stopwatch_usleep_wd(PLL2_START_US);
	uint32_t power = ati_mm_read(W218X_PWRMGT_CNTL);
	ati_mm_write(W218X_PWRMGT_CNTL, POWER_FAST_ON_ACTIVITY);
	uint32_t slow_div_ps = copy_ps_per_pixel_with(SCLK_XTAL_DIV_9);
	ati_mm_update(W218X_PWRMGT_CNTL_2, 0, W218X_PWRMGT_CNTL_2_SCLK_FREQ_CHANGE_ONLY_PLL_SRC);
	uint32_t fast_div_ps = copy_ps_per_pixel_with(SCLK_XTAL_DIV_9);
	ati_mm_read(W218X_SCRATCH_REG0);
	uint32_t mode = ati_cfg_read(W218X_CFG_STATUS) & W218X_CFG_STATUS_SYSTEM_PWM_MODE;
	ati_mm_update(W218X_PWRMGT_CNTL_2, W218X_PWRMGT_CNTL_2_SCLK_FREQ_CHANGE_ONLY_PLL_SRC, 0);
	ati_mm_write(W218X_PWRMGT_CNTL, power);
	ati_mm_update(W218X_SCLK_CNTL, W218X_SCLK_CNTL_SCLK_POST_DIV_SLOW, 0);
	test_eq_u32("PWM_NOML_FAST_HW_EN: activity switches the chip to Fast mode", 0, mode);
	test_check("SCLK_FREQ_CHANGE_ONLY_PLL_SRC switches SCLK from SCLK_POST_DIV_SLOW 8 to SCLK_POST_DIV_FAST 0",
		test_u32_in_interval(slow_div_ps, fast_div_ps * 80 / 10, fast_div_ps * 100 / 10));
}

static void test_copy_time(void) {
	test_category("2D copy time at the reset clocks");
	uint32_t slope_ps = engine_ps_per_pixel("SRCCOPY", engine_configure_copy, &E2_UNITY);
	test_check("a 16 bpp SRCCOPY takes 95 ns per pixel +- 15% at the reset clocks",
		test_u32_in_interval(slope_ps, COPY_PS_PER_PIXEL * 85 / 100, COPY_PS_PER_PIXEL * 115 / 100));
}

static void test_e2_time(void) {
	test_category("2D E2 time at the reset clocks");
	uint32_t datatype = ati_mm_read(W218X_DP_DATATYPE);
	static const struct engine_params E2_UP_2X = { E2_DATATYPE, E2_HALF_INCREMENT };
	static const struct engine_params E2_DOWN_2X = { E2_DATATYPE, E2_DOUBLE_INCREMENT };
	static const struct engine_params E2_UP_4X = { E2_DATATYPE, E2_QUARTER_INCREMENT };
	static const struct engine_params E2_DOWN_1_5X = { E2_DATATYPE, E2_ONE_AND_HALF_INCREMENT };
	uint32_t add_ps = engine_ps_per_pixel("E2 SRC1_ADD_SRC2", engine_configure_e2_add, &E2_UNITY);
	uint32_t blend_ps = engine_ps_per_pixel("E2 DST_SADDBLEND_SRC2", engine_configure_e2_blend, &E2_UNITY);
	uint32_t scale_ps = engine_ps_per_pixel("E2 SCALE_SRC2 1:1", engine_configure_e2_scale, &E2_UNITY);
	uint32_t up_ps = engine_ps_per_pixel("E2 SCALE_SRC2 2:1 up", engine_configure_e2_scale, &E2_UP_2X);
	uint32_t down_ps = engine_ps_per_pixel("E2 SCALE_SRC2 1:2 down", engine_configure_e2_scale, &E2_DOWN_2X);
	uint32_t up4_ps = engine_ps_per_pixel("E2 SCALE_SRC2 4:1 up", engine_configure_e2_scale, &E2_UP_4X);
	uint32_t down15_ps = engine_ps_per_pixel("E2 SCALE_SRC2 2:3 down", engine_configure_e2_scale, &E2_DOWN_1_5X);
	printf("# E2 per destination pixel: add %lu ps, blend %lu ps, scale 1:1 %lu ps, 2x up %lu ps, 4x up %lu ps, "
		"1.5x down %lu ps, 2x down %lu ps\n", add_ps, blend_ps, scale_ps, up_ps, up4_ps, down15_ps, down_ps);
	test_check("a 4x upscale takes 103 ns per destination pixel +- 15%, like every upscale",
		test_u32_in_interval(up4_ps, E2_ADD_PS_PER_PIXEL * 85 / 100, E2_ADD_PS_PER_PIXEL * 115 / 100));
	test_check("a 1.5x downscale takes 165 ns per destination pixel +- 15%",
		test_u32_in_interval(down15_ps, E2_ONE_AND_HALF_DOWNSCALE_PS_PER_PIXEL * 85 / 100,
			E2_ONE_AND_HALF_DOWNSCALE_PS_PER_PIXEL * 115 / 100));
	test_check("a 16 bpp E2 SRC1_ADD_SRC2 takes 103 ns per pixel +- 15% at the reset clocks",
		test_u32_in_interval(add_ps, E2_ADD_PS_PER_PIXEL * 85 / 100, E2_ADD_PS_PER_PIXEL * 115 / 100));
	test_check("a 16 bpp E2 global-alpha blend takes 103 ns per pixel +- 15% at the reset clocks",
		test_u32_in_interval(blend_ps, E2_ADD_PS_PER_PIXEL * 85 / 100, E2_ADD_PS_PER_PIXEL * 115 / 100));
	test_check("a 16 bpp E2 1:1 linear scale takes 103 ns per pixel +- 15% at the reset clocks",
		test_u32_in_interval(scale_ps, E2_ADD_PS_PER_PIXEL * 85 / 100, E2_ADD_PS_PER_PIXEL * 115 / 100));
	test_check("a 2x upscale takes 103 ns per destination pixel +- 15%",
		test_u32_in_interval(up_ps, E2_ADD_PS_PER_PIXEL * 85 / 100, E2_ADD_PS_PER_PIXEL * 115 / 100));
	test_check("a 2x downscale takes 227 ns per destination pixel +- 15%",
		test_u32_in_interval(down_ps, E2_DOWNSCALE_PS_PER_PIXEL * 85 / 100, E2_DOWNSCALE_PS_PER_PIXEL * 115 / 100));

	static const struct fill_size SMALL = { 64, 8 };
	static const struct engine_params E2_NO_DST_DATATYPE = {
		E2_DATATYPE & ~(W218X_DP_DATATYPE_DP_DST_DATATYPE | W218X_DP_DATATYPE_DP_BRUSH_DATATYPE),
		E2_UNITY_INCREMENT,
	};
	uint32_t elapsed_us = 0;
	test_check("an E2 scale with DP_DST_DATATYPE 0 never finishes",
		!engine_execute(engine_configure_e2_scale, &E2_NO_DST_DATATYPE, &SMALL, &elapsed_us));
	ati_soft_reset();
	ati_mm_write(W218X_DP_DATATYPE, datatype);
}

static bool cp_filler_min_us(uint32_t dwords, uint32_t *best_us) {
	for (uint32_t i = 0; i < CP_REPEATS; i++) {
		for (uint32_t j = 0; j < dwords; j++)
			cp_ring_put(PM4_TYPE2);
		stopwatch_t started = stopwatch_get();
		if (!cp_ring_commit(CP_TIMEOUT_US))
			return false;
		uint32_t elapsed_us = stopwatch_elapsed_us(started);
		if (i == 0 || elapsed_us < *best_us)
			*best_us = elapsed_us;
	}
	return true;
}

static void test_cp_time(void) {
	test_category("CP ring processing time at the reset clocks");
	if (!cp_microcode_is_present()) {
		test_skip("CP ring processing time", "the board firmware has no CP microcode at the known address");
		return;
	}
	cp_load_microcode();
	cp_ring_init();
	/* Completion of a ring run jitters by about 100 us, so the dword time is the difference of the fastest runs. */
	uint32_t short_us = 0;
	uint32_t long_us = 0;
	bool completed = cp_filler_min_us(CP_SHORT_DWORDS, &short_us) && cp_filler_min_us(CP_LONG_DWORDS, &long_us);
	if (!test_check("every ring run completes", completed))
		return;
	uint32_t ns_per_dword = (long_us - short_us) * 1000 / (CP_LONG_DWORDS - CP_SHORT_DWORDS);
	printf("# fastest of %lu runs: %lu type-2 dwords %lu us, %lu dwords %lu us, %lu ns per dword\n", CP_REPEATS,
		CP_SHORT_DWORDS, short_us, CP_LONG_DWORDS, long_us, ns_per_dword);
	test_check("the CP takes 127 ns per type-2 dword +- 15% at the reset clocks",
		test_u32_in_interval(ns_per_dword, CP_NS_PER_DWORD * 85 / 100, CP_NS_PER_DWORD * 115 / 100));
}

static void me_program(uint32_t extra_insns) {
	static const struct cp_insn ME_CONT = { 0x01200000, 2 }; /* base = acc[11:0]; cont */
	static const struct cp_insn ME_NOP_REPEAT = { 0x00005000, 0 }; /* iREQ; oRDY; repeat */
	for (uint32_t i = 0; i < extra_insns; i++)
		cp_me_write(ME_ROUTINE + i, ME_CONT);
	cp_me_write(ME_ROUTINE + extra_insns, ME_NOP_REPEAT);
}

static bool me_packets_min_us(uint32_t *best_us) {
	for (uint32_t i = 0; i < CP_REPEATS; i++) {
		for (uint32_t j = 0; j < ME_PACKETS; j++) {
			cp_ring_put(cp_type3(PM4_NOP, 1));
			cp_ring_put(0);
		}
		stopwatch_t started = stopwatch_get();
		if (!cp_ring_commit(CP_TIMEOUT_US))
			return false;
		uint32_t elapsed_us = stopwatch_elapsed_us(started);
		if (i == 0 || elapsed_us < *best_us)
			*best_us = elapsed_us;
	}
	return true;
}

static void test_me_insn_time(void) {
	test_category("CP microengine instruction time at the reset clocks");
	if (!cp_microcode_is_present()) {
		test_skip("CP microengine instruction time", "the board firmware has no CP microcode at the known address");
		return;
	}
	cp_restart();
	cp_me_install_dispatch(ME_ROUTINE);
	uint32_t short_us = 0;
	uint32_t long_us = 0;
	me_program(0);
	bool completed = me_packets_min_us(&short_us);
	me_program(ME_EXTRA_INSNS);
	completed = completed && me_packets_min_us(&long_us);
	if (!test_check("every ring run completes", completed))
		return;
	uint32_t ns_per_insn = (long_us - short_us) * 1000 / (ME_PACKETS * ME_EXTRA_INSNS);
	printf("# %lu NOP packets: %lu us with the bare handler, %lu us with %lu more instructions\n",
		(unsigned long) ME_PACKETS, short_us, long_us, (unsigned long) ME_EXTRA_INSNS);
	printf("# %lu ns per microengine instruction\n", ns_per_insn);
	test_check("a microengine instruction takes one reference clock (97 ns +- 10%)",
		test_u32_in_interval(ns_per_insn, ME_NS_PER_INSN * 90 / 100, ME_NS_PER_INSN * 110 / 100));
}

static uint32_t read_ready_polls(void) {
	uint32_t polls = 0;
	stopwatch_usleep_wd(STATUS_POLL_GAP_US);
	while ((ati_status_read() & W218X_HOST_INDEX_INDEX4_RD_DATA_RDY) == 0 && polls < RD_DATA_RDY_POLLS_MAX) {
		polls++;
		stopwatch_usleep_wd(STATUS_POLL_GAP_US);
	}
	(void) MMIO32(ati_board_data_window);
	return polls;
}

static void test_read_latency(void) {
	test_category("RD_DATA_RDY latency");
	static const struct {
		const char *name;
		uint32_t bam;
		uint32_t address;
	} READS[] = {
		{ "status reads before SRAM data", W218X_HOST_INDEX_BAM_DWORD, ATI_SRAM_BASE },
		{ "status reads before pre-fetched SRAM data", W218X_HOST_INDEX_BAM_PREFETCH, ATI_SRAM_BASE },
		{ "status reads before an MM register", W218X_HOST_INDEX_BAM_DWORD, ATI_MM_BASE + W218X_SCRATCH_REG0 },
	};
	for (size_t i = 0; i < ARRAY_SIZE(READS); i++) {
		ati_address_write(READS[i].bam, READS[i].address);
		test_eq_u32(READS[i].name, READ_STATUS_POLLS, read_ready_polls());
		test_eq_u32("the next read of the burst", READ_STATUS_POLLS, read_ready_polls());
	}
}

int main(void) {
	test_start("ATI engine timing");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	test_read_latency();
	test_fill_time();
	test_copy_time();
	test_e2_time();
	test_cp_time();
	test_me_insn_time();
	test_sclk_dividers();
	test_fast_mode_on_activity();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
