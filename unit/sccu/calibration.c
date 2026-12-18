#include <pmb887x.h>

#include "cgu/clock.h"
#include "sccu/sccu-hw.h"
#include "test.h"

#define MAX_ATTEMPTS 10
#define CALIBRATION_TIMEOUT_MS 200
#define SHORT_NQTZ (SCCU_HW_NQTZ - 1)
#define REFERENCE_INTERVAL_CLOCKS 7500
#define REFOUT_TOLERANCE 4
#define STANDBY_HZ 32768
#define WINDOW_TOLERANCE_US 30

struct sample {
	uint32_t control;
	uint32_t ref;
	uint32_t us;
	uint32_t frames;
};

static __SRAM void light_sleep(void) {
	uint32_t refresh = EBU_SDRMREF(0) & ~(EBU_SDRMREF_SELFREN | EBU_SDRMREF_SELFREX);
	uint32_t con1 = CGU_CON1;
	uint32_t con2 = CGU_CON2;

	__asm__ volatile("mcr p15, 0, %0, c7, c10, 4" : : "r" (0) : "memory");
	EBU_SDRMREF(0) = refresh | EBU_SDRMREF_SELFREN;
	while (!(EBU_SDRMREF(0) & EBU_SDRMREF_SELFRENST))
		;
	EBU_SDRMREF(0) = refresh;
	CGU_CON2 = con2 | CGU_CON2_CPU_DIV | CGU_CON2_CPU_DIV_EN;
	CGU_CON1 = con1 & ~CGU_CON1_AHB_CLKSEL;
	__asm__ volatile("mcr p15, 0, %0, c7, c0, 4" : : "r" (0) : "memory");
	CGU_CON1 = con1;
	CGU_CON2 = con2;
	EBU_SDRMREF(0) = refresh | EBU_SDRMREF_SELFREX;
	while (!(EBU_SDRMREF(0) & EBU_SDRMREF_SELFREXST))
		;
	EBU_SDRMREF(0) = refresh;
}

static void start_frame_clock(void) {
	STM_CLC = (26 << MOD_CLC_RMC_SHIFT) | (26 << STM_CLC_RMC2_SHIFT);
	cgu_pll_enable();
	CGU_CON1 |= CGU_CON1_FPI2_CLKSEL_PLL;
	stopwatch_update();
	cgu_fsys_select(CGU_FSYS_PLL);
	cgu_ahb_select(CGU_AHB_PLL);
	TPU_CLC = 1 << MOD_CLC_RMC_SHIFT;
	TPU_PARAM = 0;
	TPU_TGER = 0;
	TPU_GSMCLK1 = 1 << TPU_GSMCLK1_K_SHIFT;
	TPU_GSMCLK2 = 4 << TPU_GSMCLK2_L_SHIFT;
	TPU_GSMCLK3 = TPU_GSMCLK3_INIT;
	TPU_OVERFLOW = 9999;
	TPU_OFFSET = 0;
	TPU_INT(0) = 0;
	TPU_INT(1) = 30000;
	TPU_SRC(1) = MOD_SRC_CLRR;
	TPU_PARAM = TPU_PARAM_TINI | TPU_PARAM_FDIS;
	VIC_CON(VIC_TPU_INT0_IRQ) = 8;
	TPU_SRC(0) = MOD_SRC_SRE | MOD_SRC_CLRR;
}

static void calibrate(struct sample *sample, bool idle) {
	if (idle)
		TPU_SRC(0) = MOD_SRC_SRE | MOD_SRC_CLRR;
	SCCU_SLPCTRL &= ~SCCU_SLPCTRL_SLPRST;
	SCCU_SLPCTRL &= ~SCCU_SLPCTRL_SLPSTP;
	SCCU_SLPCTRL &= ~SCCU_SLPCTRL_REFEN;
	stopwatch_t start = stopwatch_get();
	SCCU_SLPCTRL |= SCCU_SLPCTRL_REFEN;
	sample->frames = 0;
	do {
		if (idle) {
			light_sleep();
			if (TPU_SRC(0) & MOD_SRC_SRR) {
				TPU_SRC(0) = MOD_SRC_SRE | MOD_SRC_CLRR;
				sample->frames++;
			}
		}
		sample->control = SCCU_SLPCTRL;
		if (!(sample->control & SCCU_SLPCTRL_REFEN))
			break;
		test_watchdog_serve();
	} while (stopwatch_elapsed_ms(start) < CALIBRATION_TIMEOUT_MS);
	sample->us = stopwatch_elapsed_us(start);
	sample->ref = SCCU_REF;
}

