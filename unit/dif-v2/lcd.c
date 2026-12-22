#include <pmb887x.h>
#include <stdbool.h>
#include <stdint.h>

#include "dmac.h"
#include "lcd/lcd-controller.h"
#include "lcd/lcd-transport.h"
#include "lcd-board.h"
#include "test.h"

#if !defined(BOARD_SIEMENS_E71) && !defined(BOARD_SIEMENS_EL71)
#error The DIFv2 LCD interface test currently requires BOARD=siemens-e71 or BOARD=siemens-el71
#endif

#define DIF_TIMEOUT_MS 100
#define LCD_GRAM_TEST_BYTES_MAX 4U
#define DMA_TX_CHANNEL 1
#define LCD_BLIT_SCANLINE_WORDS_MAX 160U
#define LCD_BLIT_PROGRESS_ROWS 32U
/*
 * TXFA_2 splits every 32-bit TXD stage into two 16-bit lanes and BSCONF_2x8BIT splits every lane into
 * two bus bytes, so the stage leaves the FIFO as byte 0, byte 1, byte 2, byte 3 with the bit
 * multiplexer left at identity. The panel latches RGB565 high byte first, so the high byte of a pixel
 * has to sit in the low byte of the word: red 0xF800 becomes 0x00F8, and a stage carrying two red
 * pixels is 0x00F800F8. An inverted byte order would emit 0x00F8 to the panel instead, i.e. blue.
 */
#define LCD_BLIT_RED_PIXEL_PAIR 0x00F800F8U
#define LCD_BLIT_GREEN_PIXEL_PAIR 0xE007E007U
#define LCD_BLIT_BLUE_PIXEL_PAIR 0x1F001F00U
#define LCD_RED_PIXEL 0xF800U
#define LCD_GREEN_PIXEL 0x07E0U
#define LCD_DMA_SOURCE_WORDS 2048U
#define LCD_DMA_PATCH_WORDS 64U
/* The bus sends this patch at 41-44% of the transfer, before the CPU writes it at 50% */
#define LCD_DMA_SENT_PATCH_WORD (LCD_DMA_SOURCE_WORDS * 13U / 32U)
#define LCD_DMA_CALIBRATION_LOOPS 100000U
/* Both supported panels use the fast write profile; reads require a longer /RD cycle. */
#define LCD_WRITE_TIM1 0x00000400U
#define LCD_WRITE_TIM2 0x02000400U
#define LCD_READ_TIM1 0x00030F00U
#define LCD_READ_TIM2 0x05020601U

static const struct lcd_bsconf_profile {
	const char *name;
	uint32_t value;
	uint16_t color;
} LCD_BSCONF_PROFILES[] = {
	{ "1x8", DIF_CSREG_BSCONF_1x8BIT, 0xF800 },
	{ "2x8", DIF_CSREG_BSCONF_2x8BIT, 0x07E0 },
	{ "3x8", DIF_CSREG_BSCONF_3x8BIT, 0x001F },
	{ "4x8", DIF_CSREG_BSCONF_4x8BIT, 0xFFFF },
	{ "1x9", DIF_CSREG_BSCONF_1x9BIT, 0xFFE0 },
	{ "2x9", DIF_CSREG_BSCONF_2x9BIT, 0x07FF },
	{ "3x9", DIF_CSREG_BSCONF_3x9BIT, 0xF81F },
};

static const struct lcd_bsconf_profile LCD_DIRECT_PROFILES[] = {
	{ "1x8", DIF_CSREG_BSCONF_1x8BIT, 0x1234 },
	{ "1x9", DIF_CSREG_BSCONF_1x9BIT, 0x2345 },
	{ "2x9", DIF_CSREG_BSCONF_2x9BIT, 0x3456 },
	{ "3x9", DIF_CSREG_BSCONF_3x9BIT, 0x4567 },
};

static const struct lcd_packed_bsconf_profile {
	const char *name;
	uint32_t value;
	uint32_t word_bits;
	uint32_t lane_words;
} LCD_PACKED_BSCONF_PROFILES[] = {
	{ "1x8", DIF_CSREG_BSCONF_1x8BIT, 8, 1 },
	{ "2x8", DIF_CSREG_BSCONF_2x8BIT, 8, 2 },
	{ "3x8", DIF_CSREG_BSCONF_3x8BIT, 8, 3 },
	{ "4x8", DIF_CSREG_BSCONF_4x8BIT, 8, 4 },
	{ "1x9", DIF_CSREG_BSCONF_1x9BIT, 9, 1 },
	{ "2x9", DIF_CSREG_BSCONF_2x9BIT, 9, 1 },
	{ "3x9", DIF_CSREG_BSCONF_3x9BIT, 9, 1 },
};

static const struct lcd_txfa_profile {
	const char *name;
	uint32_t value;
	uint32_t align;
} LCD_TXFA_PROFILES[] = {
	{ "4", DIF_TXFIFO_CFG_TXFA_4, 4 },
	{ "2", DIF_TXFIFO_CFG_TXFA_2, 2 },
	{ "1", DIF_TXFIFO_CFG_TXFA_1, 1 },
};

static uint32_t lcd_command_bsconf = DIF_CSREG_BSCONF_1x8BIT;
static uint32_t lcd_data_bsconf = DIF_CSREG_BSCONF_1x8BIT;
static const struct lcd_controller *lcd;

static void reset_data_conversion(void) {
	DIF_PBCCON = 0;
	DIF_BMREG0 = 0x14830820;
	DIF_BMREG1 = 0x2D4920E6;
	DIF_BMREG2 = 0x460F39AC;
	DIF_BMREG3 = 0x5ED55272;
	DIF_BMREG4 = 0x779B6B38;
	DIF_BMREG5 = 0x000003FE;
	DIF_BCSEL0 = 0;
	DIF_BCSEL1 = 0;
	DIF_BCREG = 0;
	DIF_INVERT_BIT = 0;
}

static void set_bmreg_mapping(uint32_t output_bit, uint32_t input_bit) {
	static volatile uint32_t * const REGISTERS[] = {
		&DIF_BMREG0, &DIF_BMREG1, &DIF_BMREG2, &DIF_BMREG3, &DIF_BMREG4, &DIF_BMREG5,
	};
	static const uint32_t SHIFTS[] = {0, 5, 10, 16, 21, 26};
	uint32_t register_index = output_bit / ARRAY_SIZE(SHIFTS);
	uint32_t shift = SHIFTS[output_bit % ARRAY_SIZE(SHIFTS)];
	volatile uint32_t *reg = REGISTERS[register_index];

	*reg = (*reg & ~(GENMASK(4, 0) << shift)) | (input_bit << shift);
}

static void test_reset_values(void) {
	test_category("Reset values");
	SCU_RST_REQ |= SCU_RST_REQ_DISP;
	SCU_RST_REQ &= ~SCU_RST_REQ_DISP;

	test_eq_u32("CLC reset value", MOD_CLC_DISR | MOD_CLC_DISS, DIF_CLC);
	DIF_CLC = 1 << MOD_CLC_RMC_SHIFT;
	test_eq_u32("RUNCTRL reset value", 0, DIF_RUNCTRL);
	test_eq_u32("CON reset value", 0, DIF_CON);
	test_eq_u32("PERREG reset value", 0, DIF_PERREG);
	test_eq_u32("CSREG reset value", 0, DIF_CSREG);
	test_eq_u32("LCDTIM1 reset value", 0, DIF_LCDTIM1);
	test_eq_u32("LCDTIM2 reset value", 0, DIF_LCDTIM2);
	test_eq_u32("STARTLCDRD reset value", 0, DIF_STARTLCDRD);
	test_eq_u32("STAT reset value", 0, DIF_STAT);
	test_eq_u32("COEFF_REG1 reset value", 0, DIF_COEFF_REG1);
	test_eq_u32("COEFF_REG2 reset value", 0, DIF_COEFF_REG2);
	test_eq_u32("COEFF_REG3 reset value", 0, DIF_COEFF_REG3);
	test_eq_u32("OFFSET reset value", 0, DIF_OFFSET);
	test_eq_u32("PBCCON reset value", 0, DIF_PBCCON);
	test_eq_u32("BMREG0 identity mapping", 0x14830820, DIF_BMREG0);
	test_eq_u32("BMREG1 identity mapping", 0x2D4920E6, DIF_BMREG1);
	test_eq_u32("BMREG2 identity mapping", 0x460F39AC, DIF_BMREG2);
	test_eq_u32("BMREG3 identity mapping", 0x5ED55272, DIF_BMREG3);
	test_eq_u32("BMREG4 identity mapping", 0x779B6B38, DIF_BMREG4);
	test_eq_u32("BMREG5 identity mapping", 0x000003FE, DIF_BMREG5);
	test_eq_u32("BCSEL0 reset value", 0, DIF_BCSEL0);
	test_eq_u32("BCSEL1 reset value", 0, DIF_BCSEL1);
	test_eq_u32("BCREG reset value", 0, DIF_BCREG);
	test_eq_u32("INVERT_BIT reset value", 0, DIF_INVERT_BIT);
	test_eq_u32("SYNC_CONFIG reset value", 0, DIF_SYNC_CONFIG);
	test_eq_u32("SYNC_COUNT reset value", 0, DIF_SYNC_COUNT);
	test_eq_u32("BR reset value", 0, DIF_BR);
	test_eq_u32("FDIV reset value", 0, DIF_FDIV);
	test_eq_u32("RXFIFO_CFG reset value", DIF_RXFIFO_CFG_RXBS_4_WORD, DIF_RXFIFO_CFG);
	test_eq_u32("RPS_STAT reset value", 0, DIF_RPS_STAT);
	test_eq_u32("RXFFS_STAT reset value", 0, DIF_RXFFS_STAT);
	test_eq_u32("TXFIFO_CFG reset value", DIF_TXFIFO_CFG_TXBS_8_WORD, DIF_TXFIFO_CFG);
	test_eq_u32("TPS_CTRL reset value", 0, DIF_TPS_CTRL);
	test_eq_u32("TXFFS_STAT reset value", 0, DIF_TXFFS_STAT);
	// ERRIRQSM is retained while CLC is disabled and may be configured by a previous payload.
	test_eq_u32("ERRIRQSS reset value", 0, DIF_ERRIRQSS);
	test_eq_u32("RIS reset value", 0, DIF_RIS);
	test_eq_u32("IMSC reset value", 0, DIF_IMSC);
	test_eq_u32("MIS reset value", 0, DIF_MIS);
	test_eq_u32("DMAE reset value", 0, DIF_DMAE);
}

