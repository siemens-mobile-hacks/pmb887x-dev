#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum dsp_recorder_format {
	DSP_RECORDER_PCM,
	DSP_RECORDER_IMA_ADPCM,
};

enum dsp_siemens_vm_mode {
	DSP_SIEMENS_VM_MODE_OFF = 0x0000,
	DSP_SIEMENS_VM_MODE_PCM_REC = 0x0010,
	DSP_SIEMENS_VM_MODE_ADPCM_REC = 0x0040,
};

enum dsp_apoxi_vm_mode {
	DSP_APOXI_VM_MODE_OFF = 0x0000,
	DSP_APOXI_VM_MODE_PCM_REC = 0x0004,
};

struct dsp_recorder {
	enum dsp_recorder_format format;
	uint16_t vm_mode;
	uint16_t ready_flag;
	uint16_t frame_address;
	uint16_t block_frames;
};

struct dsp_user_rom {
	const char *name;
	uint16_t mask_id;
	const uint8_t *container;
	size_t container_size;
	bool accepts_i2s_swap;
	bool supports_fc_notifications;
	bool uses_stm_command_timeout;
	const struct dsp_recorder *recorder;
};

const struct dsp_user_rom *dsp_user_rom_find(uint16_t mask_id);
bool dsp_user_rom_start(const struct dsp_user_rom **selected_rom);
