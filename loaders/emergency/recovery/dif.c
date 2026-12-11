#include "dif.h"

#include <pmb887x.h>

#include "dmac.h"
#include "cache.h"

#define DIF_TIMEOUT_MS			100
#define DIF_DMA_CHANNEL			0
#define DIF_DMA_MAX_WORDS		2048
#define DIF_PIXELS_PER_WORD		2

enum dif_mode {
	DIF_MODE_COMMAND,
	DIF_MODE_DATA,
	DIF_MODE_PIXELS,
};

static enum dif_mode dif_mode;
static uint32_t dif_dma_words[DIF_DMA_MAX_WORDS] __attribute__((aligned(16)));

void dif_configure_pins(void) {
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
	GPIO_PIN(GPIO_DIF_VD) = GPIO_PS_MANUAL | GPIO_DIR_IN;
}

void dif_configure(uint32_t lcdtim1, uint32_t lcdtim2) {
	DIF_CLC = 1 << MOD_CLC_RMC_SHIFT;
	DIF_RUNCTRL = 0;
	DIF_CON = 0;
	DIF_PERREG = DIF_PERREG_DIFPERMODE_PARALLEL;
	DIF_TXFIFO_CFG = DIF_TXFIFO_CFG_TXBS_8_WORD | DIF_TXFIFO_CFG_TXFA_4 | DIF_TXFIFO_CFG_TXFC;
	DIF_LCDTIM1 = lcdtim1;
	DIF_LCDTIM2 = lcdtim2;
	DIF_CSREG = DIF_CSREG_CS1 | DIF_CSREG_CD | DIF_CSREG_BSCONF_1x8BIT;
	DIF_RUNCTRL = DIF_RUNCTRL_RUN;
	dif_mode = DIF_MODE_COMMAND;

	DMAC_CH_CONFIG(DIF_DMA_CHANNEL) = 0;
	DMAC_TC_CLEAR = BIT(DIF_DMA_CHANNEL);
	DMAC_ERR_CLEAR = BIT(DIF_DMA_CHANNEL);
	DMAC_CONFIG = DMAC_CONFIG_ENABLE;
	dmac_request_select(DIF_DMA_TX_REQUEST, DIF_DMA_TX_SELECT);
}

void dif_set_reset(bool high) {
	gpio_init_output(GPIO_DIF_RESET1, GPIO_OS_NONE, GPIO_PS_MANUAL, high, GPIO_PPEN_PUSHPULL, GPIO_PDPU_NONE,
		GPIO_ENAQ_OFF);
}

void dif_wait_idle(void) {
	stopwatch_t start = stopwatch_get();
	while ((DIF_STAT & DIF_STAT_BSY) != 0 && stopwatch_elapsed_ms(start) < DIF_TIMEOUT_MS)
		wdt_serve();
}

static void dif_set_mode(enum dif_mode mode) {
	if (dif_mode == mode)
		return;

	dif_wait_idle();
	DIF_RUNCTRL = 0;
	if (mode == DIF_MODE_PIXELS) {
		DIF_TXFIFO_CFG = DIF_TXFIFO_CFG_TXBS_8_WORD | DIF_TXFIFO_CFG_TXFA_2;
		DIF_CSREG = DIF_CSREG_CS1 | DIF_CSREG_BSCONF_2x8BIT;
		DIF_IMSC = DIF_IMSC_TXBREQ;
		DIF_DMAE = DIF_DMAE_TXBREQ;
	} else {
		DIF_DMAE = 0;
		DIF_IMSC = 0;
		DIF_TXFIFO_CFG = DIF_TXFIFO_CFG_TXBS_8_WORD | DIF_TXFIFO_CFG_TXFA_4 | DIF_TXFIFO_CFG_TXFC;
		DIF_CSREG = DIF_CSREG_CS1 | DIF_CSREG_BSCONF_1x8BIT | (mode == DIF_MODE_COMMAND ? DIF_CSREG_CD : 0);
	}
	DIF_RUNCTRL = DIF_RUNCTRL_RUN;
	dif_mode = mode;
}

static void dif_write_byte(enum dif_mode mode, uint8_t value) {
	dif_set_mode(mode);
	dif_wait_idle();
	DIF_TXD = value;
}

