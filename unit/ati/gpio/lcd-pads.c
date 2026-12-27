#include <pmb887x.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "test.h"

#define DISCHARGE_US 20000U
#define DRIVE_US 100U
#define DATA_PAD_COUNT 18U
#define PAD_COUNT 26U
#define DATA_PADS (BIT(DATA_PAD_COUNT) - 1)
#define NO_PAD 0U

struct control_pad {
	const char *name;
	uint32_t pad;
	uint32_t input_bit;
	uint32_t cntl1_output;
	uint32_t cntl1_pull_down;
	uint32_t cntl2_output;
	uint32_t cntl2_pull_down;
};

static const struct control_pad CONTROL_PADS[] = {
	{ "DCLK", BIT(ATI_LCD_PAD_DCLK), BIT(ATI_LCD_PAD_INPUT_DCLK),
		W218X_GENLCD_CNTL1_DCLK_OE, W218X_GENLCD_CNTL1_DCLK_PD, 0, 0 },
	{ "SS", BIT(ATI_LCD_PAD_SS), BIT(ATI_LCD_PAD_INPUT_SS),
		W218X_GENLCD_CNTL1_SS_OE, W218X_GENLCD_CNTL1_SS_PD, 0, 0 },
	{ "LS", BIT(ATI_LCD_PAD_LS), BIT(ATI_LCD_PAD_INPUT_LS),
		W218X_GENLCD_CNTL1_LS_OE, W218X_GENLCD_CNTL1_LS_PD, 0, 0 },
	{ "GS", BIT(ATI_LCD_PAD_GS), BIT(ATI_LCD_PAD_INPUT_GS),
		W218X_GENLCD_CNTL1_GS_OE, W218X_GENLCD_CNTL1_GS_PD, 0, 0 },
	{ "GCLK", BIT(ATI_LCD_PAD_GCLK), BIT(ATI_LCD_PAD_INPUT_GCLK),
		0, 0, W218X_GENLCD_CNTL2_GCLK_OE, W218X_GENLCD_CNTL2_GCLK_PD },
	{ "GOE", BIT(ATI_LCD_PAD_GOE), BIT(ATI_LCD_PAD_INPUT_GOE),
		W218X_GENLCD_CNTL1_GOE_OE, W218X_GENLCD_CNTL1_GOE_PD, 0, 0 },
	{ "FRAME", BIT(ATI_LCD_PAD_FRAME), BIT(ATI_LCD_PAD_INPUT_FRAME),
		W218X_GENLCD_CNTL1_FRAME_OE, W218X_GENLCD_CNTL1_FRAME_PD, 0, 0 },
	{ "REV, which has no input", NO_PAD, BIT(ATI_LCD_PAD_INPUT_REV),
		W218X_GENLCD_CNTL1_REV_OE, W218X_GENLCD_CNTL1_REV_PD, 0, 0 },
};

static uint32_t get_all_pads(void) {
	uint32_t pads = DATA_PADS;
	for (uint32_t i = 0; i < ARRAY_SIZE(CONTROL_PADS); i++)
		pads |= CONTROL_PADS[i].pad;
	return pads;
}

static uint32_t read_pads(void) {
	return ati_mm_read(W218X_LCD_PAD_IN);
}

static void set_levels(uint32_t levels) {
	ati_mm_write(W218X_LCD_PAD_OUT, W218X_LCD_PAD_OUT_GPIO_ALL | levels);
	stopwatch_usleep_wd(DRIVE_US);
}

static void drive_all_pads(void) {
	uint32_t cntl1 = 0;
	uint32_t cntl2 = 0;
	for (uint32_t i = 0; i < ARRAY_SIZE(CONTROL_PADS); i++) {
		cntl1 |= CONTROL_PADS[i].cntl1_output;
		cntl2 |= CONTROL_PADS[i].cntl2_output;
	}
	ati_mm_write(W218X_LCDD_CNTL1, 0);
	ati_mm_write(W218X_LCDD_CNTL2, W218X_LCDD_CNTL2_LCDD_OE);
	ati_mm_write(W218X_GENLCD_CNTL1, cntl1);
	ati_mm_write(W218X_GENLCD_CNTL2, cntl2);
	stopwatch_usleep_wd(DRIVE_US);
}

/* One pad at a time goes low while the others stay high, so the panel never sees a write strobe. */
static void test_levels(void) {
	test_category("LCD_PAD_OUT and LCD_PAD_IN");
	const uint32_t pads = get_all_pads();
	ati_mm_write(W218X_LCD_PAD_IE, W218X_LCD_PAD_IE_PADS);
	set_levels(pads);
	drive_all_pads();
	test_eq_u32("every pad reads its high level", pads, read_pads());
	uint32_t errors = 0;
	for (uint32_t pad = 0; pad < PAD_COUNT; pad++) {
		uint32_t mask = BIT(pad);
		set_levels(pads & ~mask);
		uint32_t levels = read_pads();
		if (levels == (pads & ~mask))
			continue;
		printf("# pad %lu low: LCD_PAD_IN 0x%07lX\n", pad, levels);
		errors++;
	}
	test_eq_u32("bit n of both registers is the same pad", 0, errors);
	set_levels(pads);
}

