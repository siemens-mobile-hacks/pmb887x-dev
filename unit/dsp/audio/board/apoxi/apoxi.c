#include <pmb887x.h>

#ifdef BOARD_PLATFORM_APOXI
#include <stopwatch.h>
#include <gen/dsp.h>

#include "dsp/audio/board.h"
#include "dsp/audio/recorder.h"
#include "dsp/dsp-hw.h"
#include "dsp/runtime.h"
#include "test.h"

#define AUDIO_PIPE				2
#define VM_GAIN_UNITY			0x7FFF
#ifdef TEAK_AFE_VTXCTRL_TXINEN
#define VTXCTRL_INPUT_24_DB		(TEAK_AFE_VTXCTRL_TXINEN | (4 << TEAK_AFE_VTXCTRL_TXGAIN_SHIFT))
#else
#define VTXCTRL_INPUT_24_DB		(TEAK_AFE_VTXCTRL_VMIC_VOLT_2_2 | TEAK_AFE_VTXCTRL_TXGAIN3)
#endif
#if defined(BOARD_MICROPHONE_PORT_OUT_DSP_AFE_MIC1)
#define VTXCTRL_MICROPHONE		TEAK_AFE_VTXCTRL_TXINSEL_MIC1
#elif defined(BOARD_MICROPHONE_PORT_OUT_DSP_AFE_MIC2)
#define VTXCTRL_MICROPHONE		TEAK_AFE_VTXCTRL_TXINSEL_MIC2
#endif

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

static bool vb_on_execute(const uint16_t *parameters) {
	return dsp_runtime_command_execute(AUDIO_PIPE, DSP_COMMAND_VB_ON, parameters, VB_ON_PARAMETERS, true);
}

static bool vm_cmd_execute(const uint16_t *parameters) {
	return dsp_runtime_command_execute(AUDIO_PIPE, DSP_COMMAND_VM_CMD, parameters, VM_CMD_PARAMETERS, true);
}

bool audio_input_start(enum audio_input input, const struct dsp_recorder *recorder) {
	if (input != AUDIO_INPUT_MICROPHONE) {
		printf("# The APOXI driver records only the AFE microphone\n");
		return false;
	}
	dsp_recorder_reset(recorder);
#ifndef VTXCTRL_MICROPHONE
	printf("# The board has no microphone on the AFE\n");
	return false;
#else
	ADC_CLC = (1 << MOD_CLC_RMC_SHIFT) | MOD_CLC_EDIS;
	ADC_ANA_CTRL |= ADC_ANA_CTRL_BG_PWUP;
	stopwatch_usleep_wd(150);

	uint16_t vb_on[VB_ON_PARAMETERS] = {
		[VB_ON_SWITCH] = VB_ON_SWITCH_AFE,
		[VB_ON_VTXCTRL] = TEAK_AFE_VTXCTRL_TXMODE_TALK | VTXCTRL_MICROPHONE | VTXCTRL_INPUT_24_DB,
	};
	uint16_t vm_cmd[VM_CMD_PARAMETERS] = {
		[VM_CMD_MODE] = recorder->vm_mode,
		[VM_CMD_ALPHA0] = VM_GAIN_UNITY,
	};
	return vb_on_execute(vb_on) && vm_cmd_execute(vm_cmd);
#endif
}

bool audio_input_stop(void) {
	static const uint16_t VM_CMD_OFF[VM_CMD_PARAMETERS] = { [VM_CMD_MODE] = DSP_APOXI_VM_MODE_OFF };
	static const uint16_t VB_ON_OFF[VB_ON_PARAMETERS] = { [VB_ON_SWITCH] = VB_ON_SWITCH_OFF };
	bool stopped = vm_cmd_execute(VM_CMD_OFF);
	bool switched_off = vb_on_execute(VB_ON_OFF);

	ADC_ANA_CTRL &= ~ADC_ANA_CTRL_BG_PWUP;
	ADC_CLC = MOD_CLC_DISR;
	return stopped && switched_off;
}
#endif
