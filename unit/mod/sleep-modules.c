#include <pmb887x.h>
#include <gen/dsp.h>

#include "dsp/dsp-hw.h"
#include "sccu/sccu-hw.h"
#include "test.h"

#define CLC_ENABLED (1 << MOD_CLC_RMC_SHIFT)
#define OPERATION_SLEEP_US 40000
#define COUNTER_SLEEP_US 2500
#define OPERATION_TIMEOUT_US 100000
#define USART_SLOW_RELOAD 1200
#define SSC_SLOW_RELOAD 0x2FFF
#define SSC_WORD_BITS 16
#define SIM_SLOW_RMC 8
#define SIM_SLOW_BRF 0xFF
#define ADC_SLOW_DIVIDER 50
#define ADC_POWER_UP_US 2000
#define MCI_WRITE_GAP_US 10
#define MCI_TIMEOUT_CYCLES 48750
#define USIF_BAUD 1000
#define DIF_SLOW_RMC 255
#define DIF_WORDS 12
#ifdef PMB8876
#define I2C_SLOW_RMC 8
#define I2C_SLOW_DEC 1500
#else
#define I2C_SLOW_RMC 128
#endif
#define I2C_UNUSED_ADDRESS 0x0A

#ifdef PMB8876
#define STOPS_MODULES true
#else
#define STOPS_MODULES false
#endif

struct operation {
	const char *name;
	void (*start)(uint32_t edis);
	bool (*is_done)(void);
};

struct counter {
	const char *name;
	void (*start)(uint32_t edis);
	uint32_t (*read)(void);
	bool stops;
};

struct sleep_case {
	const char *name;
	uint32_t sleep_request;
	uint32_t edis;
	bool stops;
};

static const struct sleep_case CASES[] = {
	{ "no sleep request, EDIS=0", 0, 0, false },
	{ "sleep request, EDIS=0", SCU_SLEEP_REQ_REQ, 0, STOPS_MODULES },
	{ "sleep request, EDIS=1", SCU_SLEEP_REQ_REQ, MOD_CLC_EDIS, false },
};

static void reset_module(uint32_t request) {
	SCU_RST_REQ |= request;
	SCU_RST_REQ &= ~request;
}

static void usart_start(uint32_t edis) {
	uint32_t control = USART_CON_M_ASYNC_8BIT | USART_CON_LB;
	reset_module(SCU_RST_REQ_USART1);
	USART_CLC(USART1) = CLC_ENABLED | edis;
	USART_CON(USART1) = control;
	USART_BG(USART1) = USART_SLOW_RELOAD;
	USART_TMO(USART1) = 0;
	USART_DMAE(USART1) = 0;
	USART_IMSC(USART1) = 0;
	USART_RXFCON(USART1) = 0;
	USART_TXFCON(USART1) = 0;
	USART_CON(USART1) = control | USART_CON_CON_R;
	USART_WHBCON(USART1) = USART_WHBCON_SETREN;
	USART_ICR(USART1) = 0xFF;
	USART_TXB(USART1) = 0x55;
}

static bool usart_is_done(void) {
	return (USART_RIS(USART1) & USART_RIS_RX) != 0;
}

static void ssc_start(uint32_t edis) {
	SSC_CLC = CLC_ENABLED | edis;
	SSC_CON = 0;
	SSC_BR = SSC_SLOW_RELOAD;
	SSC_IMSC = 0;
	SSC_RXFCON = 0;
	SSC_TXFCON = 0;
	SSC_CON = SSC_CON_LB | SSC_CON_MS_MASTER | ((SSC_WORD_BITS - 1) << SSC_CON_BM_SHIFT);
	SSC_CON |= SSC_CON_EN;
	SSC_ICR = SSC_ICR_RX;
	SSC_TB = 0x5A5A;
}

static bool ssc_is_done(void) {
	return (SSC_RIS & SSC_RIS_RX) != 0;
}

static void sim_start(uint32_t edis) {
	reset_module(SCU_RST_REQ_SIM);
	SIM_CLC = (SIM_SLOW_RMC << MOD_CLC_RMC_SHIFT) | edis;
	SIM_CON = 0;
	SIM_BRF = SIM_SLOW_BRF;
	SIM_IRQEN = SIM_IRQEN_ENOKINT;
	SIM_IMSC = 0;
	SIM_CON = SIM_CON_SIMEN;
	SIM_CON |= SIM_CON_ERROFF | SIM_CON_RPTOFF | SIM_CON_SIMON | SIM_CON_UARTON;
	SIM_ICR = SIM_ICR_OK;
	SIM_TXB = 0x55;
}

