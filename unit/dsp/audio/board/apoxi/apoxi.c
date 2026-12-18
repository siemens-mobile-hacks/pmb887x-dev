#include <pmb887x.h>
#include <stopwatch.h>
#include <gen/dsp.h>

#include "dsp/audio/board.h"
#include "dsp/dsp-hw.h"
#include "dsp/runtime.h"
#include "test.h"

/*
 * The VS7 PCM recorder (aud_pcm_rec_handle_event, a0443ec0) switches the AFE on with VB_ON and starts VM_CMD PCM_REC.
 * Its DSP_INT2 handler (aud_int2_hisr, a043b294) copies each block of 160 samples from shared memory 0xF60014E4
 * (aud_pcm_rec_copy_block, a044433c).
 */
#define AUDIO_PIPE				2
#define RECORD_SAMPLE_RATE_HZ	8000
#define RECORD_BLOCK_OFFSET		0x0272
#define RECORD_BLOCK_FRAMES		160
#define RECORD_READY_FLAG		BIT(8)
#define RECORD_TIMEOUT_MS		100
#define VM_GAIN_UNITY			0x7FFF
#define VTXCTRL_MIC1_24_DB		(TEAK_AFE_VTXCTRL_TXMODE_TALK | TEAK_AFE_VTXCTRL_TXINSEL_MIC1 | \
	TEAK_AFE_VTXCTRL_TXINEN | (4 << TEAK_AFE_VTXCTRL_TXGAIN_SHIFT))

enum vb_on_parameter {
	VB_ON_SWITCH,
	VB_ON_VRXCTRL1,
	VB_ON_VRXCTRL2,
	VB_ON_VTXCTRL,
	VB_ON_RATESW,
	VB_ON_CSEL,
	VB_ON_NUM0,
	VB_ON_DEN0,
	VB_ON_NUM1,
	VB_ON_DEN1,
	VB_ON_RXCONF,
	VB_ON_TXCONF,
	VB_ON_OUT_MODE,
	VB_ON_PARAMETERS,
};

enum vb_on_switch {
	VB_ON_SWITCH_OFF = 0,
	VB_ON_SWITCH_AFE = 2,
};

enum vm_cmd_parameter {
	VM_CMD_MODE,
	VM_CMD_ALPHA0,
	VM_CMD_ALPHA1,
	VM_CMD_BETA0,
	VM_CMD_BETA1,
	VM_CMD_GAMMA0,
	VM_CMD_GAMMA1,
	VM_CMD_PARAMETERS,
};

enum vm_mode {
	VM_MODE_OFF = 0,
	VM_MODE_PCM_REC = BIT(2),
};

const char *audio_board_get_name(void) {
	return BOARD_NAME;
}

bool audio_board_configure_clocks(void) {
	return dsp_hw_clocks_select_pll();
}

/* The VS7 firmware uses one shared memory layout for both Mask ROMs (dsp_shared_memory_init_pointers, a0431d98). */
bool audio_board_has_mask_rom(uint16_t mask_id) {
	return mask_id == 0x0603 || mask_id == 0x0604;
}

uint32_t audio_input_get_rate_hz(void) {
	return RECORD_SAMPLE_RATE_HZ;
}

size_t audio_input_get_block_frames(void) {
	return RECORD_BLOCK_FRAMES;
}

static bool vb_on_execute(const uint16_t *parameters) {
	return dsp_runtime_command_execute(AUDIO_PIPE, DSP_COMMAND_VB_ON, parameters, VB_ON_PARAMETERS, true);
}

static bool vm_cmd_execute(const uint16_t *parameters) {
	return dsp_runtime_command_execute(AUDIO_PIPE, DSP_COMMAND_VM_CMD, parameters, VM_CMD_PARAMETERS, true);
}

bool audio_input_start(void) {
	ADC_CLC = (1 << MOD_CLC_RMC_SHIFT) | MOD_CLC_EDIS;
	ADC_ANA_CTRL |= ADC_ANA_CTRL_BG_PWUP;
	stopwatch_usleep_wd(150);

	uint16_t vb_on[VB_ON_PARAMETERS] = {
		[VB_ON_SWITCH] = VB_ON_SWITCH_AFE,
		[VB_ON_VTXCTRL] = VTXCTRL_MIC1_24_DB,
	};
	uint16_t vm_cmd[VM_CMD_PARAMETERS] = {
		[VM_CMD_MODE] = VM_MODE_PCM_REC,
		[VM_CMD_ALPHA0] = VM_GAIN_UNITY,
	};
	DSP_COM_CLEAR = RECORD_READY_FLAG;
	return vb_on_execute(vb_on) && vm_cmd_execute(vm_cmd);
}

bool audio_input_read(int16_t *samples) {
	stopwatch_t start = stopwatch_get();
	while ((DSP_COM_STATUS & RECORD_READY_FLAG) == 0) {
		if (stopwatch_elapsed_ms(start) >= RECORD_TIMEOUT_MS) {
			printf("# Recorded block did not arrive: communication=%04lX\n", (uint32_t) DSP_COM_STATUS);
			return false;
		}
		test_watchdog_serve();
	}

	DSP_COM_CLEAR = RECORD_READY_FLAG;
	for (size_t i = 0; i < RECORD_BLOCK_FRAMES; i++)
		samples[i] = (int16_t) dsp_hw_shared_memory[RECORD_BLOCK_OFFSET + i];
	return true;
}

bool audio_input_stop(void) {
	static const uint16_t VM_CMD_OFF[VM_CMD_PARAMETERS] = { [VM_CMD_MODE] = VM_MODE_OFF };
	static const uint16_t VB_ON_OFF[VB_ON_PARAMETERS] = { [VB_ON_SWITCH] = VB_ON_SWITCH_OFF };
	bool stopped = vm_cmd_execute(VM_CMD_OFF);
	bool switched_off = vb_on_execute(VB_ON_OFF);

	ADC_ANA_CTRL &= ~ADC_ANA_CTRL_BG_PWUP;
	ADC_CLC = MOD_CLC_DISR;
	return stopped && switched_off;
}