static bool dif_wait_idle(void) {
	stopwatch_t started = stopwatch_get();

	while ((DIF_STAT & DIF_STAT_BSY) != 0 && stopwatch_elapsed_ms(started) < DIF_TIMEOUT_MS)
		test_watchdog_serve();

	return (DIF_STAT & DIF_STAT_BSY) == 0;
}

static bool lcd_set_parallel_timings(uint32_t lcdtim1, uint32_t lcdtim2) {
	if (!dif_wait_idle())
		return false;
	DIF_RUNCTRL = 0;
	DIF_LCDTIM1 = lcdtim1;
	DIF_LCDTIM2 = lcdtim2;
	DIF_RUNCTRL = DIF_RUNCTRL_RUN;

	return true;
}

static bool dif_write_word(bool command, uint32_t value) {
	if (!dif_wait_idle())
		return false;
	DIF_RUNCTRL = 0;
	DIF_CSREG = DIF_CSREG_CS1 | (command ? lcd_command_bsconf : lcd_data_bsconf) |
		(command ? DIF_CSREG_CD : 0);
	DIF_RUNCTRL = DIF_RUNCTRL_RUN;
	DIF_TXD = value;

	return dif_wait_idle();
}

static bool packed_words_fit_alignment(const struct lcd_packed_bsconf_profile *profile, uint32_t align) {
	return profile->word_bits * profile->lane_words <= align * 8;
}

static uint32_t packed_words_per_write(const struct lcd_packed_bsconf_profile *profile, uint32_t align) {
	return (4 / align) * profile->lane_words;
}

static bool dif_set_tx_alignment(uint32_t txfa) {
	if (!dif_wait_idle())
		return false;
	DIF_RUNCTRL = 0;
	DIF_TXFIFO_CFG = DIF_TXFIFO_CFG_TXBS_8_WORD | txfa | DIF_TXFIFO_CFG_TXFC;
	DIF_RUNCTRL = DIF_RUNCTRL_RUN;

	return true;
}

static bool dif_write_packed(bool command, uint32_t bsconf, uint32_t txfa, uint32_t value, bool use_tps) {
	if (!dif_wait_idle())
		return false;
	DIF_RUNCTRL = 0;
	DIF_TXFIFO_CFG = DIF_TXFIFO_CFG_TXBS_8_WORD | txfa | DIF_TXFIFO_CFG_TXFC;
	DIF_CSREG = DIF_CSREG_CS1 | bsconf | (command ? DIF_CSREG_CD : 0);
	DIF_RUNCTRL = DIF_RUNCTRL_RUN;
	DIF_TXD = value;
	if (use_tps)
		DIF_TPS_CTRL = 1;

	return dif_wait_idle();
}

static uint32_t pack_words(
	const struct lcd_packed_bsconf_profile *profile,
	uint32_t align,
	uint32_t word_count,
	uint32_t offset,
	const uint16_t *pattern,
	uint32_t pattern_size
) {
	uint32_t value = 0;

	for (uint32_t word = 0; word < word_count; word++) {
		uint32_t bus_word = pattern[(offset + word) % pattern_size];
		uint32_t lane = word / profile->lane_words;
		uint32_t shift = lane * align * 8 + (word % profile->lane_words) * profile->word_bits;

		value |= bus_word << shift;
	}

	return value;
}

static bool dif_write_pattern_stream(
	bool command,
	const struct lcd_packed_bsconf_profile *profile,
	const struct lcd_txfa_profile *txfa,
	bool use_tps,
	const uint16_t *pattern,
	uint32_t pattern_size,
	uint32_t *stream_words
) {
	uint32_t words_per_write = packed_words_per_write(profile, txfa->align);
	uint32_t writes = 1;
	bool success = true;

	while ((words_per_write * writes) % pattern_size != 0)
		writes++;
	for (uint32_t write = 0; write < writes; write++) {
		uint32_t offset = write * words_per_write;
		uint32_t value = pack_words(profile, txfa->align, words_per_write, offset, pattern, pattern_size);

		success &= dif_write_packed(command, profile->value, txfa->value, value, use_tps);
	}
	*stream_words = words_per_write * writes;
	success &= dif_set_tx_alignment(DIF_TXFIFO_CFG_TXFA_4);

	return success;
}

static bool dif_write_pattern_row(
	const struct lcd_packed_bsconf_profile *profile,
	const struct lcd_txfa_profile *txfa,
	bool use_tps,
	const uint16_t *pattern,
	uint32_t pattern_size
) {
	uint32_t words_per_write = packed_words_per_write(profile, txfa->align);
	bool success = true;

	for (uint32_t offset = 0; offset < lcd->width * 2; offset += words_per_write) {
		uint32_t value = pack_words(profile, txfa->align, words_per_write, offset, pattern, pattern_size);

		success &= dif_write_packed(false, profile->value, txfa->value, value, use_tps);
		if ((offset & 0xFF) == 0)
			test_watchdog_serve();
	}
	success &= dif_set_tx_alignment(DIF_TXFIFO_CFG_TXFA_4);

	return success;
}

static bool lcd_write_gram_command(void) {
	bool success = true;

	for (uint32_t i = 0; i < lcd->gram_write_command_size; i++)
		success &= dif_write_word(true, lcd->gram_write_command[i]);

	return success;
}

static bool lcd_write_gram_read_command(void) {
	bool success = true;

	for (uint32_t i = 0; i < lcd->gram_read_command_size; i++)
		success &= dif_write_word(true, lcd->gram_read_command[i]);

	return success;
}

static bool dif_write_pbc_pixel_packet(uint16_t color) {
	if (!dif_wait_idle())
		return false;
	DIF_RUNCTRL = 0;
	DIF_CSREG = DIF_CSREG_CS1 | lcd_data_bsconf;
	DIF_RUNCTRL = DIF_RUNCTRL_RUN;
	DIF_TPS_CTRL = 4;
	DIF_TXD = 0x12;
	DIF_TXD = color >> 8;
	DIF_TXD = 0x34;
	DIF_TXD = color & 0xFF;

	return dif_wait_idle();
}

static bool dif_read_bytes_selected(uint32_t chip_select, bool data, uint8_t *buffer, uint32_t size) {
	uint32_t previous_lcdtim1 = DIF_LCDTIM1;
	uint32_t previous_lcdtim2 = DIF_LCDTIM2;

	if (!lcd_set_parallel_timings(LCD_READ_TIM1, LCD_READ_TIM2))
		return false;
	DIF_RUNCTRL = 0;
	DIF_RXFIFO_CFG = DIF_RXFIFO_CFG_RXBS_4_WORD | DIF_RXFIFO_CFG_RXFA_4 | DIF_RXFIFO_CFG_RXFC;
	DIF_CSREG = chip_select | (data ? lcd_data_bsconf : lcd_command_bsconf) |
		(data ? 0 : DIF_CSREG_CD);
	DIF_STARTLCDRD = 0;
	DIF_RUNCTRL = DIF_RUNCTRL_RUN;
	DIF_STARTLCDRD = DIF_STARTLCDRD_STARTREAD | ((size - 1) << DIF_STARTLCDRD_READBYTES_SHIFT);

	for (uint32_t i = 0; i < size; i++) {
		stopwatch_t started = stopwatch_get();

		while (DIF_RXFFS_STAT == 0 && stopwatch_elapsed_ms(started) < DIF_TIMEOUT_MS)
			test_watchdog_serve();
		if (DIF_RXFFS_STAT == 0) {
			DIF_RUNCTRL = 0;
			DIF_STARTLCDRD = 0;
			DIF_LCDTIM1 = previous_lcdtim1;
			DIF_LCDTIM2 = previous_lcdtim2;
			DIF_RUNCTRL = DIF_RUNCTRL_RUN;
			return false;
		}
		buffer[i] = DIF_RXD;
	}

	bool idle = dif_wait_idle();
	DIF_STARTLCDRD = 0;

	return idle && lcd_set_parallel_timings(previous_lcdtim1, previous_lcdtim2);
}

static bool dif_read_bytes(bool data, uint8_t *buffer, uint32_t size) {
	return dif_read_bytes_selected(DIF_CSREG_CS1, data, buffer, size);
}