static uint32_t reference_fine(const struct sample *sample) {
	return sample->ref & SCCU_REF_REFOUT;
}

static uint32_t reference_position(const struct sample *sample) {
	return (sample->ref & SCCU_REF_REFPOS) >> SCCU_REF_REFPOS_SHIFT;
}

static bool is_within(uint32_t value, uint32_t expected, uint32_t tolerance) {
	return value + tolerance >= expected && value <= expected + tolerance;
}

static void check_reference(const struct sample *sample, uint32_t expected_position, bool idle) {
	uint32_t position = reference_position(sample);
	uint32_t fine = reference_fine(sample);
	bool error = sample->control & SCCU_SLPCTRL_REFERR;
	bool pending = sample->control & SCCU_SLPCTRL_REFEN;
	printf("# %s after %lu us, %lu TPU wakes, coarse %lu, fine %lu\n",
		pending ? "Still measuring" : error ? "Reference error" : "Measurement complete",
		sample->us, sample->frames, position, fine);
	printf("# SLPCTRL=%08lX REF=%08lX\n", sample->control, sample->ref);

	// 16 TDMA frames take 73846 us. Idle observes completion on the next TPU tick.
	uint32_t latest_us = idle ? 79000 : 74000;
	test_check("Calibration ends in the 16-frame measurement window",
		!pending && test_u32_in_interval(sample->us, 73700, latest_us));
	if (idle)
		test_check("TPU wakes the CPU on frame boundaries", test_u32_in_interval(sample->frames, 16, 17));
	test_eq_u32("Coarse reference in eighths of a frame", expected_position, position);
	if (expected_position == 128) {
		test_check("13 MHz yields a valid fine reference", !error && fine > 16);
	} else {
		test_check("26 MHz raises REFERR", error);
	}
}