static bool sim_is_done(void) {
	return (SIM_RIS & SIM_RIS_OK) != 0;
}

static void adc_start(uint32_t edis) {
	ADC_CLC = CLC_ENABLED | edis;
	ADC_CLK = (1 << ADC_CLK_K_SHIFT) | (ADC_SLOW_DIVIDER << ADC_CLK_L_SHIFT);
	ADC_ANA_CTRL = ADC_ANA_CTRL_BG_PWUP;
	ADC_CTRL = ADC_CTRL_ADCON;
	stopwatch_usleep(ADC_POWER_UP_US);
	(void) ADC_DATA(0);
	ADC_CTRL = ADC_CTRL_ADCON | ADC_CTRL_ENSTOP | ADC_CTRL_MX_M1;
	ADC_CTRL |= ADC_CTRL_START;
}

static bool adc_is_done(void) {
	return (ADC_STAT & ADC_STAT_READY) != 0;
}

#ifdef PMB8876
static void select_mmci_clock(void) {
	CGU_CON3 = (CGU_CON3 & ~(CGU_CON3_MMCI_CLKSEL | CGU_CON3_MMCI_CLKDIV)) |
		CGU_CON3_MMCI_CLKSEL_OSC | CGU_CON3_MMCI_CLKDIV_DIV1;
}

static void usif_start(uint32_t edis) {
	select_mmci_clock();
	USIF_CLC = CLC_ENABLED | edis;
	USIF_RUNCTRL = 0;
	USIF_MODE_CFG = 0;
	USIF_PRTC_CFG = 8 << USIF_PRTC_CFG_CLEN_SHIFT;
	USIF_BC_CFG = (CPU_OSC_FREQ / (16 * USIF_BAUD) - 1) << USIF_BC_CFG_BCRV_SHIFT;
	USIF_FDIV_CFG = 0;
	USIF_TXFIFO_CFG = USIF_TXFIFO_CFG_TXFA_1;
	USIF_RUNCTRL = USIF_RUNCTRL_RUN;
	USIF_PIRQSC = USIF_PIRQSC_TXEND;
	USIF_TPS_CTRL = 1;
	USIF_TXD = 0x55;
}

static bool usif_is_done(void) {
	return (USIF_PIRQSS & USIF_PIRQSS_TXEND) != 0;
}

static void mci_start(uint32_t edis) {
	select_mmci_clock();
	MMCI_CLC = CLC_ENABLED | edis;
	MCI_MASK0 = 0;
	MCI_MASK1 = 0;
	MCI_POWER = MCI_POWER_CTRL_POWER_ON;
	MCI_CLOCK = MCI_CLOCK_ENABLE;
	MCI_TCR = MCI_TCR_ITEN;
	MCI_ITIP = MCI_ITIP_DATIN | MCI_ITIP_CMDIN;
	MCI_DATACTRL = 0;
	MCI_CLEAR = MCI_CLEAR_DATATIMEOUTCLR;
	MCI_DATATIMER = MCI_TIMEOUT_CYCLES;
	MCI_DATALENGTH = 1;
	stopwatch_usleep(MCI_WRITE_GAP_US);
	MCI_DATACTRL = MCI_DATACTRL_DIRECTION_READ | MCI_DATACTRL_ENABLE;
}

static bool mci_is_done(void) {
	return (MCI_STATUS & MCI_STATUS_DATATIMEOUT) != 0;
}

static void dif_start(uint32_t edis) {
	DIF_CLC = CLC_ENABLED;
	reset_module(SCU_RST_REQ_DISP);
	DIF_CLC = CLC_ENABLED;
	DIF_RUNCTRL = 0;
	DIF_CON = 0;
	DIF_PERREG = DIF_PERREG_DIFPERMODE_PARALLEL;
	DIF_CSREG = DIF_CSREG_CS1 | DIF_CSREG_BSCONF_4x8BIT;
	DIF_LCDTIM1 = DIF_LCDTIM1_ADDRDELAY | DIF_LCDTIM1_ACCESSCYCLE | DIF_LCDTIM1_DATADELAY;
	DIF_LCDTIM2 = DIF_LCDTIM2_CSACT | DIF_LCDTIM2_CSDEACT | DIF_LCDTIM2_WRRDACT | DIF_LCDTIM2_WRRDDEACT;
	DIF_TXFIFO_CFG = DIF_TXFIFO_CFG_TXFA_4 | DIF_TXFIFO_CFG_TXBS_1_WORD;
	DIF_RUNCTRL = DIF_RUNCTRL_RUN;
	DIF_CLC = (DIF_SLOW_RMC << MOD_CLC_RMC_SHIFT) | edis;
	for (uint32_t word = 0; word < DIF_WORDS; word++)
		DIF_TXD = word;
}

