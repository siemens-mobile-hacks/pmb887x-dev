#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum audio_script_format {
	AUDIO_SCRIPT_FORMAT_PMB8875,
	AUDIO_SCRIPT_FORMAT_PMB8876,
};

enum audio_script_entry {
	AUDIO_SCRIPT_ENTRY_OPEN,
	AUDIO_SCRIPT_ENTRY_CLOSE,
	AUDIO_SCRIPT_ENTRY_ADD,
	AUDIO_SCRIPT_ENTRY_REMOVE,
	AUDIO_SCRIPT_ENTRY_SET_VOLUME,
};

enum audio_script_opcode {
	AUDIO_SCRIPT_OP_NO_CMD = 0x00,
	AUDIO_SCRIPT_OP_FILTER_SET_FIRST = 0x01,
	AUDIO_SCRIPT_OP_FILTER_SET_LAST = 0x0B,
	AUDIO_SCRIPT_OP_POST_FILT = 0x0C,
	AUDIO_SCRIPT_OP_SESSION_VOLUME = 0x0E,
	AUDIO_SCRIPT_OP_ASET_AMP_G = 0x11,
	AUDIO_SCRIPT_OP_ACTRL_PP_AM = 0x12,
	AUDIO_SCRIPT_OP_ACCK_CTRL = 0x13,
	AUDIO_SCRIPT_OP_ASWIT_MUX = 0x14,
	AUDIO_SCRIPT_OP_ASET_ADC_SR = 0x15,
	AUDIO_SCRIPT_OP_ASET_DAC_SR = 0x16,
	AUDIO_SCRIPT_OP_ACON_MODE_S = 0x17,
	AUDIO_SCRIPT_OP_ASET_MUX_I = 0x18,
	AUDIO_SCRIPT_OP_AMONO_CTRL = 0x19,
	AUDIO_SCRIPT_OP_AST_CTRL = 0x1A,
	AUDIO_SCRIPT_OP_AADC_CTRL = 0x1B,
	AUDIO_SCRIPT_OP_ADAC_CTRL = 0x1C,
	AUDIO_SCRIPT_OP_ASET_VOLT = 0x1D,
	AUDIO_SCRIPT_OP_AI2S_RX_C = 0x1E,
	AUDIO_SCRIPT_OP_AI2S_TX_C = 0x1F,
	AUDIO_SCRIPT_OP_DSET_LEVELS = 0x21,
	AUDIO_SCRIPT_OP_DCONF_AUX = 0x22,
	AUDIO_SCRIPT_OP_DSET_VM_PAR = 0x23,
	AUDIO_SCRIPT_OP_DCONF_VB_SY = 0x24,
	AUDIO_SCRIPT_OP_DCONF_2S = 0x25,
	AUDIO_SCRIPT_OP_DSET_VOL = 0x28,
	AUDIO_SCRIPT_OP_DSET_SCAL = 0x29,
	AUDIO_SCRIPT_OP_DSET_MIC_M = 0x2A,
	AUDIO_SCRIPT_OP_DCONF_JTAB = 0x2B,
	AUDIO_SCRIPT_OP_DCONF_LIB = 0x2C,
	AUDIO_SCRIPT_OP_DCONF_PCM_A = 0x2D,
	AUDIO_SCRIPT_OP_DUSER_14 = 0x2E,
	AUDIO_SCRIPT_OP_DUSER_15 = 0x2F,
	AUDIO_SCRIPT_OP_WAIT_MS = 0x30,
	AUDIO_SCRIPT_OP_EXT_LS_MIC = 0x31,
	AUDIO_SCRIPT_OP_EXIT = 0x32,
	AUDIO_SCRIPT_OP_JTAB_RESET = 0x33,
	AUDIO_SCRIPT_OP_EXT_LS = 0x34,
	AUDIO_SCRIPT_OP_EXT_MIC = 0x35,
	AUDIO_SCRIPT_OP_JTAB_BANK = 0x36,
	AUDIO_SCRIPT_OP_ASP_QUERY = 0x37,
	AUDIO_SCRIPT_OP_AUDIO_MUTE = 0x38,
	AUDIO_SCRIPT_OP_NOP = 0x39,
	AUDIO_SCRIPT_OP_DAFE_VRX1 = 0x3A,
	AUDIO_SCRIPT_OP_DAFE_VRX2 = 0x3B,
	AUDIO_SCRIPT_OP_DAFE_VTX = 0x3C,
	AUDIO_SCRIPT_OP_DAFE_RING = 0x3D,
	AUDIO_SCRIPT_OP_CALL_FUN_T = 0x3E,
	AUDIO_SCRIPT_OP_CALL_SUB_C = 0x3F,
};

enum audio_script_status {
	AUDIO_SCRIPT_STATUS_OK,
	AUDIO_SCRIPT_STATUS_END,
	AUDIO_SCRIPT_STATUS_EXIT,
	AUDIO_SCRIPT_STATUS_UNSUPPORTED,
	AUDIO_SCRIPT_STATUS_CORRUPT,
};

#define AUDIO_SCRIPT_SELECTORS_MAX	22
#define AUDIO_SCRIPT_ARGS_MAX		27
#define AUDIO_SCRIPT_DEPTH_MAX		32
#define AUDIO_SCRIPT_JTAB_GROUPS	8

struct audio_script {
	const uint16_t *words;
	size_t word_count;
	enum audio_script_format format;
	uint8_t hwid_count;
};

struct audio_script_command {
	enum audio_script_opcode opcode;
	uint8_t count;
	uint16_t args[AUDIO_SCRIPT_ARGS_MAX];
};

struct audio_script_frame {
	size_t pc;
	uint16_t remaining;
};

struct audio_script_run {
	const struct audio_script *script;
	uint8_t selectors[AUDIO_SCRIPT_SELECTORS_MAX];
	struct audio_script_frame stack[AUDIO_SCRIPT_DEPTH_MAX];
	size_t depth;
	uint16_t jtab_indices[AUDIO_SCRIPT_JTAB_GROUPS];
	uint16_t jtab_bank;
	uint16_t asp_query;
};

bool audio_script_init(struct audio_script *script, const uint16_t *words, size_t word_count);
uint16_t audio_script_get_mask_rom(const struct audio_script *script);
enum audio_script_status audio_script_start(
	struct audio_script_run *run,
	const struct audio_script *script,
	enum audio_script_entry entry
);
enum audio_script_status audio_script_next(struct audio_script_run *run, struct audio_script_command *command);
const char *audio_script_get_opcode_name(enum audio_script_opcode opcode);