static void lcd_configure_dif_gpio(void) {
	uint32_t control = GPIO_IS_ALT0 | GPIO_OS_ALT0 | GPIO_PS_ALT | GPIO_DATA_HIGH;
	GPIO_PIN(GPIO_DIF_CD) = control;
	GPIO_PIN(GPIO_DIF_CS1) = control;
	GPIO_PIN(GPIO_DIF_WR) = control;
	GPIO_PIN(GPIO_DIF_RD) = control;

	GPIO_PIN(GPIO_DIF_D0) = GPIO_IS_ALT0 | GPIO_OS_ALT0 | GPIO_PS_ALT;
	uint32_t data = GPIO_IS_ALT0 | GPIO_OS_ALT0 | GPIO_PS_ALT | GPIO_PDPU_PULLDOWN;
	GPIO_PIN(GPIO_DIF_D1) = data;
	GPIO_PIN(GPIO_DIF_D2) = data;
	GPIO_PIN(GPIO_DIF_D3) = data;
	GPIO_PIN(GPIO_DIF_D4) = data;
	GPIO_PIN(GPIO_DIF_D5) = data;
	GPIO_PIN(GPIO_DIF_D6) = data;
	GPIO_PIN(GPIO_DIF_D7) = data;
}

static void lcd_init_gpio(void) {
	GPIO_CLC = 1U << MOD_CLC_RMC_SHIFT;
	lcd_configure_dif_gpio();

	GPIO_PIN(GPIO_DIF_VD) = GPIO_PS_MANUAL | GPIO_DIR_IN;
	gpio_init_output(
		GPIO_DIF_RESET1,
		GPIO_OS_NONE,
		GPIO_PS_MANUAL,
		false,
		GPIO_PPEN_PUSHPULL,
		GPIO_PDPU_NONE,
		GPIO_ENAQ_OFF
	);
}

static void lcd_init_dif(void) {
	DIF_RUNCTRL = 0;
	DIF_CON = 0;
	DIF_PERREG = DIF_PERREG_DIFPERMODE_PARALLEL;
	DIF_TXFIFO_CFG = DIF_TXFIFO_CFG_TXBS_8_WORD | DIF_TXFIFO_CFG_TXFA_4 | DIF_TXFIFO_CFG_TXFC;
	DIF_RXFIFO_CFG = DIF_RXFIFO_CFG_RXBS_4_WORD | DIF_RXFIFO_CFG_RXFA_4 | DIF_RXFIFO_CFG_RXFC;
	DIF_LCDTIM1 = LCD_WRITE_TIM1;
	DIF_LCDTIM2 = LCD_WRITE_TIM2;
	DIF_CSREG = DIF_CSREG_CS1 | DIF_CSREG_CD | DIF_CSREG_BSCONF_OFF;
	DIF_RUNCTRL = DIF_RUNCTRL_RUN;
}

static bool lcd_sync_parallel_interface(void) {
	gpio_init_output(
		GPIO_DIF_CD,
		GPIO_OS_NONE,
		GPIO_PS_MANUAL,
		false,
		GPIO_PPEN_PUSHPULL,
		GPIO_PDPU_NONE,
		GPIO_ENAQ_OFF
	);
	gpio_init_output(
		GPIO_DIF_RD,
		GPIO_OS_NONE,
		GPIO_PS_MANUAL,
		true,
		GPIO_PPEN_PUSHPULL,
		GPIO_PDPU_NONE,
		GPIO_ENAQ_OFF
	);

	bool success = true;
	for (uint32_t i = 0; i < 4; i++)
		success &= dif_write_word(false, 0);

	gpio_set(GPIO_DIF_CD, true);
	gpio_set(GPIO_DIF_RD, false);
	GPIO_PIN(GPIO_DIF_CD) = GPIO_IS_ALT0 | GPIO_OS_ALT0 | GPIO_PS_ALT | GPIO_DATA_HIGH;
	GPIO_PIN(GPIO_DIF_RD) = GPIO_IS_ALT0 | GPIO_OS_ALT0 | GPIO_PS_ALT;

	return success;
}

static void lcd_reset_controller(void) {
	gpio_set(GPIO_DIF_RESET1, false);
	stopwatch_msleep_wd(10);
	gpio_set(GPIO_DIF_RESET1, true);
	stopwatch_msleep_wd(10);
}

static bool lcd_reset_and_init_controller(void) {
	lcd_command_bsconf = DIF_CSREG_BSCONF_1x8BIT;
	lcd_data_bsconf = DIF_CSREG_BSCONF_1x8BIT;
	lcd_controller_reset(lcd);

	return lcd->initialize();
}

static void transport_init(void) {
	lcd_init_gpio();
	lcd_init_dif();
}

static void transport_reset_controller(void) {
	lcd_reset_controller();
}

static bool transport_sync_parallel_interface(void) {
	return lcd_sync_parallel_interface();
}

static bool transport_write_command(uint8_t command) {
	return dif_write_word(true, command);
}

static bool transport_write_data(const uint8_t *data, uint32_t size) {
	bool success = true;

	for (uint32_t i = 0; i < size; i++)
		success &= dif_write_word(false, data[i]);

	return success;
}

static bool transport_read_data(uint8_t *data, uint32_t size) {
	return dif_read_bytes(true, data, size);
}

static const struct lcd_transport transport = {
	.init = transport_init,
	.reset_controller = transport_reset_controller,
	.sync_parallel_interface = transport_sync_parallel_interface,
	.write_command = transport_write_command,
	.write_data = transport_write_data,
	.read_data = transport_read_data,
};

const struct lcd_transport *lcd_transport = &transport;

static bool lcd_set_gram_window(uint16_t y, uint16_t height) {
	return lcd->set_window(0, lcd->width - 1, y, y + height - 1);
}

static bool lcd_draw_solid(uint32_t bsconf, uint16_t y, uint16_t height, uint16_t color) {
	lcd_data_bsconf = DIF_CSREG_BSCONF_1x8BIT;
	bool success = lcd_set_gram_window(y, height) && lcd_write_gram_command();
	lcd_data_bsconf = bsconf;

	for (uint32_t pixel = 0; pixel < lcd->width * height; pixel++) {
		success &= dif_write_word(false, color >> 8);
		success &= dif_write_word(false, color & 0xFF);
		if ((pixel & 0xFF) == 0)
			test_watchdog_serve();
	}

	return success;
}

static bool lcd_write_queued_pixel(uint16_t y, uint16_t color) {
	lcd_command_bsconf = DIF_CSREG_BSCONF_2x9BIT;
	lcd_data_bsconf = DIF_CSREG_BSCONF_2x9BIT;
	if (!lcd_set_gram_window(y, 1) || !dif_wait_idle())
		return false;

	DIF_RUNCTRL = 0;
	DIF_CSREG = DIF_CSREG_CS1 | DIF_CSREG_CD | lcd_command_bsconf;
	DIF_RUNCTRL = DIF_RUNCTRL_RUN;
	for (uint32_t i = 0; i < lcd->gram_write_command_size; i++)
		DIF_TXD = lcd->gram_write_command[i];
	DIF_CSREG = DIF_CSREG_CS1 | lcd_data_bsconf;
	DIF_TXD = color >> 8;
	DIF_TXD = color & 0xFF;

	return dif_wait_idle();
}

static bool lcd_prepare_gram(uint16_t y) {
	lcd_command_bsconf = DIF_CSREG_BSCONF_1x8BIT;
	lcd_data_bsconf = DIF_CSREG_BSCONF_1x8BIT;

	return lcd_set_gram_window(y, 1) && lcd_write_gram_command();
}

static bool lcd_write_pixels(uint32_t bsconf, uint16_t height, uint16_t color) {
	lcd_data_bsconf = bsconf;
	bool success = true;

	for (uint32_t pixel = 0; pixel < lcd->width * height; pixel++) {
		success &= dif_write_word(false, color >> 8);
		success &= dif_write_word(false, color & 0xFF);
		if ((pixel & 0xFF) == 0)
			test_watchdog_serve();
	}

	return success;
}

static bool lcd_read_gram_at(uint32_t bsconf, uint16_t x, uint16_t y, uint8_t *data, uint32_t size) {
	lcd_data_bsconf = DIF_CSREG_BSCONF_1x8BIT;
	bool success = lcd->set_window(x, x, y, y) && lcd_write_gram_read_command();
	lcd_data_bsconf = bsconf;

	return success && dif_read_bytes(true, data, size);
}

static bool lcd_read_gram(uint32_t bsconf, uint16_t y, uint8_t *data, uint32_t size) {
	return lcd_read_gram_at(bsconf, 0, y, data, size);
}

static bool lcd_read_gram_bytes(uint16_t y, uint8_t *data, uint32_t size) {
	uint8_t gram[3 + LCD_GRAM_TEST_BYTES_MAX] = { 0 };
	uint32_t dummy_size = lcd->rgb565_read_dummy_bytes;

	if (size > LCD_GRAM_TEST_BYTES_MAX ||
		!lcd_read_gram(DIF_CSREG_BSCONF_1x8BIT, y, gram, dummy_size + size))
		return false;
	for (uint32_t i = 0; i < size; i++)
		data[i] = gram[dummy_size + i];

	return true;
}

static bool lcd_read_pixel_1x8_at(uint16_t x, uint16_t y, uint16_t *pixel) {
	uint8_t gram[5] = { 0 };
	uint32_t dummy_size = lcd->rgb565_read_dummy_bytes;

	lcd_command_bsconf = DIF_CSREG_BSCONF_1x8BIT;
	if (!lcd_read_gram_at(DIF_CSREG_BSCONF_1x8BIT, x, y, gram, dummy_size + 2))
		return false;
	*pixel = gram[dummy_size] << 8 | gram[dummy_size + 1];

	return true;
}

static bool lcd_read_pixel_1x8(uint16_t y, uint16_t *pixel) {
	return lcd_read_pixel_1x8_at(0, y, pixel);
}