static bool dif_is_done(void) {
	return DIF_TXFFS_STAT == 0 && (DIF_STAT & DIF_STAT_BSY) == 0;
}

static void i2c_start(uint32_t edis) {
	uint32_t pin = GPIO_IS_ALT0 | GPIO_OS_ALT0 | GPIO_PPEN_OPENDRAIN | GPIO_PS_ALT | GPIO_DIR_IN;
	GPIO_PIN(GPIO_I2C_SCL) = pin;
	GPIO_PIN(GPIO_I2C_SDA) = pin;
	I2C_CLC = (I2C_SLOW_RMC << MOD_CLC_RMC_SHIFT) | edis;
	I2C_RUNCTRL = 0;
	I2C_ADDRCFG = I2C_ADDRCFG_MnS | I2C_ADDRCFG_SONA | I2C_ADDRCFG_SOPE;
	I2C_FDIVCFG = (I2C_SLOW_DEC << I2C_FDIVCFG_DEC_SHIFT) | (1 << I2C_FDIVCFG_INC_SHIFT);
	I2C_FIFOCFG = I2C_FIFOCFG_RXBS_1_WORD | I2C_FIFOCFG_TXBS_1_WORD | I2C_FIFOCFG_RXFC | I2C_FIFOCFG_TXFC;
	I2C_IMSC = 0;
	I2C_DMAE = 0;
	I2C_PIRQSM = I2C_PIRQSM_NACK;
	I2C_RUNCTRL = I2C_RUNCTRL_RUN;
	I2C_PIRQSC = I2C_PIRQSC_NACK;
	I2C_TPSCTRL = 1;
	I2C_TXD = I2C_UNUSED_ADDRESS << 1;
}

static bool i2c_is_done(void) {
	return (I2C_PIRQSS & I2C_PIRQSS_NACK) != 0;
}
#else
static void i2c_start(uint32_t edis) {
	i2c_init();
	I2C_CLC = (I2C_SLOW_RMC << MOD_CLC_RMC_SHIFT) | edis;
	I2C_SYSCON = I2C_SYSCON_MOD_DISABLED;
	I2C_SYSCON = I2C_SYSCON_MOD_MASTER;
	I2C_RTB = I2C_UNUSED_ADDRESS << 1;
	I2C_WHBSYSCON = I2C_WHBSYSCON_SETBUM;
}

static bool i2c_is_done(void) {
	return (I2C_SYSCON & I2C_SYSCON_IRQD) != 0;
}
#endif

static const struct operation OPERATIONS[] = {
	{ "USART1", usart_start, usart_is_done },
	{ "SSC", ssc_start, ssc_is_done },
	{ "SIM", sim_start, sim_is_done },
	{ "ADC", adc_start, adc_is_done },
#ifdef PMB8876
	{ "USIF", usif_start, usif_is_done },
	{ "MCI", mci_start, mci_is_done },
	{ "DIF", dif_start, dif_is_done },
#endif
	{ "I2C", i2c_start, i2c_is_done },
};

static void rtc_start(uint32_t edis) {
	RTC_CLC = CLC_ENABLED | edis;
	sccu_hw_start_rtc(0, false);
}

static void tpu_start(uint32_t edis) {
	sccu_hw_start_tpu();
	TPU_CLC = CLC_ENABLED | edis;
	sccu_hw_wait_tpu_counter(0);
}

static uint32_t tpu_read(void) {
	return TPU_COUNTER & TPU_COUNTER_VALUE;
}

static void dsp_start(uint32_t edis) {
	DSP_CLC = CLC_ENABLED | edis;
	dsp_hw_write_reg(TEAK_TMR2_CTRL, 0);
	dsp_hw_write_reg(TEAK_TMR2_MAX, UINT16_MAX);
	dsp_hw_write_reg(TEAK_TMR2_CNT, 0);
	dsp_hw_write_reg(TEAK_TMR2_CTRL, TEAK_TMR2_CTRL_DT2ACT);
}

static uint32_t dsp_read(void) {
	uint16_t value = 0;
	dsp_hw_read_reg(TEAK_TMR2_CNT, &value);
	return value;
}

static void stm_start(uint32_t edis) {
	STM_CLC = (STM_CLC & ~MOD_CLC_EDIS) | edis;
}

static uint32_t stm_read(void) {
	return STM_TIM0;
}