int main(void) {
	test_start("SCCU startup calibration");
	cpu_enable_irq(false);
	cpu_enable_fiq(false);
	RTC_CLC = 1 << MOD_CLC_RMC_SHIFT;
	SCU_RTCIF = 0xAA;
	uint32_t rtc = RTC_CTRL;
	uint32_t enabled = RTC_CTRL_PU32K | RTC_CTRL_CLK32KEN;
	if ((rtc & (enabled | RTC_CTRL_RTCBAD)) != enabled) {
		RTC_CTRL = RTC_CTRL_PU32K;
		stopwatch_usleep_wd(700000);
		RTC_CTRL |= RTC_CTRL_CLK32KEN;
	}
	SCU_RTCIF = 0;

	test_category("FPI2 PLL 52 MHz, SCU /2, ten light idle attempts without timer reset or NQTZ write");
	sccu_hw_drain_console();
	start_frame_clock();
	cgu_fpi1_select(CGU_FPI1_PLL_DIV_2, 0);
	SCU_CLC = 2 << MOD_CLC_RMC_SHIFT;
	SCCU_SLPCTRL = SCCU_SLPCTRL_HWACTDI;
	SCCU_HWWAKEUP = SCCU_HWWAKEUP_ICU_EN | SCCU_HWWAKEUP_RTC_EN | SCCU_HWWAKEUP_KPD_EN | SCCU_HWWAKEUP_SIM_EN;
	SCCU_SPCR = SCCU_SPCR_DREN;
#ifdef PMB8876
	// EL71 v45 A054EB94 sets the two undocumented SPCR bits separately.
	SCCU_SPCR |= BIT(7);
	SCCU_SPCR |= BIT(4);
#endif
	SCCU_WAIT = (1 << SCCU_WAIT_PREWUP_SHIFT) | SCCU_WAIT_WAIT;
	VIC_CON(VIC_SCCU_WAKE_IRQ) = 11;
	SCCU_WAKE_SRC = MOD_SRC_SRE | MOD_SRC_CLRR;
	uint32_t nqtz = SCCU_NQTZ;
	struct sample samples[MAX_ATTEMPTS];
	for (size_t i = 0; i < MAX_ATTEMPTS; i++)
		calibrate(&samples[i], true);

	SCU_CLC = 4 << MOD_CLC_RMC_SHIFT;
	struct sample retry;
	calibrate(&retry, true);
	uint32_t clocks = CGU_CON1;
	cgu_fpi1_select(CGU_FPI1_OSC, 0);
	printf("# CGU_CON1=%08lX STM_CLC=%08lX STM=%lu Hz\n", clocks, STM_CLC, cpu_get_stm_freq());
	printf("# Initial RTC_CTRL=%08lX NQTZ=%lu SPCR=%08lX\n", rtc, nqtz, SCCU_SPCR);
	for (size_t i = 0; i < MAX_ATTEMPTS; i++)
		check_reference(&samples[i], 256, true);

	test_category("FPI2 PLL 52 MHz, SCU /4, retry without reset");
	check_reference(&retry, 128, true);

	test_category("FPI2 PLL 52 MHz, SCU /2, polling");
	sccu_hw_reset_timer();
	SCU_CLC = 2 << MOD_CLC_RMC_SHIFT;
	SCCU_NQTZ = SCCU_HW_NQTZ;
	struct sample double_clock;
	calibrate(&double_clock, false);
	check_reference(&double_clock, 256, false);
	struct sample sample;

	test_category("FPI2 PLL divided to 26 MHz, SCU /2, polling");
	CGU_CON1 |= CGU_CON1_FPI2_CLKDIV_DIV2;
	stopwatch_update();
	sccu_hw_reset_timer();
	calibrate(&sample, false);
	check_reference(&sample, 128, false);

	test_category("FPI2 oscillator 26 MHz, SCU /2, polling");
	CGU_CON1 &= ~(CGU_CON1_FPI2_CLKSEL | CGU_CON1_FPI2_CLKDIV);
	stopwatch_update();
	sccu_hw_reset_timer();
	struct sample reference;
	calibrate(&reference, false);
	check_reference(&reference, 128, false);

	test_category("Fine reference counts reference clocks");
	test_check("REFOUT at twice the reference clock is twice the 13 MHz REFOUT",
		is_within(reference_fine(&double_clock), 2 * reference_fine(&reference), REFOUT_TOLERANCE));

	test_category("NQTZ one below the frame, 13 MHz, polling");
	SCCU_NQTZ = SHORT_NQTZ;
	sccu_hw_reset_timer();
	struct sample short_window;
	calibrate(&short_window, false);
	SCCU_NQTZ = SCCU_HW_NQTZ;
	uint32_t frame_clocks = SCCU_HW_CALIBRATION_FRAMES * SCCU_HW_REFERENCE_HZ / STANDBY_HZ;
	uint32_t expected_fine = reference_fine(&reference) + frame_clocks - REFERENCE_INTERVAL_CLOCKS;
	uint32_t shorter_us = SCCU_HW_CALIBRATION_FRAMES * 1000000 / STANDBY_HZ;
	printf("# NQTZ %u: %lu us, coarse %lu, fine %lu, expected fine %lu\n", SHORT_NQTZ, short_window.us,
		reference_position(&short_window), reference_fine(&short_window), expected_fine);
	test_check("Calibration ends", !(short_window.control & SCCU_SLPCTRL_REFEN));
	test_check("Window is 16 standby clocks shorter",
		is_within(short_window.us + shorter_us, reference.us, WINDOW_TOLERANCE_US));
	test_eq_u32("Coarse reference stops one interval earlier", 127, reference_position(&short_window));
	test_check("Fine reference follows equation 7",
		is_within(reference_fine(&short_window), expected_fine, REFOUT_TOLERANCE));
	test_check("Coarse reference below 128 raises REFERR", short_window.control & SCCU_SLPCTRL_REFERR);
	return test_finish();
}