enum dif_conversion {
	DIF_CONVERSION_BM,
	DIF_CONVERSION_BC,
	DIF_CONVERSION_PBC,
	DIF_CONVERSION_INVERT,
};

static void configure_conversion(enum dif_conversion conversion) {
	DIF_RUNCTRL = 0;
	reset_data_conversion();
	if (conversion == DIF_CONVERSION_BM) {
		set_bmreg_mapping(0, 1);
		set_bmreg_mapping(1, 0);
	} else if (conversion == DIF_CONVERSION_BC) {
		DIF_BCSEL0 = 1;
		DIF_BCREG = 1;
	} else if (conversion == DIF_CONVERSION_PBC) {
		DIF_CON = DIF_CON_BM_8;
		DIF_PBCCON = DIF_PBCCON_PBBCONV_MODE;
	} else {
		DIF_INVERT_BIT = 1;
	}
	DIF_RUNCTRL = DIF_RUNCTRL_RUN;
}

static void disable_conversion(void) {
	DIF_RUNCTRL = 0;
	reset_data_conversion();
	DIF_CON = 0;
	DIF_RUNCTRL = DIF_RUNCTRL_RUN;
}

static void configure_pbc_data_conversion(void);

static void configure_read_conversion(enum dif_conversion conversion) {
	if (conversion == DIF_CONVERSION_PBC) {
		configure_pbc_data_conversion();
	} else {
		configure_conversion(conversion);
	}
	if (conversion == DIF_CONVERSION_BM) {
		DIF_RUNCTRL = 0;
		reset_data_conversion();
		set_bmreg_mapping(0, 3);
		set_bmreg_mapping(3, 0);
		DIF_RUNCTRL = DIF_RUNCTRL_RUN;
	}
}

static bool dif_read_bytes_with_conversion(
	enum dif_conversion conversion,
	bool data,
	uint8_t *buffer,
	uint32_t size
) {
	configure_read_conversion(conversion);
	bool success = dif_read_bytes(data, buffer, size);
	disable_conversion();

	return success;
}

static void configure_pbc_data_conversion(void) {
	DIF_RUNCTRL = 0;
	reset_data_conversion();
	DIF_CON = DIF_CON_BM_16;
	DIF_PBCCON = DIF_PBCCON_PBBCONV_MODE;
	DIF_BMREG0 = 0x56934A30;
	DIF_BMREG1 = 0x2D4922F6;
	DIF_BMREG2 = 0x040F39AC;
	DIF_BMREG3 = 0x1CC51062;
	DIF_BMREG4 = 0x779B6B38;
	DIF_BMREG5 = 0x000003FE;
	DIF_RUNCTRL = DIF_RUNCTRL_RUN;
}

static bool probe_pbc_lcd_data(uint16_t y, uint16_t color, uint16_t *pixel) {
	const uint16_t BASELINE_COLOR = 0xF800;
	uint16_t packet_x = lcd->set_cursor != NULL ? lcd->width - 1 : 0;

	if (!lcd_reset_and_init_controller() ||
		!lcd_draw_solid(DIF_CSREG_BSCONF_1x8BIT, y, 1, BASELINE_COLOR) ||
		!lcd_set_gram_window(y, 1) ||
		(lcd->set_cursor != NULL && !lcd->set_cursor(packet_x, y)) ||
		!lcd_write_gram_command())
		return false;
	lcd_data_bsconf = DIF_CSREG_BSCONF_1x8BIT;
	configure_pbc_data_conversion();
	bool success = dif_write_pbc_pixel_packet(color);
	disable_conversion();
	bool found = false;
	*pixel = 0;
	for (uint32_t x = 0; x < lcd->width; x++) {
		uint8_t gram[5] = { 0 };
		uint32_t dummy_size = lcd->rgb565_read_dummy_bytes;

		success &= lcd_read_gram_at(DIF_CSREG_BSCONF_1x8BIT, x, y, gram, dummy_size + 2);
		uint16_t candidate = gram[dummy_size] << 8 | gram[dummy_size + 1];
		if (candidate == color) {
			*pixel = candidate;
			found = true;
			break;
		}
	}

	return success && found;
}

static bool lcd_write_pbc_gram_command(void) {
	if (!dif_wait_idle())
		return false;
	DIF_RUNCTRL = 0;
	reset_data_conversion();
	DIF_CON = DIF_CON_BM_16;
	DIF_PBCCON = DIF_PBCCON_PBBCONV_MODE;
	DIF_CSREG = DIF_CSREG_CS1 | DIF_CSREG_CD | DIF_CSREG_BSCONF_2x8BIT;
	DIF_RUNCTRL = DIF_RUNCTRL_RUN;
	DIF_TPS_CTRL = 2;
	uint32_t first = lcd->gram_write_command[0];
	uint32_t second = lcd->gram_write_command[lcd->gram_write_command_size > 1 ? 1 : 0];
	DIF_TXD = first | (second << 8);
	DIF_TXD = (first | 1) | ((second | 1) << 8);

	return dif_wait_idle();
}

static bool lcd_write_gram_command_with_conversion(enum dif_conversion conversion) {
	bool success;

	if (conversion == DIF_CONVERSION_PBC) {
		success = lcd_write_pbc_gram_command();
	} else {
		DIF_RUNCTRL = 0;
		reset_data_conversion();

		if (conversion == DIF_CONVERSION_BM) {
			set_bmreg_mapping(0, 1);
			set_bmreg_mapping(1, 0);
		} else if (conversion == DIF_CONVERSION_BC) {
			DIF_BCSEL0 = 1;
		} else {
			DIF_INVERT_BIT = 1;
		}
		DIF_RUNCTRL = DIF_RUNCTRL_RUN;
		success = true;
		for (uint32_t i = 0; i < lcd->gram_write_command_size; i++) {
			uint8_t command = lcd->gram_write_command[i];

			if (conversion != DIF_CONVERSION_BM)
				command |= 1;
			success &= dif_write_word(true, command);
		}
	}
	disable_conversion();

	return success;
}

static bool probe_lcd_command_conversion(enum dif_conversion conversion, uint16_t y, uint16_t *pixel) {
	const uint16_t BASELINE_COLOR = 0x001F;
	const uint16_t COMMAND_COLOR = 0x1234;

	if (!lcd_reset_and_init_controller() ||
		!lcd_draw_solid(DIF_CSREG_BSCONF_1x8BIT, y, 1, BASELINE_COLOR))
		return false;
	lcd_data_bsconf = DIF_CSREG_BSCONF_1x8BIT;
	bool success = lcd_set_gram_window(y, 1);
	success &= lcd_write_gram_command_with_conversion(conversion);
	success &= lcd_write_pixels(DIF_CSREG_BSCONF_1x8BIT, 1, COMMAND_COLOR);
	success &= lcd_read_pixel_1x8(y, pixel);

	return success;
}

static int32_t find_pixel(const uint8_t *data, uint32_t size, uint16_t pixel) {
	for (uint32_t i = 0; i + 1 < size; i++) {
		if (data[i] == (pixel >> 8) && data[i + 1] == (pixel & 0xFF))
			return i;
	}

	return -1;
}

static uint32_t lcd_blit_scanline[LCD_BLIT_SCANLINE_WORDS_MAX] __attribute__((aligned(16)));

static void lcd_dma_start(const uint32_t *source, uint32_t words) {
	DMAC_TC_CLEAR = BIT(DMA_TX_CHANNEL);
	DMAC_ERR_CLEAR = BIT(DMA_TX_CHANNEL);
	DMAC_CH_SRC_ADDR(DMA_TX_CHANNEL) = (uint32_t) source;
	DMAC_CH_DST_ADDR(DMA_TX_CHANNEL) = (uint32_t) &DIF_TXD;
	DMAC_CH_CONTROL(DMA_TX_CHANNEL) = (
		words | DMAC_CH_CONTROL_SB_SIZE_SZ_4 | DMAC_CH_CONTROL_DB_SIZE_SZ_4 |
		DMAC_CH_CONTROL_S_WIDTH_DWORD | DMAC_CH_CONTROL_D_WIDTH_DWORD | DMAC_CH_CONTROL_S_AHB1 |
		DIF_DMA_TX_AHB | DMAC_CH_CONTROL_SI | DMAC_CH_CONTROL_I
	);
	DMAC_CH_CONFIG(DMA_TX_CHANNEL) = (
		(DIF_DMA_TX_REQUEST << DMAC_CH_CONFIG_DST_PERIPH_SHIFT) | DMAC_CH_CONFIG_FLOW_CTRL_MEM2PER |
		DMAC_CH_CONFIG_INT_MASK_ERR | DMAC_CH_CONFIG_INT_MASK_TC | DMAC_CH_CONFIG_ENABLE
	);
	DIF_ISR = DIF_ISR_TXBREQ;
}

static bool lcd_dma_wait(void) {
	stopwatch_t start = stopwatch_get();
	while ((DMAC_RAW_TC_STATUS & BIT(DMA_TX_CHANNEL)) == 0 &&
		(DMAC_RAW_ERR_STATUS & BIT(DMA_TX_CHANNEL)) == 0 && stopwatch_elapsed_ms(start) < DIF_TIMEOUT_MS)
		test_watchdog_serve();

	return (DMAC_RAW_TC_STATUS & BIT(DMA_TX_CHANNEL)) != 0 &&
		(DMAC_RAW_ERR_STATUS & BIT(DMA_TX_CHANNEL)) == 0;
}

static bool lcd_blit_scanline_dma(uint32_t words) {
	lcd_dma_start(lcd_blit_scanline, words);
	return lcd_dma_wait();
}