static const struct counter COUNTERS[] = {
	{ "RTC", rtc_start, sccu_hw_rtc_ticks, true },
	{ "TPU", tpu_start, tpu_read, true },
	{ "DSP", dsp_start, dsp_read, false },
	{ "STM", stm_start, stm_read, false },
};

static void start_wakeup_timer(uint32_t time_us) {
	GPTU_T012RUN(GPTU0) = 0;
	GPTU_T2(GPTU0) = -(time_us * (CPU_OSC_FREQ / 1000000));
	GPTU_SRC(GPTU0, 6) = MOD_SRC_CLRR | MOD_SRC_SRE;
	GPTU_T012RUN(GPTU0) = GPTU_T012RUN_T2ASETR;
}

static void sleep(const struct sleep_case *sleep_case) {
	SCU_SLEEP_REQ = sleep_case->sleep_request;
	sccu_hw_wait_for_interrupt();
}

static void end_sleep(void) {
	SCU_SLEEP_REQ = 0;
	GPTU_SRC(GPTU0, 6) = MOD_SRC_CLRR;
	test_watchdog_serve();
}

static uint32_t wait_operation_us(const struct operation *operation) {
	stopwatch_t start = stopwatch_get();
	while (!operation->is_done() && stopwatch_elapsed_us(start) < OPERATION_TIMEOUT_US)
		test_watchdog_serve();
	return stopwatch_elapsed_us(start);
}

static void test_operation(const struct operation *operation) {
	test_category(operation->name);
	operation->start(0);
	uint32_t awake_us = wait_operation_us(operation);
	uint32_t tolerance_us = awake_us / 20 + 200;
	printf("# the operation takes %lu us\n", awake_us);
	test_check("operation is shorter than the sleep", awake_us < OPERATION_SLEEP_US);

	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		sccu_hw_drain_console();
		start_wakeup_timer(OPERATION_SLEEP_US);
		operation->start(CASES[i].edis);
		sleep(&CASES[i]);
		bool is_done = operation->is_done();
		uint32_t remaining_us = wait_operation_us(operation);
		end_sleep();

		printf("# %s: %lu us left after the sleep\n", CASES[i].name, remaining_us);
		test_eq_u32("operation completes during the sleep", !CASES[i].stops, is_done);
		if (CASES[i].stops) {
			test_check(
				"operation continues after the sleep",
				test_u32_in_interval(remaining_us, awake_us - tolerance_us, awake_us + tolerance_us)
			);
		}
	}
}

static uint32_t count_awake(const struct counter *counter) {
	counter->start(0);
	start_wakeup_timer(COUNTER_SLEEP_US);
	uint32_t first = counter->read();
	while ((GPTU_SRC(GPTU0, 6) & MOD_SRC_SRR) == 0)
		continue;
	uint32_t count = counter->read() - first;
	end_sleep();
	return count;
}

static void test_counter(const struct counter *counter) {
	test_category(counter->name);
	sccu_hw_drain_console();
	uint32_t awake_count = count_awake(counter);
	uint32_t tolerance = awake_count / 5;
	test_check("counter runs while the CPU is awake", awake_count != 0);

	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		sccu_hw_drain_console();
		counter->start(CASES[i].edis);
		start_wakeup_timer(COUNTER_SLEEP_US);
		uint32_t first = counter->read();
		sleep(&CASES[i]);
		uint32_t count = counter->read() - first;
		end_sleep();

		printf("# %s: %lu counts, %lu while awake\n", CASES[i].name, count, awake_count);
		if (CASES[i].stops && counter->stops) {
			test_check("counter stops during the sleep", count <= tolerance);
		} else {
			test_check(
				"counter runs during the sleep",
				test_u32_in_interval(count, awake_count - tolerance, awake_count + tolerance)
			);
		}
	}
}

int main(void) {
	test_start("Peripheral modules and the SCU sleep request");
	cpu_enable_irq(false);
	test_rtc_init();

	GPTU_CLC(GPTU0) = CLC_ENABLED | MOD_CLC_EDIS;
	GPTU_T2CON(GPTU0) = 0;
	GPTU_T2RCCON(GPTU0) = 0;
	GPTU_SRSEL(GPTU0) = GPTU_SRSEL_SSR6_OUV_T2B;
	VIC_CON(VIC_GPTU0_SRC6_IRQ) = 1;

	for (uint32_t i = 0; i < ARRAY_SIZE(OPERATIONS); i++)
		test_operation(&OPERATIONS[i]);

	DSP_CLC = CLC_ENABLED;
	test_check("DSP starts", dsp_hw_reset());
	for (uint32_t i = 0; i < ARRAY_SIZE(COUNTERS); i++)
		test_counter(&COUNTERS[i]);
	return test_finish();
}