void dif_write_command(uint8_t command) {
	dif_write_byte(DIF_MODE_COMMAND, command);
}

void dif_write_data(const uint8_t *data, uint32_t size) {
	for (uint32_t i = 0; i < size; i++)
		dif_write_byte(DIF_MODE_DATA, data[i]);
}

static void dif_write_pixel(uint16_t pixel) {
	uint8_t bytes[] = { pixel >> 8, pixel };
	dif_write_data(bytes, sizeof(bytes));
}

static bool dif_is_dma_finished(void) {
	return ((DMAC_RAW_TC_STATUS | DMAC_RAW_ERR_STATUS) & BIT(DIF_DMA_CHANNEL)) != 0;
}

static void dif_dma_transfer(const uint32_t *words, uint32_t count, bool is_source_incremented) {
	cache_clean_range(words, (is_source_incremented ? count : 1) * 4);
	dif_set_mode(DIF_MODE_PIXELS);
	DMAC_TC_CLEAR = BIT(DIF_DMA_CHANNEL);
	DMAC_ERR_CLEAR = BIT(DIF_DMA_CHANNEL);
	DMAC_CH_SRC_ADDR(DIF_DMA_CHANNEL) = (uint32_t) words;
	DMAC_CH_DST_ADDR(DIF_DMA_CHANNEL) = (uint32_t) &DIF_TXD;
	DMAC_CH_LLI(DIF_DMA_CHANNEL) = 0;
	DMAC_CH_CONTROL(DIF_DMA_CHANNEL) = (
		count |
		DMAC_CH_CONTROL_SB_SIZE_SZ_4 |
		DMAC_CH_CONTROL_DB_SIZE_SZ_4 |
		DMAC_CH_CONTROL_S_WIDTH_DWORD |
		DMAC_CH_CONTROL_D_WIDTH_DWORD |
		DMAC_CH_CONTROL_S_AHB1 |
		DIF_DMA_TX_AHB |
		DMAC_CH_CONTROL_I |
		(is_source_incremented ? DMAC_CH_CONTROL_SI : 0)
	);
	DMAC_CH_CONFIG(DIF_DMA_CHANNEL) = (
		(DIF_DMA_TX_REQUEST << DMAC_CH_CONFIG_DST_PERIPH_SHIFT) |
		DMAC_CH_CONFIG_FLOW_CTRL_MEM2PER |
		DMAC_CH_CONFIG_ENABLE
	);
	DIF_ISR = DIF_ISR_TXBREQ;

	stopwatch_t start = stopwatch_get();
	while (!dif_is_dma_finished() && stopwatch_elapsed_ms(start) < DIF_TIMEOUT_MS)
		wdt_serve();
	DMAC_CH_CONFIG(DIF_DMA_CHANNEL) = 0;
}

static uint32_t dif_pack_pixels(uint16_t first, uint16_t second) {
	return __builtin_bswap16(first) | ((uint32_t) __builtin_bswap16(second) << 16);
}

void dif_write_pixels(const uint16_t *pixels, uint32_t count) {
	uint32_t words = count / DIF_PIXELS_PER_WORD;
	for (uint32_t done = 0; done < words;) {
		uint32_t chunk = MIN(words - done, DIF_DMA_MAX_WORDS);
		for (uint32_t i = 0; i < chunk; i++) {
			const uint16_t *pair = &pixels[(done + i) * DIF_PIXELS_PER_WORD];
			dif_dma_words[i] = dif_pack_pixels(pair[0], pair[1]);
		}
		dif_dma_transfer(dif_dma_words, chunk, true);
		done += chunk;
	}
	if (count % DIF_PIXELS_PER_WORD != 0)
		dif_write_pixel(pixels[count - 1]);
}

void dif_fill_pixels(uint16_t color, uint32_t count) {
	static uint32_t fill_word __attribute__((aligned(16)));
	fill_word = dif_pack_pixels(color, color);

	uint32_t words = count / DIF_PIXELS_PER_WORD;
	for (uint32_t done = 0; done < words;) {
		uint32_t chunk = MIN(words - done, DIF_DMA_MAX_WORDS);
		dif_dma_transfer(&fill_word, chunk, false);
		done += chunk;
	}
	if (count % DIF_PIXELS_PER_WORD != 0)
		dif_write_pixel(color);
}