static void test_continuous_dma_blit(void) {
	uint32_t words = lcd->width / 2;
	uint32_t completed = 0;

	test_category("Full-screen continuous DMA blit");
	if (!test_check("DMA blit scanline fits the staging buffer",
			words != 0 && words <= ARRAY_SIZE(lcd_blit_scanline)))
		return;
	for (uint32_t word = 0; word < words; word++)
		lcd_blit_scanline[word] = LCD_BLIT_RED_PIXEL_PAIR;

	lcd_board_enable_backlight();
	if (!test_check("DMA blit initializes the controller", lcd_reset_and_init_controller()))
		return;
	lcd_command_bsconf = DIF_CSREG_BSCONF_1x8BIT;
	lcd_data_bsconf = DIF_CSREG_BSCONF_1x8BIT;
	if (!test_check("DMA blit selects the full panel window",
			lcd->set_window(0, lcd->width - 1, 0, lcd->height - 1) &&
			(lcd->set_cursor == NULL || lcd->set_cursor(0, 0))))
		return;
	if (!test_check("DMA blit issues the GRAM write command", lcd_write_gram_command()))
		return;

	cpu_enable_irq(false);
	DMAC_CH_CONFIG(DMA_TX_CHANNEL) = 0;
	DMAC_TC_CLEAR = BIT(DMA_TX_CHANNEL);
	DMAC_ERR_CLEAR = BIT(DMA_TX_CHANNEL);
	DMAC_CONFIG = DMAC_CONFIG_ENABLE;
	dmac_request_select(DIF_DMA_TX_REQUEST, DIF_DMA_TX_SELECT);
	DIF_IMSC = DIF_IMSC_TXBREQ;
	DIF_DMAE = DIF_DMAE_TXBREQ;

	for (uint32_t row = 0; row < lcd->height; row++) {
		if ((row % LCD_BLIT_PROGRESS_ROWS) == 0)
			printf("# DMA blit row %u\n", (unsigned int) row);
		if (!dif_wait_idle())
			break;
		DIF_RUNCTRL = 0;
		DIF_TXFIFO_CFG = DIF_TXFIFO_CFG_TXBS_8_WORD | DIF_TXFIFO_CFG_TXFA_2;
		DIF_CSREG = DIF_CSREG_CS1 | DIF_CSREG_BSCONF_2x8BIT;
		DIF_RUNCTRL = DIF_RUNCTRL_RUN;
		if (!lcd_blit_scanline_dma(words))
			break;
		completed++;
		test_watchdog_serve();
	}

	bool drained = dif_wait_idle();
	uint32_t error_status = DMAC_RAW_ERR_STATUS;
	uint32_t fifo_stages = DIF_TXFFS_STAT;
	uint32_t packet_size = DIF_TPS_CTRL;
	uint32_t error_sources = DIF_ERRIRQSS;

	DIF_DMAE = 0;
	DIF_IMSC = 0;
	DMAC_CH_CONFIG(DMA_TX_CHANNEL) = 0;
	DIF_RUNCTRL = 0;
	DIF_TXFIFO_CFG = DIF_TXFIFO_CFG_TXBS_8_WORD | DIF_TXFIFO_CFG_TXFA_4 | DIF_TXFIFO_CFG_TXFC;
	DIF_CSREG = DIF_CSREG_CS1 | DIF_CSREG_BSCONF_1x8BIT;
	DIF_RUNCTRL = DIF_RUNCTRL_RUN;

	printf("# DMA blit finished %u of %u scanlines\n",
		(unsigned int) completed, (unsigned int) lcd->height);
	test_eq_u32("DMA blit reaches terminal count on every scanline", lcd->height, completed);
	test_eq_u32("DMA blit has no bus errors", 0, error_status & BIT(DMA_TX_CHANNEL));
	test_check("DMA blit completes", drained);
	test_eq_u32("DMA blit drains TX FIFO", 0, fifo_stages);
	test_eq_u32("DMA blit does not use TPS_CTRL", 0, packet_size);
	test_eq_u32("DMA blit has no TX FIFO overflow", 0, error_sources & DIF_ERRIRQSS_TXFOFL);
}

static uint32_t lcd_dma_source[LCD_DMA_SOURCE_WORDS] __attribute__((aligned(16)));

static void cpu_delay_loops(uint32_t loops) {
	for (volatile uint32_t i = 0; i < loops; i++) {
	}
}

/* The DMA bursts match the DIF TX bursts, so one TX burst request moves one DMA burst */
static bool lcd_dma_source_prepare(void) {
	if (!lcd_reset_and_init_controller())
		return false;
	lcd_command_bsconf = DIF_CSREG_BSCONF_1x8BIT;
	lcd_data_bsconf = DIF_CSREG_BSCONF_1x8BIT;
	if (!lcd->set_window(0, lcd->width - 1, 0, lcd->height - 1))
		return false;
	if (lcd->set_cursor != NULL && !lcd->set_cursor(0, 0))
		return false;
	if (!lcd_write_gram_command() || !dif_wait_idle())
		return false;

	cpu_enable_irq(false);
	DMAC_CH_CONFIG(DMA_TX_CHANNEL) = 0;
	DMAC_CONFIG = DMAC_CONFIG_ENABLE;
	dmac_request_select(DIF_DMA_TX_REQUEST, DIF_DMA_TX_SELECT);
	DIF_IMSC = DIF_IMSC_TXBREQ;
	DIF_DMAE = DIF_DMAE_TXBREQ;
	DIF_RUNCTRL = 0;
	DIF_TXFIFO_CFG = DIF_TXFIFO_CFG_TXBS_4_WORD | DIF_TXFIFO_CFG_TXFA_2;
	DIF_CSREG = DIF_CSREG_CS1 | DIF_CSREG_BSCONF_2x8BIT;
	DIF_RUNCTRL = DIF_RUNCTRL_RUN;
	return true;
}

static bool lcd_dma_source_finish(void) {
	bool is_done = lcd_dma_wait() && dif_wait_idle();

	DIF_DMAE = 0;
	DIF_IMSC = 0;
	DMAC_CH_CONFIG(DMA_TX_CHANNEL) = 0;
	DIF_RUNCTRL = 0;
	DIF_TXFIFO_CFG = DIF_TXFIFO_CFG_TXBS_8_WORD | DIF_TXFIFO_CFG_TXFA_4 | DIF_TXFIFO_CFG_TXFC;
	DIF_CSREG = DIF_CSREG_CS1 | DIF_CSREG_BSCONF_1x8BIT;
	DIF_RUNCTRL = DIF_RUNCTRL_RUN;
	return is_done;
}

static bool lcd_read_source_pixel(uint32_t word, uint16_t *pixel) {
	uint32_t index = word * 2;
	return lcd_read_pixel_1x8_at(index % lcd->width, index / lcd->width, pixel);
}

static void test_dma_source_write(void) {
	test_category("DMA reads the source at the bus time of each burst");
	for (uint32_t word = 0; word < LCD_DMA_SOURCE_WORDS; word++)
		lcd_dma_source[word] = LCD_BLIT_RED_PIXEL_PAIR;

	if (!test_check("reference DMA transfer starts", lcd_dma_source_prepare()))
		return;
	stopwatch_t start = stopwatch_get();
	lcd_dma_start(lcd_dma_source, LCD_DMA_SOURCE_WORDS);
	bool is_reference_done = lcd_dma_source_finish();
	uint32_t transfer_us = stopwatch_elapsed_us(start);
	if (!test_check("reference DMA transfer completes", is_reference_done))
		return;

	start = stopwatch_get();
	cpu_delay_loops(LCD_DMA_CALIBRATION_LOOPS);
	uint32_t calibration_us = MAX(stopwatch_elapsed_us(start), 1U);
	uint32_t half_transfer_loops = (uint64_t) LCD_DMA_CALIBRATION_LOOPS * transfer_us / 2 / calibration_us;

	/* No MMIO access between the start and the writes: the CPU sees no DMA progress in between */
	if (!test_check("patched DMA transfer starts", lcd_dma_source_prepare()))
		return;
	lcd_dma_start(lcd_dma_source, LCD_DMA_SOURCE_WORDS);
	cpu_delay_loops(half_transfer_loops);
	for (uint32_t i = 0; i < LCD_DMA_PATCH_WORDS; i++) {
		lcd_dma_source[LCD_DMA_SENT_PATCH_WORD + i] = LCD_BLIT_BLUE_PIXEL_PAIR;
		lcd_dma_source[LCD_DMA_SOURCE_WORDS - LCD_DMA_PATCH_WORDS + i] = LCD_BLIT_GREEN_PIXEL_PAIR;
	}
	bool is_patched_done = lcd_dma_source_finish();
	printf("# DMA transfer %u us, source patched after %u delay loops\n",
		(unsigned int) transfer_us, (unsigned int) half_transfer_loops);
	if (!test_check("patched DMA transfer completes", is_patched_done))
		return;

	uint16_t sent_pixel = 0;
	uint16_t unsent_pixel = 0;
	test_check("GRAM readback of the patched words completes",
		lcd_read_source_pixel(LCD_DMA_SENT_PATCH_WORD + LCD_DMA_PATCH_WORDS / 2, &sent_pixel) &&
		lcd_read_source_pixel(LCD_DMA_SOURCE_WORDS - LCD_DMA_PATCH_WORDS / 2, &unsent_pixel));
	test_eq_u32("words sent before the CPU write keep the old data", LCD_RED_PIXEL, sent_pixel);
	test_eq_u32("words sent after the CPU write carry the new data", LCD_GREEN_PIXEL, unsent_pixel);
}