static void test_input_enables(void) {
	test_category("LCD_PAD_IE");
	uint32_t errors = 0;
	for (uint32_t pad = 0; pad < DATA_PAD_COUNT; pad++) {
		uint32_t mask = BIT(pad);
		ati_mm_write(W218X_LCD_PAD_IE, mask);
		errors += read_pads() != mask;
	}
	test_eq_u32("bit n enables the input of LCDDn only", 0, errors);
	for (uint32_t i = 0; i < ARRAY_SIZE(CONTROL_PADS); i++) {
		const struct control_pad *control = &CONTROL_PADS[i];
		ati_mm_write(W218X_LCD_PAD_IE, control->input_bit);
		test_eq_u32(control->name, control->pad, read_pads());
	}
	ati_mm_write(W218X_LCD_PAD_IE, W218X_LCD_PAD_IE_PADS);
}

static void test_control_pull_downs(void) {
	test_category("Output enables and pull-downs of the control pads");
	const uint32_t pads = get_all_pads();
	for (uint32_t i = 0; i < ARRAY_SIZE(CONTROL_PADS); i++) {
		const struct control_pad *control = &CONTROL_PADS[i];
		if (control->pad == NO_PAD || (control->pad & ATI_BOARD_PULLED_LOW_PADS) != 0)
			continue;
		printf("# %s\n", control->name);
		drive_all_pads();
		ati_mm_update(W218X_GENLCD_CNTL1, control->cntl1_output, 0);
		ati_mm_update(W218X_GENLCD_CNTL2, control->cntl2_output, 0);
		stopwatch_usleep_wd(DISCHARGE_US);
		test_eq_u32("the released pad keeps its level", pads, read_pads());
		ati_mm_update(W218X_GENLCD_CNTL1, 0, control->cntl1_pull_down);
		ati_mm_update(W218X_GENLCD_CNTL2, 0, control->cntl2_pull_down);
		stopwatch_usleep_wd(DISCHARGE_US);
		test_eq_u32("its pull-down pulls only it low", pads & ~control->pad, read_pads());
	}
	drive_all_pads();
}

static uint32_t release_data_pads(uint32_t levels, uint32_t pull_down, uint32_t pull_up_off) {
	ati_mm_write(W218X_LCDD_CNTL1, 0);
	ati_mm_write(W218X_MMREG_478, W218X_MMREG_478_PULL_UP_OFF);
	set_levels((get_all_pads() & ~DATA_PADS) | levels);
	ati_mm_write(W218X_LCDD_CNTL2, W218X_LCDD_CNTL2_LCDD_OE);
	stopwatch_usleep_wd(DRIVE_US);
	ati_mm_write(W218X_LCDD_CNTL2, 0);
	ati_mm_write(W218X_LCDD_CNTL1, pull_down << W218X_LCDD_CNTL1_LCDD_PD_SHIFT);
	ati_mm_write(W218X_MMREG_478, pull_up_off);
	stopwatch_usleep_wd(DISCHARGE_US);
	return read_pads() & DATA_PADS & ~ATI_BOARD_PULLED_HIGH_PADS;
}

static void test_data_pulls(void) {
	test_category("Pulls of the data pads");
	const uint32_t pads = DATA_PADS & ~ATI_BOARD_PULLED_HIGH_PADS;
	const uint32_t off = W218X_MMREG_478_PULL_UP_OFF;
	test_eq_u32("LCDD_OE = 0 keeps the high level", pads, release_data_pads(DATA_PADS, 0, off));
	test_eq_u32("and the low level", 0, release_data_pads(0, 0, off));
	uint32_t down_errors = 0;
	uint32_t up_errors = 0;
	for (uint32_t pad = 0; pad < DATA_PAD_COUNT; pad++) {
		uint32_t mask = BIT(pad);
		down_errors += release_data_pads(DATA_PADS, mask, off) != (pads & ~mask);
		up_errors += release_data_pads(0, 0, off & ~mask) != (pads & mask);
	}
	test_eq_u32("bit n of LCDD_PD pulls only LCDDn low", 0, down_errors);
	test_eq_u32("a clear bit n of MMREG_478 pulls only LCDDn high", 0, up_errors);
	ati_mm_write(W218X_MMREG_478, off);
}

static void test_pad_mode(void) {
	test_category("LCD_PAD_GPIO");
	const uint32_t select = BIT(ATI_LCD_PAD_DCLK);
	drive_all_pads();
	ati_mm_write(W218X_LCD_PAD_GPIO, W218X_LCD_PAD_GPIO_PADS);
	ati_mm_write(W218X_LCD_PAD_OUT, get_all_pads());
	stopwatch_usleep_wd(DRIVE_US);
	test_eq_u32("all bits work like GPIO_ALL", get_all_pads(), read_pads());
	ati_mm_write(W218X_LCD_PAD_GPIO, select);
	stopwatch_usleep_wd(DRIVE_US);
	uint32_t idle = read_pads();
	test_eq_u32("the display drives the other pads: data high, control low", DATA_PADS | select, idle);
	uint32_t errors = 0;
	for (uint32_t pad = 0; pad < PAD_COUNT; pad++) {
		uint32_t mask = BIT(pad);
		if (mask == select)
			continue;
		uint32_t level = ~idle & mask;
		ati_mm_write(W218X_LCD_PAD_OUT, select | level);
		ati_mm_write(W218X_LCD_PAD_GPIO, select | mask);
		stopwatch_usleep_wd(DRIVE_US);
		uint32_t expected = ((idle & ~mask) | level) & get_all_pads();
		errors += read_pads() != expected;
	}
	test_eq_u32("bit n moves only pad n to LCD_PAD_OUT", 0, errors);
}

int main(void) {
	test_start("ATI LCD pads");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	test_levels();
	test_input_enables();
	test_control_pull_downs();
	test_data_pulls();
	test_pad_mode();
	ati_soft_reset();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
