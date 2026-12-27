#pragma once

#include <gen/peripheral/gpu/W218X.h>
#include <gen/peripheral/gpu/W218X_CFG.h>
#include <gen/peripheral/gpu/W218X_HOST.h>
#include <pmb887x.h>
#include <stdbool.h>
#include <stdint.h>

#define ATI_MM_BASE 0x00010000U
#define ATI_CHIP_ID 0x574B1002U
#define ATI_SRAM_BASE 0x00100000U
#define ATI_SRAM_SIZE 0x00020000U
#define ATI_SDRAM_BASE 0x00800000U
#define ATI_SDRAM_SIZE 0x00200000U
#define ATI_CLI_BUFFER (ATI_SRAM_BASE + 0x1BF80U)
#define ATI_CRTC_H_TOTAL 320U
#define ATI_CRTC_V_TOTAL 330U
#define ATI_GRAPHIC_LATCH_UPDATE \
	(W218X_GRAPHIC_DB_BUF_CNTL_EN_DB_BUF | W218X_GRAPHIC_DB_BUF_CNTL_DB_BUF_CNTL_UPDATE)

enum ati_lcd_pad {
	ATI_LCD_PAD_LCDD8 = 8,
	ATI_LCD_PAD_LCDD16 = 16,
	ATI_LCD_PAD_LCDD17 = 17,
	ATI_LCD_PAD_DCLK = 18,
	ATI_LCD_PAD_SS = 19,
	ATI_LCD_PAD_LS = 20,
	ATI_LCD_PAD_GS = 21,
	ATI_LCD_PAD_GCLK = 22,
	ATI_LCD_PAD_GOE = 23,
	ATI_LCD_PAD_REV = 24,
	ATI_LCD_PAD_FRAME = 25,
};

enum ati_lcd_pad_input {
	ATI_LCD_PAD_INPUT_LS = 18,
	ATI_LCD_PAD_INPUT_GS = 19,
	ATI_LCD_PAD_INPUT_SS = 20,
	ATI_LCD_PAD_INPUT_GOE = 21,
	ATI_LCD_PAD_INPUT_REV = 22,
	ATI_LCD_PAD_INPUT_DCLK = 23,
	ATI_LCD_PAD_INPUT_GCLK = 24,
	ATI_LCD_PAD_INPUT_FRAME = 25,
};

extern uint32_t ati_read_timeouts;

bool ati_power_on(void);
void ati_select(uint32_t index, uint32_t bam);
uint32_t ati_status_read(void);
uint8_t ati_cfg_read(uint32_t index);
void ati_cfg_write(uint32_t index, uint8_t value);
bool ati_wait_read_ready(void);
void ati_address_write(uint32_t bam, uint32_t address);
bool ati_read32(uint32_t address, uint32_t *value);
uint32_t ati_read(uint32_t address);
void ati_write32(uint32_t address, uint32_t value);
void ati_write_words(uint32_t address, const uint32_t *words, size_t count);
void ati_read_words(uint32_t address, uint32_t *words, size_t count);
uint32_t ati_mm_read(uint32_t offset);
void ati_mm_write(uint32_t offset, uint32_t value);
void ati_mm_update(uint32_t offset, uint32_t clear, uint32_t set);
void ati_soft_reset(void);
bool ati_int0_is_low(void);
/* An interrupt must drive MM_INT0 low. Checks that only @mask of DSP_INT_MASK keeps it off the pin. */
bool ati_int0_is_masked_by(uint32_t mask);
void ati_pll2_start(void);
void ati_sdram_control(uint32_t control);
void ati_sdram_start(void);
bool ati_engine_wait_idle(stopwatch_t started, uint32_t timeout_us);
void ati_cli_start(uint32_t commands, uint32_t data);
bool ati_cli_wait_complete(stopwatch_t started);
bool ati_cli_execute(uint32_t commands, uint32_t data, uint32_t *elapsed_us);
void ati_crtc_start(uint32_t enables);
void ati_cli_register_access(bool enabled);