#define INBAND_GRAM_BYTES 20
#define INBAND_CS1_3X8 (DIF_TXD_INBAND_CS1 | DIF_TXD_INBAND_FORMAT_3x8BIT)
#define INBAND_CS1_3X8_BYTE (INBAND_CS1_3X8 >> 24)
#define INBAND_3X8_BYTE (DIF_TXD_INBAND_FORMAT_3x8BIT >> 24)

static const uint32_t INBAND_STRIPE[] = { 0x704010, 0x714111, 0x724212, 0x734313 };
static const uint32_t INBAND_YUV_RED[] = { 0x515AF0, 0x515AF0 };

struct inband_frame {
	const char *name;
	uint32_t csreg;
	uint32_t control;
	void (*configure)(void);
	bool use_dma;
	const uint32_t *data;
	uint32_t word_count;
	uint8_t gram[INBAND_GRAM_BYTES];
};

static uint32_t pack_color_coefficients(int32_t first, int32_t second, int32_t third) {
	return ((uint32_t) first & 0x3FF) |
		(((uint32_t) second & 0x3FF) << 10) |
		(((uint32_t) third & 0x3FF) << 20);
}

static void configure_byte_swap_matrix(void) {
	DIF_COEFF_REG1 = pack_color_coefficients(0, 0, 128);
	DIF_COEFF_REG2 = pack_color_coefficients(0, 128, 0);
	DIF_COEFF_REG3 = pack_color_coefficients(128, 0, 0);
	DIF_OFFSET = 0;
}

static void configure_control_bit_bmreg(void) {
	set_bmreg_mapping(31, 0);
}

static void configure_firmware_yuv(void) {
	DIF_COEFF_REG1 = pack_color_coefficients(0, 258, 149);
	DIF_COEFF_REG2 = pack_color_coefficients(-104, -50, 149);
	DIF_COEFF_REG3 = pack_color_coefficients(204, 0, 149);
	DIF_OFFSET = pack_color_coefficients(128, 128, 16);
	DIF_BMREG0 = 0x56934A30;
	DIF_BMREG1 = 0x2D4922F6;
	DIF_BMREG2 = 0x040F39AC;
	DIF_BMREG3 = 0x1CC51062;
	DIF_BMREG4 = 0x779B6B38;
	DIF_BMREG5 = 0x000003FE;
}

static bool dif_write_inband_txd(const uint32_t *words, uint32_t count) {
	bool success = true;

	for (uint32_t i = 0; i < count; i++) {
		DIF_TXD = words[i];
		success &= dif_wait_idle();
	}

	return success;
}

static bool dif_write_inband_dma(const uint32_t *words, uint32_t count) {
	for (uint32_t i = 0; i < count; i++)
		lcd_blit_scanline[i] = words[i];

	DMAC_CH_CONFIG(DMA_TX_CHANNEL) = 0;
	DMAC_CONFIG = DMAC_CONFIG_ENABLE;
	dmac_request_select(DIF_DMA_TX_REQUEST, DIF_DMA_TX_SELECT);
	DIF_IMSC = DIF_IMSC_TXBREQ;
	DIF_DMAE = DIF_DMAE_TXBREQ;
	DIF_TPS_CTRL = count;
	bool success = lcd_blit_scanline_dma(count) && dif_wait_idle();

	DIF_DMAE = 0;
	DIF_IMSC = 0;
	DMAC_CH_CONFIG(DMA_TX_CHANNEL) = 0;

	return success;
}

static bool dif_write_inband(
	uint32_t csreg,
	void (*configure)(void),
	bool use_dma,
	const uint32_t *words,
	uint32_t count
) {
	DIF_RUNCTRL = 0;
	if (configure != NULL)
		configure();
	DIF_PERREG = DIF_PERREG_DIFPERMODE_PARALLEL | DIF_PERREG_INBAND;
	DIF_CSREG = csreg;
	DIF_RUNCTRL = DIF_RUNCTRL_RUN;

	bool success = use_dma ? dif_write_inband_dma(words, count) : dif_write_inband_txd(words, count);

	DIF_RUNCTRL = 0;
	reset_data_conversion();
	DIF_COEFF_REG1 = 0;
	DIF_COEFF_REG2 = 0;
	DIF_COEFF_REG3 = 0;
	DIF_OFFSET = 0;
	DIF_PERREG = DIF_PERREG_DIFPERMODE_PARALLEL;
	DIF_CSREG = DIF_CSREG_CS1 | DIF_CSREG_BSCONF_1x8BIT;
	DIF_RUNCTRL = DIF_RUNCTRL_RUN;

	return success;
}

static bool lcd_read_gram_row(uint8_t *gram, uint32_t size) {
	uint8_t row[3 + INBAND_GRAM_BYTES] = { 0 };
	uint32_t dummy_size = lcd->rgb565_read_dummy_bytes;

	lcd_command_bsconf = DIF_CSREG_BSCONF_1x8BIT;
	lcd_data_bsconf = DIF_CSREG_BSCONF_1x8BIT;
	if (!lcd_set_gram_window(0, 1) || !lcd_write_gram_read_command() || !dif_read_bytes(true, row, dummy_size + size))
		return false;
	for (uint32_t i = 0; i < size; i++)
		gram[i] = row[dummy_size + i];

	return true;
}

static bool lcd_prepare_inband_row(void) {
	return lcd_reset_and_init_controller() &&
		lcd_draw_solid(DIF_CSREG_BSCONF_1x8BIT, 0, 1, 0x5A5A) &&
		lcd_set_gram_window(0, 1);
}

static void check_inband_frame(const struct inband_frame *frame) {
	uint32_t words[ARRAY_SIZE(INBAND_STRIPE)] = { 0 };
	uint8_t gram[INBAND_GRAM_BYTES] = { 0 };

	printf("# %s: control byte %02lX, CSREG %02lX, %s\n", frame->name, frame->control >> 24, frame->csreg,
		frame->use_dma ? "DMA" : "TXD");
	for (uint32_t i = 0; i < frame->word_count; i++)
		words[i] = frame->control | frame->data[i];
	test_check("in-band GRAM row is prepared", lcd_prepare_inband_row() && lcd_write_gram_command());
	test_check("in-band frame transfer completes",
		dif_write_inband(frame->csreg, frame->configure, frame->use_dma, words, frame->word_count));
	test_check("GRAM row read completes", lcd_read_gram_row(gram, sizeof(gram)));
	test_eq_memory("in-band frame GRAM bytes", frame->gram, gram, sizeof(gram));
}

static void test_inband_control(void) {
	static const struct inband_frame FRAMES[] = {
		{ "CS1 data", DIF_CSREG_CS1 | DIF_CSREG_BSCONF_3x8BIT, INBAND_CS1_3X8, NULL, false, INBAND_STRIPE, 4, {
			0x10, 0x40, 0x70, 0x11, 0x41, 0x71, 0x12, 0x42, 0x72, 0x13,
			0x43, 0x73, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A,
		} },
		{ "no chip select", DIF_CSREG_CS1 | DIF_CSREG_BSCONF_3x8BIT, DIF_TXD_INBAND_FORMAT_3x8BIT,
			NULL, false, INBAND_STRIPE, 4, {
			0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A,
			0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A,
		} },
		{ "CS1 command", DIF_CSREG_CS1 | DIF_CSREG_BSCONF_3x8BIT, INBAND_CS1_3X8 | DIF_TXD_INBAND_CD,
			NULL, false, INBAND_STRIPE, 4, {
			0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A,
			0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A,
		} },
		{ "CS2 data", DIF_CSREG_CS1 | DIF_CSREG_BSCONF_3x8BIT, DIF_TXD_INBAND_CS2 | DIF_TXD_INBAND_FORMAT_3x8BIT,
			NULL, false, INBAND_STRIPE, 4, {
			0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A,
			0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A,
		} },
		{ "CS3 data", DIF_CSREG_CS1 | DIF_CSREG_BSCONF_3x8BIT, DIF_TXD_INBAND_CS3 | DIF_TXD_INBAND_FORMAT_3x8BIT,
			NULL, false, INBAND_STRIPE, 4, {
			0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A,
			0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A,
		} },
		{ "all chip selects", DIF_CSREG_CS1 | DIF_CSREG_BSCONF_3x8BIT, (
			DIF_TXD_INBAND_CS1 | DIF_TXD_INBAND_CS2 | DIF_TXD_INBAND_CS3 | DIF_TXD_INBAND_FORMAT_3x8BIT
		), NULL, false, INBAND_STRIPE, 4, {
			0x10, 0x40, 0x70, 0x11, 0x41, 0x71, 0x12, 0x42, 0x72, 0x13,
			0x43, 0x73, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A,
		} },
		{ "CSREG without CS1 and with CD", DIF_CSREG_CD | DIF_CSREG_CS2 | DIF_CSREG_BSCONF_1x8BIT, INBAND_CS1_3X8,
			NULL, false, INBAND_STRIPE, 4, {
			0x10, 0x40, 0x70, 0x11, 0x41, 0x71, 0x12, 0x42, 0x72, 0x13,
			0x43, 0x73, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A,
		} },
		{ "converted", DIF_CSREG_CS1 | DIF_CSREG_BSCONF_3x8BIT, INBAND_CS1_3X8 | DIF_TXD_INBAND_GRACMD,
			configure_byte_swap_matrix, false, INBAND_STRIPE, 4, {
			0x70, 0x40, 0x10, 0x71, 0x41, 0x11, 0x72, 0x42, 0x12, 0x73,
			0x43, 0x13, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A,
		} },
		{ "converted", DIF_CSREG_CS1 | DIF_CSREG_BSCONF_3x8BIT, INBAND_CS1_3X8 | DIF_TXD_INBAND_GRACMD,
			configure_byte_swap_matrix, true, INBAND_STRIPE, 4, {
			0x70, 0x40, 0x10, 0x71, 0x41, 0x11, 0x72, 0x42, 0x12, 0x73,
			0x43, 0x13, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A,
		} },
		{ "BMREG clears CS1 only on the bus", DIF_CSREG_CS1 | DIF_CSREG_BSCONF_3x8BIT,
			DIF_TXD_INBAND_CS1 | DIF_TXD_INBAND_FORMAT_4x8BIT, configure_control_bit_bmreg, false,
			INBAND_STRIPE, 4, {
			0x10, 0x40, 0x70, INBAND_3X8_BYTE, 0x11, 0x41, 0x71, INBAND_CS1_3X8_BYTE, 0x12, 0x42,
			0x72, INBAND_3X8_BYTE, 0x13, 0x43, 0x73, INBAND_CS1_3X8_BYTE, 0x5A, 0x5A, 0x5A, 0x5A,
		} },
		{ "firmware BT.601 VUY red", DIF_CSREG_CS1 | DIF_CSREG_BSCONF_3x8BIT, INBAND_CS1_3X8 | DIF_TXD_INBAND_GRACMD,
			configure_firmware_yuv, true, INBAND_YUV_RED, 2, {
			0xFE, 0x00, 0x00, 0xFE, 0x00, 0x00, 0x5A, 0x5A, 0x5A, 0x5A,
			0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A,
		} },
	};
	static const uint8_t COMMAND_GRAM[INBAND_GRAM_BYTES] = {
		0x12, 0x34, 0x56, 0x78, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A,
		0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A,
	};

	test_category("In-band chip select, CD, and data format");
	lcd_board_enable_backlight();
	for (uint32_t i = 0; i < ARRAY_SIZE(FRAMES); i++)
		check_inband_frame(&FRAMES[i]);

	test_category("In-band GRAM command");
	const uint32_t command_control = DIF_TXD_INBAND_CS1 | DIF_TXD_INBAND_CD | DIF_TXD_INBAND_FORMAT_1x8BIT;
	const uint32_t data_control = DIF_TXD_INBAND_CS1 | DIF_TXD_INBAND_FORMAT_2x8BIT;
	const uint32_t words[] = {
		command_control | lcd->gram_write_command[0],
		command_control | lcd->gram_write_command[1],
		data_control | 0x3412,
		data_control | 0x7856,
	};
	uint8_t gram[INBAND_GRAM_BYTES] = { 0 };
	test_check("in-band command row is prepared", lcd_prepare_inband_row());
	test_check("in-band command transfer completes",
		dif_write_inband(DIF_CSREG_BSCONF_1x8BIT, NULL, false, words, ARRAY_SIZE(words)));
	test_check("GRAM row read completes", lcd_read_gram_row(gram, sizeof(gram)));
	test_eq_memory("in-band CD selects the GRAM write command", COMMAND_GRAM, gram, sizeof(gram));
}

int main(void) {
	test_start("DIFv2 LCD interface test");
	test_reset_values();
	test_module_id("module ID", 0xF043C000, DIF_ID);
	transport_init();
	lcd_board_initialize_light();

	test_category("Controller detection and initialization");
	uint32_t detected_id = UINT32_MAX;
	lcd = lcd_controller_detect(&detected_id);
	test_check("supported LCD controller detected", lcd != NULL);
	if (lcd == NULL)
		return test_finish();
	test_check(
		"controller ID is supported by selected backend",
		lcd_controller_matches_id(lcd, detected_id)
	);
	test_check("controller initializes", lcd_reset_and_init_controller());

	test_continuous_dma_blit();
	test_dma_source_write();
	test_inband_control();

	uint16_t probe_pixel = 0;
	test_category("TXD ordering across CD changes");
	lcd_board_enable_backlight();
	test_check("controller reset before queued polling transfer", lcd_reset_and_init_controller());
	test_check("queued 2x9 GRAM write completes", lcd_write_queued_pixel(0, 0x1234));
	test_check("GRAM read after queued write completes", lcd_read_pixel_1x8(0, &probe_pixel));
	test_eq_u32("later CSREG CD does not reclassify earlier TXD", 0x1234, probe_pixel);

	test_category("Direct polling command BSCONF writes");
	for (uint32_t i = 0; i < ARRAY_SIZE(LCD_DIRECT_PROFILES); i++) {
		const struct lcd_bsconf_profile *profile = &LCD_DIRECT_PROFILES[i];
		uint16_t pixel = 0;

		printf("# command BSCONF %s\n", profile->name);
		test_check("controller reset before command BSCONF", lcd_reset_and_init_controller());
		lcd_command_bsconf = profile->value;
		lcd_data_bsconf = DIF_CSREG_BSCONF_1x8BIT;
		test_check("command BSCONF stripe write completes",
			lcd_draw_solid(DIF_CSREG_BSCONF_1x8BIT, 0, 16, profile->color));
		test_check("command BSCONF stripe read completes", lcd_read_pixel_1x8(0, &pixel));
		test_eq_u32("command BSCONF selects the correct GRAM address", profile->color, pixel);
	}

	test_category("Direct polling data BSCONF writes");
	for (uint32_t i = 0; i < ARRAY_SIZE(LCD_DIRECT_PROFILES); i++) {
		const struct lcd_bsconf_profile *profile = &LCD_DIRECT_PROFILES[i];
		uint16_t pixel = 0;

		printf("# data BSCONF %s\n", profile->name);
		test_check("controller reset before data BSCONF", lcd_reset_and_init_controller());
		lcd_command_bsconf = DIF_CSREG_BSCONF_1x8BIT;
		test_check("data BSCONF stripe write completes", lcd_draw_solid(profile->value, 0, 16, profile->color));
		test_check("data BSCONF stripe read completes", lcd_read_pixel_1x8(0, &pixel));
		test_eq_u32("data BSCONF writes the expected RGB565 pixel", profile->color, pixel);
	}

	for (uint32_t tps = 0; tps < 2; tps++) {
		bool use_tps = tps != 0;

		test_category(use_tps ? "TPS-packed command BSCONF writes" : "Polling-packed command BSCONF writes");
		for (uint32_t t = 0; t < ARRAY_SIZE(LCD_TXFA_PROFILES); t++) {
			const struct lcd_txfa_profile *txfa = &LCD_TXFA_PROFILES[t];

			for (uint32_t i = 0; i < ARRAY_SIZE(LCD_PACKED_BSCONF_PROFILES); i++) {
				const struct lcd_packed_bsconf_profile *profile = &LCD_PACKED_BSCONF_PROFILES[i];
				uint16_t command_words[ARRAY_SIZE(lcd->gram_write_command)] = { 0 };
				uint32_t stream_words = 0;
				uint16_t pixel = 0;

				if (!packed_words_fit_alignment(profile, txfa->align))
					continue;
				for (uint32_t byte = 0; byte < lcd->gram_write_command_size; byte++) {
					command_words[byte] = lcd->gram_write_command[byte] |
						(profile->word_bits == 9 ? BIT(8) : 0);
				}

				printf("# %s command BSCONF %s TXFA %s\n",
					use_tps ? "TPS" : "polling", profile->name, txfa->name);
				test_check("controller reset before packed command", lcd_reset_and_init_controller());
				test_check("packed command baseline write completes",
					lcd_draw_solid(DIF_CSREG_BSCONF_1x8BIT, 0, 1, 0x001F));
				lcd_command_bsconf = DIF_CSREG_BSCONF_1x8BIT;
				lcd_data_bsconf = DIF_CSREG_BSCONF_1x8BIT;
				test_check("packed command GRAM address write completes", lcd_set_gram_window(0, 1));
				test_check("packed GRAM command completes", dif_write_pattern_stream(
					true,
					profile,
					txfa,
					use_tps,
					command_words,
					lcd->gram_write_command_size,
					&stream_words
				));
				test_check("packed command emits complete instructions",
					stream_words % lcd->gram_write_command_size == 0);
				lcd_command_bsconf = DIF_CSREG_BSCONF_1x8BIT;
				lcd_data_bsconf = DIF_CSREG_BSCONF_1x8BIT;
				test_check("row write after packed command completes",
					lcd_write_pixels(DIF_CSREG_BSCONF_1x8BIT, 1, 0x1234));
				test_check("pixel read after packed command completes", lcd_read_pixel_1x8(0, &pixel));
				test_eq_u32("packed BSCONF command selects GRAM", 0x1234, pixel);
			}
		}

		test_category(use_tps ? "TPS-packed data BSCONF writes" : "Polling-packed data BSCONF writes");
		for (uint32_t t = 0; t < ARRAY_SIZE(LCD_TXFA_PROFILES); t++) {
			const struct lcd_txfa_profile *txfa = &LCD_TXFA_PROFILES[t];

			for (uint32_t i = 0; i < ARRAY_SIZE(LCD_PACKED_BSCONF_PROFILES); i++) {
				const struct lcd_packed_bsconf_profile *profile = &LCD_PACKED_BSCONF_PROFILES[i];
				uint16_t pattern[] = {
					profile->word_bits == 9 ? 0x112 : 0x12,
					profile->word_bits == 9 ? 0x134 : 0x34,
				};
				uint8_t expected[LCD_GRAM_TEST_BYTES_MAX] = { 0 };
				uint8_t actual[sizeof(expected)] = { 0 };
				uint32_t stream_words = LCD_GRAM_TEST_BYTES_MAX;

				if (!packed_words_fit_alignment(profile, txfa->align))
					continue;
				printf("# %s data BSCONF %s TXFA %s\n",
					use_tps ? "TPS" : "polling", profile->name, txfa->name);
				test_check("controller reset before packed data", lcd_reset_and_init_controller());
				test_check("packed data prepares GRAM", lcd_prepare_gram(0));
				test_check("packed GRAM row completes", dif_write_pattern_row(
					profile,
					txfa,
					use_tps,
					pattern,
					ARRAY_SIZE(pattern)
				));
				for (uint32_t word = 0; word < stream_words; word++)
					expected[word] = (word & 1) == 0 ? 0x12 : 0x34;
				lcd_command_bsconf = DIF_CSREG_BSCONF_1x8BIT;
				test_check("packed GRAM data read completes", lcd_read_gram_bytes(0, actual, stream_words));
				test_eq_memory("packed BSCONF data preserves every bus byte", expected, actual, stream_words);
			}
		}
	}

	test_eq_u32("direct polling does not use TPS_CTRL", 0, DIF_TPS_CTRL);
	test_eq_u32("direct writes drain TX FIFO", 0, DIF_TXFFS_STAT);
	test_eq_u32("direct writes have no FIFO errors", 0, DIF_ERRIRQSS &
		(DIF_ERRIRQSS_TXFOFL | DIF_ERRIRQSS_TXUFL));

	test_category("Command reads with BSCONF");
	uint8_t reference_id[2] = { 0 };
	test_check("controller reset before command reads", lcd_reset_and_init_controller());
	lcd_command_bsconf = DIF_CSREG_BSCONF_1x8BIT;
	test_check("reference command read completes", dif_read_bytes(false, reference_id, sizeof(reference_id)));
	for (uint32_t i = 0; i < ARRAY_SIZE(LCD_BSCONF_PROFILES); i++) {
		const struct lcd_bsconf_profile *profile = &LCD_BSCONF_PROFILES[i];
		uint8_t id[2] = { 0 };

		printf("# command read BSCONF %s\n", profile->name);
		test_check("controller reset before command BSCONF read", lcd_reset_and_init_controller());
		lcd_command_bsconf = profile->value;
		test_check("command BSCONF read completes", dif_read_bytes(false, id, sizeof(id)));
		test_eq_memory("command BSCONF read matches reference", reference_id, id, sizeof(id));
	}
	static const struct conversion_profile {
		const char *name;
		enum dif_conversion conversion;
	} CONVERSION_PROFILES[] = {
		{ "BMREG", DIF_CONVERSION_BM },
		{ "BCREG", DIF_CONVERSION_BC },
		{ "PBCCON", DIF_CONVERSION_PBC },
		{ "INVERT_BIT", DIF_CONVERSION_INVERT },
	};
	test_category("CD=1 command writes with data conversion enabled");
	for (uint32_t i = 0; i < ARRAY_SIZE(CONVERSION_PROFILES); i++) {
		const struct conversion_profile *profile = &CONVERSION_PROFILES[i];
		uint16_t pixel = 0;

		printf("# command write with %s\n", profile->name);
		test_check("converted CD=1 GRAM command completes",
			probe_lcd_command_conversion(profile->conversion, 20, &pixel));
		test_eq_u32("converted CD=1 command selects GRAM", 0x1234, pixel);
	}
	test_category("CD=1 command reads with data conversion enabled");
	for (uint32_t i = 0; i < ARRAY_SIZE(CONVERSION_PROFILES); i++) {
		const struct conversion_profile *profile = &CONVERSION_PROFILES[i];
		uint8_t control[sizeof(reference_id)] = { 0 };
		uint8_t converted[sizeof(reference_id)] = { 0 };

		printf("# command read with %s\n", profile->name);
		test_check("controller reset before CD=1 control read", lcd_reset_and_init_controller());
		test_check("CD=1 control read completes", dif_read_bytes(false, control, sizeof(control)));
		test_check("controller reset before converted CD=1 read", lcd_reset_and_init_controller());
		test_check("converted CD=1 read completes",
			dif_read_bytes_with_conversion(profile->conversion, false, converted, sizeof(converted)));
		test_eq_memory("CD=1 read bypasses data conversion", control, converted, sizeof(converted));
	}

	test_category("GRAM reads with BSCONF");
	for (uint32_t i = 0; i < ARRAY_SIZE(LCD_BSCONF_PROFILES); i++) {
		const struct lcd_bsconf_profile *profile = &LCD_BSCONF_PROFILES[i];
		uint8_t gram[16] = { 0 };

		test_check("controller reset before GRAM BSCONF", lcd_reset_and_init_controller());
		lcd_command_bsconf = DIF_CSREG_BSCONF_1x8BIT;
		test_check("GRAM reference stripe write completes",
			lcd_draw_solid(DIF_CSREG_BSCONF_1x8BIT, 0, 1, profile->color));
		test_check("GRAM BSCONF read completes", lcd_read_gram(profile->value, 0, gram, sizeof(gram)));
		int32_t offset = find_pixel(gram, sizeof(gram), profile->color);
		printf("# GRAM BSCONF %s: pixel offset=%d\n", profile->name, (int) offset);
		test_check("GRAM BSCONF read contains expected RGB565 pixel", offset >= 0);
	}
	test_eq_u32("reads have no FIFO errors", 0, DIF_ERRIRQSS &
		(DIF_ERRIRQSS_RXFUFL | DIF_ERRIRQSS_RXFOFL));

	test_category("CD=0 GRAM reads with data conversion enabled");
	const uint16_t RX_TEST_Y = 21;
	const uint16_t RX_TEST_COLOR = 0xF800;
	for (uint32_t i = 0; i < ARRAY_SIZE(CONVERSION_PROFILES); i++) {
		const struct conversion_profile *profile = &CONVERSION_PROFILES[i];
		uint8_t control[8] = { 0 };
		uint8_t converted[sizeof(control)] = { 0 };

		printf("# GRAM read with %s\n", profile->name);
		test_check("controller reset before CD=0 control read", lcd_reset_and_init_controller());
		test_check("CD=0 control stripe write completes",
			lcd_draw_solid(DIF_CSREG_BSCONF_1x8BIT, RX_TEST_Y, 1, RX_TEST_COLOR));
		test_check("CD=0 control read prepares GRAM", lcd_prepare_gram(RX_TEST_Y));
		test_check("CD=0 control read completes", dif_read_bytes(true, control, sizeof(control)));
		test_check("controller reset before converted CD=0 read", lcd_reset_and_init_controller());
		test_check("converted CD=0 reference stripe write completes",
			lcd_draw_solid(DIF_CSREG_BSCONF_1x8BIT, RX_TEST_Y, 1, RX_TEST_COLOR));
		test_check("converted CD=0 read prepares GRAM", lcd_prepare_gram(RX_TEST_Y));
		test_check("converted CD=0 read completes",
			dif_read_bytes_with_conversion(profile->conversion, true, converted, sizeof(converted)));
		test_eq_memory("CD=0 read bypasses data conversion", control, converted, sizeof(converted));
	}

	test_category("CD=0 data conversion with direct polling BSCONF");
	static const struct write_conversion_profile {
		const char *name;
		uint16_t input;
		uint16_t expected;
	} WRITE_CONVERSION_PROFILES[] = {
		{ "BMREG", 0xF801, 0xF802 },
		{ "BCREG", 0xF800, 0xF901 },
		{ "INVERT_BIT zero-to-one", 0xF800, 0xF901 },
		{ "INVERT_BIT one-to-zero", 0xF901, 0xF800 },
	};
	for (uint32_t bs = 0; bs < ARRAY_SIZE(LCD_DIRECT_PROFILES); bs++) {
		const struct lcd_bsconf_profile *bsconf = &LCD_DIRECT_PROFILES[bs];

		for (uint32_t conversion = 0; conversion < ARRAY_SIZE(WRITE_CONVERSION_PROFILES); conversion++) {
			const struct write_conversion_profile *profile = &WRITE_CONVERSION_PROFILES[conversion];
			uint16_t pixel = 0;

			printf("# conversion %s with BSCONF %s\n", profile->name, bsconf->name);
			test_check("controller reset before converted write", lcd_reset_and_init_controller());
			test_check("converted write prepares GRAM", lcd_prepare_gram(0));
			DIF_RUNCTRL = 0;
			if (conversion == 0) {
				set_bmreg_mapping(0, 1);
				set_bmreg_mapping(1, 0);
			} else if (conversion == 1) {
				DIF_BCSEL0 = 1;
				DIF_BCREG = 1;
			} else {
				DIF_INVERT_BIT = 1;
			}
			DIF_RUNCTRL = DIF_RUNCTRL_RUN;
			test_check("converted pixel write completes", lcd_write_pixels(bsconf->value, 1, profile->input));
			DIF_RUNCTRL = 0;
			reset_data_conversion();
			DIF_RUNCTRL = DIF_RUNCTRL_RUN;
			test_check("converted pixel read completes", lcd_read_pixel_1x8(0, &pixel));
			test_eq_u32("converted RGB565 pixel matches", profile->expected, pixel);
		}
	}
	uint16_t pbc_pixel = 0;
	test_check("CD=0 PBCCON pixel write completes", probe_pbc_lcd_data(22, 0x07E0, &pbc_pixel));
	test_eq_u32("CD=0 PBCCON removes packet markers and preserves RGB565", 0x07E0, pbc_pixel);

	return test_finish();
}
